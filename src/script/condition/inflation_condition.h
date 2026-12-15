#pragma once

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "script/condition/numerical_condition.h"

namespace metternich {

class inflation_condition final : public numerical_condition<domain, read_only_context, decimillesimal_int>
{
public:
	explicit inflation_condition(const std::string &value, const gsml_operator condition_operator)
		: numerical_condition<domain, read_only_context, decimillesimal_int>(value, condition_operator)
	{
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "inflation";
		return class_identifier;
	}

	virtual decimillesimal_int get_scope_value(const domain *scope, const read_only_context &ctx) const override
	{
		Q_UNUSED(ctx);

		return scope->get_economy()->get_inflation();
	}

	virtual std::string get_value_name() const override
	{
		return "Inflation";
	}
};

}
