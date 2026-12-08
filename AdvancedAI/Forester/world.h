#pragma once

#include <array>
#include <bitset>
#include <functional>
#include <unordered_map>

#include "SDLGame/app.h"
#include "SDLGame/enums.h"
#include "SDLGame/numeric.h"
#include "SDLGame/slots.h"

#include "Forester/plan.h"
#include "Forester/entity.h"

namespace agent
{
	struct set;

	using handle = uint32_t;
}

namespace world
{
	static constexpr uint8_t const cells_per_chunk_sqrt = 16;

	static constexpr size_t const cells_per_chunk = cells_per_chunk_sqrt * cells_per_chunk_sqrt;

	using attribute_value = numeric::clamped<float, 0.f, 1.f>;

	using position = numeric::vector2<double>;

	enum biome : uint8_t
	{
		biome_water,
		biome_sand,
		biome_dirt,
		biome_grass,
		biome_stony,
		biome_snowy,
		biome_max,
	};

	using biome_flags = enums::flags<biome_max>;

	inline float biome_cost(biome const & biome)
	{
		switch (biome)
		{
			case biome_water: return 10.f;
			case biome_sand: return 1.5f;
			case biome_dirt: return 1.25f;
			case biome_grass: return 1.f;
			case biome_stony: return 2.5f;
			case biome_snowy: return 4.f;
			default: app::unreachable();
		}
	}

	struct cell final
	{
		entity::structure const * structure = nullptr;

		attribute_value health = attribute_value::min();

		uint16_t variance = 0;

		biome biome;
	};

	using chunk = std::array<cell, cells_per_chunk>;

	struct params final
	{
		using chance = numeric::clamped<float, 0.f, 1.f>;

		explicit params() {};

		explicit params(uint64_t const & seed) : _seed(seed) {}

		chunk generate(std::pair<int32_t, int32_t> const & chunk) const;

		params & place(entity::structure const & structure, chance const & spawn, biome_flags const & biomes);

		uint64_t seed(std::pair<int32_t, int32_t> const & chunk) const;

		private:
		struct placement final
		{
			std::reference_wrapper<entity::structure const> structure;

			chance chance;
		};

		uint64_t _seed = 0;

		std::array<std::vector<placement>, biome_max> _biome_placements;
	};

	struct space final
	{
		space() {}

		space(space const &) = delete;

		space(space &&) = delete;

		cell get_cell(position const & position) const;

		chunk get_chunk(position const & position) const;

		bool damage(position const & position, float const & amount);

		bool harvest(agent::set & agents, agent::handle const & agent, position const & position);

		void build(position const & position, entity::structure const & structure);

		bool is_built_up(position const & origin, double const & range) const;

		std::optional<position> query_built_up(position const & origin, double const & range) const;

		params const & params() const { return _params; }

		std::optional<position> query_structure(position const & origin, entity::structure const & structure) const;

		world::params & seed(uint64_t const & seed);

		private:
		struct chunk_ops final
		{
			size_t operator()(std::pair<int32_t, int32_t> const & chunk) const
			{
				auto const & [x, y] = chunk;
				size_t const hash_x = std::hash<int32_t>()(x);
				size_t const hash_y = std::hash<int32_t>()(y);

				return hash_x ^ (hash_y << 1);
			}
		};

		using chunk_map = std::unordered_map<std::pair<int32_t, int32_t>, chunk, chunk_ops>;

		chunk_map _saved_chunks;

		world::params _params;

		chunk load_chunk(std::pair<int32_t, int32_t> const & coords) const;

		std::optional<position> query(position const & origin, double const & range, std::function<bool(cell const &)> const & predicate) const;

		void save_chunk(std::pair<int32_t, int32_t> const & coords, chunk const & data);
	};
}
