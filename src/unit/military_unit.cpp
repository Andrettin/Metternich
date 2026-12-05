#include "metternich.h"

#include "unit/military_unit.h"

#include "character/character.h"
#include "character/character_defines.h"
#include "character/character_game_data.h"
#include "character/damage_reduction_type.h"
#include "character/monster_type.h"
#include "culture/cultural_group.h"
#include "culture/culture.h"
#include "domain/domain.h"
#include "domain/domain_diplomacy.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_military.h"
#include "economy/commodity.h"
#include "game/attack_result.h"
#include "game/battle.h"
#include "game/battle_defines.h"
#include "game/battle_resolution_type.h"
#include "game/game.h"
#include "item/item.h"
#include "item/item_type.h"
#include "map/map.h"
#include "map/pathfinder.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/province_map_data.h"
#include "script/condition/and_condition.h"
#include "script/modifier.h"
#include "species/phenotype.h"
#include "species/species.h"
#include "ui/icon.h"
#include "unit/army.h"
#include "unit/military_unit_domain.h"
#include "unit/military_unit_stat.h"
#include "unit/military_unit_type.h"
#include "unit/promotion.h"
#include "unit/promotion_container.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/log_util.h"
#include "util/map_util.h"
#include "util/number_util.h"
#include "util/string_conversion_util.h"
#include "util/vector_random_util.h"
#include "util/vector_util.h"

namespace metternich {

QCoro::Task<qunique_ptr<military_unit>> military_unit::create(const military_unit_type *type)
{
	auto military_unit = make_qunique<metternich::military_unit>(type);
	co_await military_unit->set_hit_points(military_unit->get_max_hit_points());
	co_await military_unit->check_free_promotions();
	co_return military_unit;
}

QCoro::Task<qunique_ptr<military_unit>> military_unit::create(const military_unit_type *type, const metternich::domain *domain, const metternich::phenotype *phenotype)
{
	auto military_unit = co_await metternich::military_unit::create(type);

	military_unit->owner = domain;
	military_unit->phenotype = phenotype;

	military_unit->generate_name();

	assert_throw(military_unit->get_phenotype() != nullptr);

	if (military_unit->get_owner() != nullptr) {
		military_unit->get_owner()->get_game_data()->change_consumption(type->get_consumption());
		military_unit->get_owner()->get_game_data()->change_military_score(military_unit->get_score());

		for (int i = 0; i < static_cast<int>(military_unit_stat::count); ++i) {
			const military_unit_stat stat = static_cast<military_unit_stat>(i);
			const centesimal_int type_stat_value = type->get_stat_for_domain(stat, military_unit->get_owner());
			military_unit->change_stat(stat, type_stat_value - type->get_stat(stat));
		}
	}

	co_await military_unit->check_free_promotions();

	co_return military_unit;
}

QCoro::Task<qunique_ptr<military_unit>> military_unit::create(const military_unit_type *type, const metternich::domain *domain, const metternich::character *character)
{
	auto military_unit = co_await metternich::military_unit::create(type, domain, character->get_phenotype());

	military_unit->character = character;
	military_unit->name.clear();

	character->get_game_data()->set_military_unit(military_unit.get());

	//update stats in accordance with the character stats
	co_await character->get_game_data()->update_military_unit_hit_points();
	character->get_game_data()->update_military_unit_stats();

	co_await character->get_game_data()->apply_military_unit_modifier(military_unit.get(), 1);

	//character military units do not have any province set as their home province, since they don't consume food

	co_return military_unit;
}

military_unit::military_unit()
{
	connect(this, &military_unit::type_changed, this, &military_unit::icon_changed);
}

military_unit::military_unit(const military_unit_type *type) : military_unit()
{
	this->type = type;

	assert_throw(this->get_type() != nullptr);

	this->max_hit_points = type->get_stat(military_unit_stat::hit_points).to_int();

	for (const auto &[stat, value] : type->get_stats()) {
		this->set_stat(stat, value);
	}

	if (!type->get_battle_resolution_types().empty()) {
		this->battle_resolution_type = vector::get_random(type->get_battle_resolution_types());
	} else {
		this->battle_resolution_type = static_cast<metternich::battle_resolution_type>(random::get()->generate_in_range(1, static_cast<int>(battle_resolution_type::count) - 1));
	}
}

military_unit::military_unit(const gsml_data &scope) : military_unit()
{
	scope.process(this);

	assert_throw(this->get_type() != nullptr);
}

void military_unit::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "name") {
		this->name = value;
	} else if (key == "type") {
		this->type = military_unit_type::get(value);
	} else if (key == "owner") {
		this->owner = domain::get(value);
	} else if (key == "phenotype") {
		this->phenotype = phenotype::get(value);
	} else if (key == "character") {
		this->character = game::get()->get_character(value);
		this->character->get_game_data()->set_military_unit(this);
	} else if (key == "province") {
		this->province = province::get(value);
		this->province->get_game_data()->add_military_unit(this, false);
	} else if (key == "hit_points") {
		this->hit_points = std::stoi(value);
	} else if (key == "max_hit_points") {
		this->max_hit_points = std::stoi(value);
	} else if (key == "battle_resolution_type") {
		this->battle_resolution_type = string::to_enum<metternich::battle_resolution_type>(value);
	} else if (key == "army_index") {
		assert_throw(this->owner != nullptr);
		const size_t index = std::stoull(value);
		this->army = this->owner->get_military()->get_armies().at(index).get();
		this->army->add_military_unit(this);
	} else {
		throw std::runtime_error(std::format("Invalid military unit property: \"{}\".", key));
	}
}

