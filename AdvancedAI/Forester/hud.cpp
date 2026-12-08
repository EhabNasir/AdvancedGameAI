#include "hud.h"

using namespace hud;

namespace
{
	constexpr float const card_spacing = 15;

	constexpr float const card_width = 192;

	constexpr float const card_total = card_spacing + card_width;

	constexpr float const panning_speed = 1.f;
}

void overlay::update(app::context const & context, float const & delta_time, agent::set const & agents, world::space const & space, gfx::camera & camera)
{
	using enum app::text_alignment;
	using colors::grayscale;
	using colors::rgb;
	using enum gui::action;
	using gui::background;
	using gui::color;
	using enum gui::control;
	using gui::event;
	using gui::item;
	using gui::max_parent;
	using gui::min_parent;
	using gui::pixel_value;
	using gui::relative_parent;
	using gui::text_alignment;
	using gui::text_color;
	using numeric::point;

	_canvas.clear_items(_viewport);
	_canvas.clear_items(_cards_scroller);
	_canvas.set_bounds(_cards_scroller, {.left = pixel_value(_scroll_smoothed)});

	_canvas.set_bounds(_mouse,
	{
		.left = pixel_value(context.mouse().position.x()),
		.top = pixel_value(context.mouse().position.y()),
		.right = pixel_value(context.mouse().position.x() + 32.f),
		.bottom = pixel_value(context.mouse().position.y() + 32.f),
	});

	_entity_cards.clear();

	if (!agents.remaining())
	{
		item const game_over_message = _canvas.append(control_none, _viewport,
		{
			.left = relative_parent(0.25f),
			.top = relative_parent(0.4f),
			.right = relative_parent(0.75f),
			.bottom = relative_parent(0.6f),
		});

		_canvas.set_style(game_over_message, text_alignment
		{
			.horizontal = text_alignment_mid,
			.vertical = text_alignment_mid,
		});

		_canvas.set_style(game_over_message, text_color(rgb(0.5f, 0.f, 0.f)));
		_canvas.set_text(game_over_message, "All entities have perished.");
		_canvas.update(context);

		return;
	}

	float content_width = card_spacing;

	for (agent::handle const & agent : agents)
	{
		size_t const index = _entity_cards.size();
		float const card_offset = card_spacing + (card_total * index);

		_entity_cards.push_back(_canvas.append(control_input, _cards_scroller,
		{
			.left = pixel_value(card_offset),
			.top = relative_parent(0.05f),
			.right = pixel_value(card_offset + card_width),
			.bottom = relative_parent(0.95f),
		}));

		_canvas.set_name(_entity_cards.back(), "Card");

		if (_selected_index == index)
		{
			_canvas.set_style(_entity_cards.back(), color(rgb(0.f, 0.25f, 0.f)));

			_selected_agent = agent;
		}
		else
		{
			_canvas.set_style(_entity_cards.back(), color(grayscale(0.25f)));
		}

		content_width += card_total;
	}

	// Populate details.
	{
		size_t index = 0;

		for (agent::details const & details : agents.details())
		{
			item const & _card = _entity_cards[index];

			item const name_label = _canvas.append(control_none, _card,
			{
				.left = relative_parent(0.4f),
				.top = min_parent(),
				.right = relative_parent(0.95f),
				.bottom = relative_parent(0.3f),
			});

			_canvas.set_text(name_label, details.name);
			_canvas.set_style(name_label, text_alignment(text_alignment_max, text_alignment_max));
			_canvas.set_style(name_label, color(colors::transparent));

			index += 1;
		}
	}

	// Populate status.
	{
		size_t index = 0;

		for (agent::status const & status : agents.statuses())
		{
			item const & _card = _entity_cards[index];

			item const bar_background = _canvas.append(control_none, _card,
			{
				.top = relative_parent(0.9f),
			});

			_canvas.set_style(bar_background, color(grayscale(0.1f)));

			item const health_bar = _canvas.append(control_none, bar_background,
			{
				.right = relative_parent(status.health),
			});

			_canvas.set_style(health_bar, color(rgb(0.9f, 0, 0)));

			index += 1;
		}
	}

	// Populate goal.
	{
		size_t index = 0;

		for (agent::goal_queue const & goals : agents.goals())
		{
			item const goal_label = _canvas.append(control_none, _entity_cards[index],
			{
				.top = relative_parent(0.6f),
			});

			_canvas.set_style(goal_label, text_alignment(text_alignment_mid, text_alignment_min));
			_canvas.set_style(goal_label, color(colors::transparent));
			_canvas.set_text(goal_label, "");

			if (agent::goal * const overall_goal = goals.peek())
			{
				if (agent::goal * const current_task = overall_goal->get_next(space, agents))
				{
					_canvas.set_text(goal_label, current_task->name());
				}
			}

			index += 1;
		}
	}

	if (_selected_index)
	{
		if (*_selected_index >= agents.remaining())
		{
			_selected_index = std::nullopt;
		}
		else
		{
			agent::location const & agent_location = agents.locations()[*_selected_index];
			item const _arrow = _canvas.append(control_none, _viewport, {});

			_canvas.set_style(_arrow, background(_selection_arrow_texture));

			if (agent_location.origin == agent_location.target)
			{
				numeric::point const screen_position = camera.to_screen(agent_location.origin);

				_canvas.set_bounds(_arrow,
				{
					.left = pixel_value(screen_position.x() - 16.f),
					.top = pixel_value(screen_position.y() - 32.f),
					.right = pixel_value(screen_position.x() + 16.f),
					.bottom = pixel_value(screen_position.y()),
				});
			}
			else
			{
				numeric::point const screen_position = camera.to_screen(agent_location.target);

				_canvas.set_bounds(_arrow,
				{
					.left = pixel_value(screen_position.x() - 16.f),
					.top = pixel_value(screen_position.y() - 32.f),
					.right = pixel_value(screen_position.x() + 16.f),
					.bottom = pixel_value(screen_position.y()),
				});
			}
		}
	}

	_canvas.update(context, [&](event const & event)
	{
		if (event.item == _cards_view)
		{
			constexpr float const scroll_step = 150.f;
			float const scroll_max = std::max(0.f, content_width - event.box.get_width());
			float const scroll_offset = context.mouse().scroll * scroll_step;

			_scroll = std::clamp(_scroll - scroll_offset, -scroll_max, 0.f);

			return;
		}

		if (event.item == _viewport)
		{
			world::position const mouse_position = camera.to_world(context.mouse().position);

			numeric::point const grid_point = camera.to_screen(world::position(
				numeric::snap(mouse_position.x() - 0.5, 1.0),
				numeric::snap(mouse_position.y() - 0.5, 1.0)));

			float const tile_size = camera.get_tile_size();

			item const grid_cursor = _canvas.append(control_none, _viewport,
			{
				.left = pixel_value(grid_point.x()),
				.top = pixel_value(grid_point.y()),
				.right = pixel_value(grid_point.x() + tile_size),
				.bottom = pixel_value(grid_point.y() + tile_size),
			});

			_canvas.set_style(grid_cursor, background(_grid_cursor_texture));

			world::cell const cell = space.get_cell(mouse_position);

			if (cell.structure)
			{
				float const bottom_offset = 16;
				float const width = 160;
				float const height = 48;

				auto const tooltip_point = point(
					context.mouse().position.x() - (width / 2),
					(context.mouse().position.y() - height) - bottom_offset);

				auto const info_position = point(
					std::clamp(tooltip_point.x(), event.box.left(), event.box.right() - width),
					std::clamp(tooltip_point.y(), event.box.top(), event.box.bottom() - height));

				item const info_card = _canvas.append(control_none, _viewport,
				{
					.left = pixel_value(info_position.x()),
					.top = pixel_value(info_position.y()),
					.right = pixel_value(info_position.x() + width),
					.bottom = pixel_value(info_position.y() + height),
				});

				_canvas.set_style(info_card, color(grayscale(0.25f)));
				_canvas.set_style(info_card, text_color(grayscale(1.f)));
				_canvas.set_style(info_card, text_alignment(text_alignment_mid, text_alignment_mid));

				item const label = _canvas.append(control_none, info_card,
				{
					.bottom = relative_parent(0.8f),
				});

				_canvas.set_text(label, cell.structure->name);
				_canvas.set_style(label, color(grayscale(0.5f)));

				item const health_bar = _canvas.append(control_none, info_card,
				{
					.top = relative_parent(0.8f),
					.right = relative_parent(cell.health),
				});

				_canvas.set_style(health_bar, color(rgb(0.75f, 0.f, 0.f)));
			}

			if (event.actions[action_pan])
			{
				camera.move(world::position(-(context.mouse().relative * numeric::point::of(panning_speed * delta_time))));
			}
			else if (event.actions[action_tap] && _selected_index && !_interaction_handlers.empty())
			{
				for (auto const & handler : _interaction_handlers)
				{
					handler(mouse_position, _selected_agent);
				}
			}

			return;
		}

		if (_canvas.get_name(event.item) == "Card")
		{
			size_t const index = _canvas.get_index(event.item);
			bool const is_selected = (_selected_index == index);

			_canvas.set_style(event.item, color(is_selected ? rgb(0.f, 0.33f, 0.f) : grayscale(0.33f)));

			if (event.actions[gui::action_tap])
			{
				_selected_index = index;
			}

			return;
		}
	});

	_scroll_smoothed = std::lerp(_scroll_smoothed, _scroll, 0.1f);
}

