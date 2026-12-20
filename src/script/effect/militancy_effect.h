#pragma once

#include "population/population_unit.h"
#include "script/effect/effect.h"
#include "util/decimillesimal_int.h"
#include "util/string_util.h"

namespace metternich {

class militancy_effect final : public effect<population_unit>
{
public:
	explicit militancy_effect(const std::string &value, const gsml_operator effect_operator)
		: effect<population_unit>(effect_operator)
	{
		this->value = decimillesimal_int(value);
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string identifier = "militancy";
		return identifier;
	}

	[[nodiscard]] virtual QCoro::Task<void> do_assignment_effect_coro(population_unit *scope, context &ctx) const override
	{
		Q_UNUSED(ctx);

		co_await scope->set_militancy(this->value);
	}

	[[nodiscard]] virtual QCoro::Task<void> do_addition_effect_coro(population_unit *scope, context &ctx) const override
	{
		Q_UNUSED(ctx);

		co_await scope->change_militancy(this->value);
	}

	[[nodiscard]] virtual QCoro::Task<void> do_subtraction_effect_coro(population_unit *scope, context &ctx) const override
	{
		Q_UNUSED(ctx);

		co_await scope->change_militancy(-this->value);
	}

	virtual std::string get_assignment_string() const override
	{
		return std::format("Set {} to {}", string::highlight("Militancy"), this->value.to_string());
	}

	virtual std::string get_addition_string() const override
	{
		return std::format("Gain {} {}", this->value.to_string(), string::highlight("Militancy"));
	}

	virtual std::string get_subtraction_string() const override
	{
		return std::format("Lose {} {}", this->value.to_string(), string::highlight("Militancy"));
	}

private:
	decimillesimal_int value;
};

}
