#include "app.h"

using namespace app;

void context::clear_inputs()
{
	_keys.reset();
	_mouse.buttons.reset();

	_mouse.scroll = 0;
	_mouse.relative = numeric::point::of(0);
}

void context::consume_event(SDL_Event const & event)
{
	switch (event.type)
	{
		case SDL_EVENT_QUIT: return quit();

		case SDL_EVENT_KEY_DOWN:
		{
			if (!event.key.repeat)
			{
				_keys.set(event.key.scancode, true);
			}
		}
		break;

		case SDL_EVENT_KEY_UP:
		{
			if (!event.key.repeat)
			{
				_keys.set(event.key.scancode, false);
			}
		}
		break;

		case SDL_EVENT_MOUSE_WHEEL:
		{
			_mouse.scroll = event.wheel.y;
		}
		break;

		case SDL_EVENT_MOUSE_MOTION:
		{
			_mouse.position = {event.motion.x, event.motion.y};
			_mouse.relative = {event.motion.xrel, event.motion.yrel};
		}
		break;

		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		{
			_mouse.buttons.set(static_cast<mouse_button>(event.button.button), true);
		}
		break;

		case SDL_EVENT_MOUSE_BUTTON_UP:
		{
			_mouse.buttons.set(static_cast<mouse_button>(event.button.button), false);
		}
		break;

		default: break;
	}
}

std::pair<uint32_t, uint32_t> context::get_display_size() const
{
	int width = 0, height = 0;

	if (!SDL_GetRenderOutputSize(_renderer, &width, &height))
	{
		return {0, 0};
	}

	assert(width >= 0 && height >= 0);

	return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
}

std::chrono::milliseconds context::get_time_elapsed() const
{
	return std::chrono::milliseconds(SDL_GetTicks());
}

numeric::point context::key_axis(key_axis_mapping const & mapping) const
{
	return numeric::point(
		static_cast<float>(_keys.is_held(mapping.x_pos)) - static_cast<float>(_keys.is_held(mapping.x_neg)),
		static_cast<float>(_keys.is_held(mapping.y_pos)) - static_cast<float>(_keys.is_held(mapping.y_neg)));
}

std::optional<std::vector<uint8_t>> context::load_data(std::string const & data_path)
{
	auto const file = std::unique_ptr<SDL_IOStream, sdl_deleter>(SDL_IOFromFile(data_path.c_str(), "rb"));
	int64_t const size_or_error = SDL_GetIOSize(file.get());

	if (size_or_error <= 0)
	{
		return std::nullopt;
	}

	std::vector<uint8_t> data;

	data.resize(static_cast<size_t>(size_or_error));

	if (SDL_ReadIO(file.get(), data.data(), data.size()) != data.size())
	{
		return std::nullopt;
	}

	return data;
}

texture context::load_image(std::string const & image_path, SDL_ScaleMode const & image_scaling)
{
	auto const image = std::unique_ptr<SDL_Surface, sdl_deleter>(IMG_Load(image_path.c_str()));

	if (!image) [[unlikely]]
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to load %s", image_path.c_str());
	}

	auto const image_texture = texture(SDL_CreateTextureFromSurface(_renderer, image.get()), sdl_deleter());

	if (image_scaling != SDL_SCALEMODE_INVALID)
	{
		SDL_SetTextureScaleMode(image_texture.get(), image_scaling);
	}

	return image_texture;
}

