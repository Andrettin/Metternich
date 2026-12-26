#pragma once

#include "map/site.h"
#include "map/site_game_data.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
class population_capacity_modifier_modifier_effect final : public modifier_effect<scope_type>
{
public:
	explicit population_capacity_modifier_modifier_effect(const std::string &value)
		: modifier_effect<scope_type>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "population_capacity_modifier";
		return identifier;
	}

	virtual void apply(scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		scope->get_game_data()->change_population_capacity_modifier(centesimal_int(this->value * multiplier));
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return "Population Capacity Modifier";
	}

	virtual bool are_decimals_relevant() const override
	{
		return true;
	}

	virtual bool is_percent() const override
	{
		return true;
	}
};

}
