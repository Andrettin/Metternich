#pragma once

#include "infrastructure/construction_type.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "script/condition/numerical_condition.h"

namespace metternich {

class construction_level_condition final : public numerical_condition<site, read_only_context, centesimal_int>
{
public:
	explicit construction_level_condition(const construction_type *construction_type, const std::string &value, const gsml_operator condition_operator)
		: numerical_condition<site, read_only_context, centesimal_int>(value, condition_operator), construction_type(construction_type)
	{
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "construction_level";
		return class_identifier;
	}

	virtual centesimal_int get_scope_value(const site *scope, const read_only_context &ctx) const override
	{
		Q_UNUSED(ctx);

		return scope->get_game_data()->get_construction_level(this->construction_type);
	}

	virtual std::string get_value_name() const override
	{
		return this->construction_type->get_name();
	}

private:
	const metternich::construction_type *construction_type = nullptr;
};

}
