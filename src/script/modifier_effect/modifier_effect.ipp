#pragma once

#include "script/modifier_effect/modifier_effect.h"

#include "character/character.h"
#include "script/modifier_effect/administrative_efficiency_modifier_effect.h"
#include "script/modifier_effect/agricultural_employment_capacity_modifier_effect.h"
#include "script/modifier_effect/agricultural_output_modifier_effect.h"
#include "script/modifier_effect/ai_building_desire_modifier_effect.h"
#include "script/modifier_effect/artillery_cost_modifier_effect.h"
#include "script/modifier_effect/attribute_skill_bonus_modifier_effect.h"
#include "script/modifier_effect/base_armor_class_modifier_effect.h"
#include "script/modifier_effect/base_population_capacity_modifier_effect.h"
#include "script/modifier_effect/building_cost_efficiency_modifier_effect.h"
#include "script/modifier_effect/burgher_opinion_modifier_effect.h"
#include "script/modifier_effect/capital_commodity_bonus_modifier_effect.h"
#include "script/modifier_effect/capital_commodity_bonus_per_population_modifier_effect.h"
#include "script/modifier_effect/capital_commodity_output_modifier_effect.h"
#include "script/modifier_effect/caster_level_modifier_effect.h"
#include "script/modifier_effect/cavalry_cost_modifier_effect.h"
#include "script/modifier_effect/challenge_rating_modifier_effect.h"
#include "script/modifier_effect/character_stat_modifier_effect.h"
#include "script/modifier_effect/commodity_bonus_modifier_effect.h"
#include "script/modifier_effect/commodity_bonus_for_holding_threshold_modifier_effect.h"
#include "script/modifier_effect/commodity_bonus_per_building_modifier_effect.h"
#include "script/modifier_effect/commodity_bonus_per_holding_modifier_effect.h"
#include "script/modifier_effect/commodity_bonus_per_population_modifier_effect.h"
#include "script/modifier_effect/commodity_output_modifier_effect.h"
#include "script/modifier_effect/commodity_throughput_modifier_effect.h"
#include "script/modifier_effect/construction_level_modifier_effect.h"
#include "script/modifier_effect/craft_modifier_effect.h"
#include "script/modifier_effect/damage_bonus_modifier_effect.h"
#include "script/modifier_effect/damage_reduction_modifier_effect.h"
#include "script/modifier_effect/deployment_limit_modifier_effect.h"
#include "script/modifier_effect/diplomatic_penalty_for_expansion_modifier_effect.h"
#include "script/modifier_effect/domain_attribute_modifier_effect.h"
#include "script/modifier_effect/employment_capacity_modifier_effect.h"
#include "script/modifier_effect/employment_capacity_modifier_modifier_effect.h"
#include "script/modifier_effect/experience_modifier_effect.h"
#include "script/modifier_effect/experience_cost_modifier_effect.h"
#include "script/modifier_effect/fortification_defense_modifier_effect.h"
#include "script/modifier_effect/free_artillery_promotion_modifier_effect.h"
#include "script/modifier_effect/free_building_class_modifier_effect.h"
#include "script/modifier_effect/free_cavalry_promotion_modifier_effect.h"
#include "script/modifier_effect/free_consulate_modifier_effect.h"
#include "script/modifier_effect/free_infantry_promotion_modifier_effect.h"
#include "script/modifier_effect/free_warship_promotion_modifier_effect.h"
#include "script/modifier_effect/gain_technologies_known_by_others_modifier_effect.h"
#include "script/modifier_effect/general_opinion_modifier_effect.h"
#include "script/modifier_effect/hit_dice_modifier_effect.h"
#include "script/modifier_effect/health_modifier_effect.h"
#include "script/modifier_effect/health_per_hit_dice_modifier_effect.h"
#include "script/modifier_effect/holding_level_modifier_effect.h"
#include "script/modifier_effect/industrial_output_modifier_effect.h"
#include "script/modifier_effect/industrial_throughput_modifier_effect.h"
#include "script/modifier_effect/infantry_cost_modifier_effect.h"
#include "script/modifier_effect/inflation_change_modifier_effect.h"
#include "script/modifier_effect/law_cost_modifier_effect.h"
#include "script/modifier_effect/leader_cost_modifier_effect.h"
#include "script/modifier_effect/level_adjustment_modifier_effect.h"
#include "script/modifier_effect/maintenance_modifier_effect.h"
#include "script/modifier_effect/manpower_recovery_modifier_effect.h"
#include "script/modifier_effect/max_current_researches_modifier_effect.h"
#include "script/modifier_effect/max_level_modifier_effect.h"
#include "script/modifier_effect/merchant_ship_stat_modifier_effect.h"
#include "script/modifier_effect/militancy_modifier_effect.h"
#include "script/modifier_effect/military_unit_stat_modifier_effect.h"
#include "script/modifier_effect/mineral_output_modifier_effect.h"
#include "script/modifier_effect/mining_employment_capacity_modifier_effect.h"
#include "script/modifier_effect/monthly_commodity_bonus_modifier_effect.h"
#include "script/modifier_effect/monthly_technology_category_research_modifier_effect.h"
#include "script/modifier_effect/movement_speed_modifier_effect.h"
#include "script/modifier_effect/natural_armor_class_modifier_effect.h"
#include "script/modifier_effect/natural_weapon_modifier_effect.h"
#include "script/modifier_effect/naval_range_modifier_effect.h"
#include "script/modifier_effect/overlord_commodity_tribute_rate_modifier_effect.h"
#include "script/modifier_effect/population_capacity_modifier_effect.h"
#include "script/modifier_effect/population_capacity_modifier_modifier_effect.h"
#include "script/modifier_effect/population_strata_tax_rate_modifier_effect.h"
#include "script/modifier_effect/population_tax_rate_modifier_effect.h"
#include "script/modifier_effect/population_type_bonus_modifier_effect.h"
#include "script/modifier_effect/population_type_militancy_modifier_effect.h"
#include "script/modifier_effect/quarterly_technology_category_research_modifier_effect.h"
#include "script/modifier_effect/reputation_modifier_effect.h"
#include "script/modifier_effect/research_speed_modifier_effect.h"
#include "script/modifier_effect/resource_output_modifier_effect.h"
#include "script/modifier_effect/same_culture_opinion_modifier_effect.h"
#include "script/modifier_effect/save_modifier_effect.h"
#include "script/modifier_effect/scripted_modifier_effect_modifier_effect.h"
#include "script/modifier_effect/ship_stat_modifier_effect.h"
#include "script/modifier_effect/site_attribute_modifier_effect.h"
#include "script/modifier_effect/skill_training_modifier_effect.h"
#include "script/modifier_effect/soldiering_employment_capacity_modifier_effect.h"
#include "script/modifier_effect/species_armor_class_bonus_modifier_effect.h"
#include "script/modifier_effect/spell_modifier_effect.h"
#include "script/modifier_effect/storage_capacity_modifier_effect.h"
#include "script/modifier_effect/taxation_efficiency_modifier_effect.h"
#include "script/modifier_effect/technology_spread_modifier_effect.h"
#include "script/modifier_effect/throughput_modifier_effect.h"
#include "script/modifier_effect/toll_rate_modifier_effect.h"
#include "script/modifier_effect/trade_efficiency_modifier_effect.h"
#include "script/modifier_effect/trade_power_modifier_effect.h"
#include "script/modifier_effect/trait_modifier_effect.h"
#include "script/modifier_effect/trait_of_type_modifier_effect.h"
#include "script/modifier_effect/unit_upgrade_cost_modifier_effect.h"
#include "script/modifier_effect/unrest_modifier_effect.h"
#include "script/modifier_effect/vassal_commodity_tribute_rate_modifier_effect.h"
#include "script/modifier_effect/vassal_opinion_modifier_effect.h"
#include "script/modifier_effect/warship_cost_modifier_effect.h"
#include "script/modifier_effect/weapon_damage_bonus_modifier_effect.h"
#include "script/modifier_effect/weapon_to_hit_bonus_modifier_effect.h"
#include "script/modifier_effect/weight_modifier_effect.h"
#include "util/string_conversion_util.h"

