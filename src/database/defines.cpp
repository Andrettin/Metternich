#include "metternich.h"

#include "database/defines.h"

#include "database/database.h"
#include "database/preferences.h"
#include "domain/diplomacy_state.h"
#include "economy/commodity.h"
#include "game/character_event.h"
#include "game/domain_event.h"
#include "game/event_trigger.h"
#include "game/province_event.h"
#include "game/scenario.h"
#include "map/direction.h"
#include "map/terrain_adjacency_type.h"
#include "map/tile_image_provider.h"
#include "util/assert_util.h"
#include "util/log_util.h"
#include "util/path_util.h"
#include "util/string_conversion_util.h"

namespace metternich {

defines::defines() : min_log_level(log_level::warning)
{
	connect(this, &defines::changed, this, &defines::scaled_tile_size_changed);
	connect(preferences::get(), &preferences::scale_factor_changed, this, &defines::scaled_tile_size_changed);
}

defines::~defines()
{
}

void defines::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "exploration_spread_religion_mtth") {
		this->exploration_spread_religion_mtth = std::chrono::duration_cast<std::chrono::months>(string::to_duration(value));
	} else if (key == "exploration_spread_technology_group_mtth") {
		this->exploration_spread_technology_group_mtth = std::chrono::duration_cast<std::chrono::months>(string::to_duration(value));
	} else {
		defines_base::process_gsml_property(property);
	}
}

void defines::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "months_per_turn_from_year") {
		scope.to_map(this->months_per_turn_from_year);
	} else if (tag == "holding_commodity_bonuses") {
		scope.to_map(this->holding_commodity_bonuses);
	} else if (tag == "river_holding_commodity_bonuses") {
		scope.to_map(this->river_holding_commodity_bonuses);
	} else if (tag == "diplomacy_state_colors") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const std::string &child_tag = child_scope.get_tag();
			const diplomacy_state diplomacy_state = string::to_enum<metternich::diplomacy_state>(child_tag);
			this->diplomacy_state_colors[diplomacy_state] = child_scope.to_color();
		});
	} else if (tag == "event_trigger_none_random_weights") {
		scope.for_each_property([this](const gsml_property &property) {
			const event_trigger trigger = string::to_enum<event_trigger>(property.get_key());
			const int weight = std::stoi(property.get_value());

			this->event_trigger_none_random_weights[trigger] = weight;
		});
	} else if (tag == "domain_maintenance_cost_per_domain_size") {
		assert_throw(this->get_wealth_commodity() != nullptr);

		scope.for_each_property([this](const gsml_property &property) {
			const int domain_size = std::stoi(property.get_key());
			const decimillesimal_int cost = this->get_wealth_commodity()->string_to_value(property.get_value());

			this->domain_maintenance_cost_per_domain_size[domain_size] = cost;
		});
	} else if (tag == "river_adjacency_subtiles") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const int subtile = std::stoi(child_scope.get_tag());
			std::vector<int> subtiles;
			subtiles.push_back(subtile);

			terrain_adjacency adjacency;

			child_scope.for_each_property([this, &adjacency](const gsml_property &property) {
				const direction direction = string_to_direction(property.get_key());
				const terrain_adjacency_type adjacency_type = string_to_terrain_adjacency_type(property.get_value());
				adjacency.set_direction_adjacency_type(direction, adjacency_type);
			});

			child_scope.for_each_child([this, &subtiles](const gsml_data &grandchild_scope) {
				if (grandchild_scope.get_tag() == "variations") {
					for (const std::string &value : grandchild_scope.get_values()) {
						subtiles.push_back(std::stoi(value));
					}
				} else {
					assert_throw(false);
				}
			});

			this->set_river_adjacency_subtiles(adjacency, subtiles);
		});
	} else if (tag == "rivermouth_adjacency_tiles") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const int tile = std::stoi(child_scope.get_tag());

			terrain_adjacency adjacency;

			child_scope.for_each_property([this, &adjacency](const gsml_property &property) {
				const direction direction = string_to_direction(property.get_key());
				const terrain_adjacency_type adjacency_type = string_to_terrain_adjacency_type(property.get_value());
				adjacency.set_direction_adjacency_type(direction, adjacency_type);
			});

			this->set_rivermouth_adjacency_tile(adjacency, tile);
		});
	} else if (tag == "route_adjacency_tiles") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const int tile = std::stoi(child_scope.get_tag());

			terrain_adjacency adjacency;

			child_scope.for_each_property([this, &adjacency](const gsml_property &property) {
				const direction direction = string_to_direction(property.get_key());
				const terrain_adjacency_type adjacency_type = string_to_terrain_adjacency_type(property.get_value());
				adjacency.set_direction_adjacency_type(direction, adjacency_type);
			});

			this->set_route_adjacency_tile(adjacency, tile);
		});
	} else {
		defines_base::process_gsml_scope(scope);
	}
}

