#include "metternich.h"

#include "map/route_game_data.h"

#include "database/defines.h"
#include "database/preferences.h"
#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "economy/commodity.h"
#include "game/game.h"
#include "map/province.h"
#include "map/province_defines.h"
#include "map/province_game_data.h"
#include "map/province_map_data.h"
#include "map/route.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "map/site_map_data.h"
#include "script/condition/and_condition.h"
#include "script/modifier.h"
#include "ui/ui_defines.h"
#include "util/assert_util.h"
#include "util/point_util.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"
#include "util/vector_util.h"

namespace metternich {

route_game_data::route_game_data(const metternich::route *route) : route(route)
{
	connect(this, &route_game_data::active_changed, game::get(), &game::active_routes_changed);
}

void route_game_data::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "active") {
		this->active = string::to_bool(value);
	} else {
		throw std::runtime_error(std::format("Invalid route game data property: \"{}\".", key));
	}
}

void route_game_data::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "map_rect") {
		this->map_rect = scope.to_rect();
	} else {
		throw std::runtime_error(std::format("Invalid route game data scope: \"{}\".", tag));
	}
}

gsml_data route_game_data::to_gsml_data() const
{
	gsml_data data(this->route->get_identifier());

	assert_throw(this->is_on_map());

	data.add_property("active", string::from_bool(this->is_active()));
	data.add_child("map_rect", gsml_data::from_rect(this->get_map_rect()));

	return data;
}

void route_game_data::on_setup_finished()
{
	assert_throw(this->is_on_map());

	bool first = true;
	for (const province *province : this->route->get_path_provinces()) {
		assert_throw(province->get_map_data()->is_on_map());

		if (first) {
			this->map_rect = province->get_map_data()->get_territory_rect();
			first = false;
		} else {
			this->map_rect = this->map_rect.united(province->get_map_data()->get_territory_rect());
		}
	}
}

bool route_game_data::is_on_map() const
{
	if (this->route->get_path_provinces().empty()) {
		return false;
	}

	for (const site *holding_site : this->route->get_connected_holdings()) {
		if (!holding_site->get_map_data()->is_on_map()) {
			return false;
		}
	}

	for (const province *province : this->route->get_path_provinces()) {
		if (!province->get_map_data()->is_on_map()) {
			return false;
		}
	}

	return true;
}

QCoro::Task<void> route_game_data::set_active(const bool active)
{
	if (active == this->is_active()) {
		co_return;
	}

	this->active = active;

	if (active) {
		co_await this->apply(1);

		for (const province *path_province : this->route->get_path_provinces()) {
			path_province->get_game_data()->add_active_route(this->route);
		}

		for (const site *holding_site : this->route->get_connected_holdings()) {
			holding_site->get_game_data()->add_active_route(this->route);
		}
	} else {
		co_await this->apply(-1);

		for (const province *path_province : this->route->get_path_provinces()) {
			path_province->get_game_data()->remove_active_route(this->route);
		}

		for (const site *holding_site : this->route->get_connected_holdings()) {
			holding_site->get_game_data()->remove_active_route(this->route);
		}
	}

	if (game::get()->is_running()) {
		std::vector<const domain *> domains_to_update;
		for (const province *path_province : this->route->get_path_provinces()) {
			for (const domain *holding_domain : path_province->get_game_data()->get_holding_domains()) {
				if (!vector::contains(domains_to_update, holding_domain)) {
					domains_to_update.push_back(holding_domain);
				}
			}
		}

		for (const domain *domain : domains_to_update) {
			domain->get_economy()->update_tradeable_domains();
		}
	}

	emit active_changed();
}

QCoro::Task<void> route_game_data::check_active()
{
	if (!this->is_on_map()) {
		co_return;
	}

	for (const site *holding_site : this->route->get_connected_holdings()) {
		if (!holding_site->get_game_data()->is_built()) {
			co_await this->set_active(false);
			co_return;
		}

		if (this->route->get_holding_conditions() != nullptr) {
			if (!this->route->get_holding_conditions()->check(holding_site)) {
				co_await this->set_active(false);
				co_return;
			}
		}
	}

	for (const province *province : this->route->get_path_provinces()) {
		if (province->is_water_zone()) {
			continue;
		}

		if (province->get_game_data()->get_owner() == nullptr) {
			co_await this->set_active(false);
			co_return;
		}

		if (this->route->get_province_conditions() != nullptr) {
			if (!this->route->get_province_conditions()->check(province)) {
				co_await this->set_active(false);
				co_return;
			}
		}
	}

	co_await this->set_active(true);
}

