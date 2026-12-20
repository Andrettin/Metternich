#pragma once

#include "character/character.h"
#include "character/character_game_data.h"
#include "character/trait_type.h"
#include "script/modifier_effect/modifier_effect.h"

namespace metternich {

class trait_of_type_modifier_effect final : public modifier_effect<const character>
{
public:
	explicit trait_of_type_modifier_effect(const std::string &value)
	{
		this->trait_type = trait_type::get(value);
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "trait_of_type";
		return identifier;
	}

	[[nodiscard]] virtual QCoro::Task<void> apply_coro(const character *scope, const decimillesimal_int &multiplier) const override
	{
		if (multiplier > 0) {
			co_await scope->get_game_data()->add_trait_of_type(this->trait_type);
		} else if (multiplier < 0) {
			co_await scope->get_game_data()->remove_trait_of_type(this->trait_type);
		}
	}

	virtual std::string get_base_string(const character *scope) const override
	{
		Q_UNUSED(scope);

		return "Trait of Type";
	}

	virtual std::string get_string(const character *scope, const decimillesimal_int &multiplier, const size_t indent, const bool ignore_decimals, const std::string &separator) const override
	{
		Q_UNUSED(indent);
		Q_UNUSED(ignore_decimals);
		Q_UNUSED(separator);

		return std::format("{} {}: {}", multiplier > 0 ? "Gain" : "Lose", this->get_base_string(scope), this->trait_type->get_name());
	}

	virtual bool is_mergeable() const override
	{
		return false;
	}

private:
	const metternich::trait_type *trait_type = nullptr;
};

}
