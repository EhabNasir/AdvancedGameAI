#include "Forester/gfx.h"

using namespace gfx;

namespace
{
	constexpr auto const camera_speed = world::position::of(3.5);

	constexpr float const interpolation_speed = 10.f;

	constexpr float const max_shadow_distance = 10;

	constexpr std::chrono::duration<float> const day_duration = std::chrono::seconds(60);

	constexpr SDL_Color const midnight_color = colors::rgba(0, 0, 0.25f, 0.8f);

	constexpr SDL_Color const sunrise_color = colors::rgba(1, 0.5f, 0.3f, 0.3f);

	constexpr SDL_Color const sunset_color = colors::rgba(0.6f, 0.3f, 0, 0.5f);

	constexpr auto const day_gradient = std::to_array<colors::gradient_stop>(
	{
		{midnight_color, 0.15f},
		{sunrise_color, 0.25f},
		{colors::transparent, 0.35f},
		{colors::transparent, 0.70f},
		{sunset_color, 0.8f},
		{midnight_color, 0.9f},
	});

	// R and G represent X and Y of shadow offset, A represents alpha.
	constexpr auto const shadow_gradient = std::to_array<colors::gradient_stop>(
	{
		{colors::rgba(0.5f, 0.0f, 0.0f, 0.0f), 0.10f},
		{colors::rgba(1.0f, 0.5f, 0.0f, 0.6f), 0.25f},
		{colors::rgba(0.5f, 0.7f, 0.0f, 0.4f), 0.35f},
		{colors::rgba(0.5f, 0.7f, 0.0f, 0.6f), 0.70f},
		{colors::rgba(0.0f, 0.5f, 0.0f, 0.6f), 0.80f},
		{colors::rgba(0.5f, 0.0f, 0.0f, 0.0f), 0.95f},
	});

	struct deferred_agent final
	{
		agent::location location;

		app::texture texture;
	};
}

camera::camera(app::context & context)
{
	_tiles_texture = context.load_image("assets/tiles.png", SDL_SCALEMODE_NEAREST);
	_agent_texture = context.load_image("assets/agent.png", SDL_SCALEMODE_LINEAR);
	_guard_texture = context.load_image("assets/guard.png", SDL_SCALEMODE_LINEAR);
	_bandit_texture = context.load_image("assets/bandit.png", SDL_SCALEMODE_NEAREST);
	_boat_texture = context.load_image("assets/boat.png", SDL_SCALEMODE_LINEAR);
}

float camera::get_tile_size() const
{
	auto const [_, tile_height] = app::get_texture_size(_tiles_texture);

	return tile_height;
}

void camera::move(world::position const & delta)
{
	_view_target += camera_speed * delta;
}

