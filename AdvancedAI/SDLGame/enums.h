#pragma once

#include <limits>
#include <bitset>

namespace enums
{
	template<auto Ordinal> struct flags final
	{
		using bit_set = std::bitset<Ordinal>;

		using element = decltype(Ordinal);

		constexpr flags() {}

		template<std::same_as<element>... Values> constexpr flags(Values const &... values)
		{
			(_flags.set(static_cast<size_t>(values)), ...);
		}

		bool has(element const & value) const
		{
			return static_cast<size_t>(value) < Ordinal && _flags.test(static_cast<size_t>(value));
		}

		bit_set::reference operator[](element const & value) { return _flags[static_cast<size_t>(value)]; }

		bool operator[](element const & value) const { return _flags[static_cast<size_t>(value)]; }

		private:
		bit_set _flags;
	};
}