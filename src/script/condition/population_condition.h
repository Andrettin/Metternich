#pragma once

#include "script/condition/numerical_condition.h"

namespace metternich {

template <typename scope_type>
class population_condition final : public numerical_condition<scope_type, read_only_context, int64_t>
{
public:
	explicit population_condition(const std::string &value, const gsml_operator condition_operator)
		: numerical_condition<scope_type, read_only_context, int64_t>(value, condition_operator)
	{
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "population";
		return class_identifier;
	}

	virtual int64_t get_scope_value(const scope_type *scope, const read_only_context &ctx) const override
	{
		Q_UNUSED(ctx);

		return scope->get_game_data()->get_population()->get_size();
	}

	virtual std::string get_value_name() const override
	{
		return "Population";
	}
};

}