void military_unit::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "stats") {
		scope.to_map(this->stats);
	} else if (tag == "promotions") {
		for (const std::string &value : values) {
			this->promotions.push_back(promotion::get(value));
		}
	} else {
		throw std::runtime_error(std::format("Invalid military unit scope: \"{}\".", tag));
	}
}

gsml_data military_unit::to_gsml_data() const
{
	gsml_data data;

	data.add_property("name", std::format("\"{}\"", this->get_name()));
	data.add_property("type", this->get_type()->get_identifier());
	data.add_property("owner", this->get_owner()->get_identifier());
	data.add_property("phenotype", this->get_phenotype()->get_identifier());

	if (this->get_character() != nullptr) {
		data.add_property("character", this->get_character()->get_identifier());
	}

	data.add_property("province", this->get_province()->get_identifier());
	data.add_property("hit_points", std::to_string(this->hit_points));
	data.add_property("max_hit_points", std::to_string(this->max_hit_points));
	data.add_property("battle_resolution_type", std::string(magic_enum::enum_name(battle_resolution_type)));

	if (this->army != nullptr) {
		for (size_t i = 0; i < this->get_owner()->get_military()->get_armies().size(); ++i) {
			if (this->get_owner()->get_military()->get_armies().at(i).get() == this->army) {
				data.add_property("army_index", std::to_string(i));
				break;
			}
		}
	}

	if (!this->stats.empty()) {
		data.add_child(gsml_data::from_map(this->stats, "stats"));
	}

	if (!this->promotions.empty()) {
		gsml_data promotions_data("promotions");
		for (const promotion *promotion : this->promotions) {
			promotions_data.add_value(promotion->get_identifier());
		}
		data.add_child(std::move(promotions_data));
	}

	return data;
}

QCoro::Task<void> military_unit::do_turn()
{
	bool is_out_of_supply_range = false;
	const metternich::province *next_turn_province = this->get_army() != nullptr && this->get_army()->get_target_province() != nullptr ? this->get_army()->get_target_province() : this->get_province();
	assert_throw(next_turn_province != nullptr);
	if ((next_turn_province->is_water_zone() || this->get_domain() == military_unit_domain::water) && this->get_owner() != nullptr && !this->get_owner()->get_game_data()->is_province_within_naval_range(next_turn_province)) {
		is_out_of_supply_range = true;
	}

	if (is_out_of_supply_range) {
		//lost 15% of hit points (and at least 1 hit point) per turn if out of supply range
		const int hit_point_loss = std::max(this->get_max_hit_points() * 15 / 100, 1);

		//this can destroy the unit, so nothing should be done after calling this
		co_await this->change_hit_points(-hit_point_loss);
	} else {
		if (!this->is_moving()) {
			const int missing_hit_points = this->get_max_hit_points() - this->get_hit_points();
			assert_throw(missing_hit_points >= 0);
			if (missing_hit_points > 0) {
				//recover unit HP if it is not moving, and if it is within supply range
				co_await this->change_hit_points(std::min(this->get_hit_point_recovery_per_turn(), missing_hit_points));
			}
		}
	}
}

void military_unit::do_ai_turn()
{
	if (this->is_moving()) {
		return;
	}

	//FIXME: implement logic for upgrading military units, and for moving them to places in order to do combat or defend against attacks
}

std::string military_unit::get_name() const
{
	if (this->get_character() != nullptr) {
		if (this->get_character()->get_game_data()->get_domain() != nullptr) {
			return this->get_character()->get_game_data()->get_full_name_for_domain(this->get_character()->get_game_data()->get_domain());
		} else {
			return this->get_character()->get_game_data()->get_full_name();
		}
	}

	return this->name;
}

