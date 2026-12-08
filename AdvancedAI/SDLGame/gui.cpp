#include "gui.h"

using namespace gui;

void canvas::assign_string(slots::key16 & string, std::string_view const & data)
{
	if (!data.empty())
	{
		if (!string)
		{
			if (_string_pool.empty())
			{
				_string_pool.push_back("");
			}

			string = _strings.insert(std::move(_string_pool.back()));

			_string_pool.pop_back();
		}

		_strings.get(string)->assign(data);
	}
	else if (string)
	{
		_string_pool.push_back(std::move(*_strings.get(string)));
		_string_pool.back().clear();

		bool const string_erased = _strings.erase(string);

		app::assert(string_erased);

		string = slots::key16::none();
	}
}

canvas::child_iterator & canvas::child_iterator::operator++()
{
	_child = _canvas->_appended_items.get<1>(slots::key32(_child))->relatives.next_sibling;

	return *this;
}

canvas::child_iterator canvas::child_iterator::operator++(int)
{
	child_iterator const temp = *this;

	operator++();

	return temp;
}

item canvas::append(control const & control, bounds const & bounds)
{
	using slots::key32;

	key32 const appended = _appended_items.insert(stylesheet(), structure
	{
		.bounds = bounds,
		.control = control,
	});

	if (_last_child)
	{
		structure & last_child_structure = *_appended_items.get<1>(key32(_last_child));

		app::assert(!last_child_structure.relatives.next_sibling);

		last_child_structure.relatives.next_sibling = appended;
		_last_child = appended;
		_appended_items.get<1>(appended)->index = last_child_structure.index + 1;
	}
	else
	{
		_first_child = appended;
		_last_child = _first_child;
	}

	_layouts.clear();

	return appended;
}

item canvas::append(control const & control, item const & item, bounds const & bounds)
{
	using slots::key32;

	key32 const appended = _appended_items.insert(stylesheet(), structure
	{
		.bounds = bounds,
		.control = control,
	});

	structure & parent_structure = *_appended_items.get<1>(key32(item));

	if (parent_structure.relatives.last_child)
	{
		structure & last_child_structure = *_appended_items.get<1>(key32(parent_structure.relatives.last_child));

		app::assert(!last_child_structure.relatives.next_sibling);

		last_child_structure.relatives.next_sibling = appended;
		parent_structure.relatives.last_child = appended;
		_appended_items.get<1>(appended)->index = last_child_structure.index + 1;
	}
	else
	{
		parent_structure.relatives.first_child = appended;
		parent_structure.relatives.last_child = parent_structure.relatives.first_child;
	}

	_layouts.clear();

	return appended;
}

canvas::child_range canvas::children(item const & item) const
{
	return child_range(child_iterator(*this, _appended_items.get<1>(slots::key32(item))->relatives.first_child), child_iterator(*this, 0));
}

canvas::child_range canvas::children() const
{
	return child_range(child_iterator(*this, _first_child), child_iterator(*this, 0));
}

void canvas::clear_items()
{
	using slots::key32;

	for (std::string & string : _strings.values())
	{
		_string_pool.push_back(std::move(string));
	}

	_appended_items.clear();
	_strings.clear();
	_layouts.clear();

	_first_child = key32::none();
	_last_child = _first_child;
}

void canvas::clear_items(item const & item)
{
	using slots::key32;

	structure & item_structure = *_appended_items.get<1>(key32(item));

	while (item_structure.relatives.first_child)
	{
		auto const child = key32(item_structure.relatives.first_child);

		clear_items(item_structure.relatives.first_child);

		structure child_structure = *_appended_items.get<1>(child);

		assign_string(child_structure.text, "");
		assign_string(child_structure.name, "");

		bool const item_erased = _appended_items.erase(child);

		app::assert(item_erased);

		item_structure.relatives.first_child = child_structure.relatives.next_sibling;
	}

	item_structure.relatives.last_child = item_structure.relatives.first_child;

	_layouts.clear();
}

void canvas::clear_style(item const & item)
{
	_appended_items.get<0>(slots::key32(item))->style_flags.reset();
}

relatives canvas::get_relatives(item const & item) const
{
	return _appended_items.get<1>(slots::key32(item))->relatives;
}

