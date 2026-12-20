#pragma once

#include "character/character.h"
#include "character/character_game_data.h"
#include "script/modifier_effect/modifier_effect.h"
#include "util/dice.h"

namespace metternich {

class hit_dice_modifier_effect final : public modifier_effect<const character>
{
public:
	explicit hit_dice_modifier_effect(const std::string &value)
	{
		this->hit_dice = dice(value);
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "hit_dice";
		return identifier;
	}

	[[nodiscard]] virtual QCoro::Task<void> apply_coro(const character *scope, const decimillesimal_int &multiplier) const override
	{
		if (multiplier > 0) {
			co_await scope->get_game_data()->apply_hit_dice(this->hit_dice);
		} else if (multiplier < 0) {
			co_await scope->get_game_data()->remove_hit_dice(this->hit_dice);
		}
	}

	virtual std::string get_base_string(const character *scope) const override
	{
		Q_UNUSED(scope);

		return "Health";
	}

	virtual std::string get_string(const character *scope, const decimillesimal_int &multiplier, const size_t indent, const bool ignore_decimals, const std::string &separator) const override
	{
		Q_UNUSED(indent);
		Q_UNUSED(ignore_decimals);
		Q_UNUSED(separator);

		return std::format("{}: {}{}", this->get_base_string(scope), multiplier > 0 ? "+" : "-", this->hit_dice.to_display_string());
	}

	const dice &get_hit_dice() const
	{
		return this->hit_dice;
	}

	virtual bool is_mergeable() const override
	{
		return false;
	}

private:
	dice hit_dice;
};

}
