#pragma once

#include <concepts>
#include <exception>
#include <memory>
#include <span>
#include <tuple>

namespace slots
{
	template<typename T> concept keyable = requires (T key)
	{
		{ T::none() } -> std::same_as<T>;
		{ T::make({}, {}) } -> std::same_as<T>;
		{ key.to_index() } -> std::same_as<typename T::index>;
		{ key.to_salt() } -> std::same_as<typename T::salt>;
	};

	struct key16 final
	{
		using index = uint16_t;

		using salt = uint16_t;

		static constexpr size_t const index_max = (1 << 14) - 1;

		static constexpr size_t const salt_max = (1 << 2) - 1;

		explicit constexpr key16(uint16_t raw) : _raw(raw) {}

		static constexpr key16 none() { return key16(0); }

		static key16 make(index const & key_index, salt const & key_salt)
		{
			return key16((key_index << 2) | (key_salt & 0x03));
		}

		index to_index() const
		{
			return static_cast<index>((_raw >> 2) & 0x3FFF); // Extract index (14 bits)
		}

		salt to_salt() const
		{
			return static_cast<salt>(_raw & 0x03); // Extract salt (2 bits)
		}

		operator uint16_t() const { return _raw; }

		private:
		uint16_t _raw = 0;
	};

	struct key32 final
	{
		using index = uint32_t;

		using salt = uint32_t;

		static constexpr size_t const index_max = (1 << 28) - 1;

		static constexpr size_t const salt_max = (1 << 4) - 1;

		explicit key32(uint32_t raw) : _raw(raw) {}

		static key32 none() { return key32(0); }

		static key32 make(index const & key_index, salt const & key_salt)
		{
			return key32((key_index << 4) | (key_salt & 0x0F));
		}

		index to_index() const
		{
			return static_cast<index>((_raw >> 4) & 0x0FFFFFFF);  // Extract index (28 bits)
		}

		salt to_salt() const
		{
			return static_cast<salt>(_raw & 0x0F); // Extract salt (4 bits)
		}

		operator uint32_t() const { return _raw; }

		private:
		uint32_t _raw = 0;
	};

