#include "colors.h"

using namespace colors;

SDL_Color colors::gradient(std::span<gradient_stop const> const & stops, float const & position)
{
	switch (stops.size())
	{
		case 0: return transparent;
		case 1: return stops[0].color;
		default: break;
	}

	if (position <= stops.front().position)
	{
		return stops.front().color;
	}

    if (position >= stops.back().position)
	{
		return stops.back().color;
	}

	size_t const stop_tail = stops.size() - 1;

    for (size_t i = 0; i < stop_tail; i += 1)
	{
		gradient_stop const & next_stop = stops[i + 1];

        if (position >= stops[i + 1].position)
		{
            continue;
        }

		gradient_stop const & stop = stops[i];
		float const range = next_stop.position - stop.position;
		float const local_fraction = (position - stop.position) / range;

		return interpolate(stop.color, next_stop.color, local_fraction);
    }

    return stops.back().color;
}

SDL_Color colors::interpolate(SDL_Color const & a, SDL_Color const & b, numeric::clamped<float, 0.f, 1.f> const & t)
{
	return
	{
		.r = static_cast<uint8_t>(a.r + (b.r - a.r) * t),
		.g = static_cast<uint8_t>(a.g + (b.g - a.g) * t),
		.b = static_cast<uint8_t>(a.b + (b.b - a.b) * t),
		.a = static_cast<uint8_t>(a.a + (b.a - a.a) * t),
	};
}

