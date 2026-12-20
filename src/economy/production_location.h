#pragma once

#include "database/data_entry_container.h"
#include "economy/commodity_container.h"

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class commodity;
class employment_capacity_type;

class production_location
{
public:
	production_location();
	virtual ~production_location();

	bool process_gsml_property(const gsml_property &property);
	bool process_gsml_scope(const gsml_data &scope);
	void to_gsml_data(gsml_data &data) const;

	int64_t get_employment_capacity_modifier(const employment_capacity_type *capacity_type) const;
	void set_employment_capacity_modifier(const employment_capacity_type *capacity_type, const int64_t modifier);

	void change_employment_capacity_modifier(const employment_capacity_type *capacity_type, const int64_t change)
	{
		this->set_employment_capacity_modifier(capacity_type, this->get_employment_capacity_modifier(capacity_type) + change);
	}

	virtual void on_employment_capacity_modifier_changed(const employment_capacity_type *capacity_type)
	{
		Q_UNUSED(capacity_type);
	}

	int get_throughput_modifier() const
	{
		return this->throughput_modifier;
	}

	void set_throughput_modifier(const int value);

	void change_throughput_modifier(const int value)
	{
		this->set_throughput_modifier(this->get_throughput_modifier() + value);
	}

	virtual void on_throughput_modifier_changed()
	{
	}

	const commodity_map<int> &get_commodity_throughput_modifiers() const
	{
		return this->commodity_throughput_modifiers;
	}

	int get_commodity_throughput_modifier(const commodity *commodity) const;
	void set_commodity_throughput_modifier(const commodity *commodity, const int value);

	void change_commodity_throughput_modifier(const commodity *commodity, const int value)
	{
		this->set_commodity_throughput_modifier(commodity, this->get_commodity_throughput_modifier(commodity) + value);
	}

	virtual void on_commodity_throughput_modifier_changed(const commodity *commodity)
	{
		Q_UNUSED(commodity);
	}

	const commodity_map<centesimal_int> &get_commodity_output_modifiers() const
	{
		return this->commodity_output_modifiers;
	}

	const centesimal_int &get_commodity_output_modifier(const commodity *commodity) const;

	void set_commodity_output_modifier(const commodity *commodity, const centesimal_int &value)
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

	void change_commodity_output_modifier(const commodity *commodity, const centesimal_int &change)
	{
		this->set_commodity_output_modifier(commodity, this->get_commodity_output_modifier(commodity) + change);
	}

	virtual void on_commodity_output_modifier_changed(const commodity *commodity)
	{
		Q_UNUSED(commodity);
	}

private:
	data_entry_map<employment_capacity_type, int64_t> employment_capacity_modifiers;
	int throughput_modifier = 0;
	commodity_map<int> commodity_throughput_modifiers;
	commodity_map<centesimal_int> commodity_output_modifiers;
};

}