void military_unit::generate_name(const std::map<std::string, int> &used_name_counts)
{
	const culture_base *culture = this->get_culture();
	if (culture == nullptr) {
		culture = this->get_cultural_group();
	}

	if (culture == nullptr) {
		return;
	}

	this->name = culture->generate_military_unit_name(this->get_type(), used_name_counts);

	//if no name could be generated for the unit, give it a name along the patterns of "1st Regulars"
	int ordinal_name_count = 1;
	while (this->get_name().empty()) {
		std::string ordinal_name = std::format("{}{} {}", ordinal_name_count, number::get_ordinal_number_suffix(ordinal_name_count), this->get_type()->get_name());
		if (used_name_counts.contains(ordinal_name)) {
			++ordinal_name_count;
		} else {
			this->name = std::move(ordinal_name);
		}
	}

	if (!this->get_name().empty()) {
		log_trace(std::format("Generated name \"{}\" for military unit of type \"{}\" and culture \"{}\".", this->get_name(), this->get_type()->get_identifier(), culture->get_identifier()));
	}
}

void military_unit::generate_name()
{
	const std::map<std::string, int> &used_name_counts = this->get_owner() ? this->get_owner()->get_game_data()->get_unit_name_counts() : archimedes::map::empty_string_to_int_map;
	this->generate_name(used_name_counts);
}

QCoro::Task<void> military_unit::set_type(const military_unit_type *type)
{
	if (type == this->get_type()) {
		co_return;
	}

	const military_unit_type *old_type = this->get_type();

	const bool different_category = this->get_category() != type->get_category();
	if (this->get_province() != nullptr && different_category) {
		this->get_province()->get_game_data()->change_military_unit_category_count(this->get_category(), -1);
	}

	for (const auto &[commodity, cost] : old_type->get_commodity_costs()) {
		if (commodity->is_manpower()) {
			co_await this->get_owner()->get_economy()->change_commodity_storage_capacity(commodity, cost.to_int64());
		}
	}

	this->type = type;

	if (this->get_province() != nullptr && different_category) {
		this->get_province()->get_game_data()->change_military_unit_category_count(this->get_category(), 1);
	}

	if (type->get_stat(military_unit_stat::hit_points).to_int() != old_type->get_stat(military_unit_stat::hit_points).to_int()) {
		co_await this->change_max_hit_points(type->get_stat(military_unit_stat::hit_points).to_int() - old_type->get_stat(military_unit_stat::hit_points).to_int());
	}

	for (int i = 0; i < static_cast<int>(military_unit_stat::count); ++i) {
		const military_unit_stat stat = static_cast<military_unit_stat>(i);
		const centesimal_int type_stat_value = type->get_stat_for_domain(stat, this->get_owner());
		const centesimal_int old_type_stat_value = old_type->get_stat_for_domain(stat, this->get_owner());
		if (type_stat_value != old_type_stat_value) {
			this->change_stat(stat, type_stat_value - old_type_stat_value);
		}
	}

	if (this->get_battle_resolution_type() == battle_resolution_type::none || !vector::contains(type->get_battle_resolution_types(), this->get_battle_resolution_type())) {
		if (!type->get_battle_resolution_types().empty()) {
			this->battle_resolution_type = vector::get_random(type->get_battle_resolution_types());
		} else {
			this->battle_resolution_type = static_cast<metternich::battle_resolution_type>(random::get()->generate_in_range(1, static_cast<int>(battle_resolution_type::count) - 1));
		}
	}

	for (const auto &[commodity, cost] : type->get_commodity_costs()) {
		if (commodity->is_manpower()) {
			co_await this->get_owner()->get_economy()->change_commodity_storage_capacity(commodity, -cost.to_int64());
		}
	}

	//check promotions in case any have been invalidated by the type change, or if new free promotions have been gained
	co_await this->check_promotions();

	emit type_changed();

	if (this->get_owner() != nullptr) {
		if (type->get_maintenance_commodity_costs() != old_type->get_maintenance_commodity_costs()) {
			emit this->get_owner()->get_game_data()->maintenance_cost_changed();
		}

		if (type->get_consumption() != old_type->get_consumption()) {
			this->get_owner()->get_game_data()->change_consumption(type->get_consumption() - old_type->get_consumption());
		}
	}
}

military_unit_category military_unit::get_category() const
{
	return this->get_type()->get_category();
}

military_unit_domain military_unit::get_domain() const
{
	return this->get_type()->get_domain();
}

const icon *military_unit::get_icon() const
{
	if (this->get_type()->is_monster()) {
		assert_throw(this->get_character() != nullptr);
		assert_throw(this->get_character()->get_monster_type() != nullptr);

		return this->get_character()->get_monster_type()->get_icon();
	}

	return this->get_type()->get_icon();
}

const metternich::culture *military_unit::get_culture() const
{
	if (this->get_owner() != nullptr) {
		return this->get_owner()->get_game_data()->get_culture();
	}

	if (this->get_type()->get_culture() != nullptr) {
		return this->get_type()->get_culture();
	}

	return nullptr;
}

