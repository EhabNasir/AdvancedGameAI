#pragma once

#pragma warning(disable: 26819)
#include "SDL3/SDL.h"
#pragma warning(default: 26819)

#include <cmath>
#include <optional>

#include "numeric.h"

namespace shape
{
	struct line final
	{
		line() = default;

		explicit line(numeric::point const & from, numeric::point const & to) : _from(from), _to(to) {}

		numeric::point const & from() const { return _from; }

		numeric::point const & to() const { return _to; }

		private:
		numeric::point _from = {};

		numeric::point _to = {};
	};

	struct circle;

	struct aabb final
	{
		aabb() = default;

		explicit aabb(SDL_FRect const & rect) : aabb(numeric::point(rect.x, rect.y), numeric::point(rect.x + rect.w, rect.y + rect.h)) {}

		explicit aabb(numeric::point const & top_left, numeric::point const & bottom_right) : _top_left(top_left), _bottom_right(bottom_right) {}

		std::optional<numeric::point> has_intersection(line const & shape) const;

		std::optional<numeric::point> has_intersection(aabb const & shape) const;

		std::optional<float> has_overlap(circle const & shape) const;

		bool contains_point(numeric::point const & point) const;

		float get_height() const;

		float get_width() const;

		float const & left() const { return _top_left.x(); }

		float const & top() const { return _top_left.y(); }

		numeric::point const & top_left() const { return _top_left; }

		float const & right() const { return _bottom_right.x(); }

		float const & bottom() const { return _bottom_right.y(); }

		numeric::point const & bottom_right() const { return _bottom_right; }

		private:
		numeric::point _top_left = {};

		numeric::point _bottom_right = {};
	};

	struct circle final
	{
		circle() = default;

		explicit circle(numeric::point const & origin, float const & radius) : _origin(origin), _radius(radius) {}

		std::optional<numeric::point> has_intersection(line const & shape) const;

		std::optional<numeric::point> has_intersection(aabb const & shape) const;

		std::optional<float> has_overlap(circle const & shape) const;

		numeric::point const & origin() const { return _origin; }

		float const & radius() const { return _radius; }

		private:
		numeric::point _origin = {};

		float _radius = 0;
	};

	inline float angle_difference(float const & from, float const & to)
	{
		constexpr float const tau = static_cast<float>(M_PI * 2 * (180.f / M_PI));
		float const difference = std::fmod(to - from, tau);

		return std::fmod(2.f * difference, tau) - difference;
	}

	inline float lerped_angle(float const & from, float const & to, float const & weight)
	{
		return std::fmod(from + (angle_difference(from, to) * weight), 360.f);
	}

	template<typename Scalar> constexpr Scalar const pi = static_cast<Scalar>(M_PI);
}