size_t canvas::get_index(item const & item) const
{
	return _appended_items.get<1>(slots::key32(item))->index;
}

std::string_view canvas::get_name(item const & item) const
{
	slots::key16 const & name = _appended_items.get<1>(slots::key32(item))->name;

	return name ? *_strings.get(name) : std::string_view();
}

canvas::stylesheet canvas::stylesheet::layer(stylesheet const & underlay, stylesheet const & overlay)
{
	stylesheet stylesheet = underlay;

	if (overlay.style_flags[background::style_index])
	{
		stylesheet.background = overlay.background;
		stylesheet.style_flags[background::style_index] = true;
	}

	if (overlay.style_flags[color::style_index])
	{
		stylesheet.color = overlay.color;
		stylesheet.style_flags[color::style_index] = true;
	}

	if (overlay.style_flags[text_alignment::style_index])
	{
		stylesheet.text_alignment = overlay.text_alignment;
		stylesheet.style_flags[text_alignment::style_index] = true;
	}

	if (overlay.style_flags[text_color::style_index])
	{
		stylesheet.text_color = overlay.text_color;
		stylesheet.style_flags[text_color::style_index] = true;
	}

	if (overlay.style_flags[text_font::style_index])
	{
		stylesheet.text_font = overlay.text_font;
		stylesheet.style_flags[text_font::style_index] = true;
	}

	stylesheet.style_flags[clip::style_index] = overlay.style_flags[clip::style_index];

	return stylesheet;
}

void canvas::render(app::context & context)
{
	app::render_pass pass = context.render(std::nullopt);

	for (layout const & layout : _layouts)
	{
		if (layout.stylesheet.style_flags[background::style_index])
		{
			pass.render_sprite(layout.stylesheet.background, layout.box.top_left(),
			{
				.size = numeric::point(layout.box.get_width(), layout.box.get_height()),
				.tint_color = layout.stylesheet.style_flags[color::style_index] ? layout.stylesheet.color : colors::grayscale(1),
			});
		}
		else if (layout.stylesheet.style_flags[color::style_index])
		{
			pass.render_rect_solid(layout.stylesheet.color,
			{
				.x = layout.box.left(),
				.y = layout.box.top(),
				.w = layout.box.get_width(),
				.h = layout.box.get_height(),
			});
		}

		if (layout.stylesheet.style_flags[clip::style_index])
		{
			pass.set_clip(layout.box);
		}

		if (layout.text)
		{
			std::string const & text = *_strings.get(layout.text);

			pass.render_text(layout.stylesheet.style_flags[text_font::style_index] ? *layout.stylesheet.text_font : _default_font, layout.box, text,
			{
				.fill_color = layout.stylesheet.text_color,
				.horizontal_alignment = layout.stylesheet.text_alignment.horizontal,
				.vertical_alignment = layout.stylesheet.text_alignment.vertical,
			});
		}
	}

	pass.render_sheet(_default_cursor, context.mouse().position,
	{
		.columns = static_cast<size_t>(cursor_max),
		.frame = static_cast<size_t>(_cursor_state),
		.tint_color = colors::grayscale(1),
	});
}

void canvas::update(app::context const & context, event_callback const & on_event)
{
	using numeric::point;

	auto const [render_width, render_height] = context.get_display_size();
	auto const viewport = shape::aabb(point(), point(render_width, render_height));

	if (_layouts.empty())
	{
		_layouts.resize(_appended_items.size());
		compute_layouts(viewport);
	}

	_cursor_state = cursor_default;

	if (on_event)
	{
		bool const left_mouse_pressed = context.mouse().buttons.is_pressed(app::mouse_button_left);
		bool const right_mouse_held = context.mouse().buttons.is_held(app::mouse_button_right);

		for (size_t i = 0; i < _layouts.size(); i += 1)
		{
			layout const & layout = _layouts[(_layouts.size() - 1) - i];

			if (!layout.control)
			{
				continue;
			}

			if (layout.box.contains_point(context.mouse().position))
			{
				action_flags actions;

				if (layout.control == control_panel)
				{
					on_event(
					{
						.box = layout.box,
						.item = layout.item,
						.actions = actions,
					});

					break;
				}

				actions[action_tap] = left_mouse_pressed;
				actions[action_pan] = right_mouse_held;
				_cursor_state = right_mouse_held ? cursor_grabbing : cursor_pointing;

				on_event(
				{
					.box = layout.box,
					.item = layout.item,
					.actions = actions,
				});
			}
		}

		if (_layouts.empty())
		{
			_layouts.resize(_appended_items.size());
			compute_layouts(viewport);
		}
	}

	cascade_layouts();
}

