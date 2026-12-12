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

QVariantList institution_type::get_institutions_qvariant_list() const
{
	return container::to_qvariant_list(this->get_institutions());
}

}

#include "moc_institution_type.cpp"
