#pragma once

#include <random>
#include <span>

#include "Forester/agent.h"
#include "Forester/world.h"

#include "SDLGame/slots.h"

namespace bandit
{
	using handle = uint32_t;

	static constexpr agent::handle const no_target = 0;

	struct location final
	{
		world::position origin;

		world::position target;
	};

	struct pursuit final
	{
		agent::handle target = no_target;

		float cooldown = 0.f;
	};

	struct vitality final
	{
		agent::attribute health = agent::attribute::max();
	};

	struct set final
	{
		private:
		using slot_map = slots::map32<location, pursuit, vitality>;

		public:
		using iterator = slot_map::key_iterator;

		set() = default;

		iterator begin() const { return _alive.begin(); }

		iterator end() const { return _alive.end(); }

		bool damage(handle const & bandit, float const & amount);

		std::span<location const> locations() const { return _alive.values<0>(); }

		handle spawn(world::position const & position);

		void update(world::space & space, agent::set & agents, world::position const & view_origin, world::position const & view_extent, float const & delta_time);

		private:
		static world::position off_screen_position(world::position const & view_origin, world::position const & view_extent, std::minstd_rand & randomizer);

		slot_map _alive;

		float _spawn_cooldown = 0.f;

		std::minstd_rand _randomizer;
	};
}
