#pragma once

#include "database/defines.h"
#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "economy/commodity.h"
#include "economy/commodity_unit.h"
#include "script/effect/effect.h"

namespace metternich {

class wealth_inflated_effect final : public effect<const domain>
{
public:
	explicit wealth_inflated_effect(const std::string &value, const gsml_operator effect_operator)
		: effect<const domain>(effect_operator)
	{
		this->quantity = defines::get()->get_wealth_commodity()->string_to_value(value);
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string identifier = "wealth_inflated";
		return identifier;
	}

	virtual void do_assignment_effect(const domain *scope) const override
	{
		scope->get_economy()->set_wealth(scope->get_economy()->get_inflated_value(this->quantity));
	}

	virtual void do_addition_effect(const domain *scope) const override
	{
		scope->get_economy()->change_wealth_inflated(this->quantity);
	}

	virtual void do_subtraction_effect(const domain *scope) const override
	{
		scope->get_economy()->change_wealth_inflated(-this->quantity);
	}

	virtual std::string get_assignment_string(const domain *scope, const read_only_context &ctx, const size_t indent, const std::string &prefix) const override
	{
		Q_UNUSED(ctx);
		Q_UNUSED(indent);
		Q_UNUSED(prefix);

		return std::format("Set {} to {}", string::highlight("Wealth"), defines::get()->get_wealth_commodity()->value_to_string(scope->get_economy()->get_inflated_value(this->quantity), false));
	}

	virtual std::string get_addition_string(const domain *scope, const read_only_context &ctx, const size_t indent) const override
	{
		Q_UNUSED(ctx);
		Q_UNUSED(indent);

		return std::format("Gain {}", defines::get()->get_wealth_commodity()->value_to_string(scope->get_economy()->get_inflated_value(this->quantity), false));
	}

	virtual std::string get_subtraction_string(const domain *scope, const read_only_context &ctx) const override
	{
		Q_UNUSED(ctx);

		return std::format("Lose {}", defines::get()->get_wealth_commodity()->value_to_string(scope->get_economy()->get_inflated_value(this->quantity), false));
	}

private:
	decimillesimal_int quantity;
	const commodity_unit *unit = nullptr;
};

}