void defines::initialize()
{
	log::min_log_level = this->get_min_log_level();

	for (const auto &[event_trigger, random_weight] : this->get_event_trigger_none_random_weights()) {
		character_event::add_trigger_none_random_weight(event_trigger, random_weight);
		domain_event::add_trigger_none_random_weight(event_trigger, random_weight);
		province_event::add_trigger_none_random_weight(event_trigger, random_weight);
	}

	QTimer::singleShot(0, []() -> QCoro::Task<void> {
		co_await tile_image_provider::get()->load_image("river/0");
		co_await tile_image_provider::get()->load_image("rivermouth/0");
	});
}

void defines::check() const
{
	if (this->get_default_scenario() == nullptr) {
		throw std::runtime_error("No default scenario has been defined.");
	}

	if (this->get_default_scenario()->is_hidden()) {
		throw std::runtime_error("The default scenario is hidden.");
	}

	if (this->get_default_scenario()->get_parent_scenario() != nullptr) {
		throw std::runtime_error("The default scenario has a parent scenario.");
	}

	if (this->is_exploration_enabled() && this->get_exploration_skill() == nullptr) {
		throw std::runtime_error("Exploration is enabled, but no exploration skill has been defined.");
	}

	if (this->is_exploration_enabled() && this->get_exploration_icon() == nullptr) {
		throw std::runtime_error("Exploration is enabled, but no exploration icon has been defined.");
	}

	if (this->is_exploration_enabled() && this->get_exploration_spread_religion_mtth().count() == 0) {
		throw std::runtime_error("Exploration is enabled, but no exploration spread religion MTTH has been defined.");
	}

	if (this->is_exploration_enabled() && this->get_exploration_spread_technology_group_mtth().count() == 0) {
		throw std::runtime_error("Exploration is enabled, but no exploration spread technology group MTTH has been defined.");
	}

	if (this->get_domain_income_unit() == nullptr) {
		throw std::runtime_error("No domain income unit has been defined.");
	}

	if (!this->get_wealth_commodity()->has_unit(this->get_domain_income_unit())) {
		throw std::runtime_error("The wealth commodity does not have the domain income unit as a commodity unit for it.");
	}

	if (this->get_ruling_party_institution_type() == nullptr) {
		throw std::runtime_error("No ruling party institution type has been defined.");
	}

	if (this->get_major_deity_slot() == nullptr) {
		throw std::runtime_error("No major deity slot has been defined.");
	}

	assert_throw(this->get_click_sound() != nullptr);
	assert_throw(this->get_error_sound() != nullptr);
}

QSize defines::get_scaled_tile_size() const
{
	return this->get_tile_size() * preferences::get()->get_scale_factor();
}

int defines::get_scaled_tile_width() const
{
	return (this->get_tile_width() * preferences::get()->get_scale_factor()).to_int();
}

int defines::get_scaled_tile_height() const
{
	return (this->get_tile_height() * preferences::get()->get_scale_factor()).to_int();
}

const QDate &defines::get_default_start_date() const
{
	assert_throw(this->get_default_scenario() != nullptr);

	return this->get_default_scenario()->get_start_date();
}

void defines::set_river_image_filepath(const std::filesystem::path &filepath)
{
	if (filepath == this->get_river_image_filepath()) {
		return;
	}

	this->river_image_filepath = database::get()->get_graphics_filepath(filepath);
}

void defines::set_rivermouth_image_filepath(const std::filesystem::path &filepath)
{
	if (filepath == this->get_rivermouth_image_filepath()) {
		return;
	}

	this->rivermouth_image_filepath = database::get()->get_graphics_filepath(filepath);
}

QString defines::get_default_menu_background_filepath_qstring() const
{
	return path::to_qstring(this->default_menu_background_filepath);
}

void defines::set_default_menu_background_filepath(const std::filesystem::path &filepath)
{
	this->default_menu_background_filepath = database::get()->get_graphics_filepath(filepath);
}

decimillesimal_int defines::get_domain_income_unit_value() const
{
	return decimillesimal_int(this->get_wealth_commodity()->get_unit_value(this->get_domain_income_unit()));
}

decimillesimal_int defines::get_domain_maintenance_cost_for_domain_size(const int domain_size) const
{
	if (domain_size > 100) {
		//special case for province counts above 100
		return this->get_domain_income_unit_value() * domain_size / 3;
	}

	const auto find_iterator = this->domain_maintenance_cost_per_domain_size.upper_bound(domain_size);
	assert_throw(find_iterator != this->domain_maintenance_cost_per_domain_size.begin());
	return std::prev(find_iterator)->second * this->get_domain_income_unit_value();
}