namespace metternich {

template <typename scope_type>
std::unique_ptr<modifier_effect<scope_type>> modifier_effect<scope_type>::from_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	static const std::string monthly_prefix = "monthly_";
	static const std::string bonus_suffix = "_bonus";

	if constexpr (std::is_same_v<scope_type, const character>) {
		if (key == "base_armor_class") {
			return std::make_unique<base_armor_class_modifier_effect>(value);
		} else if (key == "burgher_opinion") {
			return std::make_unique<burgher_opinion_modifier_effect>(value);
		} else if (key == "caster_level") {
			return std::make_unique<caster_level_modifier_effect>(value);
		} else if (key == "challenge_rating") {
			return std::make_unique<challenge_rating_modifier_effect>(value);
		} else if (key == "craft") {
			return std::make_unique<craft_modifier_effect>(value);
		} else if (key == "damage_bonus") {
			return std::make_unique<damage_bonus_modifier_effect>(value);
		} else if (key == "experience_modifier") {
			return std::make_unique<experience_modifier_effect>(value);
		} else if (key == "experience_cost_modifier") {
			return std::make_unique<experience_cost_modifier_effect>(value);
		} else if (key == "general_opinion") {
			return std::make_unique<general_opinion_modifier_effect>(value);
		} else if (key == "health") {
			return std::make_unique<health_modifier_effect>(value);
		} else if (key == "health_per_hit_dice") {
			return std::make_unique<health_per_hit_dice_modifier_effect>(value);
		} else if (key == "hit_dice") {
			return std::make_unique<hit_dice_modifier_effect>(value);
		} else if (key == "level_adjustment") {
			return std::make_unique<level_adjustment_modifier_effect>(value);
		} else if (key == "natural_armor_class") {
			return std::make_unique<natural_armor_class_modifier_effect>(value);
		} else if (key == "natural_weapon") {
			return std::make_unique<natural_weapon_modifier_effect>(value);
		} else if (key == "reputation") {
			return std::make_unique<reputation_modifier_effect>(value);
		} else if (key == "same_culture_opinion") {
			return std::make_unique<same_culture_opinion_modifier_effect>(value);
		} else if (key == "save_bonus") {
			return std::make_unique<save_modifier_effect>(value);
		} else if (key == "skill_training") {
			return std::make_unique<skill_training_modifier_effect>(value);
		} else if (key == "spell") {
			return std::make_unique<spell_modifier_effect>(value);
		} else if (key == "trait") {
			return std::make_unique<trait_modifier_effect>(value);
		} else if (key == "trait_of_type") {
			return std::make_unique<trait_of_type_modifier_effect>(value);
		} else if (key == "vassal_opinion") {
			return std::make_unique<vassal_opinion_modifier_effect>(value);
		} else if (key == "weight") {
			return std::make_unique<weight_modifier_effect>(value);
		} else if (character_stat::try_get_stat(key) != nullptr) {
			return std::make_unique<character_stat_modifier_effect>(character_stat::get_stat(key), value);
		} else if (damage_reduction_type::try_get(key) != nullptr) {
			return std::make_unique<damage_reduction_modifier_effect>(damage_reduction_type::get(key), value);
		}
	} else if constexpr (std::is_same_v<scope_type, const domain>) {
		static const std::string capital_commodity_bonus_prefix = "capital_";
		static const std::string commodity_bonus_per_population_suffix = "_bonus_per_population";
		static const std::string commodity_per_building_infix = "_per_";
		static const std::string merchant_ship_stat_modifier_prefix = "merchant_ship_";
		static const std::string military_unit_type_stat_modifier_suffix = "_modifier";
		static const std::string output_modifier_suffix = "_output_modifier";
		static const std::string research_modifier_suffix = "_research_modifier";
		static const std::string ship_stat_modifier_prefix = "ship_";

		if (key == "artillery_cost_modifier") {
			return std::make_unique<artillery_cost_modifier_effect>(value);
		} else if (key == "building_cost_efficiency") {
			return std::make_unique<building_cost_efficiency_modifier_effect>(value);
		} else if (key == "cavalry_cost_modifier") {
			return std::make_unique<cavalry_cost_modifier_effect>(value);
		} else if (key == "deployment_limit") {
			return std::make_unique<deployment_limit_modifier_effect>(value);
		} else if (key == "diplomatic_penalty_for_expansion_modifier") {
			return std::make_unique<diplomatic_penalty_for_expansion_modifier_effect>(value);
		} else if (key == "free_artillery_promotion") {
			return std::make_unique<free_artillery_promotion_modifier_effect>(value);
		} else if (key == "free_building_class") {
			return std::make_unique<free_building_class_modifier_effect>(value);
		} else if (key == "free_cavalry_promotion") {
			return std::make_unique<free_cavalry_promotion_modifier_effect>(value);
		} else if (key == "free_consulate") {
			return std::make_unique<free_consulate_modifier_effect>(value);
		} else if (key == "free_infantry_promotion") {
			return std::make_unique<free_infantry_promotion_modifier_effect>(value);
		} else if (key == "free_warship_promotion") {
			return std::make_unique<free_warship_promotion_modifier_effect>(value);
		} else if (key == "gain_technologies_known_by_others") {
			return std::make_unique<gain_technologies_known_by_others_modifier_effect>(value);
		} else if (key == "infantry_cost_modifier") {
			return std::make_unique<infantry_cost_modifier_effect>(value);
		} else if (key == "inflation_change") {
			return std::make_unique<inflation_change_modifier_effect>(value);
		} else if (key == "law_cost_modifier") {
			return std::make_unique<law_cost_modifier_effect>(value);
		} else if (key == "leader_cost_modifier") {
			return std::make_unique<leader_cost_modifier_effect>(value);
		} else if (key == "maintenance") {
			return std::make_unique<maintenance_modifier_effect>(value);
		} else if (key == "manpower_recovery_modifier") {
			return std::make_unique<manpower_recovery_modifier_effect>(value);
		} else if (key == "max_current_researches") {
			return std::make_unique<max_current_researches_modifier_effect>(value);
		} else if (key == "monthly_inflation_change") {
			return std::make_unique<inflation_change_modifier_effect>(decimillesimal_int(value) * defines::get()->get_default_months_per_turn());
		} else if (key == "population_tax_rate") {
			return std::make_unique<population_tax_rate_modifier_effect>(value);
		} else if (key == "research_speed_modifier") {
			return std::make_unique<research_speed_modifier_effect>(value);
		} else if (key == "storage_capacity") {
			return std::make_unique<storage_capacity_modifier_effect>(value);
		} else if (key == "toll_rate") {
			return std::make_unique<toll_rate_modifier_effect>(value);
		} else if (key == "unit_upgrade_cost_modifier") {
			return std::make_unique<unit_upgrade_cost_modifier_effect>(value);
		} else if (key == "unrest") {
			return std::make_unique<unrest_modifier_effect>(value);
		} else if (key == "warship_cost_modifier") {
			return std::make_unique<warship_cost_modifier_effect>(value);
		} else if (key == "yearly_inflation_change") {
			return std::make_unique<inflation_change_modifier_effect>(decimillesimal_int(value) * defines::get()->get_default_months_per_turn() / 12);
		} else if (domain_attribute::try_get(key) != nullptr) {
			return std::make_unique<domain_attribute_modifier_effect>(domain_attribute::get(key), value);
		} else if (key.starts_with(capital_commodity_bonus_prefix) && key.ends_with(bonus_suffix) && commodity::try_get(key.substr(capital_commodity_bonus_prefix.size(), key.size() - capital_commodity_bonus_prefix.size() - bonus_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(capital_commodity_bonus_prefix.size(), key.size() - capital_commodity_bonus_prefix.size() - bonus_suffix.size()));
			return std::make_unique<capital_commodity_bonus_modifier_effect>(commodity, value);
		} else if (key.starts_with(capital_commodity_bonus_prefix) && key.ends_with(commodity_bonus_per_population_suffix) && commodity::try_get(key.substr(capital_commodity_bonus_prefix.size(), key.size() - capital_commodity_bonus_prefix.size() - commodity_bonus_per_population_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(capital_commodity_bonus_prefix.size(), key.size() - capital_commodity_bonus_prefix.size() - commodity_bonus_per_population_suffix.size()));
			return std::make_unique<capital_commodity_bonus_per_population_modifier_effect>(commodity, value);
		} else if (key.starts_with(capital_commodity_bonus_prefix) && key.ends_with(output_modifier_suffix) && commodity::try_get(key.substr(capital_commodity_bonus_prefix.size(), key.size() - capital_commodity_bonus_prefix.size() - output_modifier_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(capital_commodity_bonus_prefix.size(), key.size() - capital_commodity_bonus_prefix.size() - output_modifier_suffix.size()));
			return std::make_unique<capital_commodity_output_modifier_effect>(commodity, value);
		} else if (key.ends_with(commodity_bonus_per_population_suffix) && commodity::try_get(key.substr(0, key.size() - commodity_bonus_per_population_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(0, key.size() - commodity_bonus_per_population_suffix.size()));
			return std::make_unique<commodity_bonus_per_population_modifier_effect>(commodity, value);
		}
		
		size_t infix_pos = key.find(commodity_per_building_infix);
		if (infix_pos != std::string::npos && !key.starts_with(commodity_per_building_infix) && !key.ends_with(commodity_per_building_infix) && building_type::try_get(key.substr(infix_pos + commodity_per_building_infix.size(), key.size() - commodity_per_building_infix.size() - infix_pos)) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(0, infix_pos));

			const size_t building_identifier_pos = infix_pos + commodity_per_building_infix.size();
			const building_type *building = building_type::get(key.substr(building_identifier_pos, key.size() - building_identifier_pos));

			return std::make_unique<commodity_bonus_per_building_modifier_effect<scope_type>>(commodity, building, value);
		}
		
		const size_t suffix_pos = key.rfind(military_unit_type_stat_modifier_suffix);
		if (suffix_pos != std::string::npos && key.ends_with(military_unit_type_stat_modifier_suffix)) {
			if (key.starts_with(ship_stat_modifier_prefix)) {
				const std::string stat_name = key.substr(ship_stat_modifier_prefix.size(), key.size() - ship_stat_modifier_prefix.size() - military_unit_type_stat_modifier_suffix.size());

				return std::make_unique<ship_stat_modifier_effect>(stat_name, value);
			} else if (key.starts_with(merchant_ship_stat_modifier_prefix)) {
				const std::string stat_name = key.substr(merchant_ship_stat_modifier_prefix.size(), key.size() - merchant_ship_stat_modifier_prefix.size() - military_unit_type_stat_modifier_suffix.size());

				return std::make_unique<merchant_ship_stat_modifier_effect>(string::to_enum<military_unit_stat>(stat_name), value);
			}
		}
	} else if constexpr (std::is_same_v<scope_type, const province>) {
		if (key == "max_level") {
			return std::make_unique<max_level_modifier_effect>(value);
		} else if (key == "movement_speed_modifier") {
			return std::make_unique<movement_speed_modifier_effect>(value);
		}
	} else if constexpr (std::is_same_v<scope_type, const site>) {
		static const std::string level_suffix = "_level";

		if (key == "base_population_capacity") {
			return std::make_unique<base_population_capacity_modifier_effect>(value);
		} else if (key == "holding_level") {
			return std::make_unique<holding_level_modifier_effect>(value);
		} else if (key == "naval_range") {
			return std::make_unique<naval_range_modifier_effect>(value);
		} else if (key == "population_capacity") {
			return std::make_unique<population_capacity_modifier_effect>(value);
		} else if (key.starts_with(monthly_prefix) && key.ends_with(bonus_suffix) && commodity::try_get(key.substr(monthly_prefix.size(), key.size() - monthly_prefix.size() - bonus_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(monthly_prefix.size(), key.size() - monthly_prefix.size() - bonus_suffix.size()));
			return std::make_unique<monthly_commodity_bonus_modifier_effect>(commodity, value);
		} else if (key.ends_with(level_suffix) && construction_type::try_get(key.substr(0, key.size() - level_suffix.size())) != nullptr) {
			const construction_type *construction_type = construction_type::get(key.substr(0, key.size() - level_suffix.size()));
			return std::make_unique<construction_level_modifier_effect>(construction_type, value);
		} else if (key.ends_with(bonus_suffix)) {
			const size_t commodity_identifier_size = key.size() - bonus_suffix.size();
			const commodity *commodity = commodity::get(key.substr(0, commodity_identifier_size));

			return std::make_unique<commodity_bonus_modifier_effect>(commodity, value);
		}
	}

	if constexpr (std::is_same_v<scope_type, const character> || std::is_same_v<scope_type, military_unit>) {
		if (magic_enum::enum_contains<military_unit_stat>(key)) {
			return std::make_unique<military_unit_stat_modifier_effect<scope_type>>(string::to_enum<military_unit_stat>(key), value);
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const province>) {
		static const std::string commodity_bonus_for_holding_threshold_suffix = "_bonus_for_holding_threshold";

		if (key == "administrative_efficiency") {
			return std::make_unique<administrative_efficiency_modifier_effect<scope_type>>(value);
		} else if (key == "fortification_defense_modifier") {
			return std::make_unique<fortification_defense_modifier_effect<scope_type>>(value);
		} else if (key == "taxation_efficiency") {
			return std::make_unique<taxation_efficiency_modifier_effect<scope_type>>(value);
		} else if (key == "technology_spread_modifier") {
			return std::make_unique<technology_spread_modifier_effect<scope_type>>(value);
		} else if (key.ends_with(commodity_bonus_for_holding_threshold_suffix)) {
			const size_t commodity_identifier_size = key.size() - commodity_bonus_for_holding_threshold_suffix.size();
			const commodity *commodity = commodity::get(key.substr(0, commodity_identifier_size));

			return std::make_unique<commodity_bonus_for_holding_threshold_modifier_effect<scope_type>>(commodity, value);
		} else if (key.ends_with(bonus_suffix) && population_type::try_get(key.substr(0, key.size() - bonus_suffix.size())) != nullptr) {
			const population_type *population_type = population_type::get(key.substr(0, key.size() - bonus_suffix.size()));

			return std::make_unique<population_type_bonus_modifier_effect<scope_type>>(population_type, value);
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const province> || std::is_same_v<scope_type, const site>) {
		static const std::string militancy_modifier_suffix = "_militancy";
		static const std::string output_modifier_suffix = "_output_modifier";
		static const std::string throughput_modifier_suffix = "_throughput_modifier";

		if (key == "agricultural_employment_capacity_modifier") {
			return std::make_unique<agricultural_employment_capacity_modifier_effect<scope_type>>(value);
		} else if (key == "agricultural_output_modifier") {
			return std::make_unique<agricultural_output_modifier_effect<scope_type>>(value);
		} else if (key == "industrial_output_modifier") {
			return std::make_unique<industrial_output_modifier_effect<scope_type>>(value);
		} else if (key == "industrial_throughput_modifier") {
			return std::make_unique<industrial_throughput_modifier_effect<scope_type>>(value);
		} else if (key == "militancy") {
			return std::make_unique<militancy_modifier_effect<scope_type>>(value);
		} else if (key == "mineral_output_modifier") {
			return std::make_unique<mineral_output_modifier_effect<scope_type>>(value);
		} else if (key == "mining_employment_capacity_modifier") {
			return std::make_unique<mining_employment_capacity_modifier_effect<scope_type>>(value);
		} else if (key == "monthly_militancy") {
			return std::make_unique<militancy_modifier_effect<scope_type>>(decimillesimal_int(value) * defines::get()->get_default_months_per_turn());
		} else if (key == "population_capacity_modifier") {
			return std::make_unique<population_capacity_modifier_modifier_effect<scope_type>>(value);
		} else if (key == "resource_output_modifier") {
			return std::make_unique<resource_output_modifier_effect<scope_type>>(value);
		} else if (key == "soldiering_employment_capacity_modifier") {
			return std::make_unique<soldiering_employment_capacity_modifier_effect<scope_type>>(value);
		} else if (key == "throughput_modifier") {
			return std::make_unique<throughput_modifier_effect<scope_type>>(value);
		} else if (key == "trade_efficiency") {
			return std::make_unique<trade_efficiency_modifier_effect<scope_type>>(value);
		} else if (key == "trade_power_modifier") {
			return std::make_unique<trade_power_modifier_effect<scope_type>>(value);
		} else if (key.ends_with(output_modifier_suffix) && commodity::try_get(key.substr(0, key.size() - output_modifier_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(0, key.size() - output_modifier_suffix.size()));
			return std::make_unique<commodity_output_modifier_effect<scope_type>>(commodity, value);
		} else if (key.ends_with(throughput_modifier_suffix) && commodity::try_get(key.substr(0, key.size() - throughput_modifier_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(0, key.size() - throughput_modifier_suffix.size()));
			return std::make_unique<commodity_throughput_modifier_effect<scope_type>>(commodity, value);
		} else if (key.ends_with(militancy_modifier_suffix) && key.starts_with(monthly_prefix) && population_type::try_get(key.substr(monthly_prefix.size(), key.size() - monthly_prefix.size() - militancy_modifier_suffix.size())) != nullptr) {
			const population_type *population_type = population_type::get(key.substr(monthly_prefix.size(), key.size() - monthly_prefix.size() - militancy_modifier_suffix.size()));

			return std::make_unique<population_type_militancy_modifier_effect<scope_type>>(population_type, decimillesimal_int(value) * defines::get()->get_default_months_per_turn());
		} else if (key.ends_with(militancy_modifier_suffix) && key.starts_with(monthly_prefix) && estate::try_get(key.substr(monthly_prefix.size(), key.size() - monthly_prefix.size() - militancy_modifier_suffix.size())) != nullptr) {
			const estate *estate = estate::get(key.substr(monthly_prefix.size(), key.size() - monthly_prefix.size() - militancy_modifier_suffix.size()));

			return std::make_unique<population_type_militancy_modifier_effect<scope_type>>(estate, decimillesimal_int(value) * defines::get()->get_default_months_per_turn());
		} else if (key.ends_with(militancy_modifier_suffix) && population_type::try_get(key.substr(0, key.size() - militancy_modifier_suffix.size())) != nullptr) {
			const population_type *population_type = population_type::get(key.substr(0, key.size() - militancy_modifier_suffix.size()));

			return std::make_unique<population_type_militancy_modifier_effect<scope_type>>(population_type, value);
		} else if (key.ends_with(militancy_modifier_suffix) && estate::try_get(key.substr(0, key.size() - militancy_modifier_suffix.size())) != nullptr) {
			const estate *estate = estate::get(key.substr(0, key.size() - militancy_modifier_suffix.size()));

			return std::make_unique<population_type_militancy_modifier_effect<scope_type>>(estate, value);
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const site>) {
		if (site_attribute::try_get(key) != nullptr) {
			return std::make_unique<site_attribute_modifier_effect<scope_type>>(site_attribute::get(key), value);
		}
	}

	if (key == "scripted_modifier_effect") {
		return std::make_unique<scripted_modifier_effect_modifier_effect<scope_type>>(value);
	}

	throw std::runtime_error(std::format("Invalid property modifier effect: \"{}\".", key));
}

template <typename scope_type>
std::unique_ptr<modifier_effect<scope_type>> modifier_effect<scope_type>::from_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	std::unique_ptr<modifier_effect> modifier_effect;

	if constexpr (std::is_same_v<scope_type, const character>) {
		if (tag == "attribute_skill_bonus") {
			modifier_effect = std::make_unique<attribute_skill_bonus_modifier_effect>();
		} else if (tag == "natural_weapon_count") {
			modifier_effect = std::make_unique<natural_weapon_modifier_effect>();
		} else if (tag == "species_armor_class_bonus") {
			modifier_effect = std::make_unique<species_armor_class_bonus_modifier_effect>();
		} else if (tag == "spell") {
			modifier_effect = std::make_unique<spell_modifier_effect>();
		} else if (tag == "trait") {
			modifier_effect = std::make_unique<trait_modifier_effect>();
		} else if (tag == "weapon_damage_bonus") {
			modifier_effect = std::make_unique<weapon_damage_bonus_modifier_effect>();
		} else if (tag == "weapon_to_hit_bonus") {
			modifier_effect = std::make_unique<weapon_to_hit_bonus_modifier_effect>();
		} else if (character_stat::try_get_stat(tag) != nullptr) {
			modifier_effect = std::make_unique<character_stat_modifier_effect>(character_stat::get_stat(tag));
		}
	} else if constexpr (std::is_same_v<scope_type, const domain>) {
		if (tag == "ai_building_desire") {
			modifier_effect = std::make_unique<ai_building_desire_modifier_effect>();
		} else if (tag == "building_cost_efficiency") {
			modifier_effect = std::make_unique<building_cost_efficiency_modifier_effect>();
		} else if (tag == "commodity_bonus_per_holding") {
			modifier_effect = std::make_unique<commodity_bonus_per_holding_modifier_effect<scope_type>>();
		} else if (tag == "monthly_technology_category_research") {
			modifier_effect = std::make_unique<monthly_technology_category_research_modifier_effect>();
		} else if (tag == "overlord_commodity_tribute_rate_modifier") {
			modifier_effect = std::make_unique<overlord_commodity_tribute_rate_modifier_effect>();
		} else if (tag == "population_strata_tax_rate") {
			modifier_effect = std::make_unique<population_strata_tax_rate_modifier_effect>();
		} else if (tag == "quarterly_technology_category_research") {
			modifier_effect = std::make_unique<quarterly_technology_category_research_modifier_effect>();
		} else if (tag == "storage_capacity") {
			modifier_effect = std::make_unique<storage_capacity_modifier_effect>();
		} else if (tag == "research_speed_modifier") {
			modifier_effect = std::make_unique<research_speed_modifier_effect>();
		} else if (tag == "vassal_commodity_tribute_rate") {
			modifier_effect = std::make_unique<vassal_commodity_tribute_rate_modifier_effect>();
		}
	} else if constexpr (std::is_same_v<scope_type, const site>) {
		if (tag == "employment_capacity") {
			modifier_effect = std::make_unique<employment_capacity_modifier_effect>();
		}
	}
	
	if constexpr (std::is_same_v<scope_type, const character> || std::is_same_v<scope_type, const domain>) {
		if (tag == "military_unit_stat") {
			modifier_effect = std::make_unique<military_unit_stat_modifier_effect<scope_type>>();
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const province>) {
		if (tag == "technology_spread_modifier") {
			modifier_effect = std::make_unique<technology_spread_modifier_effect<scope_type>>();
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const province> || std::is_same_v<scope_type, const site>) {
		if (tag == "commodity_output_modifier") {
			modifier_effect = std::make_unique<commodity_output_modifier_effect<scope_type>>();
		} else if (tag == "employment_capacity_modifier") {
			modifier_effect = std::make_unique<employment_capacity_modifier_modifier_effect<scope_type>>();
		}
	}

	if (modifier_effect == nullptr) {
		throw std::runtime_error(std::format("Invalid scope modifier effect: \"{}\".", tag));
	}

	scope.process(modifier_effect.get());

	return modifier_effect;
}

}
