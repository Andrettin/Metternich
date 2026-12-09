#include "metternich.h"

#include "map/site_game_data.h"

#include "character/character.h"
#include "character/character_class.h"
#include "character/character_game_data.h"
#include "character/skill.h"
#include "culture/culture.h"
#include "database/defines.h"
#include "database/gsml_data.h"
#include "database/gsml_property.h"
#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/domain_technology.h"
#include "domain/government_type.h"
#include "economy/commodity.h"
#include "economy/employment_capacity_type.h"
#include "economy/employment_type.h"
#include "economy/resource.h"
#include "engine_interface.h"
#include "game/domain_event.h"
#include "game/event_trigger.h"
#include "game/game.h"
#include "game/site_event.h"
#include "infrastructure/building_class.h"
#include "infrastructure/building_item_slot.h"
#include "infrastructure/building_slot.h"
#include "infrastructure/building_slot_type.h"
#include "infrastructure/building_type.h"
#include "infrastructure/construction_type.h"
#include "infrastructure/holding_defines.h"
#include "infrastructure/holding_type.h"
#include "infrastructure/pathway.h"
#include "infrastructure/wonder.h"
#include "item/item.h"
#include "item/item_creation_type.h"
#include "map/map.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/region.h"
#include "map/route.h"
#include "map/route_game_data.h"
#include "map/site.h"
#include "map/site_attribute.h"
#include "map/site_feature.h"
#include "map/site_map_data.h"
#include "map/site_type.h"
#include "map/tile.h"
#include "population/population.h"
#include "population/population_defines.h"
#include "population/population_type.h"
#include "population/population_unit.h"
#include "population/population_unit_percentages.h"
#include "religion/religion.h"
#include "script/condition/and_condition.h"
#include "script/context.h"
#include "script/effect/effect_list.h"
#include "script/modifier.h"
#include "script/scripted_site_modifier.h"
#include "ui/icon.h"
#include "ui/portrait.h"
#include "unit/army.h"
#include "util/assert_util.h"
#include "util/log_util.h"
#include "util/map_util.h"
#include "util/number_util.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"
#include "util/vector_random_util.h"
#include "util/vector_util.h"

namespace metternich {

site_game_data::site_game_data(const metternich::site *site) : site(site)
{
	connect(this, &site_game_data::holding_type_name_changed, this, &site_game_data::title_name_changed);
	connect(this, &site_game_data::ruin_changed, this, &site_game_data::title_name_changed);

	connect(this, &site_game_data::title_name_changed, this, &site_game_data::titled_name_changed);
	connect(this, &site_game_data::culture_changed, this, &site_game_data::titled_name_changed);

	connect(this, &site_game_data::titled_name_changed, this, &site_game_data::display_text_changed);

	connect(this, &site_game_data::holding_type_changed, this, &site_game_data::icon_changed);
	connect(this, &site_game_data::ruin_changed, this, &site_game_data::icon_changed);

	connect(this, &site_game_data::holding_type_changed, this, &site_game_data::portrait_changed);
	connect(this, &site_game_data::ruin_changed, this, &site_game_data::portrait_changed);

	if (this->get_province() != nullptr) {
		connect(this, &site_game_data::fortification_level_changed, this->get_province()->get_game_data(), &province_game_data::fortification_level_changed);
		connect(this, &site_game_data::holding_type_changed, this->get_province()->get_game_data(), &province_game_data::fortification_level_changed);
		connect(this, &site_game_data::owner_changed, this->get_province()->get_game_data(), &province_game_data::fortification_level_changed);
	}
}

void site_game_data::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "owner") {
		this->owner = domain::get(value);
		if (this->can_have_population()) {
			QCoro::waitFor(this->get_population()->add_upper_population(this->owner->get_game_data()->get_population()));
		}
	} else if (key == "culture") {
		this->culture = culture::get(value);
	} else if (key == "religion") {
		this->religion = religion::get(value);
	} else if (key == "holding_type") {
		this->holding_type = holding_type::get(value);
	} else if (key == "holding_level") {
		this->holding_level = centesimal_int(value);
	} else if (key == "weighted_holding_level") {
		this->weighted_holding_level = centesimal_int(value);
	} else if (key == "holding_type_name") {
		this->holding_type_name = value;
	} else if (key == "ruin_building_count") {
		this->ruin_building_count = std::stoi(value);
	} else if (key == "resource_discovered") {
		this->resource_discovered = string::to_bool(value);
	} else if (key == "population_capacity_level") {
		this->population_capacity_level = decimillesimal_int(value);
	} else if (key == "base_population_capacity") {
		this->base_population_capacity = std::stoll(value);
	} else if (key == "population_capacity_modifier") {
		this->population_capacity_modifier = centesimal_int(value);
	} else if (key == "population_capacity") {
		this->population_capacity = std::stoll(value);
	} else if (key == "free_food_consumption") {
		this->free_food_consumption = decimillesimal_int(value);
	} else if (key == "quarterly_population_growth_rate") {
		this->quarterly_population_growth_rate = decimillesimal_int(value);
	} else if (key == "output_modifier") {
		this->output_modifier = centesimal_int(value);
	} else if (key == "holding_level_income") {
		this->holding_level_income = std::stoll(value);
	} else if (key == "trade_efficiency_modifier") {
		this->trade_efficiency_modifier = std::stoi(value);
	} else if (key == "trade_power_modifier") {
		this->trade_power_modifier = std::stoi(value);
	} else if (key == "naval_range") {
		this->naval_range = std::stoi(value);
	} else {
		throw std::runtime_error(std::format("Invalid site game data property: \"{}\".", key));
	}
}

void site_game_data::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "tile_pos") {
		const QPoint tile_pos = scope.to_point();
		this->site->get_map_data()->set_tile_pos(tile_pos);
	} else if (tag == "construction_levels") {
		scope.to_map(this->construction_levels);
	} else if (tag == "features") {
		for (const std::string &value : values) {
			this->features.insert(site_feature::get(value));
		}
	} else if (tag == "attributes") {
		scope.to_map(this->attribute_values);
	} else if (tag == "attribute_roll_results") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const std::string &child_tag = child_scope.get_tag();
			const site_attribute *attribute = site_attribute::get(child_tag);

			child_scope.for_each_child([this, attribute](const gsml_data &grandchild_scope) {
				const std::string &grandchild_tag = grandchild_scope.get_tag();
				const std::vector<std::string> &grandchild_values = grandchild_scope.get_values();

				const dice dice(grandchild_tag);
				for (const std::string &grandchild_value : grandchild_values) {
					this->attribute_roll_results[attribute][dice].push_back(std::stoi(grandchild_value));
				}
			});
		});
	} else if (tag == "building_slots") {
		this->building_slots.clear();
		this->building_slot_map.clear();
		scope.for_each_child([this](const gsml_data &child_scope) {
			this->add_building_slot(make_qunique<building_slot>(child_scope, this->site));
		});
	} else if (tag == "scripted_modifiers") {
		scope.to_map(this->get_scripted_modifiers());
	} else if (tag == "population_units") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			auto population_unit = make_qunique<metternich::population_unit>(child_scope);
			this->get_province()->get_game_data()->add_population_unit(population_unit.get());
			this->population_units.push_back(std::move(population_unit));
		});
	} else if (tag == "population") {
		if (this->get_province() != nullptr) {
			//add province population as an upper population here, since when loading a game that won't be done during initialization
			QCoro::waitFor(this->get_population()->add_upper_population(this->get_province()->get_game_data()->get_population()));
		}

		scope.process(this->get_population());
	} else if (tag == "employment_sizes") {
		scope.to_map(this->employment_sizes);
	} else if (tag == "effective_employment_sizes") {
		scope.to_map(this->effective_employment_sizes);
	} else if (tag == "base_employment_capacities") {
		scope.to_map(this->base_employment_capacities);
	} else if (tag == "employment_capacity_modifiers") {
		scope.to_map(this->employment_capacity_modifiers);
	} else if (tag == "employment_capacities") {
		scope.to_map(this->employment_capacities);
	} else if (tag == "base_commodity_outputs") {
		scope.to_map(this->base_commodity_outputs);
	} else if (tag == "commodity_outputs") {
		scope.to_map(this->commodity_outputs);
	} else if (tag == "commodity_output_modifiers") {
		scope.to_map(this->commodity_output_modifiers);
	} else if (tag == "commodity_throughput_modifiers") {
		scope.to_map(this->commodity_throughput_modifiers);
	} else if (tag == "taxes_by_holding") {
		scope.to_map(this->taxes_by_holding);
	} else if (tag == "homed_characters") {
		for (const std::string &value : values) {
			this->homed_characters.push_back(game::get()->get_character(value));
		}
	} else {
		throw std::runtime_error(std::format("Invalid site game data scope: \"{}\".", tag));
	}
}

gsml_data site_game_data::to_gsml_data() const
{
	gsml_data data(this->site->get_identifier());

	assert_throw(this->is_on_map());
	data.add_child("tile_pos", gsml_data::from_point(this->get_tile_pos()));

	if (this->get_owner() != nullptr) {
		//this must be written before the population, since otherwise when adding the owner's population as an upper population will duplicate the impact of this site's population on the owner's
		data.add_property("owner", this->get_owner()->get_identifier());
	}

	if (this->get_culture() != nullptr) {
		data.add_property("culture", this->get_culture()->get_identifier());
	}

	if (this->get_religion() != nullptr) {
		data.add_property("religion", this->get_religion()->get_identifier());
	}

	if (this->get_holding_type() != nullptr) {
		data.add_property("holding_type", this->get_holding_type()->get_identifier());
		data.add_property("holding_type_name", this->get_holding_type_name());
	}

	if (this->ruin_building_count != 0) {
		data.add_property("ruin_building_count", std::to_string(this->ruin_building_count));
	}

	data.add_property("resource_discovered", string::from_bool(this->resource_discovered));

	if (this->get_holding_level() != 0) {
		data.add_property("holding_level", this->get_holding_level().to_string());
	}

	if (this->get_weighted_holding_level() != 0) {
		data.add_property("weighted_holding_level", this->get_weighted_holding_level().to_string());
	}

	data.add_property("holding_level_income", std::to_string(this->holding_level_income));

	if (!this->get_construction_levels().empty()) {
		data.add_child(gsml_data::from_map(this->construction_levels, "construction_levels"));
	}

	if (!this->get_features().empty()) {
		gsml_data features_data("features");
		for (const site_feature *feature : this->get_features()) {
			features_data.add_value(feature->get_identifier());
		}
		data.add_child(std::move(features_data));
	}

	if (!this->attribute_values.empty()) {
		data.add_child(gsml_data::from_map(this->attribute_values, "attributes"));
	}

	if (!this->attribute_roll_results.empty()) {
		gsml_data attribute_roll_results_data("attribute_roll_results");
		for (const auto &[attribute, dice_roll_results] : attribute_roll_results) {
			gsml_data roll_results_data(attribute->get_identifier());
			for (const auto &[dice, roll_results] : dice_roll_results) {
				gsml_data dice_data(dice.to_string());
				for (const int roll_result : roll_results) {
					dice_data.add_value(std::to_string(roll_result));
				}
				roll_results_data.add_child(std::move(dice_data));
			}
			attribute_roll_results_data.add_child(std::move(roll_results_data));
		}
		data.add_child(std::move(attribute_roll_results_data));
	}

	if (this->site->is_holding()) {
		gsml_data building_slots_data("building_slots");
		for (const auto &building_slot : this->get_building_slots()) {
			building_slots_data.add_child(building_slot->to_gsml_data());
		}
		data.add_child(std::move(building_slots_data));
	}

	if (!this->get_scripted_modifiers().empty()) {
		data.add_child(gsml_data::from_map(this->get_scripted_modifiers(), "scripted_modifiers"));
	}

	if (!this->population_units.empty()) {
		gsml_data population_units_data("population_units");
		for (const auto &population_unit : this->population_units) {
			population_units_data.add_child(population_unit->to_gsml_data());
		}
		data.add_child(std::move(population_units_data));
	}

	data.add_child(this->get_population()->to_gsml_data());

	if (this->population_capacity_level != 0) {
		data.add_property("population_capacity_level", this->population_capacity_level.to_string());
	}

	if (this->get_base_population_capacity() != 0) {
		data.add_property("base_population_capacity", std::to_string(this->get_base_population_capacity()));
	}

	if (this->get_population_capacity_modifier() != 0) {
		data.add_property("population_capacity_modifier", this->get_population_capacity_modifier().to_string());
	}

	if (this->get_population_capacity() != 0) {
		data.add_property("population_capacity", std::to_string(this->get_population_capacity()));
	}

	if (this->free_food_consumption != 0) {
		data.add_property("free_food_consumption", this->free_food_consumption.to_string());
	}

	if (this->get_quarterly_population_growth_rate() != 0) {
		data.add_property("quarterly_population_growth_rate", this->get_quarterly_population_growth_rate().to_string());
	}

	if (!this->employment_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->employment_sizes, "employment_sizes"));
	}

	if (!this->effective_employment_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->effective_employment_sizes, "effective_employment_sizes"));
	}

	if (!this->base_employment_capacities.empty()) {
		data.add_child(gsml_data::from_map(this->base_employment_capacities, "base_employment_capacities"));
	}

	if (!this->employment_capacity_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->employment_capacity_modifiers, "employment_capacity_modifiers"));
	}

	if (!this->employment_capacities.empty()) {
		data.add_child(gsml_data::from_map(this->employment_capacities, "employment_capacities"));
	}

	if (!this->base_commodity_outputs.empty()) {
		data.add_child(gsml_data::from_map(this->base_commodity_outputs, "base_commodity_outputs"));
	}

	if (!this->commodity_outputs.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_outputs, "commodity_outputs"));
	}

	if (this->output_modifier != 0) {
		data.add_property("output_modifier", this->output_modifier.to_string());
	}

	if (!this->commodity_output_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_output_modifiers, "commodity_output_modifiers"));
	}

	if (!this->commodity_throughput_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_throughput_modifiers, "commodity_throughput_modifiers"));
	}

	if (!this->taxes_by_holding.empty()) {
		data.add_child(gsml_data::from_map(this->taxes_by_holding, "taxes_by_holding"));
	}

	if (this->get_trade_efficiency_modifier() != 0) {
		data.add_property("trade_efficiency_modifier", std::to_string(this->get_trade_efficiency_modifier()));
	}

	if (this->get_trade_power_modifier() != 0) {
		data.add_property("trade_power_modifier", std::to_string(this->get_trade_power_modifier()));
	}

	if (this->naval_range != 0) {
		data.add_property("naval_range", std::to_string(this->naval_range));
	}

	if (!this->get_homed_characters().empty()) {
		gsml_data homed_characters_data("homed_characters");
		for (const character *character : this->get_homed_characters()) {
			homed_characters_data.add_value(character->get_identifier());
		}
		data.add_child(std::move(homed_characters_data));
	}

	return data;
}

