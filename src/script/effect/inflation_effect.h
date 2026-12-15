#pragma once

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "script/effect/effect.h"

namespace metternich {

class inflation_effect final : public effect<const domain>
{
public:
	explicit inflation_effect(const std::string &value, const gsml_operator effect_operator)
		: effect<const domain>(effect_operator)
	{
		this->quantity = decimillesimal_int(value);
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string identifier = "inflation";
		return identifier;
	}

	virtual void do_assignment_effect(const domain *scope) const override
	{
		scope->get_economy()->set_inflation(this->quantity);
	}

	virtual void do_addition_effect(const domain *scope) const override
	{
		scope->get_economy()->change_inflation(this->quantity);
	}

	virtual void do_subtraction_effect(const domain *scope) const override
	{
		scope->get_economy()->change_inflation(-this->quantity);
	}

	virtual std::string get_assignment_string() const override
	{
		return std::format("Set {} to {}%", string::highlight("Inflation"), this->quantity.to_string());
	}

	virtual std::string get_addition_string() const override
	{
		return std::format("Gain {}% {}", this->quantity.to_string(), string::highlight("Inflation"));
	}

	virtual std::string get_subtraction_string() const override
	{
		return std::format("Lose {}% {}", this->quantity.to_string(), string::highlight("Inflation"));
	}

private:
	decimillesimal_int quantity;
};

}
