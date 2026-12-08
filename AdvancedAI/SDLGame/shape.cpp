#include "shape.h"

using namespace shape;

std::optional<numeric::point> aabb::has_intersection(line const & shape) const
{
	auto const has_edge_intersection = [&](float const & x1, float const & y1, float const & x2, float const & y2) -> std::optional<numeric::point>
	{
		// Line intersection algorithm (can be based on parametric line equations)
		float const denom = (shape.from().x() - shape.to().x()) * (y1 - y2) - (shape.from().y() - shape.to().y()) * (x1 - x2);
		bool const are_lines_parallel = denom == 0;

		if (are_lines_parallel)
		{
			return std::nullopt;
		}

		float const t1 = ((shape.from().x() - x1) * (y1 - y2) - (shape.from().y() - y1) * (x1 - x2)) / denom;
		float const t2 = ((shape.from().x() - x1) * (shape.from().y() - shape.to().y()) - (shape.from().y() - y1) * (shape.from().x() - shape.to().x())) / denom;

		if (t1 >= 0 && t1 <= 1 && t2 >= 0 && t2 <= 1)
		{
			return numeric::point(shape.from().x() + (t1 * (shape.to().x() - shape.from().x())), shape.from().y() + (t1 * (shape.to().y() - shape.from().y())));
		}

		return std::nullopt;
	};

	if (std::optional const left_edge = has_edge_intersection(_top_left.x(), _top_left.y(), _top_left.x(), _bottom_right.y()))
	{
		return left_edge;
	}

	if (std::optional const right_edge = has_edge_intersection(_bottom_right.x(), _top_left.y(), _bottom_right.x(), _bottom_right.y()))
	{
		return right_edge;
	}

	if (std::optional const top_edge = has_edge_intersection(_top_left.x(), _top_left.y(), _bottom_right.x(), _top_left.y()))
	{
		return top_edge;
	}

	if (std::optional const bottom_edge = has_edge_intersection(_top_left.x(), _bottom_right.y(), _bottom_right.x(), _bottom_right.y()))
	{
		return bottom_edge;
	}

	return std::nullopt;
}

std::optional<numeric::point> aabb::has_intersection(aabb const & shape) const
{
	using numeric::point;

	if (_bottom_right.x() > shape.left() && _top_left.x() < shape.right() && _bottom_right.y() > shape.top() && _top_left.y() < shape.bottom())
	{
		auto const intersection_min = point(
			std::max(_top_left.x(), shape.left()),
			std::max(_top_left.y(), shape.top()));

		auto const intersection_max = point(
			std::min(_bottom_right.x(), shape.right()),
			std::min(_bottom_right.y(), shape.bottom()));

		return (intersection_min + intersection_max) - intersection_min;
	}

	return std::nullopt;
}

std::optional<float> aabb::has_overlap(circle const & shape) const
{
	auto const closest_point = numeric::point(
		std::clamp(shape.origin().x(), _top_left.x(), _bottom_right.x()),
		std::clamp(shape.origin().y(), _top_left.y(), _bottom_right.y()));

	float const distance = (shape.origin() - closest_point).length();

	if (distance <= shape.radius())
	{
		return shape.radius() - distance;
	}

	return std::nullopt;
}

bool aabb::contains_point(numeric::point const & point) const
{
	return
		point.x() >= _top_left.x() &&
		point.y() >= _top_left.y() &&
		point.x() <= _bottom_right.x() &&
		point.y() <= _bottom_right.y();
}

float aabb::get_height() const
{
	return _bottom_right.y() - _top_left.y();
}

float aabb::get_width() const
{
	return _bottom_right.x() - _top_left.x();
}

std::optional<numeric::point> circle::has_intersection(aabb const & shape) const
{
	auto const closest_point = numeric::point(
		(_origin.x() < shape.left()) ? shape.left() : (_origin.x() > shape.right()) ? shape.right() : _origin.x(),
		(_origin.y() < shape.top()) ? shape.top() : (_origin.y() > shape.bottom()) ? shape.bottom() : _origin.y());

	if ((closest_point - _origin).length() <= _radius)
	{
		return closest_point;
	}

	return std::nullopt;
}

std::optional<numeric::point> circle::has_intersection(line const & shape) const
{
	using numeric::point;

	point const p1_to_p2 = shape.to() - shape.from();
	point const origin_to_p1 = shape.from() - _origin;
	// Quadratic coefficients.
	float const a = (p1_to_p2.x() * p1_to_p2.x()) + (p1_to_p2.y() * p1_to_p2.y());
	float const b = 2 * (origin_to_p1.x() * p1_to_p2.x() + origin_to_p1.y() * p1_to_p2.y());
	float const c = ((origin_to_p1.x() * origin_to_p1.x()) + (origin_to_p1.y() * origin_to_p1.y())) - (_radius * _radius);
	// Quadratic discriminant.
	float discriminant = b * b - 4 * a * c;

	if (discriminant < 0)
	{
		return std::nullopt;
	}

	discriminant = std::sqrt(discriminant);

	float const t1 = (-b - discriminant) / (2 * a);
	float const t2 = (-b + discriminant) / (2 * a);

	auto const is_point_on_segment = [&](point const & point)
	{
		return (std::min(shape.from().x(), shape.to().x()) <= point.x() && point.x() <= std::max(shape.from().x(), shape.to().x())) &&
			   (std::min(shape.from().y(), shape.to().y()) <= point.y() && point.y() <= std::max(shape.from().y(), shape.to().y()));
	};

	auto const intersection1 = point(shape.from().x() + t1 * p1_to_p2.x(), shape.from().y() + t1 * p1_to_p2.y());

	if (is_point_on_segment(intersection1))
	{
		return intersection1;
	}

	auto const intersection2 = point(shape.from().x() + t2 * p1_to_p2.x(), shape.from().y() + t2 * p1_to_p2.y());

	if (is_point_on_segment(intersection2))
	{
		return intersection2;
	}

	return std::nullopt;
}

std::optional<float> circle::has_overlap(circle const & shape) const
{
	float const distance = (shape.origin() - _origin).length();
	float const sum_of_radii = _radius + shape.radius();

	if (distance <= sum_of_radii)
	{
		return distance - sum_of_radii;
	}

	return std::nullopt;
}
