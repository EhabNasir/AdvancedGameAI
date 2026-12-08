#include "bandit.h"

#include <algorithm>
#include <limits>

using namespace bandit;

namespace
{
	constexpr double const bandit_proximity_radius = 3.0;

	constexpr double const attack_radius = 0.7;

	constexpr double const arrival_tolerance = 1e-6;

	constexpr double const settlement_radius = 4.0;

	constexpr double const move_step = 0.005;

	constexpr float const attack_damage = 0.25f;

	constexpr float const attack_interval = 0.75f;

	constexpr float const spawn_interval = 12.f;

	constexpr size_t const max_bandits = 16;

	constexpr double const spawn_margin = 2.0;

	constexpr double const guard_attack_radius = 1.25;

	constexpr float const guard_attack_damage = 0.5f;

	constexpr float const guard_attack_interval = 0.5f;

	constexpr handle const no_bandit = std::numeric_limits<handle>::max();

	constexpr agent::handle const no_guard = std::numeric_limits<agent::handle>::max();

	bool is_guard(agent::set const & agents, agent::handle const & handle)
	{
		agent::profession const * const profession = agents.get_profession(handle);

		return profession && *profession == agent::profession_guard;
	}

	agent::handle nearest_guard(agent::set const & agents, world::position const & origin)
	{
		agent::handle closest = no_guard;
		double closest_distance_squared = attack_radius * attack_radius;

		for (agent::handle const candidate : agents)
		{
			if (!is_guard(agents, candidate))
			{
				continue;
			}

			world::position const * const candidate_position = agents.get_position(candidate);

			if (!candidate_position)
			{
				continue;
			}

			double const distance_squared = (origin - *candidate_position).length_squared();

			if (distance_squared <= closest_distance_squared)
			{
				closest_distance_squared = distance_squared;
				closest = candidate;
			}
		}

		return closest;
	}
}

handle set::spawn(world::position const & position)
{
	return _alive.insert(
		location
		{
			.origin = position,
			.target = position,
		},
		pursuit(),
		vitality());
}

bool set::damage(handle const & bandit, float const & amount)
{
	vitality * const target = _alive.get<2>(slots::key32(bandit));

	if (!target)
	{
		return false;
	}

	target->health -= amount;

	return true;
}

world::position set::off_screen_position(world::position const & view_origin, world::position const & view_extent, std::minstd_rand & randomizer)
{
	world::position const view_end = view_origin + view_extent;

	std::uniform_real_distribution<double> along_x(view_origin.x(), view_end.x());
	std::uniform_real_distribution<double> along_y(view_origin.y(), view_end.y());
	std::uniform_int_distribution<int> edge(0, 3);

	switch (edge(randomizer))
	{
		case 0: return world::position(along_x(randomizer), view_origin.y() - spawn_margin);
		case 1: return world::position(view_end.x() + spawn_margin, along_y(randomizer));
		case 2: return world::position(along_x(randomizer), view_end.y() + spawn_margin);
		default: return world::position(view_origin.x() - spawn_margin, along_y(randomizer));
	}
}