sprite_font context::load_sprite_font(std::string const & font_path, uint8_t const & font_size)
{
	sprite_font font;

	if (auto const ttf = std::unique_ptr<TTF_Font, sdl_deleter>(TTF_OpenFont(font_path.c_str(), font_size)))
	{
		constexpr SDL_Color const base_color =
		{
			.r = UINT8_MAX,
			.g = UINT8_MAX,
			.b = UINT8_MAX,
			.a = UINT8_MAX,
		};

		std::array<std::unique_ptr<SDL_Surface, sdl_deleter>, font.glyphs.size()> glyph_symbols;
		constexpr int const glyph_padding = 2;
		int max_glyph_width = 0, max_glyph_height = 0;

		for (size_t i = 0; i < glyph_symbols.size(); i += 1)
		{
			auto const c = static_cast<char>(i + sprite_font::glyph_head);
			auto glyph_symbol = std::unique_ptr<SDL_Surface, sdl_deleter>(TTF_RenderGlyph_Blended(ttf.get(), c, base_color));

			if (!glyph_symbol)
			{
				continue;
			}

			max_glyph_width = std::max(max_glyph_width, glyph_symbol->w + glyph_padding);
			max_glyph_height = std::max(max_glyph_height, glyph_symbol->h + glyph_padding);
			glyph_symbols[i] = std::move(glyph_symbol);
		}

		int const atlas_width = max_glyph_width * 16;
		int const atlas_height = max_glyph_height * 8;

		if (auto const atlas = std::unique_ptr<SDL_Surface, sdl_deleter>(SDL_CreateSurface(atlas_width, atlas_height, SDL_PIXELFORMAT_RGBA32)))
		{
			SDL_FillSurfaceRect(atlas.get(), nullptr, 0);

			for (size_t i = 0; i < glyph_symbols.size(); i += 1)
			{
				SDL_Surface * const glyph_symbol = glyph_symbols[i].get();

				if (!glyph_symbol)
				{
					continue;
				}

				SDL_Rect const region =
				{
					.x = static_cast<int>(i % 16) * max_glyph_width,
					.y = static_cast<int>(i / 16) * max_glyph_height,
					.w = glyph_symbol->w,
					.h = glyph_symbol->h,
				};

				SDL_BlitSurface(glyph_symbol, nullptr, atlas.get(), &region);

				auto const c = static_cast<char>(i + sprite_font::glyph_head);
				sprite_font::glyph_metrics & glyph = font.glyphs[i];
				SDL_Point min = {};
				int advance = 0;

				TTF_GetGlyphMetrics(ttf.get(), c, &min.x, nullptr, &min.y, nullptr, &advance);
				SDL_RectToFRect(&region, &glyph.region);

				glyph.advance = static_cast<float>(advance);
				glyph.offset = static_cast<float>(min.x);
			}

			font.atlas = texture(SDL_CreateTextureFromSurface(_renderer, atlas.get()), sdl_deleter());
			font.line_height = static_cast<float>(TTF_GetFontHeight(ttf.get()));

			SDL_SetTextureScaleMode(font.atlas.get(), SDL_SCALEMODE_LINEAR);
		}
	}

	if (!font.atlas) [[unlikely]]
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to load %s", font_path.c_str());
	}

	return font;
}

std::pair<float, float> app::get_texture_size(texture const & texture)
{
	float width = 0, height = 0;

	SDL_GetTextureSize(texture.get(), &width, &height);

	return {width, height};
}

void context::quit()
{
	_has_quit = true;
}

std::pair<uint32_t, uint32_t> render_pass::get_target_size() const
{
	int width = 0, height = 0;

	if (!SDL_GetCurrentRenderOutputSize(_renderer, &width, &height))
	{
		return {0, 0};
	}

	assert(width >= 0 && height >= 0);

	return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
}

render_pass::render_pass(SDL_Renderer * renderer, std::optional<SDL_Color> const & clear_color) : _renderer(renderer)
{
	if (clear_color)
	{
		SDL_SetRenderClipRect(_renderer, nullptr);
		SDL_SetRenderDrawColor(_renderer, clear_color->r, clear_color->g, clear_color->b, clear_color->a);
		SDL_RenderClear(_renderer);
	}
}

void render_pass::render_atlas(texture const & atlas, numeric::point const & origin, atlas_options const & options)
{
	SDL_Texture * const atlas_ptr = atlas.get();

	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetTextureColorMod(atlas_ptr, options.tint_color.r, options.tint_color.g, options.tint_color.b);
	SDL_SetTextureAlphaMod(atlas_ptr, options.tint_color.a);

	SDL_FRect const target =
	{
		.x = origin.x(),
		.y = origin.y(),
		.w = static_cast<float>(options.region.w),
		.h = static_cast<float>(options.region.h),
	};

	SDL_RenderTextureRotated(_renderer, atlas_ptr, &options.region, &target, options.rotation, options.center ? &*options.center : nullptr, SDL_FLIP_NONE);
}