	template<keyable Key, typename... Elements> struct map final
	{
		private:
		struct slot final
		{
			Key::index index = {};

			Key::salt salt = {};
		};

		using data_buffers = std::tuple<Elements *...>;

		public:
		template<size_t I> using element_t = std::remove_pointer_t<std::tuple_element_t<I, data_buffers>>;

		struct key_iterator final
		{
			using iterator_category = std::random_access_iterator_tag;
			using value_type        = Key;
			using difference_type   = std::ptrdiff_t;
			using pointer           = Key const*;
			using reference         = Key;

			explicit key_iterator(map const & context, size_t index) noexcept : _context(context), _current_index(index) {}

			key_iterator(key_iterator const & that) : key_iterator(that._context, that._current_index) {}

			key_iterator & operator=(key_iterator const & that) noexcept
			{
				_context = that._context;
				_current_index = that._current_index;

				return *this;
			}

			bool operator==(key_iterator const & that) const noexcept { return _current_index == that._current_index; }
    
			auto operator<=>(key_iterator const & that) const noexcept { return _current_index <=> that._current_index; }

			value_type operator*() const
			{
				size_t const slot_index = _context.get()._erase[_current_index];
				typename Key::salt const salt = _context.get()._slots[slot_index].salt;

				return Key::make(static_cast<typename Key::index>(slot_index), salt);
			}

			key_iterator & operator++()
			{
				++_current_index;
				
				return *this;
			}

			key_iterator operator++(int)
			{
				key_iterator temp = *this;
				++_current_index;

				return temp;
			}

			key_iterator & operator--()
			{
				--_current_index;

				return *this;
			}

			key_iterator operator--(int)
			{
				key_iterator temp = *this;

				--_current_index;

				return temp;
			}

			key_iterator & operator+=(difference_type n)
			{
				_current_index += n;

				return *this;
			}
    
			key_iterator operator+(difference_type n) const noexcept
			{ 
				return key_iterator(_context, _current_index + n);
			}

			difference_type operator-(key_iterator const & that) const noexcept
			{ 
				return static_cast<difference_type>(_current_index) - static_cast<difference_type>(that._current_index);
			}

			private:
			std::reference_wrapper<map const> _context;

			size_t _current_index = 0;
		};

		map() noexcept = default;

		// TODO: Copy and move semantics.
		map(map const & that) = delete;
		map(map && that) = delete;

		~map()
		{
			(std::ranges::destroy_n(std::get<Elements *>(_data), _len), ...);

			size_t const cap = _slots.size();

			(std::allocator<Elements>().deallocate(std::get<Elements*>(_data), cap), ...);
		}

		void reserve(size_t const & new_cap)
		{
			size_t const cap = _slots.size();

			if (cap < new_cap)
			{
				auto const resize_buffer = [&]<typename T>(T * & buffer)
				{
					std::allocator<T> allocator;
					T * const resized_buffer = allocator.allocate(new_cap);

					std::uninitialized_move(buffer, buffer + _len, resized_buffer);
					allocator.deallocate(buffer, cap);

					buffer = resized_buffer;
				};

				_slots.resize(new_cap);
				(resize_buffer(std::get<Elements *>(_data)), ...);
				_erase.resize(new_cap);

				// Add new items to the freelist
				for (size_t i = cap; i < new_cap; ++i)
				{
					slot & new_slot = _slots[i];

					new_slot.index = static_cast<Key::index>(i + 1);
					new_slot.salt = 1;
				}
			}
		}

		void clear() noexcept
		{
			(std::ranges::destroy_n(std::get<Elements *>(_data), _len), ...);

			for (size_t i = _next_free; i < _slots.size(); ++i)
			{
				slot & cleared_slot = _slots[i];

				cleared_slot.index = static_cast<Key::index>(i + 1);
				cleared_slot.salt = (cleared_slot.salt + 1) % Key::salt_max;

				if (cleared_slot.salt == 0)
				{
					cleared_slot.salt = 1;
				}
			}

			_next_free = 0;
			_len = 0;
		}

		template<typename... Values> Key insert(Values&&... values)
			requires (sizeof...(Values) == sizeof...(Elements)) && (std::same_as<std::decay_t<Values>, Elements> && ...)
		{
			if (_len == Key::index_max)
			{
				throw std::overflow_error("out of indices");
			}

			size_t const cap = _slots.size();

			if (_len == cap)
			{
				reserve(std::clamp<size_t>(cap + cap, 1, Key::index_max));
			}

			slot & redirect = _slots[_next_free];
			typename Key::index const index_of_redirect = _next_free;

			_next_free = redirect.index;
			redirect.index = static_cast<Key::index>(_len);

			// Construct each element into its dedicated buffer using the corresponding
			// element type (Elements) and the forwarded argument.
			(new (&std::get<Elements *>(_data)[redirect.index]) Elements(std::forward<Values>(values)), ...);

			_erase[redirect.index] = index_of_redirect;
			_len += 1;

			return Key::make(index_of_redirect, redirect.salt);
		}

		bool is_valid_key(Key const & key) const
		{
			typename Key::index const index = key.to_index();

			return (index < _slots.size()) && (key.to_salt() == _slots[index].salt);
		}

		bool erase(Key const & key)
		{
			typename Key::salt const salt = key.to_salt();

			if (salt == 0)
			{
				return false;
			}

			typename Key::index const index = key.to_index();

			if (index >= _slots.size())
			{
				return false;
			}

			slot & redirect = _slots[index];

			if (salt != redirect.salt)
			{
				return false;
			}

			typename Key::index const free_index = redirect.index;

			_len -= 1;

			if (_len > 0)
			{
				// Swap last item with the one to remove.
				if (free_index != _len)
				{
					(std::swap(std::get<Elements*>(_data)[free_index], std::get<Elements*>(_data)[_len]), ...);
				}

				_erase[free_index] = _erase[_len];
				_slots[_erase[free_index]].index = free_index;
			}

			(std::destroy_at(&std::get<Elements *>(_data)[_len]), ...);

			redirect.salt = (redirect.salt + 1) % Key::salt_max;

			if (redirect.salt == 0)
			{
				redirect.salt = 1;
			}

			redirect.index = _next_free;
			_next_free = index;

			return true;
		}

		key_iterator erase(key_iterator const & it)
		{
			if (it == end())
			{
				return it;
			}

			if (!erase(*it))
			{
				throw std::invalid_argument("invalid key iterator");
			}

			auto const pos = static_cast<size_t>(it - begin());

			if (pos >= _len)
			{
				return end();
			}

			return key_iterator(*this, pos);
		}

		template<size_t Index> element_t<Index> get(Key const & key) noexcept
		{
			slot const & redirect = _slots[key.to_index()];

			if (key.to_salt() != redirect.salt)
			{
				return nullptr;
			}

			return &std::get<Index>(_data)[redirect.index];
		}

		element_t<0> * get(Key const & key) noexcept requires (sizeof...(Elements) == 1)
		{
			typename Key::salt const salt = key.to_salt();

			if (salt == 0)
			{
				return nullptr;
			}

			slot const & redirect = _slots[key.to_index()];

			if (salt != redirect.salt)
			{
				return nullptr;
			}

			return &std::get<0>(_data)[redirect.index];
		}

		template<size_t Index> element_t<Index> * get(Key const & key) noexcept requires (sizeof...(Elements) > 1)
		{
			using tuple_element = element_t<Index>;

			typename Key::salt const salt = key.to_salt();

			if (salt == 0)
			{
				return static_cast<tuple_element *>(nullptr);
			}

			slot const & redirect = _slots[key.to_index()];

			if (salt != redirect.salt)
			{
				return static_cast<tuple_element *>(nullptr);
			}

			return &std::get<Index>(_data)[redirect.index];
		}

		element_t<0> const * get(Key const & key) const noexcept requires (sizeof...(Elements) == 1)
		{
			typename Key::salt const salt = key.to_salt();

			if (salt == 0)
			{
				return nullptr;
			}

			slot const & redirect = _slots[key.to_index()];

			if (salt != redirect.salt)
			{
				return nullptr;
			}

			return &std::get<0>(_data)[redirect.index];
		}

		template<size_t Index> element_t<Index> const * get(Key const & key) const noexcept requires (sizeof...(Elements) > 1)
		{
			using tuple_element = element_t<Index>;

			typename Key::salt const salt = key.to_salt();

			if (salt == 0)
			{
				return static_cast<tuple_element const *>(nullptr);
			}

			slot const & redirect = _slots[key.to_index()];

			if (salt != redirect.salt)
			{
				return static_cast<tuple_element const*>(nullptr);
			}

			return &std::get<Index>(_data)[redirect.index];
		}

		template<size_t Index = 0> std::span<element_t<Index>> values() noexcept
		{
			return std::span(std::get<Index>(_data), _len);
		}

		template<size_t Index = 0> std::span<element_t<Index> const> values() const noexcept
		{
			return std::span(std::get<Index>(_data), _len);
		}

		key_iterator begin() const noexcept { return key_iterator(*this, 0); }

		size_t capacity() const noexcept { return _slots.size(); }

		key_iterator end() const noexcept { return key_iterator(*this, _len); }

		size_t size() const noexcept { return _len; }

		private:
		std::vector<slot> _slots;

		data_buffers _data = {};

		std::vector<size_t> _erase;

		Key::index _next_free = {};

		size_t _len = 0;
	};

	template<typename... Elements> using map16 = map<key16, Elements...>;

	template<typename... Elements> using map32 = map<key32, Elements...>;
}
