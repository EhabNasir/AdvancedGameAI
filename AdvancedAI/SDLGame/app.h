#pragma once

#include <array>
#include <bitset>
#include <chrono>
#include <csignal>
#include <optional>
#include <memory>
#include <random>
#include <string>
#include <vector>

#pragma warning(disable: 26819)
#ifdef _WIN32
#include <Windows.h>
#endif
#include "SDL3/SDL.h"
#include "SDL3_image/SDL_image.h"
#include "SDL3_ttf/SDL_ttf.h"
#pragma warning(default: 26819)

#include "enums.h"
#include "shape.h"
#include "colors.h"

namespace app
{
	[[noreturn]] inline void unreachable()
	{
#if defined(__clang__) || defined(__GNUC__)
		__builtin_unreachable();
#elif defined(_MSC_VER)
		__assume(0);
#else
		std::abort();
#endif
	}

	inline void assert(bool const & condition)
	{
		if (!condition) [[unlikely]]
		{
#if defined(__clang__) || defined(__GNUC__)
#if __has_builtin(__builtin_debugtrap)
			__builtin_debugtrap();
#else
			__builtin_trap();
#endif
#elif defined(_MSC_VER)
			__debugbreak();
#else
			std::raise(SIGTRAP);
#endif
		}
	}

	struct sdl_deleter final
	{
		void operator()(SDL_Window * window) const
		{
			SDL_DestroyWindow(window);
		}

		void operator()(SDL_Renderer * renderer) const
		{
			SDL_DestroyRenderer(renderer);
		}

		void operator()(SDL_IOStream * stream) const
		{
			SDL_CloseIO(stream);
		}

		void operator()(SDL_Texture * texture) const
		{
			SDL_DestroyTexture(texture);
		}

		void operator()(SDL_Surface * surface) const
		{
			SDL_DestroySurface(surface);
		}

		void operator()(TTF_Font* font) const
		{
			TTF_CloseFont(font);
		}
	};

	struct key_axis_mapping final
	{
		SDL_Scancode x_neg = SDL_SCANCODE_UNKNOWN, x_pos = SDL_SCANCODE_UNKNOWN;

		SDL_Scancode y_neg = SDL_SCANCODE_UNKNOWN, y_pos = SDL_SCANCODE_UNKNOWN;
	};

	using texture = std::shared_ptr<SDL_Texture>;

	std::pair<float, float> get_texture_size(texture const & texture);

	struct sprite_font final
	{
		static constexpr char glyph_head = 32;

		static constexpr char glyph_tail = 126;

		struct glyph_metrics final
		{
			SDL_FRect region = {};

			float offset = 0;

			float advance = 0;
		};

		float line_height = 0;

		texture atlas;

		std::array<glyph_metrics, (glyph_tail - glyph_head) + 1> glyphs;
	};

	template<typename E, E max> struct button_set final
	{
		void reset()
		{
			_pressed.reset();
			_released.reset();
		}

		bool is_held(E const & element) const
		{
			return _held[element];
		}

		bool is_pressed(E const & element) const
		{
			return _pressed[element];
		}

		bool is_released(E const & element) const
		{
			return _released[element];
		}

		void set(E const & element, bool const & state)
		{
			_held.set(element, state);

			if (state)
			{
				_pressed.set(element, true);
			}
			else
			{
				_released.set(element, true);
			}
		}

		private:
		using bitset = std::bitset<max>;

		bitset _held = {};

		bitset _pressed = {};

		bitset _released = {};
	};

	enum mouse_button
	{
		mouse_button_left = SDL_BUTTON_LEFT,
		mouse_button_middle = SDL_BUTTON_MIDDLE,
		mouse_button_right = SDL_BUTTON_RIGHT,
		mouse_button_x1 = SDL_BUTTON_X1,
		mouse_button_x2 = SDL_BUTTON_X2,
		mouse_button_max,
	};

	struct mouse_state final
	{
		numeric::point position;

		numeric::point relative;

		float scroll = 0.f;

		button_set<mouse_button, mouse_button_max> buttons;
	};

	using key_buttons = button_set<SDL_Scancode, SDL_SCANCODE_COUNT>;

	enum text_alignment
	{
		text_alignment_min,
		text_alignment_mid,
		text_alignment_max,
	};

	struct render_pass final
	{
		enum flag
		{
			flag_debug,
			flag_max,
		};