const metternich::cultural_group *military_unit::get_cultural_group() const
{
	const culture *culture = this->get_culture();
	if (culture != nullptr) {
		return culture->get_group();
	}

	if (this->get_type()->get_cultural_group() != nullptr) {
		return this->get_type()->get_cultural_group();
	}

	return nullptr;
}

const metternich::religion *military_unit::get_religion() const
{
	if (this->get_owner() != nullptr) {
		return this->get_owner()->get_game_data()->get_religion();
	}

	return nullptr;
}

const species *military_unit::get_species() const
{
	if (this->get_phenotype() == nullptr) {
		return nullptr;
	}

	return this->get_phenotype()->get_species();
}

const creature_size *military_unit::get_creature_size() const
{
	if (this->get_character() != nullptr) {
		return this->get_character()->get_game_data()->get_creature_size();
	}

	if (this->get_species() == nullptr) {
		return nullptr;
	}

	return this->get_species()->get_default_creature_size();
}

void military_unit::set_province(const metternich::province *province)
{
	if (province == this->get_province()) {
		return;
	}

	if (this->get_province() != nullptr) {
		this->get_province()->get_game_data()->remove_military_unit(this);
	}

	this->province = province;

	if (this->get_province() != nullptr) {
		this->get_province()->get_game_data()->add_military_unit(this, true);
	}

	emit province_changed();
}

QCoro::Task<void> military_unit::move_to_province(const metternich::province *province)
{
	this->set_province(province);

	if (this->get_province() != nullptr) {
		//when ships move to a water zone, explore all adjacent water zones and coasts as well
		if (this->get_province()->is_water_zone()) {
			for (const metternich::province *neighbor_province : this->get_province()->get_game_data()->get_neighbor_provinces()) {
				if (this->get_owner()->get_game_data()->is_province_explored(neighbor_province)) {
					continue;
				}

				co_await this->get_owner()->get_game_data()->explore_province(neighbor_province);
			}
		}
	}
}

void military_unit::set_army(metternich::army *army)
{
	if (army == this->get_army()) {
		return;
	}

	const metternich::army *old_army = this->get_army();

	this->army = army;

	if (this->get_province() != nullptr) {
		if (army != nullptr && old_army == nullptr) {
			this->get_province()->get_game_data()->change_military_unit_category_count(this->get_category(), -1);
		} else if (army == nullptr && old_army != nullptr) {
			this->get_province()->get_game_data()->change_military_unit_category_count(this->get_category(), 1);
		}
	}

	if (game::get()->is_running()) {
		emit army_changed();
	}
}

const metternich::character *military_unit::get_commander() const
{
	if (this->get_army() != nullptr) {
		return this->get_army()->get_commander();
	}

	return nullptr;
}

bool military_unit::can_move_between(const metternich::province *source_province, const metternich::province *target_province) const
{
	bool docking = false;

	switch (this->get_domain()) {
		case military_unit_domain::land:
			if (target_province->is_water_zone()) {
				return false;
			}
			break;
		case military_unit_domain::water:
			if (!target_province->is_water_zone()) {
				//ships can only move from water to land provinces, but not between land provinces
				if (source_province != nullptr && !source_province->is_water_zone()) {
					return false;
				}

				docking = true;
			}
			break;
		case military_unit_domain::air:
		case military_unit_domain::space:
			//air and space units can move both on land and water
			break;
		default:
			assert_throw(false);
	}

	if (!this->get_type()->get_allowed_terrains().empty() && !this->get_type()->get_allowed_terrains().contains(target_province->get_map_data()->get_terrain())) {
		if (!docking) { //ship allowed terrains only matter for moving to water zones
			return false;
		}
	}

	if (target_province->is_water_zone()) {
		if (!this->get_owner()->get_game_data()->is_province_within_naval_range(target_province)) {
			//water zones out of naval range cannot be moved to, unless it is to move from a water zone which is even more out of naval range
			const int target_naval_range = this->get_owner()->get_game_data()->get_effective_naval_range_for_province(target_province);
			if (source_province == nullptr || !source_province->is_water_zone() || this->get_owner()->get_game_data()->get_effective_naval_range_for_province(source_province) >= target_naval_range) {
				return false;
			}
		}

		//water zones can be freely moved to, if there is a path to them, as they are never owned by countries
		return true;
	}

	const metternich::domain *province_owner = target_province->get_game_data()->get_owner();

	if (province_owner == nullptr) {
		//empty land (or space) provinces cannot be entered, they need to be settled first
		return false;
	}

	if (province_owner == this->get_owner()) {
		return true;
	}

	if (province_owner->get_diplomacy()->is_any_vassal_of(this->get_owner())) {
		return true;
	}

	return this->is_hostile_to(province_owner);
}