void set::update(world::space & space, agent::set & agents, world::position const & view_origin, world::position const & view_extent, float const & delta_time)
{
	_spawn_cooldown = std::max(0.f, _spawn_cooldown - delta_time);

	if (_spawn_cooldown <= 0.f)
	{
		_spawn_cooldown = spawn_interval;

		if (_alive.size() < max_bandits)
		{
			spawn(off_screen_position(view_origin, view_extent, _randomizer));
		}
	}

	std::span const locations = _alive.values<0>();
	std::span const pursuits = _alive.values<1>();

	for (agent::handle const candidate : agents)
	{
		if (!is_guard(agents, candidate))
		{
			continue;
		}

		agent::status * const guard_status = agents.get_status(candidate);

		if (!guard_status || guard_status->attack_cooldown > 0.f)
		{
			continue;
		}

		world::position const * const guard_position = agents.get_position(candidate);

		if (!guard_position)
		{
			continue;
		}

		handle closest = no_bandit;
		double closest_distance_squared = guard_attack_radius * guard_attack_radius;

		for (size_t i = 0; i < locations.size(); i += 1)
		{
			double const distance_squared = (*guard_position - locations[i].origin).length_squared();

			if (distance_squared <= closest_distance_squared)
			{
				closest_distance_squared = distance_squared;
				closest = *(_alive.begin() + i);
			}
		}

		if (closest != no_bandit && damage(closest, guard_attack_damage))
		{
			guard_status->attack_cooldown = guard_attack_interval;
		}
	}

	for (size_t i = 0; i < locations.size(); i += 1)
	{
		location & location = locations[i];
		pursuit & behaviour = pursuits[i];

		behaviour.cooldown = std::max(0.f, behaviour.cooldown - delta_time);

		bool has_allies = false;

		for (size_t j = 0; j < locations.size(); j += 1)
		{
			if (i == j)
			{
				continue;
			}

			if ((location.origin - locations[j].origin).length_squared() <= bandit_proximity_radius * bandit_proximity_radius)
			{
				has_allies = true;

				break;
			}
		}

		std::optional<world::position> const settlement =
			has_allies ? space.query_built_up(location.origin, settlement_radius) : std::nullopt;

		if (settlement)
		{
			behaviour.target = no_target;

			world::position const to_settlement = *settlement - location.origin;
			double const distance = to_settlement.length();

			if (distance <= attack_radius + arrival_tolerance)
			{
				location.target = location.origin;

				if (behaviour.cooldown <= 0.f)
				{
					agent::handle const defender = nearest_guard(agents, location.origin);

					if (defender != no_guard)
					{
						agents.damage(defender, attack_damage);
					}
					else
					{
						space.damage(*settlement, attack_damage);
					}

					behaviour.cooldown = attack_interval;
				}
			}
			else
			{
				location.target = *settlement;
				location.origin += to_settlement.normalized() * world::position::of(std::min(move_step, distance - attack_radius));
			}

			continue;
		}

		// Never pursue anyone into a settlement while alone - except a guard that threatens us.
		bool const near_settlement = space.is_built_up(location.origin, settlement_radius);

		if (near_settlement)
		{
			agent::handle const defender = nearest_guard(agents, location.origin);

			behaviour.target = (defender == no_guard) ? no_target : defender;
		}

		if (behaviour.target == no_target && !near_settlement)
		{
			agent::handle closest = no_target;
			double closest_distance_squared = std::numeric_limits<double>::max();

			for (agent::handle const candidate : agents)
			{
				world::position const * const candidate_position = agents.get_position(candidate);

				if (!candidate_position)
				{
					continue;
				}

				double const distance_squared = (location.origin - *candidate_position).length_squared();

				if (distance_squared < closest_distance_squared)
				{
					closest_distance_squared = distance_squared;
					closest = candidate;
				}
			}

			behaviour.target = closest;
		}

		if (behaviour.target == no_target)
		{
			location.target = location.origin;

			continue;
		}

		world::position const * const target_position = agents.get_position(behaviour.target);

		if (!target_position
			|| (space.is_built_up(*target_position, settlement_radius) && !is_guard(agents, behaviour.target)))
		{
			behaviour.target = no_target;
			location.target = location.origin;

			continue;
		}

		world::position const to_target = *target_position - location.origin;
		double const distance = to_target.length();

		if (distance <= attack_radius + arrival_tolerance)
		{
			location.target = location.origin;

			if (behaviour.cooldown <= 0.f)
			{
				agents.damage(behaviour.target, attack_damage);

				behaviour.cooldown = attack_interval;
			}
		}
		else
		{
			location.target = *target_position;
			location.origin += to_target.normalized() * world::position::of(std::min(move_step, distance - attack_radius));
		}
	}

	std::span const vitalities = _alive.values<2>();

	for (size_t i = 0; i < vitalities.size();)
	{
		if (vitalities[i].health.is_min())
		{
			_alive.erase(_alive.begin() + i);
		}
		else
		{
			i += 1;
		}
	}
}