		struct atlas_options final
		{
			float rotation = 0;

			SDL_Color tint_color = colors::grayscale(1);

			SDL_FRect region = {};

			std::optional<SDL_FPoint> center;
		};

		struct text_options final
		{
			SDL_Color fill_color = colors::grayscale(1);

			text_alignment horizontal_alignment = text_alignment_min;

			text_alignment vertical_alignment = text_alignment_max;
		};

		struct sheet_options final
		{
			std::optional<numeric::point> center;

			size_t columns = 1;

			size_t frame = 0;

			float rotation = 0;

			size_t rows = 1;

			SDL_Color tint_color = colors::white;
		};

		struct sprite_options final
		{
			numeric::point center = numeric::point::of(0.5f);

			float rotation = 0.f;

			std::optional<numeric::point> size = std::nullopt;

			SDL_Color tint_color = colors::white;
		};

		struct tiled_options final
		{
			std::optional<shape::aabb> region = std::nullopt;

			float scale = 1.f;

			SDL_Color tint_color = colors::white;
		};

		render_pass(SDL_Renderer * renderer, std::optional<SDL_Color> const & clear_color);

		inline std::bitset<flag_max> & flags() { return _flags; }

		std::pair<uint32_t, uint32_t> get_target_size() const;

		void render_atlas(texture const & atlas, numeric::point const & origin, atlas_options const & options);

		void render_point(SDL_Color const & point_color, numeric::point const & point);

		void render_rect_outline(SDL_Color const & color, float const & width, SDL_FRect const & rect);

		void render_rect_solid(SDL_Color const & color, SDL_FRect const & rect);

		void render_sheet(texture const & sheet, numeric::point const & origin, sheet_options const & options);

		void render_sprite(texture const & sprite, numeric::point const & origin, sprite_options const & options);

		void render_text(sprite_font const & font, shape::aabb const & bounds, std::string_view const & text, text_options const & options);

		void render_tiled(texture const & tile, shape::aabb const & bounds, tiled_options const & options);

		void render_line(SDL_Color const & color, numeric::point const & origin, numeric::point const & target);

		void set_clip(std::optional<shape::aabb> const & viewport);

		private:
		SDL_Renderer * _renderer = nullptr;

		std::bitset<flag_max> _flags = {};

		std::optional<SDL_Rect> _viewport = {};
	};

	struct context final
	{
		explicit context(SDL_Renderer * renderer) : _renderer(renderer) {}

		context(context const &) = delete;

		context(context &&) = delete;

		void clear_inputs();

		void consume_event(SDL_Event const & event);

		std::pair<uint32_t, uint32_t> get_display_size() const;

		std::chrono::milliseconds get_time_elapsed() const;

		bool has_quit() const { return _has_quit; }

		std::optional<std::vector<uint8_t>> load_data(std::string const & data_path);

		texture load_image(std::string const & image_path, SDL_ScaleMode const & image_scaling = SDL_SCALEMODE_INVALID);

		sprite_font load_sprite_font(std::string const & font_path, uint8_t const & font_size);

		void quit();

		numeric::point key_axis(key_axis_mapping const & mapping) const;

		key_buttons const & keys() const { return _keys; }

		mouse_state const & mouse() const { return _mouse; }

		uint32_t const & seed() const { return _seed; }

		render_pass render(std::optional<SDL_Color> const & clear_color) { return render_pass(_renderer, clear_color); }

		private:
		SDL_Renderer * _renderer = nullptr;

		uint32_t _seed = std::random_device()();

		bool _has_quit = false;

		key_buttons _keys;

		mouse_state _mouse;
	};

	enum launch
	{
		launch_cursor,
		launch_resizable,
		launch_max,
	};

	using launch_flags = enums::flags<launch_max>;

	struct launch_info final
	{
		char const * title = nullptr;

		uint16_t width = 1280;

		uint16_t height = 720;

		float target_frame_time = 1.f / 60.f;

		launch_flags flags;
	};

	template<typename State> concept game_stateable = requires (State state, context context)
	{
		{ state.on_ready(context) } -> std::convertible_to<bool>;
		{ state.on_render(context) } -> std::same_as<void>;
	};