bool military_unit::can_move_to(const metternich::province *province) const
{
	if (this->get_province() == nullptr) {
		return this->can_move_between(nullptr, province);
	}

	const find_movement_path_result result = map::get()->get_pathfinder()->find_movement_path(this->get_province(), province, this);
	return result.success;
}

bool military_unit::is_hostile_to(const metternich::domain *domain) const
{
	return this->get_owner()->get_diplomacy()->can_attack(domain);
}

QCoro::Task<void> military_unit::set_hit_points(const int hit_points)
{
	if (hit_points == this->get_hit_points()) {
		co_return;
	}

	this->hit_points = hit_points;

	assert_throw(this->get_hit_points() <= this->get_max_hit_points());

	if (this->get_hit_points() <= 0) {
		co_await this->disband(true);
	} else {
		emit hit_points_changed();
	}
}

int military_unit::get_hit_point_recovery_per_turn() const
{
	return military_unit::hit_point_recovery_per_turn;
}

QCoro::Task<void> military_unit::fully_recover()
{
	co_await this->set_hit_points(this->get_max_hit_points());

	if (this->get_character() != nullptr) {
		co_await this->get_character()->get_game_data()->fully_recover();
	}
}

const centesimal_int &military_unit::get_stat(const military_unit_stat stat) const
{
	static constexpr centesimal_int zero;
	return archimedes::map::get_or_default(this->stats, stat, zero);
}

void military_unit::set_stat(const military_unit_stat stat, const centesimal_int &value)
{
	if (value == this->get_stat(stat)) {
		return;
	}

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_game_data()->change_military_score(-this->get_score());
	}

	if (value == 0) {
		this->stats.erase(stat);
	} else {
		this->stats[stat] = value;
	}

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_game_data()->change_military_score(this->get_score());
	}

	emit stats_changed();
}

centesimal_int military_unit::get_effective_stat(const military_unit_stat stat) const
{
	centesimal_int stat_value = this->get_stat(stat);

	const metternich::character *commander = this->get_commander();
	if (commander != nullptr) {
		stat_value += commander->get_game_data()->get_commanded_military_unit_stat_modifier(stat);
		stat_value += commander->get_game_data()->get_commanded_military_unit_type_stat_modifier(this->get_type(), stat);
	}

	return stat_value;
}

int military_unit::get_battle_movement() const
{
	return (this->get_effective_stat(military_unit_stat::movement) * battle_defines::get()->get_battle_map_scale()).to_int();
}

QVariantList military_unit::get_promotions_qvariant_list() const
{
	return container::to_qvariant_list(this->get_promotions());
}

bool military_unit::can_have_promotion(const promotion *promotion) const
{
	if (promotion->get_conditions() != nullptr && !promotion->get_conditions()->check(this, read_only_context(this))) {
		return false;
	}

	return true;
}

bool military_unit::has_promotion(const promotion *promotion) const
{
	return vector::contains(this->get_promotions(), promotion);
}

QCoro::Task<void> military_unit::add_promotion(const promotion *promotion)
{
	if (vector::contains(this->get_promotions(), promotion)) {
		log::log_error(std::format("Tried to add promotion \"{}\" to military unit \"{}\" ({}), but it already has the promotion.", promotion->get_identifier(), this->get_name(), this->get_type()->get_name()));
		co_return;
	}

	const read_only_context ctx(this);
	if (promotion->get_conditions() != nullptr && !promotion->get_conditions()->check(this, ctx)) {
		log::log_error(std::format("Tried to add promotion \"{}\" to military unit \"{}\" ({}), for which the promotion's conditions are not fulfilled.", promotion->get_identifier(), this->get_name(), this->get_type()->get_name()));
		co_return;
	}

	this->promotions.push_back(promotion);

	if (promotion->get_modifier() != nullptr) {
		co_await promotion->get_modifier()->apply(this);
	}

	if (game::get()->is_running()) {
		emit promotions_changed();
	}
}

QCoro::Task<void> military_unit::remove_promotion(const promotion *promotion)
{
	std::erase(this->promotions, promotion);

	if (promotion->get_modifier() != nullptr) {
		co_await promotion->get_modifier()->remove(this);
	}

	if (game::get()->is_running()) {
		emit promotions_changed();
	}
}

QCoro::Task<void> military_unit::check_promotions()
{
	co_await this->check_free_promotions();

	std::vector<const promotion *> promotions_to_remove;

	const read_only_context ctx(this);

	for (const promotion *promotion : this->promotions) {
		if (vector::contains(promotions_to_remove, promotion)) {
			continue;
		}

		if (promotion->get_conditions() != nullptr && !promotion->get_conditions()->check(this, ctx)) {
			promotions_to_remove.push_back(promotion);
		}
	}

	if (!promotions_to_remove.empty()) {
		for (const promotion *promotion : promotions_to_remove) {
			co_await this->remove_promotion(promotion);
		}

		//check promotions again, as the removal of a promotion might have invalidated other ones
		co_await this->check_promotions();
	}
}