QCoro::Task<void> site_game_data::initialize()
{
	//multiplying by 3 is not entirely accurate, but a good enough approximation
	this->change_quarterly_population_growth_rate(population_defines::get()->get_base_monthly_population_growth_rate() * 3);

	if (this->site->is_holding()) {
		this->initialize_building_slots();
	}

	const resource *resource = this->get_resource();
	if (resource == nullptr || resource->get_required_technology() != nullptr || resource->is_prospectable()) {
		this->set_resource_discovered(false);
	} else {
		this->set_resource_discovered(true);
	}

	if (this->get_province() != nullptr) {
		co_await this->get_population()->add_upper_population(this->get_province()->get_game_data()->get_population());
	}

	if (resource != nullptr && resource->get_modifier() != nullptr) {
		co_await resource->get_modifier()->apply(this->site);
	}
}

QCoro::Task<void> site_game_data::do_turn()
{
	co_await this->decrement_scripted_modifiers();
}

QCoro::Task<void> site_game_data::do_events()
{
	if (!this->site->is_holding() || !this->is_built()) {
		co_return;
	}

	const bool is_last_turn_of_year = game::get()->is_last_turn_of_year();
	if (is_last_turn_of_year) {
		co_await site_event::check_events_for_scope(this->site, event_trigger::yearly_pulse);
	}

	const bool is_last_turn_of_quarter = game::get()->is_last_turn_of_quarter();
	if (is_last_turn_of_quarter) {
		co_await site_event::check_events_for_scope(this->site, event_trigger::quarterly_pulse);
	}

	co_await site_event::check_events_for_scope(this->site, event_trigger::per_turn_pulse);
}

void site_game_data::check_item_slots()
{
	std::vector<building_item_slot *> item_slots = this->get_item_slots();

	for (building_item_slot *item_slot : item_slots) {
		if (item_slot->get_item_creation_type()->is_mundane()) {
			//mundane item slots are always refilled
			item_slot->create_item();
		}
	}

	std::erase_if(item_slots, [](const building_item_slot *item_slot) {
		return item_slot->get_item_creation_type()->is_mundane();
	});

	if (item_slots.empty()) {
		return;
	}

	std::vector<building_item_slot *> empty_item_slots = item_slots;
	std::erase_if(empty_item_slots, [](const building_item_slot *item_slot) {
		return item_slot->get_item() != nullptr;
	});

	building_item_slot *item_slot = nullptr;

	if (!empty_item_slots.empty()) {
		item_slot = vector::get_random(empty_item_slots);
	} else {
		//if no empty item slots are available, refill an item slot which already has an item
		item_slot = vector::get_random(item_slots);
	}

	assert_throw(item_slot != nullptr);
	
	item_slot->create_item();
}

QCoro::Task<void> site_game_data::do_construction()
{
	for (const auto &building_slot : this->get_building_slots()) {
		if (building_slot->get_under_construction_building() != nullptr) {
			building_slot->change_construction_progress(decimillesimal_int(100));

			if (building_slot->get_construction_progress() >= 100) {
				const building_type *building = building_slot->get_under_construction_building();
				co_await building_slot->set_building(building_slot->get_under_construction_building());
				building_slot->set_under_construction_building(nullptr);

				emit this->get_owner()->get_game_data()->building_built(building, this->site);
			}
		}
	}
}

const QPoint &site_game_data::get_tile_pos() const
{
	return this->site->get_map_data()->get_tile_pos();
}

tile *site_game_data::get_tile() const
{
	return this->site->get_map_data()->get_tile();
}

bool site_game_data::is_coastal() const
{
	return this->site->get_map_data()->is_coastal();
}

bool site_game_data::is_near_water() const
{
	return this->site->get_map_data()->is_near_water();
}

const pathway *site_game_data::get_pathway() const
{
	if (this->get_province() == nullptr) {
		return nullptr;
	}

	return this->get_province()->get_game_data()->get_pathway();
}

bool site_game_data::has_pathway_or_better(const pathway *pathway) const
{
	if (this->get_province() == nullptr) {
		return false;
	}

	return this->get_province()->get_game_data()->has_pathway_or_better(pathway);
}

const province *site_game_data::get_province() const
{
	return this->site->get_map_data()->get_province();
}

bool site_game_data::is_provincial_capital() const
{
	if (this->get_province() == nullptr) {
		return false;
	}

	return this->get_province()->get_game_data()->get_provincial_capital() == this->site;
}

bool site_game_data::is_capital() const
{
	if (this->get_owner() == nullptr) {
		return false;
	}

	const metternich::site *owner_capital = this->get_owner()->get_game_data()->get_capital();
	const bool is_capital = owner_capital == this->site;
	return is_capital;
}

bool site_game_data::can_be_capital(const bool allowed_only) const
{
	if (!this->site->is_holding()) {
		return false;
	}

	if (!this->is_built()) {
		return false;
	}

	if (this->get_owner() == nullptr) {
		return false;
	}

	const domain_game_data *owner_game_data = this->get_owner()->get_game_data();

	if (allowed_only) {
		if (!owner_game_data->get_government_type()->is_holding_type_allowed(this->get_holding_type())) {
			return false;
		}
	}

	if (owner_game_data->get_province_count() > 0 && this->get_province()->get_game_data()->get_owner() != this->get_owner()) {
		//if there is only one province, only consider the owner to have provinces if that province has the owner set as its owner; this prevents issues if the owner is in the process of losing their last province
		if (owner_game_data->get_province_count() > 1 || owner_game_data->get_provinces().at(0)->get_game_data()->get_owner() == this->get_owner()) {
			return false;
		}
	}

	return true;
}

int site_game_data::get_level() const
{
	if (this->get_holding_type() != nullptr) {
		return this->get_holding_level().to_int();
	}

	return 0;
}

const std::string &site_game_data::get_title_name() const
{
	if (this->get_holding_type() != nullptr || this->is_ruin()) {
		return this->get_holding_type_name();
	}

	return string::empty_str;
}

std::string site_game_data::get_titled_name() const
{
	std::string titled_name;

	const std::string &title_name = this->get_title_name();
	if (!title_name.empty()) {
		titled_name = title_name + " of ";
	}

	titled_name += this->get_current_cultural_name();

	return titled_name;
}

std::string site_game_data::get_display_text() const
{
	std::string text = this->get_titled_name();

	if (this->get_holding_type() != nullptr) {
		text += std::format(" (Level {})", this->get_holding_level().to_int());

		if (this->get_owner() != nullptr) {
			text += std::format(" ({})", this->get_owner()->get_name());
		}

		if (this->is_capital()) {
			text += " (Capital)";
		} else if (this->is_provincial_capital()) {
			text += " (Provincial Capital)";
		}
	} else if (this->is_ruin()) {
		text += " (Ruin)";
	} else if (this->site->get_holding_type() != nullptr && !this->is_ruin()) {
		text += " (" + this->site->get_holding_type()->get_name() + " Holding Slot)";
	}

	if (!this->get_visiting_armies().empty()) {
		text += " (Visiting)";
	}

	return text;
}

QCoro::Task<void> site_game_data::set_owner(const domain *owner)
{
	if (owner == this->get_owner()) {
		co_return;
	}

	const domain *old_owner = this->get_owner();

	const int old_owner_old_province_naval_range = old_owner != nullptr ? old_owner->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;
	const int new_owner_old_province_naval_range = owner != nullptr ? owner->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;

	if (old_owner != nullptr) {
		if (this->can_have_population()) {
			co_await this->get_population()->remove_upper_population(old_owner->get_game_data()->get_population());
		}

		if (this->site->is_holding() && this->is_built()) {
			for (const auto &[commodity, bonus] : old_owner->get_economy()->get_holding_commodity_bonuses()) {
				this->change_base_commodity_output(commodity, decimillesimal_int(-bonus));
			}

			for (const auto &[building, commodity_bonuses] : old_owner->get_economy()->get_building_commodity_bonuses()) {
				if (!this->has_building(building)) {
					continue;
				}

				for (const auto &[commodity, bonus] : commodity_bonuses) {
					this->change_base_commodity_output(commodity, -decimillesimal_int(bonus));
				}
			}
		}

		co_await old_owner->get_game_data()->remove_site(this->site);

		for (const auto &[commodity, output] : this->get_commodity_outputs()) {
			if (commodity->is_local()) {
				continue;
			}

			old_owner->get_economy()->change_commodity_output(commodity, -this->get_commodity_output(commodity));
		}

		disconnect(this, &site_game_data::item_slots_changed, old_owner->get_game_data(), &domain_game_data::item_slots_changed);
	}

	this->owner = owner;

	for (const qunique_ptr<population_unit> &population_unit : this->get_population_units()) {
		population_unit->set_domain(owner);
	}

	if (this->get_owner() != nullptr) {
		for (const auto &[commodity, output] : this->get_commodity_outputs()) {
			if (commodity->is_local()) {
				continue;
			}

			this->get_owner()->get_economy()->change_commodity_output(commodity, this->get_commodity_output(commodity));
		}

		if (this->can_have_population()) {
			co_await this->get_population()->add_upper_population(this->get_owner()->get_game_data()->get_population());
		}

		if (this->site->is_holding() && this->is_built()) {
			for (const auto &[commodity, bonus] : this->get_owner()->get_economy()->get_holding_commodity_bonuses()) {
				this->change_base_commodity_output(commodity, decimillesimal_int(bonus));
			}

			for (const auto &[building, commodity_bonuses] : this->get_owner()->get_economy()->get_building_commodity_bonuses()) {
				if (!this->has_building(building)) {
					continue;
				}

				for (const auto &[commodity, bonus] : commodity_bonuses) {
					this->change_base_commodity_output(commodity, decimillesimal_int(bonus));
				}
			}
		}

		co_await this->get_owner()->get_game_data()->add_site(this->site);

		connect(this, &site_game_data::item_slots_changed, this->get_owner()->get_game_data(), &domain_game_data::item_slots_changed);
	}

	if (this->site->is_holding() && this->is_built()) {
		co_await this->check_building_conditions();
		co_await this->check_free_buildings();

		if (this->is_provincial_capital()) {
			this->get_province()->get_game_data()->choose_provincial_capital();
		}
	}

	if (this->get_holding_type() != nullptr) {
		if (this->get_holding_type()->is_economic()) {
			this->get_province()->get_game_data()->check_trade_zone_domain_for_province_and_neighbors();
		}

		if (this->get_holding_type()->is_religious()) {
			this->get_province()->get_game_data()->check_temple_domain_for_province_and_neighbors();
		}

		if (this->get_holding_type()->is_cultural()) {
			this->get_province()->get_game_data()->check_cultural_society_domain_for_province_and_neighbors();
		}
	}

	const int old_owner_new_province_naval_range = old_owner != nullptr ? old_owner->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;
	const int new_owner_new_province_naval_range = owner != nullptr ? owner->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;
	if (old_owner != nullptr && old_owner_new_province_naval_range != old_owner_old_province_naval_range) {
		old_owner->get_game_data()->on_coastal_province_naval_range_changed(this->get_province(), old_owner_new_province_naval_range - old_owner_old_province_naval_range);
	}
	if (owner != nullptr && new_owner_new_province_naval_range != new_owner_old_province_naval_range) {
		owner->get_game_data()->on_coastal_province_naval_range_changed(this->get_province(), new_owner_new_province_naval_range - new_owner_old_province_naval_range);
	}

	if (game::get()->is_running()) {
		emit owner_changed();
	}
}

const terrain_type *site_game_data::get_terrain() const
{
	return this->site->get_map_data()->get_terrain();
}

const std::string &site_game_data::get_current_cultural_name() const
{
	return this->site->get_cultural_name(this->get_culture());
}

void site_game_data::set_culture(const metternich::culture *culture)
{
	if (culture == this->get_culture()) {
		return;
	}

	this->culture = culture;

	emit culture_changed();
}

void site_game_data::on_population_main_culture_changed(const metternich::culture *culture)
{
	if (culture != nullptr) {
		this->set_culture(culture);
	} else if (this->get_province() != nullptr) {
		this->set_culture(this->get_province()->get_game_data()->get_culture());
	} else {
		this->set_culture(nullptr);
	}
}

QCoro::Task<void> site_game_data::set_religion(const metternich::religion *religion)
{
	if (religion == this->get_religion()) {
		co_return;
	}

	this->religion = religion;

	if (game::get()->is_running()) {
		//check routes, since e.g. pilgrimage routes can depend on the religion of their connected holdings
		co_await this->check_routes();

		emit religion_changed();
	}
}

