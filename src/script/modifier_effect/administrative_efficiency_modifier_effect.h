#pragma once

#include "domain/domain.h"
#include "domain/domain_government.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
class administrative_efficiency_modifier_effect final : public modifier_effect<scope_type>
{
public:
	explicit administrative_efficiency_modifier_effect(const std::string &value) : modifier_effect<scope_type>(value)
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "administrative_efficiency";
		return identifier;
	}

	virtual void apply(const scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		if constexpr (std::is_same_v<scope_type, const domain>) {
			scope->get_government()->change_administrative_efficiency_modifier((this->value * multiplier).to_int());
		} else {
			scope->get_game_data()->change_administrative_efficiency_modifier((this->value * multiplier).to_int());
		}
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return "Administrative Efficiency";
	}

	virtual bool is_percent() const override
	{
		return true;
	}
};

}
