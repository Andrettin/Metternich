#include "metternich.h"

#include "domain/policy.h"

#include "database/gsml_data.h"
#include "domain/institution_trait.h"
#include "domain/policy_type.h"
#include "script/factor.h"

namespace metternich {

void policy::process_database(const bool definition, const data_module_map<std::vector<gsml_data>> &gsml_data_to_process, const data_type_metadata *metadata)
{
	data_type::process_database(definition, gsml_data_to_process, metadata);

	if (definition) {
		for (policy *policy : policy::get_all()) {
			//add an institution trait with the same identifier as its policy
			institution_trait *trait = institution_trait::add(policy->get_identifier(), policy->get_module());
			trait->set_policy(policy);
			policy->trait = trait;
		}
	}
}

policy::policy(const std::string &identifier) : named_data_entry(identifier)
{
}

policy::~policy()
{
}

void policy::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "trait") {
		this->trait->process_gsml_data(scope);
	} else if (tag == "weight_factor") {
		auto factor = std::make_unique<metternich::factor<population_unit>>();
		factor->process_gsml_data(scope);
		this->weight_factor = std::move(factor);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void policy::initialize()
{
	if (this->type != nullptr) {
		this->type->add_policy(this);
	}

	if (this->trait != nullptr) {
		this->trait->set_name(this->get_name());
	}

	named_data_entry::initialize();
}

void policy::check() const
{
	if (this->get_type() == nullptr) {
		throw std::runtime_error(std::format("Policy \"{}\" has no policy type.", this->get_identifier()));
	}

	if (this->get_trait() == nullptr) {
		throw std::runtime_error(std::format("Policy \"{}\" has no corresponding institution trait.", this->get_identifier()));
	}

	if (!this->color.isValid()) {
		throw std::runtime_error(std::format("Policy \"{}\" has no color.", this->get_identifier()));
	}

	if (this->get_weight_factor() == nullptr) {
		throw std::runtime_error(std::format("Policy \"{}\" does not have a weight factor.", this->get_identifier()));
	}

	named_data_entry::check();
}

const technology *policy::get_required_technology() const
{
	return this->get_trait()->get_required_technology();
}

}

#include "moc_policy.cpp"