QCoro::Task<void> site_game_data::on_population_main_religion_changed(const metternich::religion *religion)
{
	if (religion != nullptr) {
		co_await this->set_religion(religion);
	} else if (this->get_province() != nullptr) {
		co_await this->set_religion(this->get_province()->get_game_data()->get_religion());
	} else {
		co_await this->set_religion(nullptr);
	}
}

QCoro::Task<void> site_game_data::set_holding_type(const metternich::holding_type *holding_type)
{
	assert_throw(this->site->is_holding());

	if (holding_type == this->get_holding_type()) {
		co_return;
	}

	if (holding_type != nullptr && this->get_owner() == nullptr) {
		throw std::runtime_error(std::format("Tried to set a holding type for site \"{}\", which has no owner.", this->site->get_identifier()));
	}

	const metternich::holding_type *old_holding_type = this->get_holding_type();

	const int old_province_naval_range = this->get_owner() != nullptr ? this->get_owner()->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;

	if (old_holding_type != nullptr) {
		if (old_holding_type->get_modifier() != nullptr) {
			co_await old_holding_type->get_modifier()->apply(this->site, -1);
		}

		this->change_population_capacity_level(-this->get_province()->get_game_data()->get_population_capacity_level_for_holding_level(this->get_holding_level()));
		this->change_free_food_consumption(-this->get_province()->get_game_data()->get_free_food_consumption_for_holding_level(this->get_holding_level()));
	}

	this->holding_type = holding_type;

	if (this->get_holding_type() != nullptr) {
		assert_throw(this->get_holding_type() == this->site->get_holding_type());

		this->change_population_capacity_level(this->get_province()->get_game_data()->get_population_capacity_level_for_holding_level(this->get_holding_level()));
		this->change_free_food_consumption(this->get_province()->get_game_data()->get_free_food_consumption_for_holding_level(this->get_holding_level()));
	}

	if (old_holding_type == nullptr && this->get_holding_type() != nullptr) {
		co_await this->on_holding_built(1);

		co_await this->check_features();

		if (this->get_owner() != nullptr) {
			if (this->get_owner()->get_game_data()->is_better_capital(this->site)) {
				co_await this->get_owner()->get_game_data()->set_capital(this->site);
			}
		}
	} else if (old_holding_type != nullptr && this->get_holding_type() == nullptr) {
		co_await this->on_holding_built(-1);

		co_await this->check_features();

		if (this->get_owner() != nullptr) {
			if (this->get_owner()->get_game_data()->get_capital() == this->site) {
				co_await this->get_owner()->get_game_data()->choose_capital();
			}

			co_await this->set_owner(this->get_province()->get_game_data()->get_owner());
		}
	}

	if (this->get_holding_type() != nullptr) {
		if (this->get_holding_type()->get_modifier() != nullptr) {
			co_await this->get_holding_type()->get_modifier()->apply(this->site, 1);
		}
	}

	if ((old_holding_type != nullptr && old_holding_type->can_tax()) || (holding_type != nullptr && holding_type->can_tax())) {
		this->get_province()->get_game_data()->update_province_level_taxation();

		for (const metternich::site *other_holding : this->get_province()->get_game_data()->get_holding_sites()) {
			if (other_holding == this->site || !other_holding->get_game_data()->is_built()) {
				continue;
			}

			other_holding->get_game_data()->update_holding_level_income();
		}
	}

	co_await this->check_building_conditions();

	if (this->get_holding_type() != nullptr) {
		co_await this->check_free_buildings();
	}

	this->update_holding_type_name();

	if ((this->get_holding_type() != nullptr && this->get_holding_type()->is_economic()) || (old_holding_type != nullptr && old_holding_type->is_economic())) {
		this->get_province()->get_game_data()->check_trade_zone_domain_for_province_and_neighbors();
	}

	if ((this->get_holding_type() != nullptr && this->get_holding_type()->is_religious()) || (old_holding_type != nullptr && old_holding_type->is_religious())) {
		this->get_province()->get_game_data()->check_temple_domain_for_province_and_neighbors();
	}

	if ((this->get_holding_type() != nullptr && this->get_holding_type()->is_cultural()) || (old_holding_type != nullptr && old_holding_type->is_cultural())) {
		this->get_province()->get_game_data()->check_cultural_society_domain_for_province_and_neighbors();
	}

	const int new_province_naval_range = this->get_owner() != nullptr ? this->get_owner()->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;
	if (new_province_naval_range != old_province_naval_range) {
		this->get_owner()->get_game_data()->on_coastal_province_naval_range_changed(this->get_province(), new_province_naval_range - old_province_naval_range);
	}

	if (game::get()->is_running()) {
		co_await this->check_routes();

		emit holding_type_changed();
		emit map::get()->tile_holding_type_changed(this->get_tile_pos());
	}
}

QCoro::Task<void> site_game_data::check_holding_type()
{
	if (this->get_holding_type() == nullptr) {
		co_return;
	}

	if (this->get_holding_type()->get_conditions() == nullptr || this->get_holding_type()->get_conditions()->check(this->site, read_only_context(this->site))) {
		co_return;
	}

	co_await this->set_holding_type(nullptr);
}

QString site_game_data::get_holding_level_qstring() const
{
	return QString::fromStdString(number::to_formatted_string(this->get_holding_level().to_int()));
}

void site_game_data::set_holding_level(const centesimal_int &level)
{
	province_game_data *province_game_data = this->get_province()->get_game_data();

	assert_throw(this->site->is_holding());
	assert_throw(level <= province_game_data->get_max_level());

	if (level == this->get_holding_level()) {
		return;
	}

	const centesimal_int holding_level_change = level - this->get_holding_level();

	for (const route *route : this->site->get_routes()) {
		if (route->get_game_data()->is_active()) {
			route->get_game_data()->apply_output(-1);
		}
	}

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_game_data()->change_score((-this->get_holding_level() * 100).to_int());
		this->get_owner()->get_game_data()->change_domain_power(-this->get_holding_level().to_int());
	}

	if (this->get_holding_type() != nullptr) {
		this->change_population_capacity_level(-province_game_data->get_population_capacity_level_for_holding_level(this->get_holding_level()));
		this->change_free_food_consumption(-province_game_data->get_free_food_consumption_for_holding_level(this->get_holding_level()));
	}

	this->holding_level = level;

	if (this->get_holding_type() != nullptr) {
		//need to do this before changing the province's level or its total holding level, since those update the province's holdings' population capacity based on their holding level
		this->change_population_capacity_level(province_game_data->get_population_capacity_level_for_holding_level(this->get_holding_level()));
		this->change_free_food_consumption(province_game_data->get_free_food_consumption_for_holding_level(this->get_holding_level()));
	}

	//use the site's holding type, rather than the constructed holding type, in case the holding type is being lost
	const domain_skill *domain_skill = this->site->get_holding_type()->get_domain_skill();
	if (domain_skill != nullptr) {
		//the site's province increases in level whenever the total holding level for a domain skill goes beyond the current province level
		//the total holding level can continue to go beyond the province's max level (albeit holdings in the province are limited in their holding level to the province's max level), but it won't continue to increase the province's level
		const int new_domain_skill_total_holding_level = (province_game_data->get_domain_skill_total_holding_level(domain_skill) + holding_level_change).to_int();
		if (new_domain_skill_total_holding_level > province_game_data->get_level() && province_game_data->get_level() < province_game_data->get_max_level()) {
			province_game_data->set_level(std::min(new_domain_skill_total_holding_level, province_game_data->get_max_level()));
			assert_throw(province_game_data->get_level() == new_domain_skill_total_holding_level || province_game_data->get_level() == province_game_data->get_max_level());
		}
	}

	province_game_data->change_total_holding_level(holding_level_change);
	if (domain_skill != nullptr) {
		province_game_data->change_domain_skill_total_holding_level(domain_skill, holding_level_change);
	}

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_game_data()->change_score((this->get_holding_level() * 100).to_int());
		this->get_owner()->get_game_data()->change_domain_power(this->get_holding_level().to_int());
	}

	this->update_weighted_holding_level();

	for (const route *route : this->site->get_routes()) {
		if (route->get_game_data()->is_active()) {
			route->get_game_data()->apply_output(1);
		}
	}

	if (level > 0) {
		assert_throw(this->get_holding_type() != nullptr);
	} else {
		assert_throw(this->get_holding_type() == nullptr);
	}

	this->update_holding_type_name();

	if (this->get_holding_type() != nullptr) {
		if (this->get_holding_type()->is_economic()) {
			province_game_data->check_trade_zone_domain_for_province_and_neighbors();
		}

		if (this->get_holding_type()->is_religious()) {
			province_game_data->check_temple_domain_for_province_and_neighbors();
		}

		if (this->get_holding_type()->is_cultural()) {
			province_game_data->check_cultural_society_domain_for_province_and_neighbors();
		}
	}

	if (game::get()->is_running()) {
		emit holding_level_changed();
	}
}

centesimal_int site_game_data::get_building_holding_level_change(const building_type *building, const building_slot_type *building_slot_type) const
{
	assert_throw(building == nullptr || building->get_slot_type() == building_slot_type);

	const building_slot *building_slot = this->get_building_slot(building_slot_type);
	if (building_slot == nullptr) {
		return centesimal_int(0);
	}

	centesimal_int holding_level_change = building != nullptr ? building->get_holding_level() : centesimal_int(0);

	if (building_slot->get_building() != nullptr) {
		holding_level_change -= building_slot->get_building()->get_holding_level();
	}

	return holding_level_change;
}

QCoro::Task<void> site_game_data::set_holding_level_from_buildings(const int level)
{
	bool changed = true;
	while (level > this->get_holding_level().to_int() && changed) {
		changed = false;

		const centesimal_int holding_level_difference = level - this->get_holding_level();
		std::vector<const building_type *> potential_buildings;

		for (const building_type *building : building_type::get_all()) {
			if (building->get_holding_level() <= 0) {
				continue;
			}

			if (this->get_building_holding_level_change(building, building->get_slot_type()) > holding_level_difference) {
				continue;
			}

			if (!this->can_gain_free_building(building, false, false)) {
				continue;
			}

			potential_buildings.push_back(building);
		}

		if (!potential_buildings.empty()) {
			co_await this->add_building_with_prerequisites(vector::get_random(potential_buildings));
			changed = true;
		}
	}

	if (level != this->get_holding_level().to_int()) {
		log::log_error(std::format("Failed to set holding level {} from buildings for site \"{}\".", level, this->site->get_identifier()));
	}
}

int site_game_data::get_weighted_holding_level_percent() const
{
	const int province_level = this->get_province()->get_game_data()->get_level();
	if (province_level == 0) {
		return 0;
	}

	return (this->get_weighted_holding_level() * 100 / province_level).to_int();
}

void site_game_data::set_weighted_holding_level(const centesimal_int &level)
{
	province_game_data *province_game_data = this->get_province()->get_game_data();

	assert_throw(this->site->is_holding());
	assert_throw(level <= province_game_data->get_max_level());

	if (level == this->get_weighted_holding_level()) {
		return;
	}

	this->weighted_holding_level = level;

	this->update_holding_level_income();

	if (this->get_holding_type() != nullptr && this->get_holding_type()->can_tax()) {
		this->get_province()->get_game_data()->update_province_level_taxation();

		for (const metternich::site *other_holding : this->get_province()->get_game_data()->get_holding_sites()) {
			if (other_holding == this->site || !other_holding->get_game_data()->is_built()) {
				continue;
			}

			other_holding->get_game_data()->update_holding_level_income();
		}
	}

	if (game::get()->is_running()) {
		emit weighted_holding_level_changed();
	}
}

void site_game_data::update_weighted_holding_level()
{
	if (this->get_holding_type() == nullptr || this->get_holding_level() == 0) {
		this->set_weighted_holding_level(centesimal_int(0));
		return;
	}

	const int province_level = this->get_province()->get_game_data()->get_level();
	const centesimal_int province_domain_skill_total_holding_level = this->get_province()->get_game_data()->get_domain_skill_total_holding_level(this->get_holding_type()->get_domain_skill());

	if (province_domain_skill_total_holding_level <= province_level) {
		this->set_weighted_holding_level(this->get_holding_level());
	} else {
		this->set_weighted_holding_level(this->get_holding_level() * province_level / province_domain_skill_total_holding_level);
	}
}

QVariantList site_game_data::get_construction_levels_qvariant_list() const
{
	data_entry_map<construction_type, QString> construction_levels;
	for (const auto &[construction_type, construction_level] : this->get_construction_levels()) {
		const int construction_level_int = construction_level.to_int();
		if (construction_level_int == 0) {
			continue;
		}

		construction_levels[construction_type] = QString::fromStdString(number::to_formatted_string(construction_level_int));
	}

	return archimedes::map::to_qvariant_list(construction_levels);
}

const centesimal_int &site_game_data::get_construction_level(const construction_type *construction_type) const
{
	static constexpr centesimal_int zero;
	return archimedes::map::get_or_default(this->construction_levels, construction_type, zero);
}

