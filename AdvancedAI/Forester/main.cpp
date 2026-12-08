#include "Forester/agent.h"
#include "Forester/bandit.h"
#include "Forester/gfx.h"
#include "Forester/hud.h"
#include "Forester/world.h"

namespace
{
	using namespace entity;

	extern structure const tree;

	extern structure const rock;

	item const timber =
	{
		.name = "Timber",
		.harvest_chance = 0.9f,
		.source_structure = &tree,
	};

	item const stone =
	{
		.name = "Stone",
		.harvest_chance = 0.75f,
		.source_structure = &rock,
	};

	item const ore =
	{
		.name = "Ore",
		.harvest_chance = 0.33f,
		.source_structure = &rock,
	};

	structure const house =
	{
		.name = "House",
		.texture_path = "assets/house.png",
		.attributes = {attribute_safe},
		.components = {timber, stone},
	};

	structure const barracks =
	{
		.name = "Barracks",
		.texture_path = "assets/barracks.png",
		.attributes = {attribute_safe},
		.components = {timber, timber, stone, ore},
	};

	structure const tree =
	{
		.name = "Tree",
		.texture_path = "assets/trees.png",
		.texture_stages = 5,
		.texture_variations = 2,
		.attributes = {attribute_harvestable},
		.components = {timber},
	};

	structure const rock =
	{
		.name = "Rock",
		.texture_path = "assets/rocks.png",
		.texture_stages = 6,
		.texture_variations = 2,
		.attributes = {attribute_harvestable},
		.components = {stone, ore},
	};

	structure const sapling =
	{
		.name = "Sapling",
		.texture_path = "assets/saplings.png",
		.texture_variations = 2,
	};
}

namespace
{
	// TODO(student): Implement the goals for GOAP.

	struct game_loop final
	{
		explicit game_loop(app::context & context) : _agents(context), _overlay(context), _camera(context) {}

		bool on_ready(app::context & context)
		{
			using enum world::biome;

			_space.seed(2972772630913273460)
				.place(tree, 0.5f, {biome_dirt})
				.place(tree, 0.05f, {biome_sand})
				.place(tree, 0.5f, {biome_grass, biome_snowy})
				.place(rock, 0.25f, {biome_dirt, biome_grass, biome_snowy, biome_stony, biome_sand});

			for (int i = 0; i < 10; i += 1)
			{
				_agents.spawn(world::position(i, 0), {});
			}

			_overlay.on_interaction([this](world::position const & position, agent::handle const & agent)
			{
				world::cell const & cell = _space.get_cell(position);

				if (cell.biome == biome_water)
				{
					return;
				}

				// TODO(student): Once your goals are implemented, push them onto the agent's planned goal queue, e.g.
				// _agents.get_goals(agent)->push_planned(std::make_unique<goal>(_space, agent, position, house));
			});

			return true;
		}

		void on_update(app::context const & context, float const & delta_time)
		{
			_camera.update(context, delta_time);
			_agents.update(_space, delta_time);
			_bandits.update(_space, _agents, _camera.get_view_origin(), _camera.get_view_extent(), delta_time);
			_overlay.update(context, delta_time, _agents, _space, _camera);
		}

		void on_render(app::context & context)
		{
			_camera.render(context, _agents, _bandits, _space);
			_overlay.render(context);
		}

		private:
		agent::set _agents;

		bandit::set _bandits;

		world::space _space;

		hud::overlay _overlay;

		gfx::camera _camera;
	};
}

int main(int argc, char const * const * argv)
{
	return app::init<game_loop>(
	{
		.title = "Forester",
		.width = 1280,
		.height = 720,
		.flags = {app::launch_resizable},
	});
}
