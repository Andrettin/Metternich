#pragma once

#include "domain/domain.h"
#include "domain/domain_government.h"
#include "domain/institution.h"
#include "domain/institution_trait.h"
#include "domain/policy.h"
#include "script/condition/condition.h"
#include "util/string_util.h"

namespace metternich {

class ruling_party_policy_condition final : public condition<domain>
{
public:
	explicit ruling_party_policy_condition(const std::string &value, const gsml_operator condition_operator)
		: condition<domain>(condition_operator)
	{
		this->policy = policy::get(value);
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "ruling_party_policy";
		return class_identifier;
	}

	virtual bool check_assignment(const domain *scope, const read_only_context &ctx) const override
	{
		Q_UNUSED(ctx);

		return scope->get_government()->get_ruling_party() != nullptr && scope->get_government()->get_ruling_party()->has_trait(this->policy->get_trait());
	}

	virtual std::string get_assignment_string(const size_t indent) const override
	{
		Q_UNUSED(indent);

		return string::highlight(this->policy->get_name()) + " ruling party policy";
	}

private:
	const metternich::policy *policy = nullptr;
};

}
