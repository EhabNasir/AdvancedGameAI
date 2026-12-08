#pragma once

#include <random>
#include <queue>

#include "Forester/entity.h"
#include "Forester/plan.h"

#include "SDLGame/numeric.h"
#include "SDLGame/slots.h"
#include "Forester/world.h"

namespace agent
{
	using handle = uint32_t;

	using attribute = numeric::clamped<float, 0.f, 1.f>; 

	enum profession : uint8_t
	{
		profession_worker,
		profession_guard,
	};

	struct status final
	{
		attribute health = attribute::max();

		float attack_cooldown = 0.f;
	};

	struct details final
	{
		std::string name;
	};

	struct location final
	{
		world::position origin;

		world::position target;
	};

	struct set;

	using goal = plan::task<world::space, set>;

	struct goal_queue final
	{
		// TODO(student): Extent this to support both reactive and planned.
		goal * peek() const;

		std::unique_ptr<goal> pop();

		void push_planned(std::unique_ptr<goal> goal) { _planned.push(std::move(goal)); }

		private:
		std::queue<std::unique_ptr<goal>> _planned;
	};

	struct inventory final
	{
		explicit inventory(uint32_t const & capacity) : _capacity(capacity) {}

		bool give(entity::item const & item);

		bool take(entity::item const & item);

		bool has(entity::item const & item, uint32_t const & count) const;

		private:
		std::unordered_map<entity::item const *, uint32_t> _type_counts;

		uint32_t _total = 0;

		uint32_t _capacity = 0;
	};

	struct set final
	{
		private:
		using slot_map = slots::map32<status, agent::details, goal_queue, location, inventory, profession>;

		public:
		using iterator = slot_map::key_iterator;

		set(app::context & context);

		iterator begin() const { return _alive.begin(); }

		bool damage(handle const & agent, float const & amount);

		std::span<details const> details() const { return _alive.values<1>(); }

		iterator end() const { return _alive.end(); }

		goal_queue * get_goals(handle const & agent) { return _alive.get<2>(slots::key32(agent)); }

		goal_queue const * get_goals(handle const & agent) const { return _alive.get<2>(slots::key32(agent)); }

		profession const * get_profession(handle const & agent) const { return _alive.get<5>(slots::key32(agent)); }

		status * get_status(handle const & agent) { return _alive.get<0>(slots::key32(agent)); }

		status const * get_status(handle const & agent) const { return _alive.get<0>(slots::key32(agent)); }

		inventory * get_items(handle const & agent) { return _alive.get<4>(slots::key32(agent)); }

		inventory const * get_items(handle const & agent) const { return _alive.get<4>(slots::key32(agent)); }

		world::position const * get_position(handle const & agent) const;

		std::span<goal_queue const> goals() const { return _alive.values<2>(); }

		std::span<inventory const> items() const { return _alive.values<4>(); }

		std::span<location const> locations() const { return _alive.values<3>(); }

		world::position const * move_to(handle const & agent, world::position const & position);

		bool promote(handle const & agent);

		std::span<profession const> professions() const { return _alive.values<5>(); }

		size_t remaining() const { return _alive.size(); }

		handle spawn(world::position const & position, agent::details && details);

		std::span<status const> statuses() const { return _alive.values<0>(); }

		void update(world::space & space, float const & delta_time);

		private:
		slot_map _alive;

		std::vector<std::string> _possible_names;

		std::minstd_rand _randomizer;
	};
}