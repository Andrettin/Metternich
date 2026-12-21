#pragma once

#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

class toll_rate_modifier_effect final : public modifier_effect<const domain>
{
public:
	explicit toll_rate_modifier_effect(const std::string &value) : modifier_effect<const domain>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "toll_rate";
		return identifier;
	}

	virtual void apply(const domain *scope, const decimillesimal_int &multiplier) const override
	{
		scope->get_economy()->change_toll_rate((this->value * multiplier).to_int());
	}

	virtual std::string get_base_string(const domain *scope) const override
	{
		Q_UNUSED(scope);

		return "Tolls";
	}

	virtual bool is_percent() const override
	{
		return true;
	}
};

}
