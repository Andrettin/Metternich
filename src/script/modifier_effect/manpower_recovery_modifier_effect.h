#pragma once

#include "economy/commodity.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

class manpower_recovery_modifier_effect final : public modifier_effect<const domain>
{
public:
	explicit manpower_recovery_modifier_effect(const std::string &value) : modifier_effect<const domain>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "manpower_recovery_modifier";
		return identifier;
	}

	virtual void apply(const domain *scope, const decimillesimal_int &multiplier) const override
	{
		for (const commodity *commodity : commodity::get_all()) {
			if (commodity->is_army_manpower()) {
				scope->get_economy()->change_commodity_output_modifier(commodity, centesimal_int(this->value * multiplier));
			}
		}
	}

	virtual std::string get_base_string(const domain *scope) const override
	{
		Q_UNUSED(scope);

		return "Manpower Recovery";
	}

	virtual bool is_percent() const override
	{
		return true;
	}
};

}
