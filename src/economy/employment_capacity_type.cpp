#include "metternich.h"

#include "economy/employment_capacity_type.h"

#include "economy/commodity.h"
#include "economy/employment_type.h"

namespace metternich {
	
employment_capacity_type::employment_capacity_type(const std::string &identifier) : named_data_entry(identifier)
{
}

employment_capacity_type::~employment_capacity_type()
{
}

void employment_capacity_type::check() const
{
	if (this->get_employment_types().empty()) {
		throw std::runtime_error(std::format("Employment capacity type \"{}\" has no employment types.", this->get_identifier()));
	}

	named_data_entry::check();
}

bool employment_capacity_type::is_agricultural() const
{
	for (const employment_type *employment_type : this->get_employment_types()) {
		if (employment_type->get_output_commodity() != nullptr && employment_type->get_output_commodity()->is_agricultural() && employment_type->get_input_commodities().empty()) {
			return true;
		}
	}

	return false;
}

bool employment_capacity_type::is_mining() const
{
	for (const employment_type *employment_type : this->get_employment_types()) {
		if (employment_type->get_output_commodity() != nullptr && employment_type->get_output_commodity()->is_mineral() && employment_type->get_input_commodities().empty()) {
			return true;
		}
	}

	return false;
}

bool employment_capacity_type::is_soldiering() const
{
	for (const employment_type *employment_type : this->get_employment_types()) {
		if (employment_type->get_output_commodity() != nullptr && employment_type->get_output_commodity()->is_army_manpower()) {
			return true;
		}
	}

	return false;
}

}

#include "moc_employment_capacity_type.cpp"