size_t canvas::cascade_layout(item const & root, size_t const & index, stylesheet const & base_stylesheet)
{
	app::assert(index < _layouts.size());

	layout & layout = _layouts[index];

	layout.stylesheet = stylesheet::layer(base_stylesheet, *_appended_items.get<0>(slots::key32(root)));

	size_t updated_index = index + 1;

	for (item const & child : children(root))
	{
		updated_index = cascade_layout(child, updated_index, layout.stylesheet);
	}

	return updated_index;
}

void canvas::cascade_layouts()
{
	size_t index = 0;

	for (item const & child : children())
	{
		index = cascade_layout(child, index, {});
	}
}

size_t canvas::compute_layout(item const & root, size_t const & index, shape::aabb const & parent_box)
{
	using numeric::point;

	app::assert(index < _layouts.size());

	structure const & root_structure = *_appended_items.get<1>(slots::key32(root));
	layout & layout = _layouts[index];

	layout.box = shape::aabb(
		point(
			constrained_value::unconstrain(root_structure.bounds.left, parent_box.left(), parent_box.right()),
			constrained_value::unconstrain(root_structure.bounds.top, parent_box.top(), parent_box.bottom())),

		point(
			constrained_value::unconstrain(root_structure.bounds.right, parent_box.left(), parent_box.right()),
			constrained_value::unconstrain(root_structure.bounds.bottom, parent_box.top(), parent_box.bottom())));

	layout.item = root;
	layout.text = root_structure.text;
	layout.control = root_structure.control;

	size_t updated_index = index + 1;

	for (item const & child : children(root))
	{
		updated_index = compute_layout(child, updated_index, layout.box);
	}

	return updated_index;
}

void canvas::compute_layouts(shape::aabb const & root_bounds)
{
	size_t index = 0;

	for (item const & child : children())
	{
		index = compute_layout(child, index, root_bounds);
	}
}

void canvas::set_bounds(item const & item, bounds const & bounds)
{
	_appended_items.get<1>(slots::key32(item))->bounds = bounds;
}

void canvas::set_cursors(app::texture const & texture)
{
	_default_cursor = texture;
}

void canvas::set_font(app::sprite_font const & font)
{
	_default_font = font;
}

void canvas::set_name(item const & item, std::string_view const & name)
{
	assign_string(_appended_items.get<1>(slots::key32(item))->name, name);
}

void canvas::set_style(item const & item, style const & style)
{
	struct style_extraction final
	{
		explicit style_extraction(stylesheet & stylesheet) : _stylesheet(stylesheet) {}

		void operator()(background const & background)
		{
			_stylesheet.background = background.texture;
		}

		void operator()(clip const &) {}

		void operator()(color const & color)
		{
			_stylesheet.color = color.value;
		}

		void operator()(text_alignment const & text_alignment)
		{
			_stylesheet.text_alignment = text_alignment;
		}

		void operator()(text_color const & text_color)
		{
			_stylesheet.text_color = text_color.value;
		}

		void operator()(text_font const & text_font)
		{
			_stylesheet.text_font = text_font.font;
		}

		private:
		stylesheet & _stylesheet;
	};

	stylesheet & target_stylesheet = *_appended_items.get<0>(slots::key32(item));

	target_stylesheet.style_flags[style.index()] = true;

	std::visit(style_extraction(target_stylesheet), style);
}

void canvas::set_text(item const & item, std::string_view const & text)
{
	assign_string(_appended_items.get<1>(slots::key32(item))->text, text);
}

float constrained_value::unconstrain(constrained_value const & value, float const & min, float const & max)
{
	switch (value.constraint)
	{
		case constraint_pixel: return min + value.scalar;
		case constraint_relative: return min + ((max - min) * value.scalar);
		default: app::unreachable();
	}
};

