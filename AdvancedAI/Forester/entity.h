#pragma once

#include <string>
#include <unordered_map>

#include "SDLGame/app.h"
#include "SDLGame/enums.h"

namespace entity
{
	struct structure;

	struct item final
	{
		std::string name;

		numeric::clamped<float, 0.f, 1.f> harvest_chance = 1.f;

		structure const * source_structure = nullptr;
	};

	enum attribute : uint32_t
	{
		attribute_harvestable,
		attribute_safe,
		attribute_max = 32,
	};

	using attribute_flags = enums::flags<attribute_max>;

	struct structure final
	{
		char const * name = "";

		char const * texture_path = "";

		uint16_t texture_stages = 1;

		uint16_t texture_variations = 1;

		attribute_flags attributes;

		std::vector<std::reference_wrapper<item const>> components;
	};

	app::texture const & structure_texture(app::context & context, structure const & structure);
}