#pragma once

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "economy/commodity.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

class overlord_commodity_tribute_rate_modifier_effect final : public modifier_effect<const domain>
{
public:
	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "overlord_commodity_tribute_rate_modifier";
		return identifier;
	}

	virtual void process_gsml_property(const gsml_property &property) override
	{
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		if (key == "commodity") {
			this->commodity = commodity::get(value);
		} else if (key == "value") {
			this->value = decimillesimal_int(value);
		} else {
			modifier_effect::process_gsml_property(property);
		}
	}

	virtual void apply(const domain *scope, const decimillesimal_int &multiplier) const override
	{
		if (!this->commodity->is_enabled()) {
			return;
		}

		scope->get_economy()->change_overlord_commodity_tribute_rate_modifier(this->commodity, (this->value * multiplier).to_int());
	}

	virtual std::string get_base_string(const domain *scope) const override
	{
		Q_UNUSED(scope);

		return std::format("{} Tribute to Overlord", this->commodity->get_name());
	}

	virtual bool is_percent() const override
	{
		return true;
	}

	virtual bool is_hidden(const domain *scope) const override
	{
		Q_UNUSED(scope);

		return !this->commodity->is_enabled();
	}

private:
	const metternich::commodity *commodity = nullptr;
};

}
