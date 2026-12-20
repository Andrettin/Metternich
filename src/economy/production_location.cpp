#include "metternich.h"

#include "economy/production_location.h"

#include "database/gsml_data.h"
#include "economy/commodity.h"
#include "economy/employment_capacity_type.h"
#include "util/assert_util.h"
#include "util/map_util.h"

namespace metternich {

production_location::production_location()
{
}

production_location::~production_location()
{
}

bool production_location::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "throughput_modifier") {
		this->throughput_modifier = std::stoi(value);
	} else {
		return false;
	}

	return true;
}

bool production_location::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "employment_capacity_modifiers") {
		scope.to_map(this->employment_capacity_modifiers);
	} else if (tag == "commodity_throughput_modifiers") {
		scope.to_map(this->commodity_throughput_modifiers);
	} else if (tag == "commodity_output_modifiers") {
		scope.to_map(this->commodity_output_modifiers);
	} else {
		return false;
	}

	return true;
}

void production_location::to_gsml_data(gsml_data &data) const
{
	data.add_property("throughput_modifier", std::to_string(this->throughput_modifier));

	if (!this->employment_capacity_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->employment_capacity_modifiers, "employment_capacity_modifiers"));
	}

	if (!this->commodity_throughput_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_throughput_modifiers, "commodity_throughput_modifiers"));
	}

	if (!this->commodity_output_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_output_modifiers, "commodity_output_modifiers"));
	}
}

int64_t production_location::get_employment_capacity_modifier(const employment_capacity_type *capacity_type) const
{
	return archimedes::map::get_or_default(this->employment_capacity_modifiers, capacity_type);
}

void production_location::set_employment_capacity_modifier(const employment_capacity_type *capacity_type, const int64_t modifier)
{
	assert_throw(capacity_type != nullptr);

	if (modifier == this->get_employment_capacity_modifier(capacity_type)) {
		return;
	}

	if (modifier == 0) {
		this->employment_capacity_modifiers.erase(capacity_type);
	} else {
		this->employment_capacity_modifiers[capacity_type] = modifier;
	}

	this->on_employment_capacity_modifier_changed(capacity_type);
}

void production_location::set_throughput_modifier(const int value)
{
	if (value == this->get_throughput_modifier()) {
		return;
	}

	this->throughput_modifier = value;

	this->on_throughput_modifier_changed();
}

int production_location::get_commodity_throughput_modifier(const commodity *commodity) const
{
	return archimedes::map::get_or_default(this->commodity_throughput_modifiers, commodity);
}

void production_location::set_commodity_throughput_modifier(const commodity *commodity, const int value)
{
	if (value == this->get_commodity_throughput_modifier(commodity)) {
		return;
	}

	if (value == 0) {
		this->commodity_throughput_modifiers.erase(commodity);
	} else {
		this->commodity_throughput_modifiers[commodity] = value;
	}

	this->on_commodity_throughput_modifier_changed(commodity);
}

const centesimal_int &production_location::get_commodity_output_modifier(const commodity *commodity) const
{
	static constexpr centesimal_int zero;
	return archimedes::map::get_or_default(this->commodity_output_modifiers, commodity, zero);
}

void production_location::set_commodity_output_modifier(const commodity *commodity, const centesimal_int &value)
{
	if (value == this->get_commodity_output_modifier(commodity)) {
		return;
	}

	if (value == 0) {
		this->commodity_output_modifiers.erase(commodity);
	} else {
		this->commodity_output_modifiers[commodity] = value;
	}

	this->on_commodity_output_modifier_changed(commodity);
}

}