void render_pass::render_sheet(texture const & sheet, numeric::point const & origin, sheet_options const & options)
{
	SDL_Texture * const sheet_ptr = sheet.get();
	SDL_Rect const test = _viewport ? *_viewport : SDL_Rect{};

	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetTextureColorMod(sheet_ptr, options.tint_color.r, options.tint_color.g, options.tint_color.b);
	SDL_SetTextureAlphaMod(sheet_ptr, options.tint_color.a);

	auto const [sheet_width, sheet_height] = get_texture_size(sheet);
	float const frame_width = sheet_width / options.columns;
	float const frame_height = sheet_height / options.rows;

	SDL_FRect const target =
	{
		.x = origin.x(),
		.y = origin.y(),
		.w = static_cast<float>(frame_width),
		.h = static_cast<float>(frame_height),
	};

	auto const row = static_cast<float>(options.frame / options.columns);
	auto const column = static_cast<float>(options.frame % options.columns);

	SDL_FRect const region =
	{
		.x = column * frame_width,
		.y = row * frame_height,
		.w = frame_width,
		.h = frame_height,
	};

	if (options.center)
	{
		SDL_FPoint const center =
		{
			.x = options.center->x(),
			.y = options.center->y(),
		};

		SDL_RenderTextureRotated(_renderer, sheet.get(), &region, &target, options.rotation, &center, SDL_FLIP_NONE);
	}
	else
	{
		SDL_RenderTextureRotated(_renderer, sheet.get(), &region, &target, options.rotation, nullptr, SDL_FLIP_NONE);
	}
}

void render_pass::render_sprite(texture const & sprite, numeric::point const & origin, sprite_options const & options)
{
	SDL_Texture * const sprite_ptr = sprite.get();

	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetTextureColorMod(sprite_ptr, options.tint_color.r, options.tint_color.g, options.tint_color.b);
	SDL_SetTextureAlphaMod(sprite_ptr, options.tint_color.a);

	auto const [sprite_width, sprite_height] = get_texture_size(sprite);

	SDL_FRect const rect =
	{
		.x = origin.x(),
		.y = origin.y(),
		.w = options.size ? options.size->x() : sprite_width,
		.h = options.size ? options.size->y() : sprite_height,
	};

	SDL_FPoint const center =
	{
		.x = sprite_width * options.center.x(),
		.y = sprite_height * options.center.y(),
	};

	SDL_RenderTextureRotated(_renderer, sprite_ptr, nullptr, &rect, options.rotation, &center, SDL_FLIP_NONE);
}

void render_pass::render_text(
	sprite_font const & font,
	shape::aabb const & bounds,
	std::string_view const & text,
	text_options const & options)
{
	ptrdiff_t const line_count = 1 + std::count(text.begin(), text.end(), '\n');
	float const text_height = font.line_height * line_count;
	float text_vertical = 0;

	switch (options.vertical_alignment)
	{
		case text_alignment_min:
		{
			text_vertical = bounds.top();
		}
		break;

		case text_alignment_mid:
		{
			text_vertical = (bounds.top() + bounds.bottom() - text_height) / 2.f;
		}
		break;

		case text_alignment_max:
		{
			text_vertical = bounds.bottom() - text_height;
		}
		break;

		default: unreachable();
	}

	SDL_Texture * const atlas_ptr = font.atlas.get();

	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetTextureColorMod(atlas_ptr, options.fill_color.r, options.fill_color.g, options.fill_color.b);
	SDL_SetTextureAlphaMod(atlas_ptr, options.fill_color.a);
	SDL_SetRenderDrawColor(_renderer, 255, 255, 255, 255);

	size_t text_read = 0;

	auto const text_horizontal = [&]
	{
		float text_width = 0;

		while (text_read < text.size())
		{
			char const & c = text[text_read];

			if (c == '\n')
			{
				text_read += 1;

				break;
			}

			if (c >= sprite_font::glyph_head && c <= sprite_font::glyph_tail)
			{
				size_t const index = static_cast<size_t>(c) - sprite_font::glyph_head;

				text_width += font.glyphs[index].advance;
			}

			text_read += 1;
		}

		switch (options.horizontal_alignment)
		{
			case text_alignment_min: return bounds.left();
			case text_alignment_mid: return (bounds.left() + bounds.right() - text_width) / 2.f;
			case text_alignment_max: return bounds.right() - text_width;
			default: unreachable();
		}
	};

	SDL_FRect target =
	{
		.x = text_horizontal(),
		.y = text_vertical,
	};

	auto const break_line = [&]
	{
		target.x = text_horizontal();
		target.y += font.line_height;
	};

	for (char const & c : text)
	{
		switch (c)
		{
			case '\n':
			{
				break_line();
			}
			break;

			default:
			{
				if (c < sprite_font::glyph_head || c > sprite_font::glyph_tail)
				{
					continue;
				}

				size_t const index = static_cast<size_t>(c) - sprite_font::glyph_head;
				sprite_font::glyph_metrics const & glyph = font.glyphs[index];
				float const advancement = target.x + glyph.advance;

				target.x += glyph.offset;
				target.w = static_cast<float>(glyph.region.w);
				target.h = static_cast<float>(glyph.region.h);

				if (advancement > bounds.right())
				{
					break_line();
				}

				SDL_RenderTexture(_renderer, atlas_ptr, &glyph.region, &target);

#ifdef _DEBUG
				if (_flags[flag_debug])
				{
					SDL_RenderRect(_renderer, &target);
				}
#endif

				target.x = advancement;
			}
			break;
		}
	}
}

