#pragma once

#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace plan
{
	struct cost final
	{
		explicit cost(float const & value) : _value(value) {}

		static cost complete() { return cost(0.f); }

		static cost impossible() { return cost(std::numeric_limits<float>::infinity()); }

		bool is_complete() const { return _value == 0; }

		bool is_impossible() const { return _value == std::numeric_limits<float>::infinity(); }

		float const & value() const { return _value; }

		std::partial_ordering operator<=>(cost const & that) const { return _value <=> that._value; }

		private:
		float _value = 0.f;
	};

	template<typename... Args> struct task
	{
		virtual ~task() {};

		template<std::derived_from<task> Task> task & depend_on(std::unique_ptr<Task> task)
		{
			_dependencies.push_back(std::move(task));

			return *_dependencies.back();
		}

		virtual void apply(Args &... args) {};

		virtual cost test(Args const &... args) = 0;

		virtual std::string name() const { return "Unnamed Task"; }

		task * get_next(Args const &... args)
		{
			// TODO(student): Implement logic for getting the task to execute.
			return nullptr;
		}

		private:
		std::vector<std::unique_ptr<task>> _dependencies;
	};
}
