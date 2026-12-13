#pragma once

#include "domain/domain.h"
#include "domain/domain_government.h"
#include "domain/ideology.h"
#include "script/condition/condition.h"
#include "util/string_util.h"

namespace metternich {

class ruling_party_ideology_condition final : public condition<domain>
{
public:
	explicit ruling_party_ideology_condition(const std::string &value, const gsml_operator condition_operator)
		: condition<domain>(condition_operator)
	{
		this->ideology = ideology::get(value);
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "ruling_party_ideology";
		return class_identifier;
	}

	virtual bool check_assignment(const domain *scope, const read_only_context &ctx) const override
	{
		Q_UNUSED(ctx);

		return scope->get_government()->get_ruling_party_ideology() == this->ideology;
	}

	virtual std::string get_assignment_string(const size_t indent) const override
	{
		Q_UNUSED(indent);

		return string::highlight(this->ideology->get_name()) + " ruling party ideology";
	}

private:
	const metternich::ideology *ideology = nullptr;
};

}
