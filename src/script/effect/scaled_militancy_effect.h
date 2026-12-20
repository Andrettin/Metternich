#pragma once

#include "domain/ideology.h"
#include "population/population_unit.h"
#include "script/effect/effect.h"
#include "util/decimillesimal_int.h"
#include "util/string_util.h"

namespace metternich {

class scaled_militancy_effect final : public effect<population_unit>
{
public:
	explicit scaled_militancy_effect(const gsml_operator effect_operator)
		: effect<population_unit>(effect_operator)
	{
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string identifier = "scaled_militancy";
		return identifier;
	}

	virtual void process_gsml_property(const gsml_property &property) override
	{
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		if (key == "ideology") {
			this->ideology = ideology::get(value);
		} else if (key == "value") {
			this->value = decimillesimal_int(value);
		} else {
			throw std::runtime_error(std::format("Invalid scaled militancy property: \"{}\".", key));
		}
	}

	virtual void check() const override
	{
		if (this->ideology == nullptr) {
			throw std::runtime_error("Scaled militancy effect has no ideology.");
		}

		if (this->value == 0) {
			throw std::runtime_error("Scaled militancy effect has no value.");
		}
	}

	decimillesimal_int get_scaled_value(const population_unit *scope) const
	{
		return this->value * scope->get_ideology_percent(this->ideology) / 100;
	}

	[[nodiscard]] virtual QCoro::Task<void> do_assignment_effect_coro(population_unit *scope, context &ctx) const override
	{
		Q_UNUSED(ctx);

		co_await scope->change_militancy(this->get_scaled_value(scope));
	}

	virtual std::string get_assignment_string() const override
	{
		return std::format("{} {} {} {}", this->value >= 0 ? "Gain" : "Lose", this->value.abs().to_string(), this->ideology->get_name(), string::highlight("Militancy"));
	}

private:
	const metternich::ideology *ideology = nullptr;
	decimillesimal_int value;
};

}
