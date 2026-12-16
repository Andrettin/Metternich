#pragma once

#include "script/condition/and_condition.h"
#include "script/effect/scope_effect_base.h"
#include "util/string_util.h"

namespace metternich {

class population_unit;

template <typename upper_scope_type>
class any_population_unit_effect final : public scope_effect_base<upper_scope_type, population_unit>
{
public:
	explicit any_population_unit_effect(const gsml_operator effect_operator)
		: scope_effect_base<upper_scope_type, population_unit>(effect_operator)
	{
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "any_population_unit";
		return class_identifier;
	}

	virtual void process_gsml_scope(const gsml_data &scope) override
	{
		const std::string &tag = scope.get_tag();

		if (tag == "conditions") {
			this->conditions.process_gsml_data(scope);
		} else {
			scope_effect_base<upper_scope_type, population_unit>::process_gsml_scope(scope);
		}
	}

	[[nodiscard]] virtual QCoro::Task<void> do_assignment_effect_coro(upper_scope_type *upper_scope, context &ctx) const override
	{
		//create a local population units vector, to avoid issues if the effects lead to the population unit disappearing
		std::vector<population_unit *> population_units;
		if constexpr (std::is_same_v<upper_scope_type, const site>) {
			population_units.reserve(upper_scope->get_game_data()->get_population_units().size());
			for (const qunique_ptr<population_unit> &population_unit : upper_scope->get_game_data()->get_population_units()) {
				population_units.push_back(population_unit.get());
			}
		} else {
			population_units = upper_scope->get_game_data()->get_population_units();
		}

		for (population_unit *population_unit : population_units) {
			if (!this->conditions.check(population_unit, ctx)) {
				continue;
			}

			co_await this->do_scope_effect(population_unit, upper_scope, ctx);
		}
	}

	virtual std::string get_scope_name(const upper_scope_type *upper_scope, const read_only_context &ctx) const override
	{
		std::string str = "Any population unit";

		if constexpr (std::is_same_v<upper_scope_type, const province> || std::is_same_v<upper_scope_type, const site>) {
			if (ctx.is_root_scope(upper_scope)) {
				str += " in " + string::highlight(upper_scope->get_scope_name());
			}
		}

		return str;
	}

	virtual std::string get_conditions_string(const size_t indent, const bool single_line) const override
	{
		return this->conditions.get_conditions_string(indent, single_line);
	}

private:
	and_condition<population_unit> conditions;
};

}