QCoro::Task<void> military_unit::check_free_promotions()
{
	bool changed = false;

	for (const promotion *promotion : this->get_type()->get_free_promotions()) {
		if (this->has_promotion(promotion)) {
			continue;
		}

		if (!this->can_have_promotion(promotion)) {
			continue;
		}

		co_await this->add_promotion(promotion);
		changed = true;
	}

	const promotion_map<int> *free_promotion_map = nullptr;
	if (this->get_owner() != nullptr) {
		if (this->get_type()->is_infantry()) {
			free_promotion_map = &this->get_owner()->get_military()->get_free_infantry_promotion_counts();
		} else if (this->get_type()->is_cavalry()) {
			free_promotion_map = &this->get_owner()->get_military()->get_free_cavalry_promotion_counts();
		} else if (this->get_type()->is_artillery()) {
			free_promotion_map = &this->get_owner()->get_military()->get_free_artillery_promotion_counts();
		} else if (this->get_type()->is_ship()) {
			free_promotion_map = &this->get_owner()->get_military()->get_free_warship_promotion_counts();
		}
	}

	if (free_promotion_map != nullptr) {
		for (const auto &[promotion, count] : *free_promotion_map) {
			assert_throw(count > 0);

			if (this->has_promotion(promotion)) {
				continue;
			}

			if (!this->can_have_promotion(promotion)) {
				continue;
			}

			co_await this->add_promotion(promotion);
			changed = true;
		}
	}

	if (changed) {
		//check free promotions again, as the addition of a free promotion might have caused the requirements of others to be fulfilled
		co_await this->check_free_promotions();
	}
}

QCoro::Task<bool> military_unit::attack(military_unit *target, const int battle_range, const bool moved, const int to_hit_modifier, const int damage_modifier, const int weapon_damage_dice_multiplier) const
{
	assert_throw(target != nullptr);

	if (this->get_character() != nullptr && target->get_character() != nullptr) {
		//attack between characters
		co_return co_await this->attack_character(target->get_character(), battle_range, to_hit_modifier, damage_modifier, weapon_damage_dice_multiplier);
	}

	const bool ranged = battle_range > 1;

	int attack = 0;
	if (ranged) {
		if (this->get_character() != nullptr) {
			attack = character_defines::get()->get_battle_missile_for_to_hit_bonus_and_max_damage(this->get_character()->get_game_data()->get_to_hit_bonus() + to_hit_modifier, this->get_character()->get_game_data()->get_max_damage(target->get_creature_size(), true, damage_modifier, weapon_damage_dice_multiplier), true);
		} else {
			attack = this->get_effective_stat(military_unit_stat::missile).to_int();
		}
	} else if (moved && this->get_effective_stat(military_unit_stat::charge).to_int() > 0) {
		attack = this->get_effective_stat(military_unit_stat::charge).to_int();
	} else {
		if (this->get_character() != nullptr) {
			attack = character_defines::get()->get_battle_melee_for_to_hit_bonus_and_max_damage(this->get_character()->get_game_data()->get_to_hit_bonus() + to_hit_modifier, this->get_character()->get_game_data()->get_max_damage(target->get_creature_size(), false, damage_modifier, weapon_damage_dice_multiplier), true);
		} else {
			attack = this->get_effective_stat(military_unit_stat::melee).to_int();
		}
		if (target->get_type()->is_cavalry()) {
			attack += this->get_effective_stat(military_unit_stat::melee_vs_mounted).to_int();
		}
	}

	int defense = target->get_effective_stat(military_unit_stat::defense).to_int();
	if (target->get_character() != nullptr) {
		//if the target is a character, derive their defense from their armor class during the attack, so that armor class bonuses against specific species can be applied
		int armor_class = target->get_character()->get_game_data()->get_armor_class_bonus();
		if (this->get_species() != nullptr) {
			armor_class += target->get_character()->get_game_data()->get_species_armor_class_bonus(this->get_species());
		}
		defense = character_defines::get()->get_battle_defense_for_armor_class(armor_class);
	}
	if (this->get_type()->is_cavalry()) {
		defense += target->get_effective_stat(military_unit_stat::defense_vs_mounted).to_int();
	}

	const attack_result result = vector::get_random(battle_defines::get()->get_battle_resolution_results(this->get_battle_resolution_type(), target->get_battle_resolution_type(), attack - defense));

	switch (result) {
		case attack_result::miss:
		case attack_result::fall_back:
			break;
		case attack_result::hit:
		case attack_result::rout:
			co_await target->receive_damage(1);
			break;
		case attack_result::destroy:
			co_await target->die();
			break;
	}
	
	co_return true; //attacking a non-character military unit always hits
}

