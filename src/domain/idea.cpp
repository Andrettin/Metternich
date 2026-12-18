#include "metternich.h"

#include "domain/idea.h"

#include "database/gsml_data.h"
#include "script/condition/and_condition.h"
#include "script/factor.h"
#include "script/modifier.h"

namespace metternich {

idea::idea()
{
}

idea::~idea()
{
}

bool idea::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<domain>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "modifier") {
		auto modifier = std::make_unique<metternich::modifier<const domain>>();
		modifier->process_gsml_data(scope);
		this->modifier = std::move(modifier);
	} else if (tag == "ai_chance") {
		auto factor = std::make_unique<metternich::factor<domain>>(100);
		factor->process_gsml_data(scope);
		this->ai_chance = std::move(factor);
	} else {
		return false;
	}

	return true;
}

void idea::initialize()
{
	if (this->ai_chance == nullptr) {
		this->ai_chance = std::make_unique<factor<domain>>(100);
	}
}

void idea::check() const
{
	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}
}

QCoro::Task<void> idea::apply_modifier(const domain *domain, const int multiplier) const
{
	if (this->get_modifier() != nullptr) {
		co_await this->get_modifier()->apply(domain, multiplier);
	}
}

decimillesimal_int idea::calculate_ai_chance(const domain *domain) const
{
	decimillesimal_int ai_chance;

	if (this->ai_chance != nullptr) {
		ai_chance = this->ai_chance->calculate(domain);
	}

	return ai_chance;
}

}
