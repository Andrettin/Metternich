#include "metternich.h"

#include "population/population_holder.h"

#include "database/gsml_data.h"
#include "population/population.h"

namespace metternich {

population_holder::population_holder()
{
	this->reset_population();
}

population_holder::~population_holder()
{
}

bool population_holder::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "population_capacity_modifier") {
		this->population_capacity_modifier = centesimal_int(value);
	} else if (key == "militancy_modifier") {
		this->militancy_modifier = decimillesimal_int(value);
	} else {
		return false;
	}

	return true;
}

bool population_holder::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "population_type_militancy_modifiers") {
		scope.to_map(this->population_type_militancy_modifiers);
	} else {
		return false;
	}

	return true;
}

void population_holder::to_gsml_data(gsml_data &data) const
{
	if (this->get_population_capacity_modifier() != 0) {
		data.add_property("population_capacity_modifier", this->get_population_capacity_modifier().to_string());
	}

	data.add_property("militancy_modifier", this->militancy_modifier.to_string());

	if (!this->population_type_militancy_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->population_type_militancy_modifiers, "population_type_militancy_modifiers"));
	}
}

void population_holder::reset_population()
{
	this->population = make_qunique<metternich::population>(this);
}

QCoro::Task<void> population_holder::on_population_type_size_changed(const population_type *population_type, const int64_t change)
{
	Q_UNUSED(population_type);
	Q_UNUSED(change);
	co_return;
}

void population_holder::on_population_main_culture_changed(const culture *culture)
{
	Q_UNUSED(culture);
}

QCoro::Task<void> population_holder::on_population_main_religion_changed(const religion *religion)
{
	Q_UNUSED(religion);
	co_return;
}

QCoro::Task<void> population_holder::on_average_militancy_changed(const decimillesimal_int &old_average_militancy, const decimillesimal_int &new_average_militancy)
{
	Q_UNUSED(old_average_militancy);
	Q_UNUSED(new_average_militancy);
	co_return;
}

void population_holder::set_population_capacity_modifier(const centesimal_int &modifier)
{
	const centesimal_int old_modifier = this->get_population_capacity_modifier();
	if (modifier == old_modifier) {
		return;
	}

	this->population_capacity_modifier = modifier;

	this->on_population_capacity_modifier_changed(old_modifier, modifier);
}

const decimillesimal_int &population_holder::get_militancy_modifier() const
{
	return this->militancy_modifier;
}

void population_holder::change_militancy_modifier(const decimillesimal_int &change)
{
	if (change == 0) {
		return;
	}

	this->militancy_modifier += change;
}

const decimillesimal_int &population_holder::get_population_type_militancy_modifier(const population_type *type) const
{
	const auto find_iterator = this->population_type_militancy_modifiers.find(type);

	if (find_iterator != this->population_type_militancy_modifiers.end()) {
		return find_iterator->second;
	}

	static constexpr decimillesimal_int zero;
	return zero;
}

void population_holder::set_population_type_militancy_modifier(const population_type *type, const decimillesimal_int &value)
{
	const decimillesimal_int &old_value = this->get_population_type_militancy_modifier(type);
	if (value == old_value) {
		return;
	}

	if (value == 0) {
		this->population_type_militancy_modifiers.erase(type);
	} else {
		this->population_type_militancy_modifiers[type] = value;
	}
}

}
