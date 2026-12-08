#pragma once

#include <span>

#pragma warning(disable: 26819)
#include "SDL3/SDL.h"
#pragma warning(default: 26819)

#include "SDLGame/numeric.h"

namespace colors
{
	struct gradient_stop final
	{
		SDL_Color color = {};

		float position = 0;
	};

	SDL_Color gradient(std::span<gradient_stop const> const & stops, float const & position);

	SDL_Color interpolate(SDL_Color const & a, SDL_Color const & b, numeric::clamped<float, 0.f, 1.f> const & t);

	inline constexpr SDL_Color rgba(float const & r_intensity, float const & g_intensity, float const & b_intensity, float const & alpha_intensity)
	{
		return
		{
			.r = static_cast<uint8_t>(UINT8_MAX * r_intensity),
			.g = static_cast<uint8_t>(UINT8_MAX * g_intensity),
			.b = static_cast<uint8_t>(UINT8_MAX * b_intensity),
			.a = static_cast<uint8_t>(UINT8_MAX * alpha_intensity),
		};
	}

	inline constexpr SDL_Color rgb(float const & r_intensity, float const & g_intensity, float const & b_intensity)
	{
		return rgba(r_intensity, g_intensity, b_intensity, 1.f);
	}

	inline constexpr SDL_Color grayscale(float const & intensity, float const & alpha_intensity = 1.f)
	{
		auto const value = static_cast<uint8_t>(UINT8_MAX * intensity);
		auto const alpha_value = static_cast<uint8_t>(UINT8_MAX * alpha_intensity);

		return {value, value, value, alpha_value};
	}

	static constexpr SDL_Color const transparent = rgba(0, 0, 0, 0);

	static constexpr SDL_Color const white = grayscale(1);

	static constexpr SDL_Color const black = grayscale(0);

	static constexpr SDL_Color const blue = rgb(0, 0, 1);
}