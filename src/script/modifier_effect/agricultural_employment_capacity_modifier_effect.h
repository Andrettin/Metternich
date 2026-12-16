#pragma once

#include "economy/employment_capacity_type.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
class agricultural_employment_capacity_modifier_effect final : public modifier_effect<scope_type>
{
public:
	explicit agricultural_employment_capacity_modifier_effect(const std::string &value) : modifier_effect<scope_type>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "agricultural_employment_capacity_modifier";
		return identifier;
	}

	virtual void apply(const scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		for (const employment_capacity_type *employment_capacity_type : employment_capacity_type::get_all()) {
			if (employment_capacity_type->is_agricultural()) {
				if constexpr (std::is_same_v<scope_type, const domain>) {
					scope->get_economy()->change_employment_capacity_modifier(employment_capacity_type, (this->value * multiplier).to_int());
				} else {
					scope->get_game_data()->change_employment_capacity_modifier(employment_capacity_type, (this->value * multiplier).to_int());
				}
			}
		}
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return "Agricultural Employment Capacity";
	}

	virtual bool is_percent() const override
	{
		return true;
	}
};

}
