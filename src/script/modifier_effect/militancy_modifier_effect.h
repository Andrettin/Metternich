#pragma once

#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "map/province_game_data.h"
#include "map/site_game_data.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
class militancy_modifier_effect final : public modifier_effect<scope_type>
{
public:
	explicit militancy_modifier_effect(const decimillesimal_int &value)
		: modifier_effect<scope_type>(value)
	{
	}

	explicit militancy_modifier_effect(const std::string &value)
		: modifier_effect<scope_type>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "militancy_modifier";
		return identifier;
	}

	virtual void apply(scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		scope->get_game_data()->change_militancy_modifier(this->value * multiplier);
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return "Militancy Modifier";
	}

	virtual bool is_negative(const decimillesimal_int &multiplier) const override
	{
		return (this->value * multiplier) > 0;
	}

	virtual bool are_decimals_relevant() const override
	{
		return true;
	}
};

}
