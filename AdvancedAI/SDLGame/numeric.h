#pragma once

#include <array>
#include <algorithm>
#include <chrono>
#include <concepts>
#include <cmath>
#include <numeric>
#include <utility>

#pragma warning(disable: 26819)
#include "SDL3/SDL.h"
#pragma warning(default: 26819)

namespace numeric
{
	template<std::floating_point T> constexpr float const pi = static_cast<T>(M_PI);

	template<std::floating_point T> constexpr float const tau = pi<T> * 2;

	template<typename T> concept scalar = std::integral<T> || std::floating_point<T>;

	template<scalar Scalar, Scalar Lower, Scalar Upper> struct clamped final
	{
		constexpr clamped() = default;

		constexpr clamped(Scalar const & value) : _value(value) {}

		bool is_max() const { return _value == Upper; }

		bool is_min() const { return _value == Lower; }

		static clamped max() { return clamped(Upper); }

		static clamped min() { return clamped(Lower); }

		clamped & operator+=(Scalar const & other)
		{
			_value = std::clamp(_value + other, Lower, Upper);

			return *this;
		}

		clamped & operator-=(Scalar const & other)
		{
			_value = std::clamp(_value - other, Lower, Upper);

			return *this;
		}

		clamped & operator*=(Scalar const & other)
		{
			_value = std::clamp(_value * other, Lower, Upper);

			return *this;
		}

		clamped & operator/=(Scalar const & other)
		{
			_value = std::clamp(_value / other, Lower, Upper);

			return *this;
		}

		explicit operator bool() const { return _value != 0; }

		operator Scalar() const { return _value;  }

		private:
		Scalar _value;
	};

	template<std::floating_point Scalar> struct vector2 final
	{
		vector2() = default;

		template<std::convertible_to<Scalar> Input> constexpr vector2(Input const & x, Input const & y) : _x(static_cast<Scalar>(x)), _y(static_cast<Scalar>(y)) {}

		template<std::convertible_to<Scalar> Input> explicit constexpr vector2(std::array<Input, 2> const & array) : vector2(array.front(), array.back()) {}

		template<std::convertible_to<Scalar> Input> explicit constexpr vector2(std::pair<Input, Input> const & pair) : vector2(pair.first, pair.second) {}

		template<std::convertible_to<Scalar> Input> explicit constexpr vector2(vector2<Input> const & vector) : vector2(vector.x(), vector.y()) {}

		static constexpr vector2 of(Scalar const & scalar) { return vector2(scalar, scalar); }

		constexpr Scalar const & x() const { return _x; }

		constexpr Scalar const & y() const { return _y; }

		constexpr Scalar length() const { return std::sqrt(length_squared()); }

		constexpr Scalar length_squared() const { return (_x * _x) + (_y * _y); }

		constexpr vector2 projected(Scalar const & angle, Scalar const & distance) const
		{
			Scalar const angle_radians = angle * (static_cast<Scalar>(M_PI) / 180.f);

			return vector2(
				_x + (std::cos(angle_radians) * distance),
				_y + (std::sin(angle_radians) * distance));
		}

		constexpr vector2 normalized() const
		{
			Scalar const len = length();

			if (len == 0)
			{
				return of(0);
			}

			return vector2(_x / len, _y / len);
		}

		constexpr vector2 operator+(vector2 const & that) const { return vector2(_x + that.x(), _y + that.y()); }

		constexpr vector2 operator-(vector2 const & that) const { return vector2(_x - that.x(), _y - that.y()); }

		constexpr vector2 operator/(vector2 const & that) const { return vector2(_x / that.x(), _y / that.y()); }

		constexpr vector2 operator*(vector2 const & that) const { return vector2(_x * that.x(), _y * that.y()); }

		constexpr vector2 & operator+=(vector2 const & that)
		{
			_x += that.x();
			_y += that.y();

			return *this;
		}

		constexpr vector2 & operator-=(vector2 const & that)
		{
			_x -= that.x();
			_y -= that.y();

			return *this;
		}

		constexpr vector2 & operator/=(vector2 const & that)
		{
			_x /= that.x();
			_y /= that.y();

			return *this;
		}

		constexpr vector2 & operator*= (vector2 const& that)
		{
			_x *= that.x();
			_y *= that.y();

			return *this;
		}

		constexpr bool operator==(vector2 const & that) const = default;

		constexpr vector2 operator-() const { return vector2(-_x, -_y); }

		private:
		Scalar _x = 0;

		Scalar _y = 0;
	};

	using point = vector2<float>;

	template<std::floating_point Scalar> constexpr Scalar snap(Scalar const & value, Scalar const & step)
	{
		if (step == 0)
		{
			return 0;
		}

		return std::round(value / step) * step;
	}

	template<std::floating_point Scalar> constexpr Scalar wrap(Scalar const & value, Scalar const & lower, Scalar const & upper)
	{
		Scalar const range = upper - lower;

		if (range <= 0)
		{
			return lower;
		}

		Scalar wrapped_value = std::fmod(value - lower, range);

		if (wrapped_value < 0)
		{
			wrapped_value += range;
		}

		return wrapped_value + lower;
	}

	template<std::floating_point Scalar> constexpr Scalar positive_mod(Scalar const & x, Scalar const & y)
	{
		return std::fmod(std::fmod(x, y) + y, y);
	}

    struct curve
    {
        virtual ~curve() = default;
        virtual float get_value(float const & input) const = 0;
		float operator()(float const & input) const { return get_value(input); }
    };

    struct linear_curve final : public curve
    {
        explicit linear_curve(float const & slope, float const & intercept) : _slope(slope), _intercept(intercept) {}
		float get_value(float const & input) const override { return ((_slope * input) + _intercept); }

        private:
        float _slope = 0;
        float _intercept = 0;
    };

	struct power_curve final : public curve
	{
		explicit power_curve(float const & exponent) : _exponent(exponent) {}
		float get_value(float const & input) const override { return std::pow(input, _exponent); }

		private:
		float _exponent = 2.f;
	};
}

template<std::floating_point Scalar> struct std::hash<numeric::vector2<Scalar>> final
{
	size_t operator()(numeric::vector2<Scalar> const & value) const
	{
		size_t const hash_x = std::hash<Scalar>()(value.x());
		size_t const hash_y = std::hash<Scalar>()(value.y());

		return hash_x ^ (hash_y << 1);
	}
};