const std::vector<int> &defines::get_river_adjacency_subtiles(const terrain_adjacency &adjacency) const
{
	const auto find_iterator = this->river_adjacency_subtiles.find(adjacency);
	if (find_iterator != this->river_adjacency_subtiles.end()) {
		return find_iterator->second;
	}

	log::log_error(std::format("Failed to get river adjacency tile for adjacency:\n{}", adjacency.to_string()));

	static const std::vector<int> empty_vector;
	return empty_vector;
}

void defines::set_river_adjacency_subtiles(const terrain_adjacency &adjacency, const std::vector<int> &subtiles)
{
	const std::array<terrain_adjacency_type, terrain_adjacency::direction_count> &adjacency_data = adjacency.get_data();

	//convert "any" to both "same" and "other" adjacency types
	//this works recursively: we change the adjacency type for only one direction, but each recursive call will change for other further direction, until no direction is set to "any"
	for (size_t i = 0; i < adjacency_data.size(); ++i) {
		if (adjacency_data[i] == terrain_adjacency_type::any) {
			terrain_adjacency same_adjacency = adjacency;
			same_adjacency.get_data()[i] = terrain_adjacency_type::same;
			this->set_river_adjacency_subtiles(same_adjacency, subtiles);

			terrain_adjacency other_adjacency = adjacency;
			other_adjacency.get_data()[i] = terrain_adjacency_type::other;
			this->set_river_adjacency_subtiles(other_adjacency, subtiles);
			return;
		}
	}

	const auto result = this->river_adjacency_subtiles.insert_or_assign(adjacency, subtiles);

	//if this is false, that means there was already a definition for the same adjacency data
	//multiple adjacency definitions with the same adjacency data is an error
	assert_log(result.second);
}

int defines::get_rivermouth_adjacency_tile(const terrain_adjacency &adjacency) const
{
	const auto find_iterator = this->rivermouth_adjacency_tiles.find(adjacency);
	if (find_iterator != this->rivermouth_adjacency_tiles.end()) {
		return find_iterator->second;
	}

	log::log_error("Failed to get rivermouth adjacency tile for adjacency:\n" + adjacency.to_string());

	return -1;
}

void defines::set_rivermouth_adjacency_tile(const terrain_adjacency &adjacency, const int tile)
{
	const std::array<terrain_adjacency_type, terrain_adjacency::direction_count> &adjacency_data = adjacency.get_data();

	//convert "any" to both "same" and "other" adjacency types
	//this works recursively: we change the adjacency type for only one direction, but each recursive call will change for other further direction, until no direction is set to "any"
	for (size_t i = 0; i < adjacency_data.size(); ++i) {
		if (adjacency_data[i] == terrain_adjacency_type::any) {
			terrain_adjacency same_adjacency = adjacency;
			same_adjacency.get_data()[i] = terrain_adjacency_type::same;
			this->set_rivermouth_adjacency_tile(same_adjacency, tile);

			terrain_adjacency other_adjacency = adjacency;
			other_adjacency.get_data()[i] = terrain_adjacency_type::other;
			this->set_rivermouth_adjacency_tile(other_adjacency, tile);
			return;
		}
	}

	const auto result = this->rivermouth_adjacency_tiles.insert_or_assign(adjacency, tile);

	//if this is false, that means there was already a definition for the same adjacency data
	//multiple adjacency definitions with the same adjacency data is an error
	assert_throw(result.second);
}

int defines::get_route_adjacency_tile(const terrain_adjacency &adjacency) const
{
	const auto find_iterator = this->route_adjacency_tiles.find(adjacency);
	if (find_iterator != this->route_adjacency_tiles.end()) {
		return find_iterator->second;
	}

	log::log_error("Failed to get route adjacency tile for adjacency:\n" + adjacency.to_string());

	return -1;
}

void defines::set_route_adjacency_tile(const terrain_adjacency &adjacency, const int tile)
{
	const std::array<terrain_adjacency_type, terrain_adjacency::direction_count> &adjacency_data = adjacency.get_data();

	//convert "any" to both "same" and "other" adjacency types
	//this works recursively: we change the adjacency type for only one direction, but each recursive call will change for other further direction, until no direction is set to "any"
	for (size_t i = 0; i < adjacency_data.size(); ++i) {
		if (adjacency_data[i] == terrain_adjacency_type::any) {
			terrain_adjacency same_adjacency = adjacency;
			same_adjacency.get_data()[i] = terrain_adjacency_type::same;
			this->set_route_adjacency_tile(same_adjacency, tile);

			terrain_adjacency other_adjacency = adjacency;
			other_adjacency.get_data()[i] = terrain_adjacency_type::other;
			this->set_route_adjacency_tile(other_adjacency, tile);
			return;
		}
	}

	const auto result = this->route_adjacency_tiles.insert_or_assign(adjacency, tile);

	//if this is false, that means there was already a definition for the same adjacency data
	//multiple adjacency definitions with the same adjacency data is an error
	assert_log(result.second);
}

}

#include "moc_defines.cpp"