QCoro::Task<bool> military_unit::attack_character(const metternich::character *target_character, const int battle_range, const int to_hit_modifier, const int damage_modifier, const int weapon_damage_dice_multiplier) const
{
	assert_throw(this->get_character() != nullptr);

	const character_game_data *character_game_data = this->get_character()->get_game_data();

	bool any_attack_hit = false;
	int damage = 0;

	const std::vector<const item *> weapons = character_game_data->get_weapons();
	for (const item *weapon : weapons) {
		const int weapon_battle_range = battle::length_to_battle_range(weapon->get_type()->get_range()).to_int();
		if (weapon_battle_range < battle_range) {
			//we are attacking at range and the weapon's range does not suffice for the attack, so we must skip it
			continue;
		}

		const to_hit_result to_hit_result = this->check_to_hit(target_character, weapon, to_hit_modifier);

		if (!to_hit_result.hit) {
			continue;
		}

		any_attack_hit = true;

		dice damage_dice = weapon->get_type()->get_damage_dice(target_character->get_game_data()->get_creature_size());
		damage_dice.set_count(damage_dice.get_count() * weapon_damage_dice_multiplier);

		int weapon_damage = random::get()->roll_dice(damage_dice);
		weapon_damage += character_game_data->get_damage_bonus();
		weapon_damage += character_game_data->get_weapon_damage_bonus(weapon->get_type());
		weapon_damage += damage_modifier;

		if (to_hit_result.critical_hit) {
			weapon_damage *= std::max(weapon->get_type()->get_critical_damage_multiplier(), character_defines::get()->get_default_critical_damage_multiplier());
		}

		int damage_reduction = 0;
		for (const auto &[damage_reduction_type, typed_damage_reduction] : target_character->get_game_data()->get_damage_reductions()) {
			bool damage_reduction_applies = false;

			if (!damage_reduction_type->has_vulnerability()) {
				damage_reduction_applies = true;
			} else if (damage_reduction_type->get_vulnerability_material() != nullptr && damage_reduction_type->get_vulnerability_material() == weapon->get_material()) {
				damage_reduction_applies = true;
			}

			if (damage_reduction_applies) {
				damage_reduction = std::max(damage_reduction, typed_damage_reduction);
			}
		}
		if (damage_reduction > 0) {
			weapon_damage -= damage_reduction;
		}

		if (weapon_damage <= 0) {
			continue;
		}

		damage += weapon_damage;
	}

	const bool ranged = battle_range > 1;

	if (weapons.empty() && this->get_character()->get_monster_type() != nullptr && !this->get_character()->get_monster_type()->get_damage_dice().is_null() && !ranged) {
		const to_hit_result to_hit_result = this->check_to_hit(target_character, nullptr, to_hit_modifier);

		if (to_hit_result.hit) {
			any_attack_hit = true;

			dice damage_dice = this->get_character()->get_monster_type()->get_damage_dice();
			damage_dice.set_count(damage_dice.get_count() * weapon_damage_dice_multiplier);

			int attack_damage = random::get()->roll_dice(damage_dice) + character_game_data->get_damage_bonus() + damage_modifier;

			if (to_hit_result.critical_hit) {
				attack_damage *= character_defines::get()->get_default_critical_damage_multiplier();
			}

			int damage_reduction = 0;
			for (const auto &[damage_reduction_type, value] : target_character->get_game_data()->get_damage_reductions()) {
				if (!damage_reduction_type->has_vulnerability()) {
					damage_reduction = std::max(damage_reduction, value);
				}
			}
			if (damage_reduction > 0) {
				attack_damage -= damage_reduction;
			}

			if (attack_damage > 0) {
				damage += attack_damage;
			}
		}
	}

	if (damage > 0) {
		co_await target_character->get_game_data()->change_health(-damage);
	}

	co_return any_attack_hit;
}

military_unit::to_hit_result military_unit::check_to_hit(const metternich::character *target_character, const item *weapon, const int to_hit_modifier) const
{
	assert_throw(this->get_character() != nullptr);

	const character_game_data *character_game_data = this->get_character()->get_game_data();
	const metternich::character_game_data *target_character_game_data = target_character->get_game_data();

	int to_hit_bonus = character_game_data->get_to_hit_bonus();
	if (weapon != nullptr) {
		to_hit_bonus += character_game_data->get_weapon_to_hit_bonus(weapon->get_type());
	}

	to_hit_result result;

	static constexpr dice to_hit_dice(1, 20);

	const int to_hit = 20 - to_hit_bonus - to_hit_modifier;

	const int armor_class_bonus = target_character_game_data->get_armor_class_bonus() + target_character_game_data->get_species_armor_class_bonus(this->get_character()->get_species());
	const int armor_class = 10 - armor_class_bonus;

	const int to_hit_target = to_hit - armor_class;
	const int to_hit_result = random::get()->roll_dice(to_hit_dice);

	result.hit = to_hit_result >= to_hit_target;

	//check if a critical hit happened
	if (result.hit) {
		const int critical_hit_chance = std::max(weapon ? weapon->get_type()->get_critical_hit_chance() : 0, character_defines::get()->get_default_critical_hit_chance());
		const int critical_hit_target = (to_hit_dice.get_sides() + 1) - (critical_hit_chance * to_hit_dice.get_sides() / 100);

		if (to_hit_result >= critical_hit_target) {
			//confirm the critical hit
			const int critical_hit_confirmation_result = random::get()->roll_dice(to_hit_dice);
			result.critical_hit = critical_hit_confirmation_result >= to_hit_target;
		}
	}

	return result;
}

