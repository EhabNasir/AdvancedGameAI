#include "Forester/world.h"

#include "Forester/agent.h"

#include <bit>
#include <deque>
#include <fstream>
#include <random>
#include <unordered_set>

using namespace world;

namespace
{
	template<size_t num_seeds> struct voronoi_noise final
	{
		template<typename Random> voronoi_noise(Random & random, float const & width, float const & height) : _width(width), _height(height)
		{
			auto dist_x = std::uniform_real_distribution<float>(0.f, width);
			auto dist_y = std::uniform_real_distribution<float>(0.f, height);

			for (SDL_FPoint & seed : _seeds)
			{
				seed = {dist_x(random), dist_y(random)};
			}
		}

		float operator()(SDL_FPoint const & xy) const
		{
			float min_distance = std::numeric_limits<float>::max();

			for (SDL_FPoint const & seed : _seeds)
			{
				float const distance =
					std::sqrt((xy.x - seed.x) * (xy.x - seed.x) + (xy.y - seed.y) * (xy.y - seed.y));

				min_distance = std::min(min_distance, distance);
			}

			float const half_diagonal = std::sqrt((_width * _width) + (_height * _height)) * 0.5f;
			float const noise = std::clamp((half_diagonal > 0.f) ? (min_distance / half_diagonal) : 0.f, 0.f, 1.f);

			return noise;
		}

		private:
		std::array<SDL_FPoint, num_seeds> _seeds = {};

		float _width = 0, _height = 0;
	};

	uint8_t chunk_cell(position const & position)
	{
		using numeric::positive_mod;

		auto const limit = static_cast<double>(cells_per_chunk_sqrt);
		size_t cell_x = static_cast<size_t>(positive_mod(position.x(), limit));
		size_t cell_y = static_cast<size_t>(positive_mod(position.y(), limit));
		size_t const cell_index = (cell_y * cells_per_chunk_sqrt) + cell_x;

		app::assert(cell_index < cells_per_chunk);

		return static_cast<uint8_t>(cell_index);
	}

	std::pair<int32_t, int32_t> chunk_coords(position const & position)
	{
		return
		{
			static_cast<int>(std::floor(position.x() / cells_per_chunk_sqrt)),
			static_cast<int>(std::floor(position.y() / cells_per_chunk_sqrt)),
		};
	}

	struct coord final
	{
		int32_t x, y;

		bool operator==(coord const &) const = default;

		operator std::pair<int32_t, int32_t>() const { return std::pair(x, y); }
	};

	static constexpr float const harvest_damage = 0.2f;

	std::mt19937_64 & randomizer()
	{
		static thread_local std::mt19937_64 random(std::random_device{}());
		return random;
	}
}

chunk params::generate(std::pair<int32_t, int32_t> const & chunk) const
{
	auto placement_distribution = std::uniform_real_distribution<float>(0.f, 1.f);
	auto health_distribution = std::uniform_real_distribution<float>(0.1f, 1.f);
	auto random = std::mt19937_64(seed(chunk));
	auto const noise = voronoi_noise<4>(random, cells_per_chunk_sqrt, cells_per_chunk_sqrt);
	world::chunk generated;

	for (size_t i = 0; i < cells_per_chunk; i += 1)
	{
		cell & cell = generated[i];

		float const n = noise(
		{
			.x = static_cast<float>(i % cells_per_chunk_sqrt),
			.y = static_cast<float>(i / cells_per_chunk_sqrt),
		});

		cell.variance = static_cast<uint16_t>(n * std::numeric_limits<uint16_t>::max());

		if (n < 0.25f)
		{
			cell.biome = biome_water;
		}
		else if (n < 0.35f)
		{
			cell.biome = biome_sand;
		}
		else if (n < 0.4f)
		{
			cell.biome = biome_dirt;
		}
		else if (n < 0.7f)
		{
			cell.biome = biome_grass;
		}
		else if (n < 0.85f)
		{
			cell.biome = biome_stony;
		}
		else
		{
			cell.biome = biome_snowy;
		}

		for (placement const & placement : _biome_placements[static_cast<size_t>(cell.biome)])
		{
			if (placement_distribution(random) <= placement.chance)
			{
				cell.structure = &placement.structure.get();
				cell.health = health_distribution(random);
				break;
			}
		}
	}

	return generated;
}

params & params::place(entity::structure const & structure, chance const & chance, biome_flags const & biomes)
{
	for (size_t i = 0; i < biome_max; i += 1)
	{
		if (biomes.has(static_cast<biome>(i)))
		{
			_biome_placements[i].push_back(
			{
				.structure = structure,
				.chance = chance,
			});
		}
	}

	return *this;
}

uint64_t params::seed(std::pair<int32_t, int32_t> const & chunk) const
{
	uint64_t seed = (static_cast<uint64_t>(chunk.first) << 32) ^ static_cast<uint64_t>(chunk.second);
	seed += _seed;
	seed += 0x9e3779b97f4a7c15ULL;
	seed = (seed ^ (seed >> 30)) * 0xbf58476d1ce4e5b9ULL;
	seed = (seed ^ (seed >> 27)) * 0x94d049bb133111ebULL;
	seed = seed ^ (seed >> 31);

	return seed;
}

