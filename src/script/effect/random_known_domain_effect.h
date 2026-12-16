#pragma once

#include "domain/domain.h"
#include "domain/domain_diplomacy.h"
#include "script/condition/and_condition.h"
#include "script/effect/scope_effect_base.h"
#include "util/vector_random_util.h"

namespace metternich {

class domain;

class random_known_domain_effect final : public scope_effect_base<const domain, const domain>
{
public:
	explicit random_known_domain_effect(const gsml_operator effect_operator)
		: scope_effect_base<const domain, const domain>(effect_operator)
	{
	}

	virtual const std::string &get_class_identifier() const override
	{
		static const std::string class_identifier = "random_known_domain";
		return class_identifier;
	}

	virtual void process_gsml_scope(const gsml_data &scope) override
	{
		const std::string &tag = scope.get_tag();

		if (tag == "conditions") {
			this->conditions.process_gsml_data(scope);
		} else {
			scope_effect_base<const domain, const domain>::process_gsml_scope(scope);
		}
	}

	[[nodiscard]] virtual QCoro::Task<void> do_assignment_effect_coro(const domain *upper_scope, context &ctx) const override
	{
		std::vector<const domain *> potential_domains;

		for (const domain *known_domain : upper_scope->get_diplomacy()->get_known_domains()) {
			if (!this->conditions.check(known_domain, ctx)) {
				continue;
			}

			potential_domains.push_back(known_domain);
		}

		if (!potential_domains.empty()) {
			co_await this->do_scope_effect(vector::get_random(potential_domains), upper_scope, ctx);
		}
	}

	virtual std::string get_scope_name() const override
	{
		return "Random known domain";
	}

	virtual std::string get_conditions_string(const size_t indent, const bool single_line) const override
	{
		return this->conditions.get_conditions_string(indent, single_line);
	}

private:
	and_condition<domain> conditions;
};

}
