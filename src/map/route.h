#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "util/qunique_ptr.h"

Q_MOC_INCLUDE("map/route_game_data.h")
Q_MOC_INCLUDE("map/route_type.h")

namespace metternich {

class commodity;
class province;
class route_game_data;
class route_history;
class route_type;
class site;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class modifier;

class route final : public named_data_entry, public data_type<route>
{
	Q_OBJECT

	Q_PROPERTY(const metternich::route_type* type MEMBER type READ get_type NOTIFY changed)
	Q_PROPERTY(metternich::site* start_site MEMBER start_site NOTIFY changed)
	Q_PROPERTY(metternich::site* end_site MEMBER end_site NOTIFY changed)
	Q_PROPERTY(bool hidden MEMBER hidden READ is_hidden NOTIFY changed)
	Q_PROPERTY(metternich::route_game_data* game_data READ get_game_data NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "route";
	static constexpr const char property_class_identifier[] = "metternich::route*";
	static constexpr const char database_folder[] = "routes";
	static constexpr bool history_enabled = true;

	explicit route(const std::string &identifier);
	~route();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;
	virtual data_entry_history *get_history_base() override;

	route_history *get_history() const
	{
		return this->history.get();
	}

	virtual void reset_history() override;

	void reset_game_data();

	route_game_data *get_game_data() const
	{
		return this->game_data.get();
	}

	const route_type *get_type() const
	{
		return this->type;
	}

	const commodity *get_output_commodity() const;
	const decimillesimal_int &get_output_multiplier() const;

	bool is_trade_route() const;

	const site *get_start_site() const
	{
		return this->start_site;
	}

	const site *get_end_site() const
	{
		return this->end_site;
	}

	bool is_hidden() const
	{
		return this->hidden;
	}

	const std::vector<const site *> &get_connected_holdings() const
	{
		return this->connected_holdings;
	}

	const std::vector<const province *> &get_path_provinces() const
	{
		return this->path_provinces;
	}

	const and_condition<site> *get_holding_conditions() const
	{
		return this->holding_conditions.get();
	}

	const and_condition<province> *get_province_conditions() const
	{
		return this->province_conditions.get();
	}

	const modifier<const site> *get_holding_modifier() const
	{
		return this->holding_modifier.get();
	}

	const modifier<const province> *get_province_modifier() const
	{
		return this->province_modifier.get();
	}

signals:
	void changed();

private:
	const route_type *type = nullptr;
	site *start_site = nullptr;
	site *end_site = nullptr;
	bool hidden = false;
	std::vector<const site *> connected_holdings;
	std::vector<const province *> path_provinces;
	std::unique_ptr<const and_condition<site>> holding_conditions; //conditions for the connected holdings
	std::unique_ptr<const and_condition<province>> province_conditions; //conditions for the path provinces
	std::unique_ptr<const modifier<const site>> holding_modifier; //modifier for the connected holdings
	std::unique_ptr<const modifier<const province>> province_modifier; //modifier for the path provinces
	qunique_ptr<route_history> history;
	qunique_ptr<route_game_data> game_data;
};

}