QCoro::Task<void> site_game_data::set_construction_level(const construction_type *construction_type, const centesimal_int &level)
{
	assert_throw(this->site->is_holding());

	const centesimal_int old_level = this->get_construction_level(construction_type);
	if (level == old_level) {
		co_return;
	}

	if (this->get_owner() != nullptr) {
		const modifier<const metternich::site> *modifier = construction_type->get_level_modifier(old_level.to_int());
		if (modifier != nullptr) {
			co_await modifier->apply(this->site, -1);
		}

		const metternich::modifier<const domain> *domain_modifier = construction_type->get_level_domain_modifier(old_level.to_int());
		if (domain_modifier != nullptr) {
			co_await domain_modifier->apply(this->get_owner(), -1);
		}
	}

	if (level == 0) {
		this->construction_levels.erase(construction_type);
	} else {
		this->construction_levels[construction_type] = level;
	}

	if (this->get_owner() != nullptr) {
		const modifier<const metternich::site> *modifier = construction_type->get_level_modifier(level.to_int());
		if (modifier != nullptr) {
			co_await modifier->apply(this->site, 1);
		}

		const metternich::modifier<const domain> *domain_modifier = construction_type->get_level_domain_modifier(level.to_int());
		if (domain_modifier != nullptr) {
			co_await domain_modifier->apply(this->get_owner(), 1);
		}
	}

	if (game::get()->is_running()) {
		emit construction_levels_changed();

		if (construction_type == holding_defines::get()->get_fortification_construction_type()) {
			emit fortification_level_changed();
		}
	}
}

data_entry_map<construction_type, centesimal_int> site_game_data::get_building_construction_level_changes(const building_type *building, const building_slot_type *building_slot_type) const
{
	assert_throw(building == nullptr || building->get_slot_type() == building_slot_type);

	data_entry_map<construction_type, centesimal_int> construction_level_changes;

	const building_slot *building_slot = this->get_building_slot(building_slot_type);
	if (building_slot == nullptr) {
		return construction_level_changes;
	}

	if (building != nullptr) {
		construction_level_changes = building->get_construction_levels();
	}

	if (building_slot->get_building() != nullptr) {
		for (const auto &[construction_type, construction_level] : building_slot->get_building()->get_construction_levels()) {
			construction_level_changes[construction_type] -= construction_level;
		}
	}

	return construction_level_changes;
}

centesimal_int site_game_data::get_building_construction_level_change(const construction_type *construction_type, const building_type *building) const
{
	assert_throw(building != nullptr);

	const building_slot *building_slot = this->get_building_slot(building->get_slot_type());
	if (building_slot == nullptr) {
		return centesimal_int(0);
	}

	centesimal_int construction_level_change = building != nullptr ? building->get_construction_level(construction_type) : centesimal_int(0);

	if (building_slot->get_building() != nullptr) {
		construction_level_change -= building_slot->get_building()->get_construction_level(construction_type);
	}

	return construction_level_change;
}

void site_game_data::update_holding_type_name()
{
	std::string name;

	const metternich::holding_type *holding_type = this->get_holding_type();
	if (this->get_holding_type() == nullptr && this->is_ruin()) {
		holding_type = this->site->get_holding_type();
	}

	if (holding_type != nullptr) {
		name = holding_type->get_name();

		for (const auto &[conditional_name, conditions] : holding_type->get_conditional_names()) {
			assert_throw(conditions != nullptr);

			if (conditions->check(this->site, read_only_context(this->site))) {
				name = conditional_name;
				break;
			}
		}
	}

	if (name != this->get_holding_type_name()) {
		this->holding_type_name = name;
		emit holding_type_name_changed();
	}
}

bool site_game_data::is_built() const
{
	if (this->site->is_holding()) {
		return this->get_holding_type() != nullptr;
	}

	return false;
}

bool site_game_data::is_used() const
{
	return this->is_built() || this->is_ruin();
}

const resource *site_game_data::get_resource() const
{
	return this->site->get_map_data()->get_resource();
}

bool site_game_data::is_ruin() const
{
	if (this->is_built()) {
		return false;
	}

	return this->ruin_building_count > 0;
}

void site_game_data::change_ruin_building_count(const int change)
{
	if (change == 0) {
		return;
	}

	const bool was_ruin = this->is_ruin();

	this->ruin_building_count += change;

	const bool is_ruin = this->is_ruin();

	if (game::get()->is_running() && was_ruin != is_ruin) {
		emit ruin_changed();

		if (this->get_province() != nullptr) {
			emit this->get_province()->get_game_data()->ruin_sites_changed();
		}
	}
}

const icon *site_game_data::get_icon() const
{
	if (this->get_holding_type() != nullptr) {
		return this->get_holding_type()->get_icon();
	}

	if (this->is_ruin()) {
		if (this->site->get_holding_type()->get_ruin_icon() != nullptr) {
			return this->site->get_holding_type()->get_ruin_icon();
		} else {
			return this->site->get_holding_type()->get_icon();
		}
	}

	return nullptr;
}

const portrait *site_game_data::get_portrait() const
{
	if (this->get_holding_type() != nullptr) {
		return this->get_holding_type()->get_portrait();
	}

	if (this->is_ruin()) {
		if (this->site->get_holding_type()->get_ruin_portrait() != nullptr) {
			return this->site->get_holding_type()->get_ruin_portrait();
		} else {
			return this->site->get_holding_type()->get_portrait();
		}
	}

	return nullptr;
}

QCoro::Task<void> site_game_data::check_routes()
{
	for (const route *route : this->site->get_routes()) {
		co_await route->get_game_data()->check_active();
	}
}

QVariantList site_game_data::get_features_qvariant_list() const
{
	return archimedes::container::to_qvariant_list(this->get_features());
}

const site_feature *site_game_data::get_resource_feature() const
{
	for (const site_feature *feature : this->get_features()) {
		if (feature->is_resource()) {
			return feature;
		}
	}

	return nullptr;
}

bool site_game_data::can_have_feature(const site_feature *feature) const
{
	if (!this->site->can_have_feature(feature)) {
		return false;
	}

	if (!feature->get_holding_types().empty()) {
		if (this->get_holding_type() == nullptr || !vector::contains(feature->get_holding_types(), this->get_holding_type())) {
			return false;
		}
	}

	/*
	if (!feature->get_terrain_types().empty()) {
		if (this->get_terrain() == nullptr) {
			return false;
		}

		if (!vector::contains(feature->get_terrain_types(), this->get_terrain())) {
			return false;
		}
	}
	*/

	if (feature->get_conditions() != nullptr && !feature->get_conditions()->check(this->site)) {
		return false;
	}

	return true;
}

QCoro::Task<void> site_game_data::add_feature(const site_feature *feature)
{
	assert_throw(!this->has_feature(feature));

	if (feature->is_resource()) {
		//if the feature is a resource one, remove any existing resource features (a site can have only one of those)
		const site_feature *existing_feature = this->get_resource_feature();
		if (existing_feature != nullptr) {
			co_await this->remove_feature(existing_feature);
		}
	}

	this->features.insert(feature);

	if (feature->get_modifier() != nullptr) {
		co_await feature->get_modifier()->apply(this->site);
	}

	if (feature->get_domain_modifier() != nullptr && this->get_owner() != nullptr && this->is_built()) {
		co_await feature->get_domain_modifier()->apply(this->get_owner());
	}

	co_await this->get_province()->get_game_data()->change_site_feature_count(feature, 1);

	if (game::get()->is_running()) {
		emit features_changed();
	}
}

QCoro::Task<void> site_game_data::remove_feature(const site_feature *feature)
{
	assert_throw(this->has_feature(feature));

	this->features.erase(feature);

	if (feature->get_modifier() != nullptr) {
		co_await feature->get_modifier()->remove(this->site);
	}

	if (feature->get_domain_modifier() != nullptr && this->get_owner() != nullptr && this->is_built()) {
		co_await feature->get_domain_modifier()->remove(this->get_owner());
	}

	co_await this->get_province()->get_game_data()->change_site_feature_count(feature, -1);

	if (game::get()->is_running()) {
		emit features_changed();
	}
}

QCoro::Task<void> site_game_data::check_features()
{
	//remove features that this site can no longer have
	const data_entry_set<site_feature> features = this->get_features();
	for (const site_feature *feature : features) {
		if (!this->can_have_feature(feature)) {
			co_await this->remove_feature(feature);
		}
	}

	//add features that this site can now have
	for (const site_feature *feature : this->site->get_features()) {
		if (!this->has_feature(feature) && this->can_have_feature(feature)) {
			co_await this->add_feature(feature);
		}
	}

	if (game::get()->is_running() && this->get_resource_feature() == nullptr && this->get_holding_type() != nullptr && this->get_holding_type()->has_resource()) {
		//if the site became eligible for having a resource during the course of a game, allow it to receive a resource from the resource counts of its province or region
		std::vector<const site_feature *> potential_resources;
		data_entry_map<site_feature, int> resource_counts = this->get_province()->get_game_data()->get_available_resource_counts();

		for (const region *region : this->get_province()->get_regions()) {
			const data_entry_map<site_feature, int> region_resource_counts = region->get_available_resource_counts();
			for (const auto &[resource, count] : region_resource_counts) {
				if (count > 0) {
					resource_counts[resource] = std::max(count, resource_counts[resource]);
				}
			}
		}

		for (const auto &[resource, count] : resource_counts) {
			if (count <= 0) {
				continue;
			}

			assert_throw(resource->is_resource());

			if (!this->can_have_feature(resource)) {
				continue;
			}

			for (int i = 0; i < count; ++i) {
				potential_resources.push_back(resource);
			}
		}

		if (!potential_resources.empty()) {
			const site_feature *resource = vector::get_random(potential_resources);
			co_await this->add_feature(resource);
		}
	}
}

QVariantList site_game_data::get_attribute_values_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_attribute_values());
}

int site_game_data::get_attribute_value(const site_attribute *attribute) const
{
	return archimedes::map::get_or_default(this->attribute_values, attribute);
}

QCoro::Task<void> site_game_data::change_attribute_value(const site_attribute *attribute, const int change)
{
	if (change == 0) {
		co_return;
	}

	const int old_value = this->get_attribute_value(attribute);

	const int new_value = (this->attribute_values[attribute] += change);

	if (new_value == 0) {
		this->attribute_values.erase(attribute);
	}

	if (change > 0) {
		for (int i = old_value + 1; i <= new_value; ++i) {
			const modifier<const metternich::site> *value_modifier = attribute->get_value_modifier(i);
			if (value_modifier != nullptr) {
				co_await value_modifier->apply(this->site);
			}
		}
	} else {
		for (int i = old_value; i > new_value; --i) {
			const modifier<const metternich::site> *value_modifier = attribute->get_value_modifier(i);
			if (value_modifier != nullptr) {
				co_await value_modifier->remove(this->site);
			}
		}
	}

	emit attribute_values_changed();
}

QCoro::Task<void> site_game_data::add_attribute_roll_result(const site_attribute *attribute, const dice &dice, const int roll_result)
{
	this->attribute_roll_results[attribute][dice].push_back(roll_result);
	co_await this->change_attribute_value(attribute, roll_result);
}

QCoro::Task<void> site_game_data::remove_attribute_roll_result(const site_attribute *attribute, const dice &dice)
{
	auto attribute_find_iterator = this->attribute_roll_results.find(attribute);
	assert_throw(attribute_find_iterator != this->attribute_roll_results.end());

	auto dice_find_iterator = attribute_find_iterator->second.find(dice);
	assert_throw(dice_find_iterator != attribute_find_iterator->second.end());

	std::vector<int> &roll_results = dice_find_iterator->second;
	assert_throw(!roll_results.empty());

	const int last_roll_result = roll_results.back();

	roll_results.pop_back();
	if (roll_results.empty()) {
		attribute_find_iterator->second.erase(dice_find_iterator);

		if (attribute_find_iterator->second.empty()) {
			this->attribute_roll_results.erase(attribute_find_iterator);
		}
	}

	co_await this->change_attribute_value(attribute, -last_roll_result);
}

bool site_game_data::do_attribute_check(const site_attribute *attribute, const int roll_modifier) const
{
	static constexpr dice check_dice(1, 20);

	const int roll_result = random::get()->roll_dice(check_dice);

	//there should always be at least a 5% chance of failure
	if (roll_result == check_dice.get_sides()) {
		//e.g. if a 20 is rolled for a d20 roll
		return false;
	}

	const int attribute_value = this->get_attribute_value(attribute);
	const int modified_attribute_value = attribute_value + roll_modifier;
	return roll_result <= modified_attribute_value;
}

int site_game_data::get_attribute_check_chance(const site_attribute *attribute, const int roll_modifier) const
{
	assert_throw(attribute != nullptr);

	static constexpr dice check_dice(1, 20);

	int chance = this->get_attribute_value(attribute);
	chance += roll_modifier;

	if (check_dice.get_sides() != 100) {
		chance *= 100;
		chance /= check_dice.get_sides();
	}

	chance = std::min(chance, 95);

	return chance;
}

QVariantList site_game_data::get_building_slots_qvariant_list() const
{
	std::vector<const building_slot *> building_slots;
	for (const qunique_ptr<building_slot> &building_slot : this->building_slots) {
		building_slots.push_back(building_slot.get());
	}

	return container::to_qvariant_list(building_slots);
}

void site_game_data::add_building_slot(qunique_ptr<building_slot> &&building_slot)
{
	this->building_slot_map[building_slot->get_type()] = building_slot.get();
	connect(building_slot.get(), &building_slot::items_changed, this, &site_game_data::item_slots_changed);
	this->building_slots.push_back(std::move(building_slot));
}

void site_game_data::initialize_building_slots()
{
	assert_throw(this->site->is_holding());

	//initialize building slots, placing them in random order
	std::vector<building_slot_type *> building_slot_types = building_slot_type::get_all();
	vector::shuffle(building_slot_types);

	for (const building_slot_type *building_slot_type : building_slot_types) {
		if (this->site->get_holding_type() != nullptr && building_slot_type->get_building_types_for_holding_type(this->site->get_holding_type()).empty()) {
			//if the site has a predefined holding type and building slot type has no buildings for that holding type, don't create it for the site
			continue;
		}

		this->add_building_slot(make_qunique<building_slot>(building_slot_type, this->site));
	}
}

