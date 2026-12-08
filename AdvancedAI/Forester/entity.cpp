#include "entity.h"

#include <mutex>
#include <shared_mutex>

using namespace entity;

app::texture const & entity::structure_texture(app::context & context, structure const & structure)
{
	static app::texture const fallback_texture;
	static std::unordered_map<std::string, app::texture> cache;
	static std::shared_mutex mutex;

	{
		auto const read_lock = std::shared_lock(mutex);
		auto const it = cache.find(structure.texture_path);

		if (it != cache.end())
		{
			return it->second;
		}
	}

	if (app::texture texture = context.load_image(structure.texture_path, SDL_SCALEMODE_LINEAR))
	{
		auto const write_lock = std::unique_lock(mutex);

		cache.insert({structure.texture_path, std::move(texture)});

		return cache[structure.texture_path];
	}

	return fallback_texture;
}