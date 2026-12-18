#pragma once

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class administrative_location
{
public:
	administrative_location();
	virtual ~administrative_location();

	bool process_gsml_property(const gsml_property &property);
	void to_gsml_data(gsml_data &data) const;

	int get_administrative_efficiency_modifier() const
	{
		return this->administrative_efficiency_modifier;
	}

	void set_administrative_efficiency_modifier(const int value);

	void change_administrative_efficiency_modifier(const int value)
	{
		this->set_administrative_efficiency_modifier(this->get_administrative_efficiency_modifier() + value);
	}

	virtual void on_administrative_efficiency_modifier_changed(const int old_value, const int new_value)
	{
		Q_UNUSED(old_value);
		Q_UNUSED(new_value);
	}

private:
	int administrative_efficiency_modifier = 0;
};

}