building_slot *site_game_data::get_building_slot(const building_slot_type *slot_type) const
{
	return archimedes::map::get_or_default(this->building_slot_map, slot_type);
}

std::vector<const building_slot *> site_game_data::get_visible_building_slots() const
{
	std::vector<const building_slot *> visible_building_slots;
	std::map<const building_slot *, size_t> building_slots_indices;
	for (size_t i = 0; i < this->get_building_slots().size(); ++i) {
		const qunique_ptr<building_slot> &building_slot = this->get_building_slots().at(i);
		visible_building_slots.push_back(building_slot.get());
		building_slots_indices[building_slot.get()] = i;
	}

	std::erase_if(visible_building_slots, [](const building_slot *building_slot) {
		return !building_slot->is_available();
	});

	std::sort(visible_building_slots.begin(), visible_building_slots.end(), [&building_slots_indices](const building_slot *lhs, const building_slot *rhs) {
		if ((lhs->get_building() != nullptr) != (rhs->get_building() != nullptr)) {
			return lhs->get_building() != nullptr;
		}

		return building_slots_indices[lhs] < building_slots_indices[rhs];
	});

	return visible_building_slots;
}

QVariantList site_game_data::get_visible_building_slots_qvariant_list() const
{
	return container::to_qvariant_list(this->get_visible_building_slots());
}

const building_type *site_game_data::get_slot_building(const building_slot_type *slot_type) const
{
	const auto find_iterator = this->building_slot_map.find(slot_type);
	if (find_iterator != this->building_slot_map.end()) {
		return find_iterator->second->get_building();
	}

	return nullptr;
}

QCoro::Task<void> site_game_data::set_slot_building(const building_slot_type *slot_type, const building_type *building)
{
	if (building != nullptr) {
		assert_throw(building->get_slot_type() == slot_type);
	}

	const auto find_iterator = this->building_slot_map.find(slot_type);
	if (find_iterator != this->building_slot_map.end()) {
		co_await find_iterator->second->set_building(building);
		co_return;
	}

	assert_throw(false);
}

const building_type *site_game_data::get_building_class_type(const building_class *building_class) const
{
	const building_type *building_type = this->site->get_building_class_type(building_class);
	if (building_type != nullptr) {
		return building_type;
	}

	if (this->get_culture() == nullptr) {
		return nullptr;
	}

	return this->get_culture()->get_building_class_type(building_class);
}

bool site_game_data::has_building(const building_type *building) const
{
	return this->get_slot_building(building->get_slot_type()) == building;
}

bool site_game_data::has_building_or_better(const building_type *building) const
{
	if (this->has_building(building)) {
		return true;
	}

	for (const building_type *derived_building : building->get_derived_buildings()) {
		if (this->has_building_or_better(derived_building)) {
			return true;
		}
	}

	return false;
}

bool site_game_data::has_building_class(const building_class *building_class) const
{
	const building_type *building = this->get_slot_building(building_class->get_slot_type());

	if (building == nullptr) {
		return false;
	}

	return building->get_building_class() == building_class;
}

bool site_game_data::has_building_class_or_better(const building_class *building_class) const
{
	const building_type *slot_building = this->get_slot_building(building_class->get_slot_type());

	while (slot_building != nullptr) {
		if (slot_building->get_building_class() == building_class) {
			return true;
		}

		slot_building = slot_building->get_base_building();
	}

	return false;
}

bool site_game_data::can_gain_building(const building_type *building) const
{
	const building_slot *building_slot = this->get_building_slot(building->get_slot_type());
	if (building_slot == nullptr) {
		return false;
	}

	return building_slot->can_gain_building(building);
}

bool site_game_data::can_gain_building_class(const building_class *building_class) const
{
	const building_type *building = this->get_building_class_type(building_class);

	if (building == nullptr) {
		return false;
	}

	return this->can_gain_building(building);
}

QCoro::Task<void> site_game_data::add_building(const building_type *building)
{
	if (this->has_building_or_better(building)) {
		co_return;
	}

	building_slot *building_slot = this->get_building_slot(building->get_slot_type());
	assert_throw(building_slot != nullptr);
	co_await building_slot->set_building(building);
}

QCoro::Task<void> site_game_data::add_building_with_prerequisites(const building_type *building)
{
	assert_throw(building != nullptr);

	if (building->get_min_holding_level() > 0 && building->get_min_holding_level() > this->get_holding_level().to_int()) {
		co_await this->set_holding_level_from_buildings(building->get_min_holding_level());
	}

	for (const building_type *required_building : building->get_required_buildings()) {
		if (this->has_building_or_better(required_building)) {
			continue;
		}

		co_await this->add_building_with_prerequisites(required_building);
	}

	if (building->get_required_technology() != nullptr && this->get_province() != nullptr) {
		co_await this->get_province()->get_game_data()->add_technology_with_prerequisites(building->get_required_technology());
	}

	co_await this->add_building(building);
}

QCoro::Task<void> site_game_data::remove_building(const building_type *building)
{
	if (!this->has_building(building)) {
		co_return;
	}

	building_slot *building_slot = this->get_building_slot(building->get_slot_type());
	assert_throw(building_slot != nullptr);
	assert_throw(building_slot->get_building() == building);
	co_await building_slot->set_building(nullptr);
}

QCoro::Task<void> site_game_data::clear_buildings()
{
	for (const qunique_ptr<building_slot> &building_slot : this->building_slots) {
		co_await building_slot->set_wonder(nullptr);
		co_await building_slot->set_building(nullptr);
	}
}

QCoro::Task<void> site_game_data::check_building_conditions()
{
	assert_throw(this->site->is_holding());

	for (const qunique_ptr<building_slot> &building_slot : this->building_slots) {
		const building_type *building = building_slot->get_building();

		if (building == nullptr) {
			continue;
		}

		const building_type *old_building = building;
		const int building_level = building->get_level();

		const wonder *wonder = building_slot->get_wonder();
		if (wonder != nullptr && !building_slot->can_have_wonder(wonder)) {
			co_await building_slot->set_wonder(nullptr);
		}

		//if the building fails its conditions, try to replace it with one of its required buildings, if valid
		while (building != nullptr) {
			if (building_slot->can_maintain_building(building)) {
				break;
			}

			building = building->get_base_building();
		}

		//try to place a building of equivalent level for the same slot which has its conditions fulfilled
		if (building == nullptr) {
			std::vector<const building_type *> potential_buildings;

			for (const building_type *slot_building : building_slot->get_type()->get_building_types_for_holding_type(this->get_holding_type())) {
				if (slot_building->is_ruin()) {
					continue;
				}

				if (slot_building->get_base_building() != nullptr) {
					continue;
				}

				if (!building_slot->can_maintain_building(slot_building)) {
					continue;
				}

				potential_buildings.push_back(slot_building);
			}

			if (!potential_buildings.empty()) {
				building = vector::get_random(potential_buildings);
			}
		}

		if (building != nullptr) {
			while (building->get_holding_level() < old_building->get_holding_level() || building->get_total_construction_level() < old_building->get_total_construction_level() || building->get_level() < building_level) {
				std::vector<const building_type *> potential_buildings;

				for (const building_type *derived_building : building->get_derived_buildings()) {
					if (!building_slot->can_maintain_building(derived_building)) {
						continue;
					}

					//ignore buildings with higher holding level than the target
					if (derived_building->get_holding_level() > old_building->get_holding_level()) {
						continue;
					}

					//ignore buildings with higher total construction level than the target, but only if the holding level target is already fulfilled
					if (derived_building->get_total_construction_level() > old_building->get_total_construction_level() && derived_building->get_holding_level() == old_building->get_holding_level()) {
						continue;
					}

					potential_buildings.push_back(derived_building);
				}

				if (potential_buildings.empty()) {
					break;
				}

				building = vector::get_random(potential_buildings);
			}
		}

		if (building != building_slot->get_building()) {
			co_await building_slot->set_building(building);
		}
	}
}

QCoro::Task<void> site_game_data::check_free_buildings()
{
	assert_throw(this->site->is_holding());

	const domain *owner = this->get_owner();
	if (owner == nullptr) {
		co_return;
	}

	if (this->get_culture() == nullptr) {
		co_return;
	}

	const domain_game_data *owner_game_data = owner->get_game_data();

	bool changed = false;

	for (const auto &[building_class, count] : owner_game_data->get_free_building_class_counts()) {
		assert_throw(count > 0);

		const building_type *building = this->get_building_class_type(building_class);

		if (building == nullptr) {
			continue;
		}

		if (co_await this->check_free_building(building)) {
			changed = true;
		}
	}

	if (this->is_capital()) {
		for (const building_type *building : building_type::get_all()) {
			if (!building->is_free_in_capital()) {
				continue;
			}

			if (co_await this->check_free_building(building)) {
				changed = true;
			}
		}
	}

	if (changed) {
		//check free buildings again, as the addition of a free building might have caused the requirements of others to be fulfilled
		co_await this->check_free_buildings();
	}
}

bool site_game_data::can_gain_free_building(const building_type *building, const bool check_required_buildings, const bool check_required_technologies) const
{
	if (building != this->get_building_class_type(building->get_building_class())) {
		return false;
	}

	if (this->has_building_or_better(building)) {
		return false;
	}

	building_slot *building_slot = this->get_building_slot(building->get_slot_type());

	if (building_slot == nullptr) {
		return false;
	}

	if (!building_slot->can_gain_building(building)) {
		return false;
	}

	if (building->get_base_building() != nullptr && building_slot->get_building() != building->get_base_building()) {
		return false;
	}

	if (check_required_buildings) {
		for (const building_type *required_building : building->get_required_buildings()) {
			if (!this->has_building_or_better(required_building)) {
				return false;
			}
		}
	}

	if (check_required_technologies) {
		if (building->get_required_technology() != nullptr && (this->get_owner() == nullptr || !this->get_owner()->get_technology()->has_technology(building->get_required_technology()))) {
			return false;
		}
	}

	if (building->get_build_conditions() != nullptr) {
		if (!building->get_build_conditions()->check(this->site, read_only_context(this->site))) {
			return false;
		}
	}

	return true;
}

QCoro::Task<bool> site_game_data::check_free_building(const building_type *building)
{
	if (!this->can_gain_free_building(building, true, true)) {
		co_return false;
	}

	building_slot *building_slot = this->get_building_slot(building->get_slot_type());
	assert_throw(building_slot != nullptr);
	co_await building_slot->set_building(building);

	co_return true;
}

QCoro::Task<void> site_game_data::on_holding_built(const int multiplier)
{
	this->get_province()->get_game_data()->change_holding_count(multiplier);

	if (this->get_owner() != nullptr) {
		co_await this->get_owner()->get_game_data()->change_holding_count(multiplier);

		for (const site_feature *feature : this->get_features()) {
			if (feature->get_domain_modifier() != nullptr) {
				co_await feature->get_domain_modifier()->apply(this->get_owner(), multiplier);
			}
		}

		for (const auto &[attribute, value] : this->get_owner()->get_game_data()->get_site_attribute_values()) {
			co_await this->change_attribute_value(attribute, value * multiplier);
		}

		for (const qunique_ptr<building_slot> &building_slot : this->building_slots) {
			if (building_slot->get_building() != nullptr) {
				co_await this->get_owner()->get_game_data()->change_holding_building_count(building_slot->get_building(), multiplier);

				const commodity_map<int> &building_commodity_bonuses = this->get_owner()->get_economy()->get_building_commodity_bonuses(building_slot->get_building());
				for (const auto &[commodity, bonus] : building_commodity_bonuses) {
					this->change_base_commodity_output(commodity, decimillesimal_int(bonus) * multiplier);
				}
			}
		}
	}

	if (this->get_province() != nullptr) {
		for (const auto &[commodity, bonus] : defines::get()->get_holding_commodity_bonuses()) {
			this->change_base_commodity_output(commodity, decimillesimal_int(bonus) * multiplier);
		}

		if (this->site->get_map_data()->has_river()) {
			for (const auto &[commodity, bonus] : defines::get()->get_river_holding_commodity_bonuses()) {
				this->change_base_commodity_output(commodity, decimillesimal_int(bonus) * multiplier);
			}
		}

		if (this->get_owner() != nullptr) {
			for (const auto &[commodity, bonus] : this->get_owner()->get_economy()->get_holding_commodity_bonuses()) {
				this->change_base_commodity_output(commodity, decimillesimal_int(bonus) * multiplier);
			}
		}
	}
}

QCoro::Task<void> site_game_data::on_building_gained(const building_type *building, const int multiplier)
{
	assert_throw(building != nullptr);
	assert_throw(multiplier != 0);
	assert_throw(this->get_province() != nullptr);

	if (this->get_owner() != nullptr && this->is_built()) {
		domain_game_data *domain_game_data = this->get_owner()->get_game_data();
		domain_economy *domain_economy = this->get_owner()->get_economy();
		co_await domain_game_data->change_holding_building_count(building, multiplier);

		const commodity_map<int> &building_commodity_bonuses = domain_economy->get_building_commodity_bonuses(building);
		for (const auto &[commodity, bonus] : building_commodity_bonuses) {
			this->change_base_commodity_output(commodity, decimillesimal_int(bonus) * multiplier);
		}
	}

	if (building->get_province_modifier() != nullptr) {
		co_await building->get_province_modifier()->apply(this->get_province(), multiplier);
	}

	if (building->get_modifier() != nullptr) {
		co_await building->get_modifier()->apply(this->site, multiplier);
	}

	if (multiplier > 0 && building->get_effects() != nullptr) {
		context effects_ctx(this->site);
		co_await building->get_effects()->do_effects(this->site, effects_ctx);
	}
}