decimillesimal_int route_game_data::get_output() const
{
	if (this->route->get_start_site() == nullptr || this->route->get_end_site() == nullptr) {
		return decimillesimal_int(0);
	}

	centesimal_int total_holding_level;
	for (const site *holding_site : this->route->get_connected_holdings()) {
		total_holding_level += holding_site->get_game_data()->get_holding_level();
	}

	const centesimal_int average_holding_level = total_holding_level / this->route->get_connected_holdings().size();

	decimillesimal_int output = this->route->get_output_multiplier() * average_holding_level;

	if (this->route->get_connected_holdings().size() > 2) {
		//if a trade route connects more than two holdings, every holding beyond the second results in added output to the trade route (otherwise those routes would yield much worse results for each holding than a two-holding route)
		output += this->route->get_output_multiplier() * (this->route->get_connected_holdings().size() - 2);
	}

	if (this->route->is_trade_route()) {
		int trade_efficiency = 0;
		int trade_efficiency_location_count = 0;

		for (const province *province : this->route->get_path_provinces()) {
			if (province->is_water_zone()) {
				continue;
			}

			trade_efficiency += province->get_game_data()->get_trade_efficiency();
			++trade_efficiency_location_count;
		}

		for (const site *holding_site : this->route->get_connected_holdings()) {
			trade_efficiency += holding_site->get_game_data()->get_trade_efficiency();
			++trade_efficiency_location_count;
		}

		assert_throw(trade_efficiency_location_count > 0);
		trade_efficiency /= trade_efficiency_location_count;

		output *= trade_efficiency;
		output /= 100;
	}

	return output;
}

decimillesimal_int route_game_data::get_holding_output_share(const site *holding_site, const decimillesimal_int &output, const int total_trade_power) const
{
	decimillesimal_int holding_output_share = output;

	if (this->route->is_trade_route()) {
		holding_output_share *= std::max(holding_site->get_game_data()->get_trade_power(), 0);
		holding_output_share /= total_trade_power;
	} else {
		holding_output_share /= this->route->get_connected_holdings().size();
	}

	return holding_output_share;
}

int route_game_data::get_total_trade_power() const
{
	int total_trade_power = 0;

	for (const site *holding_site : this->route->get_connected_holdings()) {
		total_trade_power += std::max(holding_site->get_game_data()->get_trade_power(), 0);
	}

	return std::max(total_trade_power, 1);
}

QCoro::Task<void> route_game_data::apply(const int multiplier)
{
	//this needs to be done first, because the subsequent modifiers may cause the output to be reapplied due to a modifier effect changing e.g. trade efficiency
	this->apply_output(multiplier);

	if (this->route->get_holding_modifier() != nullptr) {
		for (const site *holding_site : this->route->get_connected_holdings()) {
			co_await this->route->get_holding_modifier()->apply(holding_site, multiplier);
		}
	}

	if (this->route->get_province_modifier() != nullptr) {
		for (const province *path_province : this->route->get_path_provinces()) {
			co_await this->route->get_province_modifier()->apply(path_province, multiplier);
		}
	}
}

void route_game_data::apply_output(const int multiplier)
{
	if (this->route->get_start_site() == nullptr || this->route->get_end_site() == nullptr) {
		return;
	}

	decimillesimal_int output = this->get_output();
	if (output == 0) {
		return;
	}

	assert_throw(this->route->get_output_commodity() != nullptr);

	if (this->route->is_trade_route()) {
		std::vector<const province *> ownable_path_provinces = this->route->get_path_provinces();
		std::erase_if(ownable_path_provinces, [](const province *province) {
			return province->is_water_zone();
		});

		if (!ownable_path_provinces.empty()) {
			for (const province *path_province : ownable_path_provinces) {
				if (path_province->get_game_data()->get_owner() == nullptr) {
					continue;
				}

				const decimillesimal_int toll = output * path_province->get_game_data()->get_owner()->get_economy()->get_toll_rate() / 100 / ownable_path_provinces.size();
				path_province->get_game_data()->change_tolls(toll * multiplier);
				output -= toll;
			}
		}
	}

	const int total_trade_power = this->get_total_trade_power();

	for (const site *holding_site : this->route->get_connected_holdings()) {
		const decimillesimal_int holding_output_share = this->get_holding_output_share(holding_site, output, total_trade_power);

		holding_site->get_game_data()->change_base_commodity_output(this->route->get_output_commodity(), holding_output_share * multiplier);
	}
}

