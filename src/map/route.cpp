#include "metternich.h"

#include "map/route.h"

#include "economy/commodity.h"
#include "map/province.h"
#include "map/route_game_data.h"
#include "map/route_history.h"
#include "map/route_type.h"
#include "map/site.h"
#include "script/condition/and_condition.h"
#include "script/modifier.h"
#include "util/assert_util.h"
#include "util/log_util.h"

namespace metternich {

route::route(const std::string &identifier) : named_data_entry(identifier)
{
	this->reset_game_data();
}

route::~route()
{
}

void route::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "path_provinces") {
		for (const std::string &value : values) {
			province *province = province::get(value);
			province->add_route(this);
			this->path_provinces.push_back(province);
		}
	} else if (tag == "holding_conditions") {
		auto conditions = std::make_unique<and_condition<site>>();
		conditions->process_gsml_data(scope);
		this->holding_conditions = std::move(conditions);
	} else if (tag == "province_conditions") {
		auto conditions = std::make_unique<and_condition<province>>();
		conditions->process_gsml_data(scope);
		this->province_conditions = std::move(conditions);
	} else if (tag == "holding_modifier") {
		auto modifier = std::make_unique<metternich::modifier<const site>>();
		modifier->process_gsml_data(scope);
		this->holding_modifier = std::move(modifier);
	} else if (tag == "province_modifier") {
		auto modifier = std::make_unique<metternich::modifier<const province>>();
		modifier->process_gsml_data(scope);
		this->province_modifier = std::move(modifier);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void route::initialize()
{
	if (this->get_start_site() != nullptr) {
		this->start_site->add_route(this);

		assert_throw(!this->get_path_provinces().empty());
		assert_throw(this->get_start_site()->get_province() == this->get_path_provinces().front());

		this->connected_holdings.push_back(this->get_start_site());
	}

	if (this->get_end_site() != nullptr) {
		this->end_site->add_route(this);

		assert_throw(!this->get_path_provinces().empty());
		assert_throw(this->get_end_site()->get_province() == this->get_path_provinces().back());

		this->connected_holdings.push_back(this->get_end_site());
	}

	named_data_entry::initialize();
}

void route::check() const
{
	if (this->get_type() == nullptr) {
		log::log_error(std::format("Route \"{}\" has no type.", this->get_identifier()));
	} else if (this->get_start_site() == nullptr || this->get_end_site() == nullptr) {
		log::log_error(std::format("Route \"{}\" has a type, but no start or end sites.", this->get_identifier()));
	} else {
		for (const site *holding_site : this->get_connected_holdings()) {
			if (!this->get_type()->has_holding_type(holding_site->get_holding_type())) {
				throw std::runtime_error(std::format("The holding type of the connected sites for route \"{}\" does not match the allowed holding types for its route type.", this->get_identifier()));
			}
		}
	}

	if (this->get_path_provinces().empty()) {
		log::log_error(std::format("Route \"{}\" has no path provinces.", this->get_identifier()));
	}
}

data_entry_history *route::get_history_base()
{
	return this->history.get();
}

void route::reset_history()
{
	this->history = make_qunique<route_history>(this);
}

void route::reset_game_data()
{
	this->game_data = make_qunique<route_game_data>(this);
}

const commodity *route::get_output_commodity() const
{
	if (this->get_type() == nullptr) {
		return nullptr;
	}

	return this->get_type()->get_output_commodity();
}

const decimillesimal_int &route::get_output_multiplier() const
{
	if (this->get_type() == nullptr) {
		static constexpr decimillesimal_int zero;
		return zero;
	}

	return this->get_type()->get_output_multiplier();
}

bool route::is_trade_route() const
{
	const commodity *output_commodity = this->get_output_commodity();
	return output_commodity != nullptr && output_commodity->is_wealth();
}

}

#include "moc_route.cpp"
