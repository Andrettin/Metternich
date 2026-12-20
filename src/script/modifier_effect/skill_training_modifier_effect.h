#pragma once

#include "character/character.h"
#include "character/character_game_data.h"
#include "character/skill.h"
#include "script/modifier_effect/modifier_effect.h"
#include "species/species.h"
#include "util/assert_util.h"
#include "util/gender.h"

namespace metternich {

class skill_training_modifier_effect final : public modifier_effect<const character>
{
public:
	explicit skill_training_modifier_effect(const std::string &value)
	{
		this->skill = skill::get(value);
		assert_throw(this->skill->is_trained_only());

		this->value = decimillesimal_int(1);
	}

	virtual const std::string &get_identifier() const override
	{
		static const std::string identifier = "skill_training";
		return identifier;
	}

	[[nodiscard]] virtual QCoro::Task<void> apply_coro(const character *scope, const decimillesimal_int &multiplier) const override
	{
		assert_throw(this->skill != nullptr);

		co_await scope->get_game_data()->change_skill_training(this->skill, multiplier.to_int());
	}

	virtual std::string get_base_string(const character *scope) const override
	{
		assert_throw(this->skill != nullptr);

		return std::format("{} Training", this->skill->get_name(scope ? scope->get_species() : nullptr, scope ? scope->get_gender() : gender::none));
	}

	virtual std::string get_value_string(const character *scope, const decimillesimal_int &value, const size_t indent, const bool ignore_decimals, const std::string &separator) const override
	{
		Q_UNUSED(value);
		Q_UNUSED(indent);
		Q_UNUSED(ignore_decimals);
		Q_UNUSED(separator);

		return this->get_base_string(scope);
	}

	const metternich::skill *get_skill() const
	{
		return this->skill;
	}

private:
	const metternich::skill *skill = nullptr;
};

}