QCoro::Task<void> site_game_data::on_wonder_gained(const wonder *wonder, const int multiplier)
{
	assert_throw(wonder != nullptr);
	assert_throw(multiplier != 0);

	if (this->get_owner() != nullptr) {
		co_await this->get_owner()->get_game_data()->on_wonder_gained(wonder, multiplier);
	}

	if (wonder->get_province_modifier() != nullptr) {
		co_await wonder->get_province_modifier()->apply(this->get_province(), multiplier);
	}
}

std::vector<building_item_slot *> site_game_data::get_item_slots() const
{
	std::vector<building_item_slot *> item_slots;

	for (const qunique_ptr<building_slot> &building_slot : this->building_slots) {
		if (building_slot->get_building() == nullptr) {
			continue;
		}

		for (const qunique_ptr<building_item_slot> &item_slot : building_slot->get_item_slots()) {
			item_slots.push_back(item_slot.get());
		}
	}

	return item_slots;
}

QVariantList site_game_data::get_item_slots_qvariant_list() const
{
	const std::map<item_key, std::vector<building_item_slot *>> item_slot_map = building_item_slot::item_slots_to_map(this->get_item_slots());

	QVariantList qvariant_list;

	for (const auto &[item_key, item_slots] : item_slot_map) {
		QVariantMap qvariant_map;

		qvariant_map["key"] = item_key.to_qvariant_map();
		qvariant_map["value"] = container::to_qvariant_list(item_slots);

		qvariant_list.push_back(std::move(qvariant_map));
	}

	return qvariant_list;
}

bool site_game_data::has_technology(const technology *technology) const
{
	assert_throw(this->get_province() != nullptr);
	return this->get_province()->get_game_data()->has_technology(technology);
}

QCoro::Task<void> site_game_data::apply_modifier(const modifier<const metternich::site> *modifier, const int multiplier)
{
	assert_throw(modifier != nullptr);

	co_await modifier->apply(this->site, multiplier);
}

bool site_game_data::can_have_population() const
{
	return this->site->is_holding() || this->site->get_type() == site_type::resource || (this->site->get_type() == site_type::celestial_body && this->get_resource() != nullptr);
}

bool site_game_data::can_have_population_type(const population_type *type) const
{
	assert_throw(this->can_have_population());
	assert_throw(this->is_built());

	if (this->site->is_holding()) {
		return this->get_holding_type()->can_have_population_type(type);
	}

	return false;
}

QVariantList site_game_data::get_population_units_qvariant_list() const
{
	return container::to_qvariant_list(this->get_population_units());
}

QCoro::Task<void> site_game_data::add_population_unit(qunique_ptr<population_unit> &&population_unit, const bool change_input_storage)
{
	co_await this->get_population()->on_population_unit_gained(population_unit.get());

	if (population_unit->get_employment_type() != nullptr) {
		this->change_employment_size(population_unit->get_employment_type(), population_unit->get_size());
		co_await this->change_effective_employment_size(population_unit->get_employment_type(), population_unit->get_effective_employment_size(), change_input_storage);
	}

	this->population_units.push_back(std::move(population_unit));

	if (this->is_capital()) {
		//recalculate commodity outputs, because there could be a capital commodity population bonus
		this->calculate_commodity_outputs();
	}

	if (game::get()->is_running()) {
		emit population_units_changed();
	}
}

QCoro::Task<qunique_ptr<population_unit>> site_game_data::pop_population_unit(population_unit *population_unit, const bool change_input_storage)
{
	for (size_t i = 0; i < this->population_units.size();) {
		if (this->population_units[i].get() == population_unit) {
			qunique_ptr<metternich::population_unit> population_unit_unique_ptr = std::move(this->population_units[i]);
			this->population_units.erase(this->population_units.begin() + i);

			if (population_unit->get_employment_type() != nullptr) {
				this->change_employment_size(population_unit->get_employment_type(), -population_unit->get_size());
				co_await this->change_effective_employment_size(population_unit->get_employment_type(), -population_unit->get_effective_employment_size(), change_input_storage);
			}

			population_unit->get_province()->get_game_data()->remove_population_unit(population_unit);
			population_unit->set_site(nullptr);

			co_await this->get_population()->on_population_unit_lost(population_unit);

			if (this->is_capital()) {
				//recalculate commodity outputs, because there could be a capital commodity population bonus
				this->calculate_commodity_outputs();
			}

			if (game::get()->is_running()) {
				emit population_units_changed();
			}

			co_return population_unit_unique_ptr;
		} else {
			++i;
		}
	}

	assert_throw(false);

	co_return nullptr;
}

void site_game_data::clear_population_units()
{
	this->population_units.clear();
}

QCoro::Task<void> site_game_data::create_population_unit(const population_type *type, const metternich::culture *culture, const metternich::religion *religion, const phenotype *phenotype, const employment_type *employment_type, const int64_t size, const population_unit_percentages &percentages, const decimillesimal_int &wealth, const bool change_input_storage)
{
	assert_throw(type != nullptr);
	assert_throw(type->is_enabled());
	assert_throw(this->can_have_population());
	assert_throw(this->is_built());
	assert_throw(this->can_have_population_type(type));

	auto population_unit = make_qunique<metternich::population_unit>(type, culture, religion, phenotype, employment_type, size, percentages, this->site);
	population_unit->change_wealth(wealth);
	this->get_province()->get_game_data()->add_population_unit(population_unit.get());

	co_await this->add_population_unit(std::move(population_unit), change_input_storage);
}

population_unit *site_game_data::get_population_unit(const population_type *type, const metternich::culture *culture, const metternich::religion *religion, const phenotype *phenotype, const employment_type *employment_type) const
{
	for (const auto &population_unit : this->get_population_units()) {
		if (population_unit->get_type() == type && population_unit->get_culture() == culture && population_unit->get_religion() == religion && population_unit->get_phenotype() == phenotype && population_unit->get_employment_type() == employment_type) {
			return population_unit.get();
		}
	}

	return nullptr;
}

QCoro::Task<void> site_game_data::change_population(const population_type *type, const metternich::culture *culture, const metternich::religion *religion, const phenotype *phenotype, const employment_type *employment_type, const int64_t size_change, const population_unit_percentages &percentages, const decimillesimal_int &wealth, const bool change_input_storage)
{
	population_unit *existing_population_unit = this->get_population_unit(type, culture, religion, phenotype, employment_type);
	if (existing_population_unit != nullptr) {
		existing_population_unit->change_wealth(wealth);
		co_await existing_population_unit->change_size(size_change, percentages, change_input_storage);
		if (existing_population_unit->get_size() == 0) {
			co_await this->pop_population_unit(existing_population_unit, change_input_storage);
		}
		co_return;
	}

	assert_throw(size_change >= 0);

	if (size_change > 0) {
		co_await this->create_population_unit(type, culture, religion, phenotype, employment_type, size_change, percentages, wealth, change_input_storage);
	}
}

QCoro::Task<void> site_game_data::on_population_type_size_changed(const population_type *population_type, const int64_t change)
{
	if (population_type->get_output_commodity() != nullptr) {
		const int64_t new_population_type_size = this->get_population()->get_type_size(population_type);
		const int64_t old_population_type_size = new_population_type_size - change;
		const decimillesimal_int old_output = population_type->get_output_value() * old_population_type_size * (100 + population_type->get_output_modifier()) / 100;
		const decimillesimal_int new_output = population_type->get_output_value() * new_population_type_size * (100 + population_type->get_output_modifier()) / 100;
		const decimillesimal_int output_change = new_output - old_output;

		this->change_base_commodity_output(population_type->get_output_commodity(), output_change);
	}

	co_return;
}

const population_class *site_game_data::get_default_population_class() const
{
	assert_throw(this->can_have_population());
	assert_throw(this->is_built());

	if (this->get_owner() != nullptr) {
		return this->get_owner()->get_game_data()->get_default_population_class();
	}

	return population_defines::get()->get_default_population_class();
}

const population_type *site_game_data::get_default_population_type() const
{
	assert_throw(this->get_culture() != nullptr);
	return this->get_culture()->get_population_class_type(this->get_default_population_class());
}

void site_game_data::set_population_capacity_level(const decimillesimal_int &capacity_level)
{
	if (capacity_level == this->get_population_capacity_level()) {
		return;
	}

	this->change_population_capacity(-(this->get_population_capacity_level() * population_defines::get()->get_base_population_size()).to_int64());

	this->population_capacity_level = capacity_level;

	this->change_population_capacity((this->get_population_capacity_level() * population_defines::get()->get_base_population_size()).to_int64());
}

void site_game_data::set_base_population_capacity(const int64_t capacity)
{
	if (capacity == this->get_base_population_capacity()) {
		return;
	}

	this->change_population_capacity(-(this->get_base_population_capacity() * (centesimal_int(100) + this->get_population_capacity_modifier()) / 100).to_int64());

	this->base_population_capacity = capacity;

	this->change_population_capacity((this->get_base_population_capacity() * (centesimal_int(100) + this->get_population_capacity_modifier()) / 100).to_int64());
}

void site_game_data::set_population_capacity_modifier(const centesimal_int &modifier)
{
	if (modifier == this->get_population_capacity_modifier()) {
		return;
	}

	this->change_population_capacity(-(this->get_base_population_capacity() * (centesimal_int(100) + this->get_population_capacity_modifier()) / 100).to_int64());

	this->population_capacity_modifier = modifier;

	this->change_population_capacity((this->get_base_population_capacity() * (centesimal_int(100) + this->get_population_capacity_modifier()) / 100).to_int64());
}

void site_game_data::set_population_capacity(const int64_t capacity)
{
	if (capacity == this->get_population_capacity()) {
		return;
	}

	this->population_capacity = capacity;

	if (game::get()->is_running()) {
		emit population_capacity_changed();
	}
}

int64_t site_game_data::get_available_population_capacity() const
{
	const int64_t available_capacity = this->get_population_capacity() - this->get_population()->get_size();
	return std::max(0ll, available_capacity);
}

void site_game_data::set_free_food_consumption(const decimillesimal_int &free_consumption)
{
	if (free_consumption == this->get_free_food_consumption()) {
		return;
	}

	this->free_food_consumption = free_consumption;
}

std::map<food_type, decimillesimal_int> site_game_data::get_food_consumption() const
{
	std::map<food_type, decimillesimal_int> food_consumption;

	decimillesimal_int remaining_free_food_consumption = this->get_free_food_consumption();

	for (const auto &population_unit : this->get_population_units()) {
		decimillesimal_int unit_total_food_consumption;
		std::map<metternich::food_type, decimillesimal_int> unit_food_consumption = population_unit->get_food_consumption_after_free_consumption(unit_total_food_consumption, &remaining_free_food_consumption);

		if (unit_food_consumption.empty()) {
			continue;
		}

		for (const auto &[food_type, unit_consumption] : unit_food_consumption) {
			food_consumption[food_type] += unit_consumption;
		}
	}

	return food_consumption;
}

decimillesimal_int site_game_data::get_population_growth_rate() const
{
	//not entirely accurate, but a good enough approximation
	return this->get_quarterly_population_growth_rate() * game::get()->get_current_quarters_per_turn();
}

decimillesimal_int site_game_data::get_effective_population_growth_rate() const
{
	//get the effective population growth rate, i.e. the actual population growth rate for each population unit, then averaged according to population size
	//this is necessary since specific population units might have a different population growth rate, e.g. because of starvation

	decimillesimal_int population_growth_rate;

	for (const auto &population_unit : this->get_population_units()) {
		population_growth_rate += population_unit->get_population_growth_rate() * population_unit->get_size();
	}

	if (this->get_population()->get_size() > 0) {
		population_growth_rate /= this->get_population()->get_size();
	}

	return population_growth_rate;
}

void site_game_data::set_quarterly_population_growth_rate(const decimillesimal_int &population_growth_rate)
{
	if (population_growth_rate == this->get_quarterly_population_growth_rate()) {
		return;
	}

	this->quarterly_population_growth_rate = population_growth_rate;

	if (game::get()->is_running()) {
		emit population_growth_rate_changed();
	}
}

QCoro::Task<void> site_game_data::do_population_growth()
{
	//copy the population units vector since it might be modified by population growth
	std::vector<population_unit *> population_units;
	for (const qunique_ptr<population_unit> &population_unit : this->get_population_units()) {
		population_units.push_back(population_unit.get());
	}

	for (population_unit *population_unit : population_units) {
		const decimillesimal_int population_growth_rate = population_unit->get_population_growth_rate();

		if (population_growth_rate == 0) {
			continue;
		}

		int64_t population_growth_size = (population_unit->get_size() * population_growth_rate / 100).to_int64();

		if (population_growth_rate > 0) {
			population_growth_size = std::max(population_growth_size, 1ll);
			population_growth_size = std::min(population_growth_size, this->get_available_population_capacity());
		} else if (population_growth_rate < 0) {
			population_growth_size = std::min(population_growth_size, -1ll);

			//don't remove more population than there is available
			population_growth_size = std::max(population_growth_size, -population_unit->get_size());
		}

		if (population_growth_size == 0) {
			continue;
		}

		co_await this->change_population(population_unit->get_type(), population_unit->get_culture(), population_unit->get_religion(), population_unit->get_phenotype(), population_growth_size > 0 ? nullptr : population_unit->get_employment_type(), population_growth_size, population_unit->get_percentages(), decimillesimal_int(0), true);
	}
}

int64_t site_game_data::get_employment_size(const employment_type *employment_type) const
{
	return archimedes::map::get_or_default(this->employment_sizes, employment_type);
}

void site_game_data::change_employment_size(const employment_type *employment_type, const int64_t change)
{
	assert_throw(employment_type != nullptr);

	const int64_t size = (this->employment_sizes[employment_type] += change);

	assert_throw(size >= 0);
	if (change > 0) {
		assert_throw(this->get_available_employment_capacity(employment_type->get_capacity_type()) >= 0);
	}

	if (size == 0) {
		this->employment_sizes.erase(employment_type);
	}
}