QCoro::Task<void> military_unit::receive_damage(const int damage)
{
	if (this->get_character() != nullptr) {
		const int health_damage = damage * character_defines::get()->get_battle_hit_point_rate();
		co_await this->get_character()->get_game_data()->change_health(-health_damage);
	} else {
		co_await this->change_hit_points(-damage);
	}
}

QCoro::Task<void> military_unit::heal(const int healing)
{
	const int missing_hit_points = this->get_max_hit_points() - this->get_hit_points();

	if (missing_hit_points == 0) {
		co_return;
	}

	co_await this->change_hit_points(std::min(healing, missing_hit_points));
}

QCoro::Task<void> military_unit::die()
{
	co_await this->change_hit_points(-this->get_hit_points());
}

QCoro::Task<void> military_unit::disband(const bool dead)
{
	if (this->get_character() != nullptr) {
		character_game_data *character_game_data = this->get_character()->get_game_data();
		character_game_data->set_military_unit(nullptr);

		if (dead) {
			co_await character_game_data->die();
		}
	}

	if (this->get_army() != nullptr) {
		this->army->remove_military_unit(this);
	}

	if (this->get_province() != nullptr) {
		this->get_province()->get_game_data()->remove_military_unit(this);
	}

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_game_data()->change_military_score(-this->get_score());
		this->get_owner()->get_game_data()->change_consumption(-this->get_type()->get_consumption());
		co_await this->get_owner()->get_military()->remove_military_unit(this);
	}
}

QCoro::Task<void> military_unit::gain_experience(const int64_t experience)
{
	if (this->get_character() != nullptr) {
		co_await this->get_character()->get_game_data()->gain_experience(experience);
		co_return;
	}

	//FIXME: implement unit experience gain
}

int64_t military_unit::get_experience_award() const
{
	if (this->get_character() != nullptr) {
		return this->get_character()->get_game_data()->get_experience_award();
	}

	return this->get_type()->get_experience_award();
}

int military_unit::get_score() const
{
	int score = 0;

	for (const auto &[stat, stat_value] : this->stats) {
		if (stat == military_unit_stat::cargo) {
			//cargo does not affect military unit score
			continue;
		}

		if (is_percent_military_unit_stat(stat)) {
			score += stat_value.to_int() / 10;
		} else {
			score += (stat_value * 25).to_int();
		}
	}

	return score;
}

std::string military_unit::get_stats_string(const bool in_battle) const
{
	std::string str;

	str += std::format("{}/{} {}", this->get_hit_points(), this->get_max_hit_points(), get_military_unit_stat_short_name(military_unit_stat::hit_points));

	for (const auto &[stat, stat_value] : this->stats) {
		if (stat == military_unit_stat::hit_points) {
			//already written
			continue;
		}

		if (!str.empty()) {
			str += ", ";
		}

		int stat_value_int = 0;
		if (stat == military_unit_stat::movement && in_battle) {
			stat_value_int = this->get_battle_movement();
		} else {
			stat_value_int = stat_value.to_int();
		}

		str += std::format("{} {}", stat_value_int, get_military_unit_stat_short_name(stat));
	}

	return str;
}

QString military_unit::get_stats_qstring() const
{
	return QString::fromStdString(this->get_stats_string(false));
}

const sound *military_unit::get_melee_attack_sound() const
{
	if (this->get_character() != nullptr && this->get_character()->get_game_data()->get_attack_sound() != nullptr) {
		return this->get_character()->get_game_data()->get_attack_sound();
	}

	return this->get_type()->get_melee_attack_sound();
}

const sound *military_unit::get_ranged_attack_sound() const
{
	if (this->get_character() != nullptr && this->get_character()->get_game_data()->get_attack_sound() != nullptr) {
		return this->get_character()->get_game_data()->get_attack_sound();
	}

	return this->get_type()->get_ranged_attack_sound();
}

const sound *military_unit::get_death_sound() const
{
	return this->get_type()->get_death_sound();
}

}

#include "moc_military_unit.cpp"
