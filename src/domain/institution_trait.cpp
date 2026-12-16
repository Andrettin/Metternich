#include "metternich.h"

#include "domain/institution_trait.h"

#include "database/gsml_data.h"
#include "script/condition/and_condition.h"
#include "script/factor.h"
#include "script/modifier.h"
#include "technology/technology.h"

namespace metternich {

institution_trait::institution_trait(const std::string &identifier) : named_data_entry(identifier)
{
}

institution_trait::~institution_trait()
{
}

void institution_trait::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<domain>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "modifier") {
		auto modifier = std::make_unique<metternich::modifier<const domain>>();
		modifier->process_gsml_data(scope);
		this->modifier = std::move(modifier);
	} else if (tag == "ai_chance") {
		auto factor = std::make_unique<metternich::factor<domain>>();
		factor->process_gsml_data(scope);
		this->ai_chance = std::move(factor);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void institution_trait::initialize()
{
	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_institution_trait(this);
	}

	named_data_entry::initialize();
}

void institution_trait::check() const
{
	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}

	if (this->get_modifier() == nullptr && this->get_policy() == nullptr) {
		throw std::runtime_error(std::format("Non-policy institution trait \"{}\" has no modifier.", this->get_identifier()));
	}

	named_data_entry::check();
}

}

#include "moc_institution_trait.cpp"
