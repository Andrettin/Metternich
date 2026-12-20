#include "metternich.h"

#include "economy/trade_location.h"

#include "database/gsml_data.h"
#include "economy/commodity.h"
#include "economy/employment_capacity_type.h"
#include "util/assert_util.h"
#include "util/map_util.h"

namespace metternich {

trade_location::trade_location()
{
}

trade_location::~trade_location()
{
}

bool trade_location::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "trade_efficiency_modifier") {
		this->trade_efficiency_modifier = std::stoi(value);
	} else if (key == "trade_power_modifier") {
		this->trade_power_modifier = std::stoi(value);
	} else {
		return false;
	}

	return true;
}

void trade_location::to_gsml_data(gsml_data &data) const
{
	if (this->get_trade_efficiency_modifier() != 0) {
		data.add_property("trade_efficiency_modifier", std::to_string(this->get_trade_efficiency_modifier()));
	}

	if (this->get_trade_power_modifier() != 0) {
		data.add_property("trade_power_modifier", std::to_string(this->get_trade_power_modifier()));
	}
}

void trade_location::set_trade_efficiency_modifier(const int value)
{
	if (value == this->get_trade_efficiency_modifier()) {
		return;
	}

	const int old_value = this->get_trade_efficiency_modifier();

	this->on_trade_efficiency_modifier_about_to_change();

	this->trade_efficiency_modifier = value;

	this->on_trade_efficiency_modifier_changed(old_value, value);
}

void trade_location::set_trade_power_modifier(const int value)
{
	if (value == this->get_trade_power_modifier()) {
		return;
	}

	const int old_value = this->get_trade_power_modifier();

	this->on_trade_power_modifier_about_to_change();

	this->trade_power_modifier = value;

	this->on_trade_power_modifier_changed(old_value, value);
}

}