int64_t site_game_data::get_effective_employment_size(const employment_type *employment_type) const
{
	return archimedes::map::get_or_default(this->effective_employment_sizes, employment_type);
}

QCoro::Task<void> site_game_data::change_effective_employment_size(const employment_type *employment_type, const int64_t change, const bool change_input_storage)
{
	assert_throw(employment_type != nullptr);

	const int64_t old_size = this->get_effective_employment_size(employment_type);

	const int64_t size = (this->effective_employment_sizes[employment_type] += change);

	assert_throw(size >= 0);

	if (size == 0) {
		this->effective_employment_sizes.erase(employment_type);
	}

	if (old_size > 0) {
		if (employment_type->get_modifier() != nullptr) {
			co_await employment_type->get_modifier()->apply(this->site, -(decimillesimal_int(old_size) / employment_type->get_base_employment_size()));
		}

		if (employment_type->get_domain_modifier() != nullptr && this->get_owner() != nullptr) {
			co_await employment_type->get_domain_modifier()->apply(this->get_owner(), -(decimillesimal_int(old_size) / employment_type->get_base_employment_size()));
		}
	}

	if (this->get_owner() != nullptr) {
		const int throughput_modifier = employment_type->get_output_commodity() ? this->get_total_commodity_throughput_modifier(employment_type->get_output_commodity()) : 0;
		for (const auto &[commodity, input] : employment_type->get_input_commodities()) {
			const decimillesimal_int input_change = employment_type->get_input_for_employment_size(commodity, size, throughput_modifier) - employment_type->get_input_for_employment_size(commodity, old_size, throughput_modifier);
			if (input_change == 0) {
				continue;
			}

			if (change_input_storage) {
				assert_throw(this->get_owner()->get_economy()->can_change_commodity_input(commodity, input_change));
			}

			this->get_owner()->get_economy()->change_commodity_input(commodity, decimillesimal_int(input_change), change_input_storage);
		}
	}

	if (size > 0) {
		if (employment_type->get_modifier() != nullptr) {
			co_await employment_type->get_modifier()->apply(this->site, decimillesimal_int(size) / employment_type->get_base_employment_size());
		}

		if (employment_type->get_domain_modifier() != nullptr && this->get_owner() != nullptr) {
			co_await employment_type->get_domain_modifier()->apply(this->get_owner(), decimillesimal_int(size) / employment_type->get_base_employment_size());
		}
	}

	if (employment_type->get_output_commodity() != nullptr) {
		this->calculate_commodity_outputs();
	}
}

int64_t site_game_data::get_base_employment_capacity(const employment_capacity_type *capacity_type) const
{
	return archimedes::map::get_or_default(this->base_employment_capacities, capacity_type);
}

void site_game_data::set_base_employment_capacity(const employment_capacity_type *capacity_type, const int64_t capacity)
{
	assert_throw(capacity_type != nullptr);

	if (capacity == this->get_base_employment_capacity(capacity_type)) {
		return;
	}

	assert_throw(capacity >= 0);

	if (capacity == 0) {
		this->base_employment_capacities.erase(capacity_type);
	} else {
		this->base_employment_capacities[capacity_type] = capacity;
	}

	this->calculate_employment_capacity(capacity_type);
}

int64_t site_game_data::get_employment_capacity_modifier(const employment_capacity_type *capacity_type) const
{
	return archimedes::map::get_or_default(this->employment_capacity_modifiers, capacity_type);
}

void site_game_data::set_employment_capacity_modifier(const employment_capacity_type *capacity_type, const int64_t modifier)
{
	assert_throw(capacity_type != nullptr);

	if (modifier == this->get_employment_capacity_modifier(capacity_type)) {
		return;
	}

	if (modifier == 0) {
		this->employment_capacity_modifiers.erase(capacity_type);
	} else {
		this->employment_capacity_modifiers[capacity_type] = modifier;
	}

	this->calculate_employment_capacity(capacity_type);
}

int64_t site_game_data::get_employment_capacity(const employment_capacity_type *capacity_type) const
{
	return archimedes::map::get_or_default(this->employment_capacities, capacity_type);
}

void site_game_data::set_employment_capacity(const employment_capacity_type *capacity_type, const int64_t capacity)
{
	assert_throw(capacity_type != nullptr);

	if (capacity == this->get_employment_capacity(capacity_type)) {
		return;
	}

	assert_throw(capacity >= 0);

	if (capacity == 0) {
		this->employment_capacities.erase(capacity_type);
	} else {
		this->employment_capacities[capacity_type] = capacity;
	}
}

void site_game_data::calculate_employment_capacity(const employment_capacity_type *capacity_type)
{
	int64_t capacity = this->get_base_employment_capacity(capacity_type);
	
	int64_t employment_capacity_modifier = this->get_employment_capacity_modifier(capacity_type);
	employment_capacity_modifier += this->get_province()->get_game_data()->get_employment_capacity_modifier(capacity_type);
	if (employment_capacity_modifier != 0) {
		capacity *= 100 + employment_capacity_modifier;
		capacity /= 100;
	}
	
	this->set_employment_capacity(capacity_type, capacity);
}

int64_t site_game_data::get_available_employment_capacity(const employment_capacity_type *capacity_type) const
{
	assert_throw(capacity_type != nullptr);

	int64_t available_capacity = this->get_employment_capacity(capacity_type);

	for (const employment_type *capacity_employment_type : capacity_type->get_employment_types()) {
		available_capacity -= this->get_employment_size(capacity_employment_type);
	}

	return available_capacity;
}

int64_t site_game_data::get_available_employment_input_capacity(const employment_type *employment_type) const
{
	int64_t input_capacity = std::numeric_limits<int64_t>::max();

	for (const auto &[commodity, input] : employment_type->get_input_commodities()) {
		if (this->get_owner() == nullptr) {
			return 0;
		}

		const int throughput_modifier = employment_type->get_output_commodity() ? this->get_total_commodity_throughput_modifier(employment_type->get_output_commodity()) : 0;
		input_capacity = std::min(input_capacity, employment_type->get_employment_size_for_input(commodity, this->get_owner()->get_economy()->get_stored_commodity(commodity), throughput_modifier));
	}

	return input_capacity;
}

QCoro::Task<void> site_game_data::decrease_employment(const employment_type *employment_type, int64_t decrease, const bool change_input_storage, const bool decrease_effective)
{
	std::vector<population_unit *> population_units;
	for (const auto &population_unit : this->get_population_units()) {
		if (population_unit->get_employment_type() == employment_type) {
			population_units.push_back(population_unit.get());
		}
	}

	//prefer unemploying population units with lower throughput
	std::stable_sort(population_units.begin(), population_units.end(), [employment_type](const population_unit *lhs, const population_unit *rhs) {
		return lhs->get_throughput_modifier(employment_type, lhs->get_type()) < rhs->get_throughput_modifier(employment_type, rhs->get_type());
	});

	for (population_unit *population_unit : population_units) {
		if (decrease_effective && population_unit->get_effective_employment_size() == 0) {
			continue;
		}

		const int64_t unemployment_size = std::min(decrease_effective ? population_unit->get_employment_size_from_effective_size(employment_type, decrease, population_unit->get_type(), population_unit->get_sick_and_starving_percent(), true) : decrease, population_unit->get_size());
		const int64_t effective_unemployment_size = population_unit->get_effective_employment_size(employment_type, unemployment_size, population_unit->get_type(), population_unit->get_sick_and_starving_percent());
		const decimillesimal_int lost_wealth = population_unit->get_wealth() * unemployment_size / population_unit->get_size();

		co_await this->change_population(population_unit->get_type(), population_unit->get_culture(), population_unit->get_religion(), population_unit->get_phenotype(), nullptr, unemployment_size, population_unit->get_percentages(), lost_wealth, change_input_storage);

		co_await this->change_population(population_unit->get_type(), population_unit->get_culture(), population_unit->get_religion(), population_unit->get_phenotype(), employment_type, -unemployment_size, population_unit->get_percentages(), -lost_wealth, change_input_storage);

		decrease -= decrease_effective ? effective_unemployment_size : unemployment_size;
		if (decrease <= 0) {
			break;
		}
	}

	if (decrease_effective) {
		assert_throw(decrease <= 0);
	} else {
		assert_throw(decrease == 0);
	}
}

QCoro::Task<void> site_game_data::check_employment()
{
	co_await this->check_employment_capacities_overflow();

	std::vector<population_unit *> unemployed_population_units;
	for (const auto &population_unit : this->get_population_units()) {
		if (population_unit->get_employment_type() == nullptr) {
			unemployed_population_units.push_back(population_unit.get());
		}
	}

	for (const auto &[capacity_type, employment_capacity] : this->get_employment_capacities()) {
		int64_t available_employment_capacity = this->get_available_employment_capacity(capacity_type);
		assert_throw(available_employment_capacity >= 0);
		if (available_employment_capacity == 0) {
			continue;
		}

		for (const employment_type *employment_type : capacity_type->get_employment_types()) {
			if (!employment_type->is_available_for_site(this->site)) {
				continue;
			}

			int64_t available_employment_input_capacity = this->get_available_employment_input_capacity(employment_type);
			assert_throw(available_employment_input_capacity >= 0);
			if (available_employment_input_capacity == 0) {
				continue;
			}

			//prefer employing population units with higher throughput
			std::stable_sort(unemployed_population_units.begin(), unemployed_population_units.end(), [employment_type](const population_unit *lhs, const population_unit *rhs) {
				return lhs->get_throughput_modifier(employment_type, lhs->get_type()) > rhs->get_throughput_modifier(employment_type, rhs->get_type());
			});

			for (size_t i = 0; i < unemployed_population_units.size();) {
				population_unit *population_unit = unemployed_population_units.at(i);

				const population_type *employed_population_type = nullptr;
				if (!employment_type->can_employ(population_unit->get_type(), employed_population_type)) {
					++i;
					continue;
				}

				assert_throw(employed_population_type != nullptr);

				if (population_unit->get_effective_employment_size(employment_type, population_unit->get_size(), employed_population_type, population_unit->get_sick_and_starving_percent()) == 0) {
					++i;
					continue;
				}

				int64_t employee_size = std::min(available_employment_capacity, population_unit->get_size());
				if (!employment_type->get_input_commodities().empty()) {
					employee_size = std::min(employee_size, population_unit->get_employment_size_from_effective_size(employment_type, available_employment_input_capacity, employed_population_type, population_unit->get_sick_and_starving_percent(), false));
				}

				if (employee_size == 0) {
					//the input capacity was not enough for a single employee, e.g. due to the employee having higher throughput
					++i;
					continue;
				}

				assert_throw(employee_size > 0);

				const int64_t effective_employee_size = population_unit->get_effective_employment_size(employment_type, employee_size, employed_population_type, population_unit->get_sick_and_starving_percent());
				const decimillesimal_int lost_wealth = population_unit->get_wealth() * employee_size / population_unit->get_size();
				const bool full_employment = employee_size == population_unit->get_size();

				co_await this->change_population(employed_population_type, population_unit->get_culture(), population_unit->get_religion(), population_unit->get_phenotype(), employment_type, employee_size, population_unit->get_percentages(), lost_wealth, true);

				co_await this->change_population(population_unit->get_type(), population_unit->get_culture(), population_unit->get_religion(), population_unit->get_phenotype(), nullptr, -employee_size, population_unit->get_percentages(), -lost_wealth, true);

				if (full_employment) {
					unemployed_population_units.erase(unemployed_population_units.begin() + i);
				} else {
					++i;
				}

				available_employment_capacity -= employee_size;
				available_employment_input_capacity -= effective_employee_size;

				assert_throw(available_employment_capacity >= 0);
				assert_throw(available_employment_input_capacity >= 0);

				if (available_employment_capacity == 0 || available_employment_input_capacity == 0) {
					break;
				}
			}

			if (available_employment_capacity == 0) {
				break;
			}
		}
	}
}

QCoro::Task<void> site_game_data::check_employment_capacities_overflow()
{
	const data_entry_map<employment_type, int64_t> employment_sizes = this->get_employment_sizes();
	for (const auto &[employment_type, employment_size] : employment_sizes) {
		if (!employment_type->is_available_for_site(this->site) || this->get_employment_capacity(employment_type->get_capacity_type()) == 0) {
			//if the employment is no longer allowed for the site, cease it entirely
			co_await this->decrease_employment(employment_type, employment_size, true, false);
			assert_throw(this->get_employment_size(employment_type) == 0);
			continue;
		}
	}

	const data_entry_map<employment_capacity_type, int64_t> employment_capacities = this->get_employment_capacities();
	for (const auto &[capacity_type, capacity] : employment_capacities) {
		//if the employment capacity is below the employment size, reduce the latter
		int64_t capacity_overflow = -this->get_available_employment_capacity(capacity_type);

		if (capacity_overflow > 0) {
			for (const employment_type *employment_type : capacity_type->get_employment_types()) {
				co_await this->decrease_employment(employment_type, std::min(capacity_overflow, this->get_employment_size(employment_type)), true, false);

				capacity_overflow = -this->get_available_employment_capacity(capacity_type);
				assert_throw(capacity_overflow >= 0);

				if (capacity_overflow == 0) {
					break;
				}
			}

			if (capacity_overflow != 0) {
				throw std::runtime_error(std::format("Capacity overflow is {} (rather than 0) after decreasing employment for capacity type \"{}\".", capacity_overflow, capacity_type->get_identifier()));
			}

			assert_throw(this->get_available_employment_capacity(capacity_type) == 0);
		}
	}
}

