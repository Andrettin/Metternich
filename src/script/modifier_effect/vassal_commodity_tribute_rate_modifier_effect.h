#pragma once

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "domain/government_group.h"
#include "domain/government_type.h"
#include "economy/commodity.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

class vassal_commodity_tribute_rate_modifier_effect final : public modifier_effect<const domain>
{
public:
	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "vassal_commodity_tribute_rate";
		return identifier;
	}

	virtual void process_gsml_property(const gsml_property &property) override
	{
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		if (key == "government_type") {
			this->government_type = government_type::get(value);
		} else if (key == "government_group") {
			this->government_group = government_group::get(value);
		} else if (key == "commodity") {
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

		if (this->government_type != nullptr) {
			scope->get_economy()->change_vassal_commodity_tribute_rate(this->government_type, this->commodity, (this->value * multiplier).to_int());
		} else if (this->government_group != nullptr) {
			for (const metternich::government_type *government_type : this->government_group->get_government_types()) {
				scope->get_economy()->change_vassal_commodity_tribute_rate(government_type, this->commodity, (this->value * multiplier).to_int());
			}
		} else {
			for (const metternich::government_type *government_type : government_type::get_all()) {
				scope->get_economy()->change_vassal_commodity_tribute_rate(government_type, this->commodity, (this->value * multiplier).to_int());
			}
		}
	}

	virtual std::string get_base_string(const domain *scope) const override
	{
		Q_UNUSED(scope);

		if (this->government_type != nullptr || this->government_group != nullptr) {
			return std::format("{} Vassal {} Tribute", this->government_type != nullptr ? this->government_type->get_name() : this->government_group->get_name(), this->commodity->get_name());
		} else {
			return std::format("Vassal {} Tribute", this->commodity->get_name());
		}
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
	const metternich::government_type *government_type = nullptr;
	const metternich::government_group *government_group = nullptr;
};

}
