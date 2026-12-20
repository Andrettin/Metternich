#pragma once

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class trade_location
{
public:
	trade_location();
	virtual ~trade_location();

	bool process_gsml_property(const gsml_property &property);
	void to_gsml_data(gsml_data &data) const;

	int get_trade_efficiency_modifier() const
	{
		return this->trade_efficiency_modifier;
	}

	void set_trade_efficiency_modifier(const int value);

	void change_trade_efficiency_modifier(const int change)
	{
		this->set_trade_efficiency_modifier(this->get_trade_efficiency_modifier() + change);
	}

	virtual void on_trade_efficiency_modifier_about_to_change()
	{
	}

	virtual void on_trade_efficiency_modifier_changed(const int old_value, const int new_value)
	{
		Q_UNUSED(old_value);
		Q_UNUSED(new_value);
	}

	int get_trade_power_modifier() const
	{
		return this->trade_power_modifier;
	}

	void set_trade_power_modifier(const int value);

	void change_trade_power_modifier(const int change)
	{
		this->set_trade_power_modifier(this->get_trade_power_modifier() + change);
	}

	virtual void on_trade_power_modifier_about_to_change()
	{
	}

	virtual void on_trade_power_modifier_changed(const int old_value, const int new_value)
	{
		Q_UNUSED(old_value);
		Q_UNUSED(new_value);
	}

private:
	int trade_efficiency_modifier = 0;
	int trade_power_modifier = 0;
};

}
