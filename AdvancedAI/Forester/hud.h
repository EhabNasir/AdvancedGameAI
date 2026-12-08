#pragma once

#include <optional>
#include <ranges>
#include <vector>

#include "Forester/agent.h"
#include "Forester/gfx.h"
#include "Forester/world.h"

#include "SDLGame/app.h"
#include "SDLGame/colors.h"
#include "SDLGame/gui.h"

namespace hud
{
	enum marker_icon
	{
		marker_icon_axe,
		marker_icon_pickaxe,
		marker_icon_hoe,
		marker_icon_sword,
		marker_icon_hammer,
		marker_icon_max,
	};

    struct overlay final
	{
		explicit overlay(app::context & context);

		template<std::invocable<world::position, agent::handle> callable> void on_interaction(callable && caller)
		{
			_interaction_handlers.push_back(std::forward<callable>(caller));
		}

		void render(app::context & context);

		void update(app::context const & context, float const & delta_time, agent::set const & agents, world::space const & space, gfx::camera & camera);

		private:
		app::texture _entities_texture;

		app::texture _selection_arrow_texture;

		gui::item _viewport;

		gui::item _toolbar;

		gui::item _cards_view;

		gui::item _cards_scroller;

		gui::item _mouse;

		std::vector<gui::item> _entity_cards;

		app::texture _grid_cursor_texture;

		gui::canvas _canvas;

		std::optional<size_t> _selected_index;

		agent::handle _selected_agent = 0;

		float _scroll_smoothed = 0;

		float _scroll = 0;

		std::vector<std::function<void(world::position const &, agent::handle const &)>> _interaction_handlers;
	};
}