void camera::render(app::context & context, agent::set const & agents, bandit::set const & bandits, world::space const & space)
{
	using numeric::point;
	using world::position;

	auto const elapsed_time = std::chrono::duration<float>(context.get_time_elapsed());
	point const tile_size = point::of(get_tile_size()); 
	app::render_pass pass = context.render(std::nullopt);
	auto const screen_size = point(pass.get_target_size());
	position const top_left_world = to_world(point(0, 0));
	position const bottom_right_world = to_world(screen_size);

	// Render water.
	{
		constexpr float const amplitude = 2.f;
		constexpr float const speed = 1.f;
		float const t = elapsed_time.count();
		point const chunk_size = tile_size * point::of(world::cells_per_chunk_sqrt);

		point const wave_motion =
		{
			amplitude * std::sin(t * speed),
			amplitude * std::cos(t * speed),
		};

		point const fractional_offset =
		{
			top_left_world.x() - std::floor(top_left_world.x()),
			top_left_world.y() - std::floor(top_left_world.y())
		};

		point const world_aligned_origin = (fractional_offset * tile_size) * point::of(- 1.f);
		point const water_origin = world_aligned_origin + wave_motion;
		point const margin = tile_size;
		float const water_scale = 1.f + ((std::sin(t * speed) + 1.f) / 100.f);

		pass.render_tiled(_tiles_texture, shape::aabb(water_origin - margin, water_origin + screen_size + margin),
		{
			.region = shape::aabb(point::of(0), tile_size),
			.scale = water_scale,
		});
	}

	thread_local std::vector<world::chunk> visible_chunks;
	int32_t const min_chunk_x = static_cast<int>(std::floor(top_left_world.x() / world::cells_per_chunk_sqrt));
	int32_t const max_chunk_x = static_cast<int>(std::floor(bottom_right_world.x() / world::cells_per_chunk_sqrt));
	int32_t const min_chunk_y = static_cast<int>(std::floor(top_left_world.y() / world::cells_per_chunk_sqrt));
	int32_t const max_chunk_y = static_cast<int>(std::floor(bottom_right_world.y() / world::cells_per_chunk_sqrt));
	int32_t const width = (max_chunk_x - min_chunk_x) + 1;
	int32_t const height = (max_chunk_y - min_chunk_y) + 1;
	int32_t const chunks_total = width * height;

	for (int32_t i = 0; i < chunks_total; i += 1)
	{
		int32_t const chunk_x = min_chunk_x + (i % width);
		int32_t const chunk_y = min_chunk_y + (i / width);

		visible_chunks.push_back(space.get_chunk(
		{
			chunk_x * world::cells_per_chunk_sqrt,
			chunk_y * world::cells_per_chunk_sqrt,
		}));
	}

	for (int32_t i = 0; i < chunks_total; i += 1)
	{
		int32_t const chunk_x = min_chunk_x + (i % width);
		int32_t const chunk_y = min_chunk_y + (i / width);

		position const chunk_origin = 
		{
			chunk_x * world::cells_per_chunk_sqrt,
			chunk_y * world::cells_per_chunk_sqrt,
		};

		world::chunk const & chunk = visible_chunks[i];

		for (size_t cell_index = 0; cell_index < world::cells_per_chunk; cell_index += 1)
		{
			point const cell_position_screen = to_screen(chunk_origin + position
			{
				cell_index % world::cells_per_chunk_sqrt,
				cell_index / world::cells_per_chunk_sqrt,
			});

			world::cell const & cell = chunk[cell_index];

			if (cell.biome != world::biome_water)
			{
				pass.render_atlas(_tiles_texture, cell_position_screen,
				{
					.region =
					{
						.x = static_cast<float>(cell.biome) * tile_size.x(),
						.w = tile_size.x(),
						.h = tile_size.y(),
					}
				});
			}
		}
	}

	thread_local std::vector<deferred_agent> deferred_agents;
	thread_local std::vector<bandit::location> deferred_bandits;
	constexpr float const sway_range_degrees = 5.f;
	float const sway_rotation = std::sin(elapsed_time.count() * 2.0f * static_cast<float>(M_PI)) * sway_range_degrees;

	auto const render_actor = [&](app::texture const & texture, auto const & location)
	{
		point const texture_center = point(app::get_texture_size(texture)) / point::of(2.f);
		point const screen_position = to_screen(location.origin) - texture_center;
		bool const is_moving = (location.target - location.origin).length() > 0;
		float const movement_rotation = (sway_rotation * static_cast<float>(is_moving));

		pass.render_sprite(texture, screen_position,
		{
			.center = {0.5f, 1.f},
			.rotation = movement_rotation,
		});

		return std::pair(screen_position, movement_rotation);
	};

	std::span const agent_locations = agents.locations();
	std::span const agent_professions = agents.professions();

	for (size_t i = 0; i < agent_locations.size(); i += 1)
	{
		agent::location const & location = agent_locations[i];
		bool const is_guard = (agent_professions[i] == agent::profession_guard);
		double const fractional_y = location.origin.y() - std::floor(location.origin.y());
		app::texture texture = is_guard ? _guard_texture : _agent_texture;

		if (fractional_y > 0.8f)
		{
			deferred_agents.push_back({location, texture });

			continue;
		}

		auto const [screen_position, movement_rotation] = render_actor(texture, location);

		if (space.get_cell(location.origin).biome == world::biome_water)
		{
			pass.render_sprite(_boat_texture, screen_position,
			{
				.center = {0.5f, 1.f},
				.rotation = movement_rotation,
			});
		}
	}

	for (bandit::location const & location : bandits.locations())
	{
		double const fractional_y = location.origin.y() - std::floor(location.origin.y());

		if (fractional_y > 0.8f)
		{
			deferred_bandits.push_back(location);

			continue;
		}

		render_actor(_bandit_texture, location);
	}

	for (int32_t i = 0; i < chunks_total; i += 1)
	{
		int32_t const chunk_x = min_chunk_x + (i % width);
		int32_t const chunk_y = min_chunk_y + (i / width);

		position const chunk_origin = 
		{
			chunk_x * world::cells_per_chunk_sqrt,
			chunk_y * world::cells_per_chunk_sqrt,
		};

		world::chunk const & chunk = visible_chunks[i];

		for (size_t cell_index = 0; cell_index < world::cells_per_chunk; cell_index += 1)
		{
			point const cell_position_screen = to_screen(chunk_origin + position
			{
				cell_index % world::cells_per_chunk_sqrt,
				cell_index / world::cells_per_chunk_sqrt,
			});

			world::cell const & cell = chunk[cell_index];

			if (cell.structure)
			{
				app::texture const & texture = entity::structure_texture(context , *cell.structure);
				auto const column_index = static_cast<size_t>(std::lerp(0.f, static_cast<float>(cell.structure->texture_stages - 1), cell.health));
				size_t const row_index = cell.variance % cell.structure->texture_variations;
				size_t const frame = (row_index * cell.structure->texture_stages) + column_index;

				pass.render_sheet(texture, cell_position_screen + _shadow_offset,
				{
					.columns = cell.structure->texture_stages,
					.frame = frame,
					.rows = cell.structure->texture_variations,
					.tint_color = colors::grayscale(0, _shadow_opacity),
				});

				pass.render_sheet(texture, cell_position_screen,
				{
					.columns = cell.structure->texture_stages,
					.frame = frame,
					.rows = cell.structure->texture_variations,
				});
			}
		}
	}

	for (deferred_agent const & deferred : deferred_agents)
	{
		agent::location const & location = deferred.location;
		auto const [screen_position, movement_rotation] = render_actor(deferred.texture, location);

		if (space.get_cell(location.origin).biome == world::biome_water)
		{
			pass.render_sprite(_boat_texture, screen_position,
			{
				.center = {0.5f, 0.5f},
				.rotation = movement_rotation,
			});
		}
	}

	for (bandit::location const & location : deferred_bandits)
	{
		render_actor(_bandit_texture, location);
	}

	visible_chunks.clear();
	deferred_agents.clear();
	deferred_bandits.clear();

	float const day_cycle_wrap = day_duration.count();
	float const day_cycle = std::fmod(elapsed_time.count(), day_cycle_wrap);
	float const day_progress = day_cycle / day_cycle_wrap;

	pass.render_rect_solid(colors::gradient(day_gradient, day_progress),
	{
		.w = screen_size.x(),
		.h = screen_size.y(),	
	});

	SDL_Color const shadow = colors::gradient(shadow_gradient, day_progress);

	_shadow_offset =
	{
		(((shadow.r / static_cast<float>(UINT8_MAX))) - 0.5f) * max_shadow_distance,
		max_shadow_distance * (shadow.g / static_cast<float>(UINT8_MAX)),
	};

	_shadow_opacity = (shadow.a / static_cast<float>(UINT8_MAX));
}

numeric::point camera::to_screen(world::position const & world_position) const
{
	return (numeric::point(world_position - _view_origin) * numeric::point::of(get_tile_size()));
}

world::position camera::to_world(numeric::point const & screen_position) const
{
	return world::position(screen_position / numeric::point::of(get_tile_size())) + _view_origin;
}

void camera::update(app::context const & context, float const & delta_time)
{
	using world::position;

	auto const [display_width, display_height] = context.get_display_size();

	_view_extent = position(display_width, display_height) / position::of(get_tile_size());

	position const delta_axis = position::of(delta_time);

	move(delta_axis * position(context.key_axis(
	{
		.x_neg = SDL_SCANCODE_A,
		.x_pos = SDL_SCANCODE_D,
		.y_neg = SDL_SCANCODE_W,
		.y_pos = SDL_SCANCODE_S,
	})));

	float const interpolation = std::clamp(interpolation_speed * delta_time, 0.f, 1.f);

	_view_origin =
	{
		std::lerp(_view_origin.x(), _view_target.x(), interpolation),
		std::lerp(_view_origin.y(), _view_target.y(), interpolation),
	};
}
