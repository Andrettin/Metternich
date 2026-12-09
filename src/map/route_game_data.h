#pragma once

#include "util/decimillesimal_int.h"

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class route;

class route_game_data final : public QObject
{
	Q_OBJECT

	Q_PROPERTY(bool active MEMBER active READ is_active NOTIFY active_changed)

public:
	explicit route_game_data(const metternich::route *route);

	void process_gsml_property(const gsml_property &property);
	void process_gsml_scope(const gsml_data &scope);

	gsml_data to_gsml_data() const;

	void on_setup_finished();

	bool is_on_map() const;

	bool is_active() const
	{
		return this->active;
	}

	[[nodiscard]] QCoro::Task<void> set_active(const bool active);
	[[nodiscard]] QCoro::Task<void> check_active();

	const QRect &get_map_rect() const
	{
		return this->map_rect;
	}

	decimillesimal_int get_output() const;

private:
	decimillesimal_int get_holding_output_share(const site *holding_site, const decimillesimal_int &output, const int total_trade_power) const;

public:
	int get_total_trade_power() const;
	[[nodiscard]] QCoro::Task<void> apply(const int multiplier);
	void apply_output(const int multiplier);

	Q_INVOKABLE QString get_site_modifier_string(const metternich::site *site) const;
	Q_INVOKABLE QString get_province_modifier_string(const metternich::province *province) const;
	Q_INVOKABLE QString get_line_path() const;

signals:
	void active_changed();

private:
	const metternich::route *route = nullptr;
	bool active = false;
	QRect map_rect;
};

}