QString route_game_data::get_site_modifier_string(const metternich::site *site) const
{
	std::string str;

	if (this->route->get_output_commodity() != nullptr) {
		const decimillesimal_int holding_output_share = this->get_holding_output_share(site, this->get_output(), this->get_total_trade_power());
		const std::string number_str = "+" + this->route->get_output_commodity()->value_to_string(holding_output_share, false);
		const QColor &number_color = ui_defines::get()->get_green_text_color();
		const std::string colored_number_str = string::colored(number_str, number_color);
		if (this->route->get_output_commodity()->is_wealth()) {
			str += std::format("Income: {}", colored_number_str);
		} else {
			str += std::format("{} Output: {}", this->route->get_output_commodity()->get_name(), colored_number_str);
		}
	}

	if (this->route->get_holding_modifier() != nullptr) {
		if (!str.empty()) {
			str += ", ";
		}

		str += this->route->get_holding_modifier()->get_single_line_string(site, 1);
	}

	return QString::fromStdString(str);
}

QString route_game_data::get_province_modifier_string(const metternich::province *province) const
{
	std::string str;

	if (this->route->get_province_modifier() != nullptr) {
		str += this->route->get_province_modifier()->get_single_line_string(province, 1);
	}

	return QString::fromStdString(str);
}

QString route_game_data::get_line_path() const
{
	if (!this->is_active()) {
		return QString();
	}

	std::vector<QPoint> line_points;

	const QPoint &start_point = this->route->get_start_site() != nullptr ? this->route->get_start_site()->get_map_data()->get_tile_pos() : this->route->get_path_provinces().front()->get_map_data()->get_center_tile_pos();
	const QPoint &end_point = this->route->get_end_site() != nullptr ? this->route->get_end_site()->get_map_data()->get_tile_pos() : this->route->get_path_provinces().back()->get_map_data()->get_center_tile_pos();

	line_points.push_back(start_point);

	//use the holding site locations in the path provinces to form the path
	for (size_t i = 0; i < this->route->get_path_provinces().size(); ++i) {
		const province *path_province = this->route->get_path_provinces().at(i);

		const bool start_province = (path_province == this->route->get_path_provinces().front());
		const bool end_province = (path_province == this->route->get_path_provinces().back());

		const QPoint &next_province_point = end_province ? end_point : this->route->get_path_provinces().at(i + 1)->get_map_data()->get_center_tile_pos();

		std::vector<const site *> province_holding_sites = path_province->get_map_data()->get_holding_sites();

		bool first = true;

		while (!province_holding_sites.empty()) {
			const QPoint &previous_point = line_points.back();
			const int previous_point_distance = point::distance_to(previous_point, next_province_point);

			std::erase_if(province_holding_sites, [&next_province_point, previous_point_distance](const site *site) {
				return point::distance_to(site->get_map_data()->get_tile_pos(), next_province_point) >= previous_point_distance;
			});

			if (province_holding_sites.empty()) {
				//for the start and end province we shouldn't add the center tile pos if no sites were available that were close enough, since we already add points in them as the start and end points anyway
				if (first && !start_province && !end_province) {
					line_points.push_back(path_province->get_map_data()->get_center_tile_pos());
				}
				break;
			}

			int best_distance_to_previous = std::numeric_limits<int>::max();
			const site *best_holding_site = nullptr;

			for (const site *holding_site : province_holding_sites) {
				const int distance_to_previous = point::distance_to(holding_site->get_map_data()->get_tile_pos(), previous_point);
				if (distance_to_previous < best_distance_to_previous) {
					best_holding_site = holding_site;
					best_distance_to_previous = distance_to_previous;
				}
			}

			assert_throw(best_holding_site != nullptr);

			if (end_province && best_holding_site == this->route->get_end_site()) {
				break;
			}

			line_points.push_back(best_holding_site->get_map_data()->get_tile_pos());
			first = false;
		}
	}

	line_points.push_back(end_point);

	std::string line_path;
	bool first = true;

	for (const QPoint &point : line_points) {
		if (first) {
			line_path += std::format("M {} {}", (point.x() * province_defines::get()->get_province_map_tile_scale() * preferences::get()->get_scale_factor()).to_int(), (point.y() * province_defines::get()->get_province_map_tile_scale() * preferences::get()->get_scale_factor()).to_int());
			first = false;
		} else {
			line_path += std::format(" L {} {}", (point.x() * province_defines::get()->get_province_map_tile_scale() * preferences::get()->get_scale_factor()).to_int(), (point.y() * province_defines::get()->get_province_map_tile_scale() * preferences::get()->get_scale_factor()).to_int());
		}
	}

	return QString::fromStdString(line_path);
}

}

#include "moc_route_game_data.cpp"