params & space::seed(uint64_t const & seed)
{
	_params = world::params(seed);

	return _params;
}

cell world::space::get_cell(position const & position) const
{
	return get_chunk(position)[chunk_cell(position)];
}

chunk space::get_chunk(world::position const & position) const
{
	return load_chunk(chunk_coords(position));
}

chunk space::load_chunk(std::pair<int32_t, int32_t> const & coords) const
{
	chunk_map::const_iterator const saved_chunk = _saved_chunks.find(coords);

	if (saved_chunk == _saved_chunks.end())
	{
		return _params.generate(coords);
	}

	return saved_chunk->second;	
}

void space::build(position const & where, entity::structure const & structure)
{
	auto const coords = chunk_coords(where);
	world::chunk data = load_chunk(coords);
	cell & built_cell = data[chunk_cell(where)];

	built_cell.structure = &structure;
	built_cell.health = attribute_value::max();

	save_chunk(coords, data);
}

bool space::damage(position const & where, float const & amount)
{
	auto const coords = chunk_coords(where);
	world::chunk data = load_chunk(coords);
	cell & damaged_cell = data[chunk_cell(where)];

	if (!damaged_cell.structure)
	{
		return false;
	}

	damaged_cell.health -= amount;

	if (damaged_cell.health.is_min())
	{
		damaged_cell.structure = nullptr;
	}

	save_chunk(coords, data);

	return true;
}

bool space::harvest(agent::set & agents, agent::handle const & agent, position const & where)
{
	auto const coords = chunk_coords(where);
	world::chunk data = load_chunk(coords);
	cell & harvested_cell = data[chunk_cell(where)];

	entity::structure const * const structure = harvested_cell.structure;

	if (!structure || !structure->attributes.has(entity::attribute_harvestable))
	{
		return false;
	}

	harvested_cell.health -= harvest_damage;

	if (harvested_cell.health.is_min())
	{
		harvested_cell.structure = nullptr;
	}

	save_chunk(coords, data);

	if (structure->components.empty())
	{
		return false;
	}

	std::mt19937_64 & random = randomizer();
	std::uniform_int_distribution<size_t> component_distribution(0, structure->components.size() - 1);
	entity::item const & item = structure->components[component_distribution(random)].get();

	std::uniform_real_distribution<float> chance_distribution(0.f, 1.f);

	if (chance_distribution(random) > item.harvest_chance)
	{
		return false;
	}

	agent::inventory * const items = agents.get_items(agent);

	if (!items || !items->give(item))
	{
		return false;
	}

	return true;
}

bool space::is_built_up(position const & origin, double const & range) const
{
	return query_built_up(origin, range).has_value();
}

std::optional<position> space::query_built_up(position const & origin, double const & range) const
{
	return query(origin, range, [](cell const & cell)
	{
		return cell.structure && cell.structure->attributes.has(entity::attribute_safe);
	});
}

std::optional<position> space::query(position const & origin, double const & range, std::function<bool(cell const &)> const & predicate) const
{
	static constexpr auto directions = std::to_array<coord>({{0, 1}, {1, 0}, {0, -1}, {-1, 0}});
	thread_local std::deque<coord> pending;
	thread_local std::unordered_set<uint64_t> visited;

	coord const start_pos =
	{
		static_cast<int32_t>(std::floor(origin.x())),
		static_cast<int32_t>(std::floor(origin.y())),
	};

	pending.push_back(start_pos);
	visited.insert(std::bit_cast<uint64_t>(start_pos));

	auto const [chunk_x, chunk_y] = chunk_coords(origin);
	coord current_chunk_coords = {chunk_x, chunk_y};
	world::chunk current_chunk = load_chunk(current_chunk_coords);
	double const range_squared = range * range;

	while (!pending.empty())
	{
		auto const current = position(std::pair<int32_t, int32_t>(pending.front()));

		pending.pop_front();

		position const distance = current - origin;

		if (distance.length_squared() > range_squared)
		{
			continue;
		}

		auto const [next_chunk_x, next_chunk_y] = chunk_coords(current);
		coord const coords = {next_chunk_x, next_chunk_y};
		bool const boundary_crossed = coords != current_chunk_coords;

		if (boundary_crossed)
		{
			current_chunk = load_chunk(coords);
			current_chunk_coords = coords;
		}

		if (predicate(current_chunk[chunk_cell(current)]))
		{
			pending.clear();
			visited.clear();

			return current + position(0.5, 0.5);
		}

		for (auto const & direction : directions)
		{
			coord const neighbor =
			{
				static_cast<int32_t>(current.x()) + direction.x,
				static_cast<int32_t>(current.y()) + direction.y
			};

			if (visited.insert(std::bit_cast<uint64_t>(neighbor)).second)
			{
				pending.push_back(neighbor);
			}
		}
	}

	pending.clear();
	visited.clear();

	return std::nullopt;
}

std::optional<position> space::query_structure(position const & origin, entity::structure const & structure) const
{
	constexpr double const query_range = 32.0;

	return query(origin, query_range, [&structure](cell const & cell)
	{
		return cell.structure == &structure;
	});
}

void space::save_chunk(std::pair<int32_t, int32_t> const & coords, world::chunk const & data)
{
	_saved_chunks.insert_or_assign(coords, data);
}
