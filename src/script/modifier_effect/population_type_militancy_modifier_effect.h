#pragma once

#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "map/province_game_data.h"
#include "map/site_game_data.h"
#include "population/population_type.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

template <typename scope_type>
class population_type_militancy_modifier_effect final : public modifier_effect<scope_type>
{
public:
	explicit population_type_militancy_modifier_effect(const metternich::population_type *population_type, const decimillesimal_int &value)
		: modifier_effect<scope_type>(value), population_type(population_type)
	{
	}

	explicit population_type_militancy_modifier_effect(const metternich::population_type *population_type, const std::string &value)
		: population_type_militancy_modifier_effect(population_type, decimillesimal_int(value))
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "population_type_militancy_modifier";
		return identifier;
	}

	virtual void apply(scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		if (!this->population_type->is_enabled()) {
			return;
		}

		scope->get_game_data()->change_population_type_militancy_modifier(this->population_type, this->value * multiplier);
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return std::format("{} Militancy Modifier", this->population_type->get_name());
	}

	virtual bool is_negative(const decimillesimal_int &multiplier) const override
	{
		return (this->value * multiplier) > 0;
	}

	virtual bool are_decimals_relevant() const override
	{
		return true;
	}

	virtual bool is_hidden(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return !this->population_type->is_enabled();
	}

private:
	const metternich::population_type *population_type = nullptr;
};

}
