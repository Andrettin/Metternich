#pragma once

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "economy/commodity.h"
#include "economy/food_type.h"
#include "economy/luxury_type.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
class commodity_output_modifier_effect final : public modifier_effect<scope_type>
{
public:
	commodity_output_modifier_effect()
	{
	}

	explicit commodity_output_modifier_effect(const metternich::commodity *commodity, const std::string &value)
		: modifier_effect<scope_type>(value), commodity(commodity)
	{
		if constexpr (!std::is_same_v<scope_type, const domain>) {
			if (commodity->is_manpower() || commodity->is_army_manpower()) {
				throw std::runtime_error("Manpower recovery modifiers are only available for domains.");
			}
		}
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "commodity_output_modifier";
		return identifier;
	}

	virtual void process_gsml_property(const gsml_property &property) override
	{
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		if (key == "food_type") {
			this->food_type = string::to_enum<metternich::food_type>(value);
		} else if (key == "luxury_type") {
			this->luxury_type = string::to_enum<metternich::luxury_type>(value);
		} else if (key == "value") {
			this->value = decimillesimal_int(value);
		} else {
			modifier_effect<scope_type>::process_gsml_property(property);
		}
	}

	virtual void apply(const scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		for (const metternich::commodity *commodity : this->get_commodities()) {
			if (!commodity->is_enabled()) {
				continue;
			}

			if constexpr (std::is_same_v<scope_type, const domain>) {
				scope->get_economy()->change_commodity_output_modifier(commodity, centesimal_int(this->value * multiplier));
			} else {
				scope->get_game_data()->change_commodity_output_modifier(commodity, centesimal_int(this->value * multiplier));
			}
		}
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		if (this->commodity != nullptr && this->commodity->is_manpower()) {
			return std::format("{} Recovery", this->commodity->get_name());
		} else {
			std::string_view commodity_name;

			if (this->food_type != food_type::none) {
				commodity_name = get_food_type_name(this->food_type);
			} else if (this->luxury_type != luxury_type::none) {
				commodity_name = get_luxury_type_name(this->luxury_type);
			} else {
				commodity_name = this->commodity->get_name();
			}

			return std::format("{} Output", commodity_name);
		}
	}

	virtual bool are_decimals_relevant() const override
	{
		return true;
	}

	virtual bool is_percent() const override
	{
		return true;
	}

	virtual bool is_hidden(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		for (const metternich::commodity *commodity : this->get_commodities()) {
			if (commodity->is_enabled()) {
				return false;
			}
		}

		return true;
	}

	std::vector<const commodity *> get_commodities() const
	{
		if (this->food_type != food_type::none) {
			return commodity::get_food_type_commodities(this->food_type);
		} else if (this->luxury_type != luxury_type::none) {
			return commodity::get_luxury_type_commodities(this->luxury_type);
		} else {
			return { this->commodity };
		}
	}

private:
	const metternich::commodity *commodity = nullptr;
	metternich::food_type food_type = food_type::none;
	metternich::luxury_type luxury_type = luxury_type::none;
};

}
