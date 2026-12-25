#include "metternich.h"

#include "technology/technology_group.h"

#include "technology/technology_group_history.h"

namespace metternich {

technology_group::technology_group(const std::string &identifier) : named_data_entry(identifier)
{
}

technology_group::~technology_group()
{
}

void technology_group::initialize()
{
	if (this->color.isValid()) {
		const auto [it, inserted] = technology_group::technology_group_colors.insert(this->get_color());
		if (!inserted) {
			throw std::runtime_error(std::format("The color for technology group \"{}\" is already used for a different technology group.", this->get_identifier()));
		}
	}

	named_data_entry::initialize();
}

void technology_group::check() const
{
	if (!this->get_color().isValid()) {
		throw std::runtime_error(std::format("Technology group \"{}\" has no color.", this->get_identifier()));
	}

	named_data_entry::check();
}

data_entry_history *technology_group::get_history_base()
{
	return this->history.get();
}

void technology_group::reset_history()
{
	this->history = make_qunique<technology_group_history>();
}

}

#include "moc_technology_group.cpp"