	template<game_stateable GameState> int init(launch_info const & info)
	{
		struct sdl_subsystem_states final
		{
			sdl_subsystem_states() = default;

			~sdl_subsystem_states()
			{
				if (TTF_WasInit())
				{
					TTF_Quit();
				}

				SDL_Quit();
			}

			bool init(SDL_InitFlags const init_flags)
			{
				return SDL_Init(init_flags);
			}

			bool init_ttf()
			{
				return TTF_Init();
			}
		};

		sdl_subsystem_states sdl_subsystems;

		for (SDL_InitFlags const initFlag : {SDL_INIT_EVENTS, SDL_INIT_GAMEPAD, SDL_INIT_AUDIO, SDL_INIT_VIDEO})
		{
			if (!sdl_subsystems.init(initFlag))
			{
				return EXIT_FAILURE;
			}
		}

		if (!sdl_subsystems.init_ttf())
		{
			return EXIT_FAILURE;
		}

#if defined(_WIN32) && defined(_DEBUG)
		AllocConsole();

		{
			FILE * dummy_file = nullptr;

			if (freopen_s(&dummy_file, "CONIN$", "r", stdin))
			{
				SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Failed to bind stdin to debug console");
			}

			if (freopen_s(&dummy_file, "CONOUT$", "w", stderr))
			{
				SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Failed to bind stdout to debug console");
			}

			if (freopen_s(&dummy_file, "CONOUT$", "w", stdout))
			{
				SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Failed to bind stderr to debug console");
			}
		}
#endif

		if (!info.flags.has(launch_cursor))
		{
			SDL_HideCursor();
		}

		SDL_WindowFlags window_flags = 0;

		if (info.flags.has(launch_resizable))
		{
			window_flags |= SDL_WINDOW_RESIZABLE;
		}

		auto const window = std::unique_ptr<SDL_Window, sdl_deleter>(SDL_CreateWindow(
			info.title,
			info.width,
			info.height,
			window_flags));

		if (!window)
		{
			return EXIT_FAILURE;
		}

		constexpr uint32_t const renderer_flags = 0;
		auto const renderer = std::unique_ptr<SDL_Renderer, sdl_deleter>(SDL_CreateRenderer(window.get(), nullptr));

		if (!renderer)
		{
			return EXIT_FAILURE;
		}

		auto context = app::context(renderer.get());

		auto const run_loop = [&](GameState & state)
		{
			if (!state.on_ready(context))
			{
				return EXIT_FAILURE;
			}

			uint64_t const ticks_initial = SDL_GetTicks();
			uint64_t ticks_previous = ticks_initial;
			float accumulated_time = 0;

			while (true)
			{
				SDL_Event event;

				while (SDL_PollEvent(&event))
				{
					context.consume_event(event);

					if constexpr (requires (GameState state, app::context & context, SDL_Event const & event) { { state.on_event(context, event) } -> std::same_as<void>; })
					{
						state.on_event(context, event);
					}

					if (context.has_quit())
					{
						if constexpr (requires (GameState state) { { state.on_finish() } -> std::same_as<void>; })
						{
							state.on_finish();
						}

						return EXIT_SUCCESS;
					}
				}

				constexpr float const milliseconds_per_second = 1000.f;
				constexpr float const max_frame_time = 0.25f;
				uint64_t const ticks_current = SDL_GetTicks();
				float const actual_frame_time = static_cast<float>(ticks_current - ticks_previous) / milliseconds_per_second;

				ticks_previous = ticks_current;
				accumulated_time += std::min(actual_frame_time, std::max(max_frame_time, info.target_frame_time));

				while (accumulated_time >= info.target_frame_time)
				{
					if constexpr (requires (GameState state, app::context const & context, float delta_time) { { state.on_update(context, delta_time) } -> std::same_as<void>; })
					{
						state.on_update(context, info.target_frame_time);
					}
					else if constexpr (requires (GameState state, app::context const & context) { { state.on_update(context) } -> std::same_as<void>; })
					{
						state.on_update(context);
					}

					accumulated_time -= info.target_frame_time;
				}

				state.on_render(context);
				SDL_RenderPresent(renderer.get());	
				context.clear_inputs();
				SDL_Delay(1);
			}
		};

		if constexpr (std::is_constructible_v<GameState, app::context &>)
		{
			auto state = GameState(context);

			return run_loop(state);
		}
		else
		{
			auto state = GameState();

			return run_loop(state);
		}
	}
}