void site_game_data::change_base_commodity_output(const commodity *commodity, const decimillesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const decimillesimal_int &count = (this->base_commodity_outputs[commodity] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->base_commodity_outputs.erase(commodity);
	}

	this->calculate_commodity_outputs();
}

QVariantList site_game_data::get_commodity_outputs_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_commodity_outputs());
}

const decimillesimal_int &site_game_data::get_commodity_output(const commodity *commodity) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->commodity_outputs, commodity, zero);
}

QString site_game_data::get_commodity_output_qstring(const metternich::commodity *commodity) const
{
	assert_throw(commodity != nullptr);

	return commodity->value_to_qstring(this->get_commodity_output(commodity));
}

void site_game_data::set_commodity_output(const commodity *commodity, const decimillesimal_int &output)
{
	assert_throw(output >= 0);

	const decimillesimal_int old_output = this->get_commodity_output(commodity);
	if (output == old_output) {
		return;
	}

	if (output == 0) {
		this->commodity_outputs.erase(commodity);
	} else {
		this->commodity_outputs[commodity] = output;
	}

	const decimillesimal_int output_change = output - old_output;

	if (commodity->is_local()) {
		if (commodity->is_provincial() && this->get_province() != nullptr) {
			this->get_province()->get_game_data()->change_local_commodity_output(commodity, output_change);
		}
	} else {
		if (this->get_owner() != nullptr) {
			this->get_owner()->get_economy()->change_commodity_output(commodity, output_change);
		}
	}

	emit commodity_outputs_changed();
}

void site_game_data::calculate_commodity_outputs()
{
	commodity_map<decimillesimal_int> outputs = this->base_commodity_outputs;

	for (const auto &[commodity, output] : this->get_commodity_outputs()) {
		//ensure the current outputs are in the new map, so that they get removed if no longer present
		outputs[commodity];
	}

	centesimal_int output_modifier = this->get_output_modifier();
	commodity_map<centesimal_int> commodity_output_modifiers = this->get_commodity_output_modifiers();
	commodity_map<int> commodity_throughput_modifiers = this->get_commodity_throughput_modifiers();

	if (this->get_owner() != nullptr) {
		for (const auto &[commodity, value] : this->get_owner()->get_economy()->get_commodity_bonuses_per_population()) {
			outputs[commodity] += decimillesimal_int(value * this->get_population_unit_count());
		}

		if (this->is_capital()) {
			for (const auto &[commodity, value] : this->get_owner()->get_economy()->get_capital_commodity_bonuses()) {
				outputs[commodity] += decimillesimal_int(value);
			}

			for (const auto &[commodity, value] : this->get_owner()->get_economy()->get_capital_commodity_bonuses_per_population()) {
				outputs[commodity] += decimillesimal_int(value * this->get_population_unit_count());
			}

			for (const auto &[commodity, modifier] : this->get_owner()->get_economy()->get_capital_commodity_output_modifiers()) {
				commodity_output_modifiers[commodity] += modifier;
			}
		}
	}

	const province *province = this->get_province();
	if (province != nullptr) {
		for (auto &[commodity, output] : outputs) {
			for (const auto &[threshold, bonus] : province->get_game_data()->get_commodity_bonus_for_tile_threshold_map(commodity)) {
				if (output >= threshold) {
					output += bonus;
				}
			}
		}

		output_modifier += province->get_game_data()->get_output_modifier();

		for (const auto &[commodity, modifier] : province->get_game_data()->get_commodity_output_modifiers()) {
			commodity_output_modifiers[commodity] += modifier;
		}

		for (const auto &[commodity, modifier] : province->get_game_data()->get_commodity_throughput_modifiers()) {
			commodity_throughput_modifiers[commodity] += modifier;
		}
	}

	if (this->get_owner() != nullptr) {
		output_modifier += this->get_owner()->get_economy()->get_output_modifier();

		for (const auto &[commodity, modifier] : this->get_owner()->get_economy()->get_commodity_output_modifiers()) {
			commodity_output_modifiers[commodity] += modifier;
		}

		for (const auto &[commodity, modifier] : this->get_owner()->get_economy()->get_commodity_throughput_modifiers()) {
			commodity_throughput_modifiers[commodity] += modifier;
		}
	}

	for (const auto &[employment_type, employment_size] : this->get_effective_employment_sizes()) {
		if (employment_type->get_output_commodity() == nullptr) {
			continue;
		}

		assert_throw(employment_type->get_base_employment_size() > 0);

		decimillesimal_int output = employment_type->get_quarterly_output_value() * game::get()->get_current_quarters_per_turn();
		output *= employment_size;
		output /= employment_type->get_base_employment_size();
		output *= 100 + commodity_throughput_modifiers[employment_type->get_output_commodity()];
		output /= 100;
		outputs[employment_type->get_output_commodity()] += output;
	}

	for (auto &[commodity, output] : outputs) {
		const centesimal_int modifier = output_modifier + commodity_output_modifiers[commodity];

		if (modifier != 0) {
			output *= centesimal_int(100) + modifier;
			output /= 100;
		}

		this->set_commodity_output(commodity, output);
	}
}

const centesimal_int &site_game_data::get_commodity_output_modifier(const commodity *commodity) const
{
	static constexpr centesimal_int zero;
	return archimedes::map::get_or_default(this->commodity_output_modifiers, commodity, zero);
}

int site_game_data::get_commodity_throughput_modifier(const commodity *commodity) const
{
	return archimedes::map::get_or_default(this->commodity_throughput_modifiers, commodity);
}

void site_game_data::set_commodity_throughput_modifier(const commodity *commodity, const int value)
{
	if (value == this->get_commodity_throughput_modifier(commodity)) {
		return;
	}

	if (value == 0) {
		this->commodity_throughput_modifiers.erase(commodity);
	} else {
		this->commodity_throughput_modifiers[commodity] = value;
	}

	this->calculate_commodity_outputs();
}

int site_game_data::get_total_commodity_throughput_modifier(const commodity *commodity) const
{
	int throughput_modifier = this->get_commodity_throughput_modifier(commodity) + this->get_province()->get_game_data()->get_commodity_throughput_modifier(commodity);

	if (this->get_owner() != nullptr) {
		throughput_modifier += this->get_owner()->get_economy()->get_commodity_throughput_modifier(commodity);
	}

	return throughput_modifier;
}

void site_game_data::update_holding_level_income()
{
	assert_throw(this->site->is_holding());

	this->change_base_commodity_output(defines::get()->get_wealth_commodity(), decimillesimal_int(-this->holding_level_income));

	for (const auto &[taxing_holding, taxes] : this->taxes_by_holding) {
		taxing_holding->get_game_data()->change_base_commodity_output(defines::get()->get_wealth_commodity(), decimillesimal_int(-taxes));
	}

	//update income from the holding's level
	this->holding_level_income = 0;
	this->taxes_by_holding.clear();

	if (!this->is_built()) {
		return;
	}

	assert_throw(this->get_owner() != nullptr);

	if (this->get_weighted_holding_level().to_int() == 0 || this->get_province()->get_game_data()->get_level() == 0) {
		return;
	}

	const dice &income_dice = this->get_holding_type()->get_income(this->get_weighted_holding_level().to_int(), this->get_province()->get_game_data()->get_level());

	if (income_dice.is_null()) {
		return;
	}

	const decimillesimal_int average_result = income_dice.get_average(defines::get()->get_domain_income_unit_value());

	if (average_result < 0) {
		//ignore negative results
		return;
	}

	const int64_t income = average_result.to_int64();
	const int64_t taxed_income = this->get_province()->get_game_data()->process_taxable_target_income(income, this->get_weighted_holding_level().to_int(), this->taxes_by_holding);

	this->holding_level_income = taxed_income;

	this->change_base_commodity_output(defines::get()->get_wealth_commodity(), decimillesimal_int(this->holding_level_income));

	for (const auto &[taxing_holding, taxes] : this->taxes_by_holding) {
		taxing_holding->get_game_data()->change_base_commodity_output(defines::get()->get_wealth_commodity(), decimillesimal_int(taxes));
	}
}

void site_game_data::set_trade_efficiency_modifier(const int value)
{
	if (value == this->get_trade_efficiency_modifier()) {
		return;
	}

	for (const route *route : this->site->get_routes()) {
		if (route->get_game_data()->is_active() && route->get_output_commodity() != nullptr && route->get_output_commodity()->is_wealth()) {
			route->get_game_data()->apply_output(-1);
		}
	}

	this->trade_efficiency_modifier = value;

	for (const route *route : this->site->get_routes()) {
		if (route->get_game_data()->is_active() && route->get_output_commodity() != nullptr && route->get_output_commodity()->is_wealth()) {
			route->get_game_data()->apply_output(1);
		}
	}
}

void site_game_data::set_trade_power_modifier(const int value)
{
	if (value == this->get_trade_power_modifier()) {
		return;
	}

	for (const route *route : this->site->get_routes()) {
		if (route->get_game_data()->is_active() && route->get_output_commodity() != nullptr && route->get_output_commodity()->is_wealth()) {
			route->get_game_data()->apply_output(-1);
		}
	}

	this->trade_power_modifier = value;

	for (const route *route : this->site->get_routes()) {
		if (route->get_game_data()->is_active() && route->get_output_commodity() != nullptr && route->get_output_commodity()->is_wealth()) {
			route->get_game_data()->apply_output(1);
		}
	}
}

void site_game_data::change_naval_range(const int change)
{
	if (change == 0) {
		return;
	}

	const int old_province_naval_range = this->get_owner() != nullptr ? this->get_owner()->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;

	this->naval_range += change;

	const int new_province_naval_range = this->get_owner() != nullptr ? this->get_owner()->get_game_data()->calculate_naval_range_for_coastal_province(this->get_province()) : 0;

	if (new_province_naval_range != old_province_naval_range) {
		this->get_owner()->get_game_data()->on_coastal_province_naval_range_changed(this->get_province(), new_province_naval_range - old_province_naval_range);
	}

	if (game::get()->is_running()) {
		emit naval_range_changed();
	}
}

bool site_game_data::can_be_visited_by(const metternich::domain *domain) const
{
	if (!this->is_ruin()) {
		return false;
	}

	if (this->get_province()->get_game_data()->get_owner() != domain) {
		return false;
	}

	return true;
}

QVariantList site_game_data::get_visiting_armies_qvariant_list() const
{
	return container::to_qvariant_list(this->get_visiting_armies());
}

QCoro::Task<void> site_game_data::explore_ruin(army *army)
{
	assert_throw(!army->get_military_units().empty());
	assert_throw(this->is_ruin());

	std::vector<const building_type *> potential_ruin_buildings;
	for (const qunique_ptr<building_slot> &building_slot : this->building_slots) {
		if (building_slot->get_building() != nullptr && building_slot->get_building()->is_ruin()) {
			potential_ruin_buildings.push_back(building_slot->get_building());
		}
	}
	assert_throw(!potential_ruin_buildings.empty());

	const building_type *ruin_building = vector::get_random(potential_ruin_buildings);

	context ctx(army->get_domain());
	ctx.root_scope = army->get_domain();
	ctx.source_scope = this->site;
	ctx.army = army;
	ctx.ruin_site = this->site;
	ctx.saved_buildings["ruin_building"] = ruin_building;

	co_await domain_event::check_events_for_scope(army->get_domain(), event_trigger::ruin_explored, ctx);

	if (!this->is_ruin()) {
		//the dungeon has been fully explored
		ctx.saved_buildings.clear();
		co_await domain_event::check_events_for_scope(army->get_domain(), event_trigger::dungeon_cleared, ctx);

		if (army->get_domain() == game::get()->get_player_domain()) {
			const portrait *war_minister_portrait = army->get_domain()->get_government()->get_war_minister_portrait();

			engine_interface::get()->add_notification("Dungeon Cleared", war_minister_portrait, std::format("{}, you have cleared the {} dungeon!", army->get_domain()->get_game_data()->get_form_of_address(), this->get_current_cultural_name()));
		}
	}
}

int site_game_data::get_skill_modifier(const skill *skill) const
{
	int modifier = 0;

	for (const auto &[attribute, value] : this->get_attribute_values()) {
		if (attribute->affects_skill(skill)) {
			modifier += value;
		}
	}

	if (skill->get_check_dice().get_sides() != 20) {
		modifier *= skill->get_check_dice().get_sides();
		modifier /= 20;
	}

	return modifier;
}

bool site_game_data::is_accessible_for_character(const character *character) const
{
	const metternich::site *character_location = character->get_game_data()->get_location();
	if (character_location != nullptr && character_location->get_game_data()->get_province() == this->get_province()) {
		return true;
	}

	if (character->get_game_data()->get_office() != nullptr) {
		return this->is_accessible_for_domain(character->get_game_data()->get_domain());
	}

	return false;
}

bool site_game_data::is_accessible_for_domain(const domain *domain) const
{
	if (this->get_owner() == domain) {
		return true;
	}

	if (this->get_province()->get_game_data()->get_owner() == domain) {
		return true;
	}

	for (const metternich::site *holding_site : this->get_province()->get_game_data()->get_holding_sites()) {
		if (holding_site->get_game_data()->get_owner() == domain) {
			return true;
		}
	}

	return false;
}

bool site_game_data::can_generate_character_of_class(const character_class *character_class) const
{
	if (character_class->get_required_technology() != nullptr && !this->get_province()->get_game_data()->has_technology(character_class->get_required_technology())) {
		return false;
	}

	if (character_class->get_obsolescence_technology() != nullptr && this->get_province()->get_game_data()->has_technology(character_class->get_obsolescence_technology())) {
		return false;
	}

	return true;
}

}

#include "moc_site_game_data.cpp"