overlay::overlay(app::context & context)
{
	using colors::grayscale;
	using enum gui::control;
	using gui::pixel_value;
	using gui::relative_parent;

	_selection_arrow_texture = context.load_image("assets/selection_arrow.png", SDL_SCALEMODE_LINEAR);
	_grid_cursor_texture = context.load_image("assets/grid_cursor.png", SDL_SCALEMODE_NEAREST);
	_viewport = _canvas.append(control_input, {});

	_canvas.set_font(context.load_sprite_font("assets/black_castle_mf.ttf", 24));

	_toolbar = _canvas.append(control_panel,
	{
		.top = relative_parent(0.85f),
	});

	_canvas.set_style(_toolbar, gui::color(grayscale(0.1f)));
	_canvas.set_style(_toolbar, gui::text_color(grayscale(0.9f)));

	_cards_view = _canvas.append(control_panel, _toolbar,
	{
		.left = pixel_value(card_spacing),
	});

	_canvas.set_style(_cards_view, gui::clip());

	_cards_scroller = _canvas.append(control_none, _cards_view, {});
	_mouse = _canvas.append(control_none, {});

	_canvas.set_style(_mouse, gui::clip());
	_canvas.set_cursors(context.load_image("assets/cursors.png", SDL_SCALEMODE_LINEAR));
}

void overlay::render(app::context & context)
{
	_canvas.render(context);
}
