#include "metternich.h"

#include "domain/administrative_location.h"

#include "database/gsml_data.h"

namespace metternich {

administrative_location::administrative_location()
{
}

administrative_location::~administrative_location()
{
}

bool administrative_location::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "administrative_efficiency_modifier") {
		this->administrative_efficiency_modifier = std::stoi(value);
	} else {
		return false;
	}

	return true;
}

void administrative_location::to_gsml_data(gsml_data &data) const
{
	data.add_property("administrative_efficiency_modifier", std::to_string(this->administrative_efficiency_modifier));
}

void administrative_location::set_administrative_efficiency_modifier(const int value)
{
	const int old_value = this->get_administrative_efficiency_modifier();
	if (value == old_value) {
		return;
	}

	this->administrative_efficiency_modifier = value;

	this->on_administrative_efficiency_modifier_changed(old_value, value);
}

}
