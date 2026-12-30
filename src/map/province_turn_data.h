#pragma once

namespace metternich {

class province;

class province_turn_data final : public QObject
{
	Q_OBJECT

public:
	explicit province_turn_data(const metternich::province *province);
	~province_turn_data();

	bool are_buildings_dirty() const
	{
		return this->buildings_dirty;
	}

	void set_buildings_dirty(const bool value)
	{
		this->buildings_dirty = value;
	}

private:
	const metternich::province *province = nullptr;
	bool buildings_dirty = false;
};

}
