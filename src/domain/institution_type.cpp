#include "metternich.h"

#include "domain/institution_type.h"

#include "domain/institution.h"
#include "util/container_util.h"

namespace metternich {

void institution_type::initialize()
{
	if (this->get_slot_name().empty()) {
		this->set_slot_name(this->get_name());
	}

	named_data_entry::initialize();
}

void institution_type::check() const
{
	if (this->get_institutions().empty()) {
		throw std::runtime_error(std::format("Institution type \"{}\" has no institutions.", this->get_identifier()));
	}

	named_data_entry::check();
}

const std::vector<const institution *> &institution_type::get_institutions() const
{
	return this->institutions;
}

QVariantList institution_type::get_institutions_qvariant_list() const
{
	return container::to_qvariant_list(this->get_institutions());
}

void institution_type::add_institution(const institution *institution)
{
	this->institutions.push_back(institution);

	this->add_idea(institution);
}

}

#include "moc_institution_type.cpp"
