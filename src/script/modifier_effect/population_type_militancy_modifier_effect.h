#pragma once

#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "map/province_game_data.h"
#include "map/site_game_data.h"
#include "population/estate.h"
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

	explicit population_type_militancy_modifier_effect(const metternich::estate *estate, const decimillesimal_int &value)
		: modifier_effect<scope_type>(value), estate(estate)
	{
	}

	explicit population_type_militancy_modifier_effect(const metternich::estate *estate, const std::string &value)
		: population_type_militancy_modifier_effect(estate, decimillesimal_int(value))
	{
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "population_type_militancy_modifier";
		return identifier;
	}

	virtual void apply(scope_type *scope, const decimillesimal_int &multiplier) const override
	{
		if (this->estate != nullptr) {
			for (const metternich::population_type *population_type : this->estate->get_population_types()) {
				if (!population_type->is_enabled()) {
					continue;
				}

				scope->get_game_data()->change_population_type_militancy_modifier(population_type, this->value * multiplier);
			}
		} else {
			if (!this->population_type->is_enabled()) {
				return;
			}

			scope->get_game_data()->change_population_type_militancy_modifier(this->population_type, this->value * multiplier);
		}
	}

	virtual std::string get_base_string(const scope_type *scope) const override
	{
		Q_UNUSED(scope);

		return std::format("{} Militancy Modifier", this->population_type != nullptr ? this->population_type->get_name() : this->estate->get_name());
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

		if (this->population_type != nullptr) {
			return !this->population_type->is_enabled();
		}

		return false;
	}

private:
	const metternich::population_type *population_type = nullptr;
	const metternich::estate *estate = nullptr;
};

}
