#pragma once

#include "map/site.h"
#include "map/site_game_data.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

class naval_range_modifier_effect final : public modifier_effect<const site>
{
public:
	explicit naval_range_modifier_effect(const std::string &value)
		: modifier_effect<const site>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "naval_range";
		return identifier;
	}

	virtual void apply(const site *scope, const decimillesimal_int &multiplier) const override
	{
		scope->get_game_data()->change_naval_range((this->value * multiplier).to_int());
	}

	virtual std::string get_base_string(const site *scope) const override
	{
		Q_UNUSED(scope);

		return "Naval Range";
	}
};

}
