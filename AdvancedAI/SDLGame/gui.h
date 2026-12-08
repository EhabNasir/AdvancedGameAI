#pragma once

#include <functional>
#include <ranges>
#include <variant>

#include "app.h"
#include "math.h"
#include "slots.h"

namespace gui
{
	enum constraint : uint8_t
	{
		constraint_pixel,
		constraint_relative,
	};

	struct constrained_value final
	{
		float scalar = 0;

		constraint constraint = constraint_pixel;

		static float unconstrain(constrained_value const & value, float const & min, float const & max);
	};

	inline constexpr constrained_value pixel_value(float const & scalar)
	{
		return
		{
			.scalar = static_cast<float>(scalar),
			.constraint = constraint_pixel,
		};
	}

	inline constexpr constrained_value relative_parent(float const & scalar)
	{
		return
		{
			.scalar = scalar,
			.constraint = constraint_relative,
		};
	}

	inline constexpr constrained_value max_parent() { return relative_parent(1.f); }

	inline constexpr constrained_value mid_parent() { return relative_parent(0.5f); }

	inline constexpr constrained_value min_parent() { return relative_parent(0.f); }

	struct bounds final
	{
		constrained_value left = min_parent();

		constrained_value top = min_parent();

		constrained_value right = max_parent();

		constrained_value bottom = max_parent();
	};

	using item = uint32_t;

	struct relatives final
	{
		item parent = {};

		item first_child = {};

		item last_child = {};

		item next_sibling = {};
	};

	struct background final
	{
		static constexpr size_t style_index = 0;

		app::texture texture;
	};

	struct clip final
	{
		static constexpr size_t style_index = 1;
	};

	struct color final
	{
		static constexpr size_t style_index = 2;

		SDL_Color value = colors::white;
	};

	struct text_color final
	{
		static constexpr size_t style_index = 3;

		SDL_Color value = colors::transparent;
	};

	struct text_alignment final
	{
		static constexpr size_t style_index = 4;

		app::text_alignment horizontal = app::text_alignment_min;

		app::text_alignment vertical = app::text_alignment_max;
	};

	struct text_font final
	{
		static constexpr size_t style_index = 5;

		std::shared_ptr<app::sprite_font> font;
	};

	using style = std::variant<background, clip, color, text_color, text_alignment, text_font>;

	enum control : uint8_t
	{
		control_none,
		control_panel,
		control_input,
	};

	enum action : uint8_t
	{
		action_tap,
		action_pan,
		action_max,
	};

	using action_flags = enums::flags<action_max>;

	struct event final
	{
		shape::aabb box;

		item item = {};

		action_flags actions = {};
	};

	enum cursor
	{
		cursor_default,
		cursor_pointing,
		cursor_grabbing,
		cursor_max,
	};

	struct canvas final
	{
		struct child_iterator final
		{
			using iterator_category = std::forward_iterator_tag;

			using value_type = item;

			using difference_type = std::ptrdiff_t;

			using reference = item;

			child_iterator() noexcept {}

			explicit child_iterator(canvas const & canvas, item const & child) noexcept : _canvas(&canvas), _child(child) {}

			child_iterator & operator=(child_iterator const & that)
			{
				_canvas = that._canvas;
				_child = that._child;

				return *this;
			}

			item operator*() const { return _child; }

			child_iterator & operator++();

			child_iterator operator++(int);

			bool operator==(child_iterator const & that) const { return _child == that._child; }

			private:
			canvas const * _canvas = nullptr;

			item _child = {};
		};

		using event_callback = std::function<void(event const &)>;

		using child_range = std::ranges::subrange<child_iterator, child_iterator>;

		canvas() = default;

		item append(control const & control, bounds const & bounds);

		item append(control const & control, item const & item, bounds const & bounds);

		child_range children() const;

		child_range children(item const & item) const;

		void clear_items();

		void clear_items(item const & item);

		void clear_style(item const & item);

		size_t get_index(item const & item) const;

		std::string_view get_name(item const & item) const;

		relatives get_relatives(item const & item) const;

		void render(app::context & context);

		void update(app::context const & context, event_callback const & on_event = nullptr);

		void set_bounds(item const & item, bounds const & bounds);

		void set_cursors(app::texture const & texture);

		void set_font(app::sprite_font const & font);

		void set_name(item const & item, std::string_view const & name);

		void set_style(item const & item, style const & style);

		void set_text(item const & item, std::string_view const & text);

		private:
		struct structure final // 64
		{
			bounds bounds; // 32

			gui::relatives relatives; // 16

			uint32_t index = 0; // 4

			slots::key16 name = slots::key16::none(); // 2

			slots::key16 text = slots::key16::none(); // 2

			control control = control_none; // 1
		};

		struct stylesheet final // 32
		{
			std::shared_ptr<app::sprite_font> text_font; // 8

			app::texture background; // 8

			SDL_Color color = {}; // 4

			SDL_Color text_color = colors::grayscale(0); // 4

			text_alignment text_alignment; // 2

			std::bitset<std::variant_size_v<style>> style_flags = {}; // 1

			static stylesheet layer(stylesheet const & underlay, stylesheet const & overlay);
		};

		struct layout final // 64
		{
			stylesheet stylesheet; // 32

			shape::aabb box; // 16

			item item; // 4

			slots::key16 text = slots::key16::none(); // 2

			control control = control_none; // 1
		};

		app::sprite_font _default_font;
		
		app::texture _default_cursor;

		slots::map32<stylesheet, structure> _appended_items;

		std::vector<layout> _layouts;

		slots::map16<std::string> _strings;

		std::vector<std::string> _string_pool;

		cursor _cursor_state = cursor_default;

		item _first_child = {};

		item _last_child = {};

		void assign_string(slots::key16 & string, std::string_view const & data);

		size_t cascade_layout(item const & root, size_t const & layout_index, stylesheet const & base_stylesheet);

		void cascade_layouts();

		size_t compute_layout(item const & root, size_t const & layout_index, shape::aabb const & parent_box);

		void compute_layouts(shape::aabb const & root_bounds);
	};
}
