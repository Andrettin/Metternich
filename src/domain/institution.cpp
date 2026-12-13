#include "metternich.h"

#include "domain/institution.h"

#include "database/defines.h"
#include "domain/institution_type.h"
#include "script/condition/and_condition.h"
#include "script/modifier.h"
#include "technology/technology.h"

namespace metternich {

institution::institution(const std::string &identifier) : named_data_entry(identifier)
{
}

institution::~institution()
{
}

void institution::process_gsml_scope(const gsml_data &scope)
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
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void institution::initialize()
{
	if (this->type != nullptr) {
		this->type->add_institution(this);
	}

	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_institution(this);
	}

	if (this->obsolescence_technology != nullptr) {
		this->obsolescence_technology->add_disabled_institution(this);
	}

	named_data_entry::initialize();
}

void institution::check() const
{
	if (this->get_type() == nullptr) {
		throw std::runtime_error(std::format("Institution \"{}\" has no institution type.", this->get_identifier()));
	}

	if (this->get_portrait() == nullptr) {
		throw std::runtime_error(std::format("Institution \"{}\" has no portrait.", this->get_identifier()));
	}

	if (this->get_ideology() == nullptr && this->get_type() == defines::get()->get_ruling_party_institution_type()) {
		throw std::runtime_error(std::format("Institution \"{}\" belongs to the ruling party institution type, but has no ideology.", this->get_identifier()));
	}

	if (this->get_ideology() != nullptr && this->get_type() != defines::get()->get_ruling_party_institution_type()) {
		throw std::runtime_error(std::format("Institution \"{}\" has an ideology, but does not belong to the ruling party institution type.", this->get_identifier()));
	}

	if (this->get_modifier() == nullptr) {
		throw std::runtime_error(std::format("Institution \"{}\" has no modifier.", this->get_identifier()));
	}

	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}
}

QString institution::get_modifier_string(const metternich::domain *domain, const bool single_line) const
{
	std::string str;

	if (this->get_modifier() != nullptr) {
		str += single_line ? this->get_modifier()->get_single_line_string(domain) : this->get_modifier()->get_string(domain);
	}

	return QString::fromStdString(str);
}

}

#include "moc_institution.cpp"
