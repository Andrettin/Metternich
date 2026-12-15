#pragma once

#include "database/defines.h"
#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "economy/commodity.h"
#include "script/condition/numerical_condition.h"

namespace metternich {

class wealth_inflated_condition final : public numerical_condition<domain, read_only_context, decimillesimal_int>
{
public:
	explicit wealth_inflated_condition(const std::string &value, const gsml_operator condition_operator)
		: numerical_condition<domain, read_only_context, decimillesimal_int>(defines::get()->get_wealth_commodity()->string_to_value(value), condition_operator)
	{
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "wealth_inflated";
		return class_identifier;
	}

	virtual decimillesimal_int get_scope_value(const domain *scope, const read_only_context &ctx) const override
	{
		Q_UNUSED(ctx);

		return scope->get_economy()->get_wealth();
	}

	virtual decimillesimal_int get_value(const domain *scope) const override
	{
		return scope->get_economy()->get_inflated_value(this->get_base_value());
	}

	virtual std::string get_value_name() const override
	{
		return "Wealth";
	}
};

}
