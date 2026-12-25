#include "metternich.h"

#include "religion/deity_slot.h"

#include "religion/deity.h"
#include "util/container_util.h"

namespace metternich {

void deity_slot::check() const
{
	if (this->get_deities().empty()) {
		throw std::runtime_error(std::format("Deity slot \"{}\" has no deities.", this->get_identifier()));
	}

	named_data_entry::check();
}

const std::vector<const deity *> &deity_slot::get_deities() const
{
	return this->deities;
}

QVariantList deity_slot::get_deities_qvariant_list() const
{
	return container::to_qvariant_list(this->get_deities());
}

void deity_slot::add_deity(const deity *deity)
{
	this->deities.push_back(deity);

	this->add_idea(deity);
}

}

#include "moc_deity_slot.cpp"
