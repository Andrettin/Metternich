#pragma once

#include "map/province.h"
#include "map/province_game_data.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

class movement_speed_modifier_effect final : public modifier_effect<const province>
{
public:
	explicit movement_speed_modifier_effect(const std::string &value) : modifier_effect(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "movement_speed_modifier";
		return identifier;
	}

	virtual void apply(const province *scope, const decimillesimal_int &multiplier) const override
	{
		scope->get_game_data()->change_movement_speed_modifier((this->value * multiplier).to_int());
	}

	virtual std::string get_base_string(const province *scope) const override
	{
		Q_UNUSED(scope);

		return "Movement Speed";
	}

	virtual bool is_percent() const override
	{
		return true;
	}
};

}
