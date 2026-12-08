#pragma once

#include "Forester/agent.h"
#include "Forester/bandit.h"
#include "Forester/world.h"

#include "SDLGame/app.h"

namespace gfx
{
	struct camera final
	{
		explicit camera(app::context & context);

		float get_tile_size() const;

		world::position const & get_view_extent() const { return _view_extent; }

		world::position const & get_view_origin() const { return _view_origin; }

		void move(world::position const & delta);

		void render(app::context & context, agent::set const & agents, bandit::set const & bandits, world::space const & space);

		world::position to_world(numeric::point const & screen_position) const;

		numeric::point to_screen(world::position const & world_position) const;

		void update(app::context const & context, float const & delta_time);

		private:
		app::texture _tiles_texture;

		world::position _view_origin;

		world::position _view_target;

		world::position _view_extent;

		numeric::point _shadow_offset = {0, 5};

		float _shadow_opacity = 0;

		app::texture _agent_texture;

		app::texture _guard_texture;

		app::texture _bandit_texture;

		app::texture _boat_texture;
	};
}
