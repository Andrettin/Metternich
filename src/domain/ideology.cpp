#include "metternich.h"

#include "domain/ideology.h"

#include "database/gsml_data.h"
#include "script/condition/and_condition.h"
#include "script/factor.h"
#include "technology/technology.h"

namespace metternich {

ideology::ideology(const std::string &identifier) : named_data_entry(identifier)
{
}

ideology::~ideology()
{
}

void ideology::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<population_unit>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "weight_factor") {
		auto factor = std::make_unique<metternich::factor<population_unit>>();
		factor->process_gsml_data(scope);
		this->weight_factor = std::move(factor);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void ideology::initialize()
{
	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_ideology(this);
	}

	named_data_entry::initialize();
}

void ideology::check() const
{
	if (!this->color.isValid()) {
		throw std::runtime_error(std::format("Ideology \"{}\" has no color.", this->get_identifier()));
	}

	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}

	if (this->get_weight_factor() == nullptr) {
		throw std::runtime_error(std::format("Ideology \"{}\" does not have a weight factor.", this->get_identifier()));
	}

	named_data_entry::check();
}

}