void render_pass::render_tiled(texture const & tile, shape::aabb const & bounds, tiled_options const & options)
{
	SDL_Texture * const tile_ptr = tile.get();

	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetTextureColorMod(tile_ptr, options.tint_color.r, options.tint_color.g, options.tint_color.b);
	SDL_SetTextureAlphaMod(tile_ptr, options.tint_color.a);

	SDL_FRect const bounds_rect =
	{
		.x = bounds.left(),
		.y = bounds.top(),
		.w = bounds.get_width(),
		.h = bounds.get_height(),
	};

	if (options.region)
	{
		SDL_FRect const region_rect =
		{
			.x = options.region->left(),
			.y = options.region->top(),
			.w = options.region->get_width(),
			.h = options.region->get_height(),
		};

		SDL_RenderTextureTiled(_renderer, tile_ptr, &region_rect, options.scale, &bounds_rect);
	}
	else
	{
		SDL_RenderTextureTiled(_renderer, tile_ptr, nullptr, options.scale, &bounds_rect);
	}
}

void render_pass::render_line(SDL_Color const & color, numeric::point const & origin, numeric::point const & target)
{
	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetRenderDrawBlendMode(_renderer, (color.a == UINT8_MAX) ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, color.a);
	SDL_RenderLine(_renderer, origin.x(), origin.y(), target.x(), target.y());
}

void render_pass::render_point(SDL_Color const & color, numeric::point const & point)
{
	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetRenderDrawBlendMode(_renderer, (color.a == UINT8_MAX) ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, color.a);
	SDL_RenderPoint(_renderer, point.x(), point.y());
}

void render_pass::render_rect_outline(SDL_Color const & color, float const & width, SDL_FRect const & rect)
{
	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetRenderDrawBlendMode(_renderer, (color.a == UINT8_MAX) ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, color.a);

	float const actual_width = std::ceil(std::min(std::min(width, rect.w), rect.h));

	if (actual_width == 1.f)
	{
		SDL_RenderRect(_renderer, &rect);
	}
	else
	{
		SDL_FRect banding_rect = rect;

		for (float i = 0; i < actual_width; i += 1)
		{
			SDL_RenderRect(_renderer, &banding_rect);

			banding_rect.x += 1;
			banding_rect.y += 1;
			banding_rect.w -= 2;
			banding_rect.h -= 2;
		}
	}
}

void render_pass::render_rect_solid(SDL_Color const & color, SDL_FRect const & rect)
{
	SDL_SetRenderClipRect(_renderer, _viewport ? &*_viewport : nullptr);
	SDL_SetRenderDrawBlendMode(_renderer, (color.a == UINT8_MAX) ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, color.a);
	SDL_RenderFillRect(_renderer, &rect);
}

void render_pass::set_clip(std::optional<shape::aabb> const & viewport)
{
	if (viewport)
	{
		_viewport =
		{
			.x = static_cast<int>(viewport->left()),
			.y = static_cast<int>(viewport->top()),
			.w = static_cast<int>(viewport->right() - viewport->left()),
			.h = static_cast<int>(viewport->bottom() - viewport->top()),
		};
	}
	else
	{
		_viewport = std::nullopt;
	}
}
