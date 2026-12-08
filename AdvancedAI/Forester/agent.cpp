#include "agent.h"

using namespace agent;

namespace
{
	constexpr double const move_step = 0.015;

	constexpr size_t const inventory_size = 8;

	constexpr char const * const default_name = "John";

	constexpr float const base_consumption = 0.01f;

	constexpr float const base_recovery = 0.02f;

	constexpr float const guard_damage_multiplier = 0.5f;
}

goal * goal_queue::peek() const
{
	return _planned.empty() ? nullptr : _planned.front().get();
}

std::unique_ptr<goal> goal_queue::pop()
{
	if (_planned.empty())
	{
		return nullptr;
	}

	std::unique_ptr goal = std::move(_planned.front());

	_planned.pop();

	return goal;
}

bool inventory::give(entity::item const & item)
{
	if (_total == _capacity)
	{
		return false;
	}

	auto const [_, inserted] = _type_counts.insert({ &item, 1 });

	if (!inserted)
	{
		_type_counts[&item] += 1;
	}

	_total += 1;

	return true;
}

bool inventory::take(entity::item const & item)
{
	if (_total == 0)
	{
		return false;
	}

	auto const it = _type_counts.find(&item);

	if (it == _type_counts.end())
	{
		return false;
	}

	if ((it->second -= 1) == 0)
	{
		_type_counts.erase(it);
	}

	_total -= 1;

	return true;
}

bool inventory::has(entity::item const & item, uint32_t const & count) const
{
	if (_total < count)
	{
		return false;
	}

	auto const it = _type_counts.find(&item);

	if (it == _type_counts.end())
	{
		return false;
	}

	return it->second >= count;
}

world::position const * set::get_position(handle const & agent) const
{
	location const * const agent_location = _alive.get<3>(slots::key32(agent));

	if (!agent_location)
	{
		return nullptr;
	}

	return &agent_location->origin;
}

set::set(app::context & context)
{
	if (std::optional const names = context.load_data("assets/names.txt"))
	{
		std::string_view names_list = std::string_view(reinterpret_cast<char const *>(names->data()), names->size());

		while (!names_list.empty())
		{
			size_t const name_length = names_list.find("\n");

			_possible_names.push_back(std::string(names_list.substr(0, name_length)));

			names_list = (name_length == std::string_view::npos) ? "" : names_list.substr(name_length + 1);
		}
	}
}

bool set::damage(handle const & agent, float const & amount)
{
	status * const agent_status = _alive.get<0>(slots::key32(agent));

	if (!agent_status)
	{
		return false;
	}

	profession const * const agent_profession = _alive.get<5>(slots::key32(agent));

	float const resistance = (agent_profession && *agent_profession == profession_guard) ? guard_damage_multiplier : 1.f;

	agent_status->health -= amount * resistance;

	return true;
}

world::position const * set::move_to(handle const & agent, world::position const & position)
{
	location * const agent_location = _alive.get<3>(slots::key32(agent));

	if (!agent_location)
	{
		return nullptr;
	}

	agent_location->target = position;

	return &agent_location->origin;
}

bool set::promote(handle const & agent)
{
	profession * const agent_profession = _alive.get<5>(slots::key32(agent));

	if (!agent_profession || *agent_profession == profession_guard)
	{
		return false;
	}

	*agent_profession = profession_guard;

	return true;
}

handle set::spawn(world::position const & position, agent::details && details)
{
	if (details.name.empty())
	{
		details.name = _possible_names.empty() ? default_name : _possible_names[_randomizer() % _possible_names.size()];
	}

	return _alive.insert(
		status(),
		details,
		goal_queue(),
		location
		{
			.origin = position,
			.target = position,
		},
		inventory(inventory_size),
		profession_worker);
}

void set::update(world::space & space, float const & delta_time)
{
	std::span const statuses = _alive.values<0>();
	std::span const plans = _alive.values<2>();
	std::span const locations = _alive.values<3>();

	for (size_t i = 0; i < statuses.size(); i += 1)
	{
		location & location = locations[i];
		status & status = statuses[i];
		status.attack_cooldown = std::max(0.f, status.attack_cooldown - delta_time);
		world::position const to = location.target - location.origin;
		bool const is_moving = to.length() > move_step;

		if (is_moving)
		{
			location.origin += to.normalized() * world::position::of(move_step);
		}
		else
		{
			location.origin = location.target;
		}

		world::cell current_cell = space.get_cell(location.origin);
		auto const move_factor = static_cast<float>(is_moving);
		float const consumption = base_consumption * world::biome_cost(current_cell.biome) * move_factor;

		status.health -= consumption * delta_time;

		auto const safe_factor = static_cast<float>(current_cell.structure && current_cell.structure->attributes.has(entity::attribute_safe));

		status.health += base_recovery * safe_factor * delta_time;
	}

	for (size_t i = 0; i < statuses.size(); i += 1)
	{
		if (statuses[i].health.is_min())
		{
			_alive.erase(_alive.begin() + i);
		}
	}

	for (goal_queue & goals : plans)
	{
		goal * const overall_goal = goals.peek();

		if (!overall_goal)
		{
			continue;
		}

		if (goal * const current_task = overall_goal->get_next(space, *this))
		{
			current_task->apply(space, *this);
		}
		else
		{
			goals.pop();
		}
	}
}