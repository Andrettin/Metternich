#pragma once

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "economy/commodity.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
class commodity_bonus_for_holding_threshold_modifier_effect final : public modifier_effect<scope_type>
{
public:
	explicit commodity_bonus_for_holding_threshold_modifier_effect(const metternich::commodity *commodity, const std::string &value)
		: commodity(commodity)
	{
		this->threshold = std::stoi(value);
		this->value = decimillesimal_int(1);
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "commodity_bonus_for_holding_threshold";
		return identifier;
	}

	virtual void apply(const scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		if (!this->commodity->is_enabled()) {
			return;
		}

		if constexpr (std::is_same_v<scope_type, const domain>) {
			scope->get_economy()->change_commodity_bonus_for_holding_threshold(this->commodity, this->threshold, (this->value * multiplier).to_int());
		} else {
			scope->get_game_data()->change_commodity_bonus_for_holding_threshold(this->commodity, this->threshold, (this->value * multiplier).to_int());
		}
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		if (this->threshold > 1) {
			return std::format("{} per {}+ {}-Producing Holding", this->commodity->get_name(), this->threshold, this->commodity->get_name());
		} else {
			return std::format("{} per {}-Producing Holding", this->commodity->get_name(), this->commodity->get_name());
		}
	}

	virtual bool is_hidden(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return !this->commodity->is_enabled();
	}

private:
	const metternich::commodity *commodity = nullptr;
	int threshold = 1;
};

}
