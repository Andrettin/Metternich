#pragma once

#include "domain/domain.h"
#include "domain/domain_technology.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "script/modifier_effect/modifier_effect.h"
#include "technology/technology_category.h"

namespace metternich {

template <typename scope_type>
class technology_spread_modifier_effect final : public modifier_effect<scope_type>
{
public:
	technology_spread_modifier_effect() = default;

	explicit technology_spread_modifier_effect(const std::string &value) : modifier_effect<scope_type>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "technology_spread_modifier";
		return identifier;
	}

	virtual void process_gsml_property(const gsml_property &property) override
	{
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		if (key == "category") {
			this->category = technology_category::get(value);
		} else if (key == "value") {
			this->value = decimillesimal_int(value);
		} else {
			modifier_effect<scope_type>::process_gsml_property(property);
		}
	}

	virtual void apply(const scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		if constexpr (std::is_same_v<scope_type, const domain>) {
			if (this->category != nullptr) {
				scope->get_technology()->change_technology_category_spread_modifier(this->category, (this->value * multiplier).to_int());
			} else {
				for (const technology_category *category : technology_category::get_all()) {
					scope->get_technology()->change_technology_category_spread_modifier(category, (this->value * multiplier).to_int());
				}
			}
		} else {
			if (this->category != nullptr) {
				scope->get_game_data()->change_technology_category_spread_modifier(this->category, (this->value * multiplier).to_int());
			} else {
				for (const technology_category *category : technology_category::get_all()) {
					scope->get_game_data()->change_technology_category_spread_modifier(category, (this->value * multiplier).to_int());
				}
			}
		}
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		if (this->category != nullptr) {
			return std::format("{} Technology Spread", this->category->get_name());
		} else {
			return "Technology Spread";
		}
	}

	virtual bool is_percent() const override
	{
		return true;
	}

private:
	const technology_category *category = nullptr;
};

}
