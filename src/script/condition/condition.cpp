#include "metternich.h"

#include "script/condition/condition.h"

#include "character/character.h"
#include "character/character_game_data.h"
#include "database/gsml_operator.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "population/population_unit.h"
#include "script/condition/advisor_condition.h"
#include "script/condition/age_category_condition.h"
#include "script/condition/age_condition.h"
#include "script/condition/any_character_condition.h"
#include "script/condition/any_holding_condition.h"
#include "script/condition/any_known_domain_condition.h"
#include "script/condition/any_nearby_province_condition.h"
#include "script/condition/any_neighbor_country_condition.h"
#include "script/condition/any_neighbor_province_condition.h"
#include "script/condition/any_population_unit_condition.h"
#include "script/condition/any_site_condition.h"
#include "script/condition/any_subject_domain_condition.h"
#include "script/condition/artillery_condition.h"
#include "script/condition/attacking_commander_condition.h"
#include "script/condition/attribute_check_chance_condition.h"
#include "script/condition/available_employment_condition.h"
#include "script/condition/can_gain_building_class_condition.h"
#include "script/condition/can_gain_technology_condition.h"
#include "script/condition/can_gain_trait_condition.h"
#include "script/condition/capital_condition.h"
#include "script/condition/capital_scope_condition.h"
#include "script/condition/caster_level_condition.h"
#include "script/condition/cavalry_condition.h"
#include "script/condition/character_condition.h"
#include "script/condition/character_class_condition.h"
#include "script/condition/character_stat_condition.h"
#include "script/condition/character_stat_modifier_condition.h"
#include "script/condition/class_skill_condition.h"
#include "script/condition/coastal_condition.h"
#include "script/condition/commodity_condition.h"
#include "script/condition/condition_base.ipp"
#include "script/condition/consciousness_condition.h"
#include "script/condition/construction_level_condition.h"
#include "script/condition/core_condition.h"
#include "script/condition/cultural_group_condition.h"
#include "script/condition/culture_condition.h"
#include "script/condition/discovered_province_condition.h"
#include "script/condition/discovered_region_condition.h"
#include "script/condition/divine_rank_condition.h"
#include "script/condition/domain_condition.h"
#include "script/condition/domain_attribute_condition.h"
#include "script/condition/domain_exists_condition.h"
#include "script/condition/domain_scope_condition.h"
#include "script/condition/domain_skill_condition.h"
#include "script/condition/domain_type_condition.h"
#include "script/condition/dungeon_condition.h"
#include "script/condition/dynasty_condition.h"
#include "script/condition/event_condition.h"
#include "script/condition/feature_condition.h"
#include "script/condition/game_rule_condition.h"
#include "script/condition/government_group_condition.h"
#include "script/condition/government_type_condition.h"
#include "script/condition/has_building_condition.h"
#include "script/condition/has_building_class_condition.h"
#include "script/condition/has_character_condition.h"
#include "script/condition/has_flag_condition.h"
#include "script/condition/has_population_culture_condition.h"
#include "script/condition/has_population_ideology_condition.h"
#include "script/condition/has_population_religion_condition.h"
#include "script/condition/has_population_type_condition.h"
#include "script/condition/has_resource_condition.h"
#include "script/condition/has_route_condition.h"
#include "script/condition/has_terrain_condition.h"
#include "script/condition/holding_level_condition.h"
#include "script/condition/holding_type_condition.h"
#include "script/condition/home_site_scope_condition.h"
#include "script/condition/ideology_condition.h"
#include "script/condition/immortal_condition.h"
#include "script/condition/independent_condition.h"
#include "script/condition/infantry_condition.h"
#include "script/condition/inflation_condition.h"
#include "script/condition/is_military_unit_category_available_condition.h"
#include "script/condition/item_condition.h"
#include "script/condition/law_condition.h"
#include "script/condition/level_condition.h"
#include "script/condition/literacy_rate_condition.h"
#include "script/condition/major_divine_domain_condition.h"
#include "script/condition/militancy_condition.h"
#include "script/condition/military_unit_category_condition.h"
#include "script/condition/military_unit_domain_condition.h"
#include "script/condition/military_unit_type_condition.h"
#include "script/condition/minor_divine_domain_condition.h"
#include "script/condition/month_condition.h"
#include "script/condition/mythic_path_condition.h"
#include "script/condition/near_water_condition.h"
#include "script/condition/office_condition.h"
#include "script/condition/opinion_condition.h"
#include "script/condition/overlord_scope_condition.h"
#include "script/condition/owns_province_condition.h"
#include "script/condition/owns_site_condition.h"
#include "script/condition/pathway_condition.h"
#include "script/condition/playable_condition.h"
#include "script/condition/population_condition.h"
#include "script/condition/population_scaled_commodity_condition.h"
#include "script/condition/population_type_condition.h"
#include "script/condition/population_type_percent_condition.h"
#include "script/condition/produces_commodity_condition.h"
#include "script/condition/primary_attribute_condition.h"
#include "script/condition/promotion_condition.h"
#include "script/condition/province_condition.h"
#include "script/condition/province_count_condition.h"
#include "script/condition/province_level_condition.h"
#include "script/condition/provincial_capital_condition.h"
#include "script/condition/random_chance_condition.h"
#include "script/condition/rank_condition.h"
#include "script/condition/realm_condition.h"
#include "script/condition/region_condition.h"
#include "script/condition/religion_condition.h"
#include "script/condition/religious_group_condition.h"
#include "script/condition/reputation_condition.h"
#include "script/condition/resource_condition.h"
#include "script/condition/river_condition.h"
#include "script/condition/root_character_condition.h"
#include "script/condition/ruler_condition.h"
#include "script/condition/ruler_scope_condition.h"
#include "script/condition/ruling_party_ideology_condition.h"
#include "script/condition/ruling_party_policy_condition.h"
#include "script/condition/saved_building_condition.h"
#include "script/condition/saved_scope_condition.h"
#include "script/condition/scripted_condition_condition.h"
#include "script/condition/scripted_modifier_condition.h"
#include "script/condition/site_attribute_condition.h"
#include "script/condition/site_condition.h"
#include "script/condition/site_scope_condition.h"
#include "script/condition/skill_condition.h"
#include "script/condition/skill_training_condition.h"
#include "script/condition/source_character_condition.h"
#include "script/condition/source_province_scope_condition.h"
#include "script/condition/source_site_condition.h"
#include "script/condition/source_site_scope_condition.h"
#include "script/condition/species_condition.h"
#include "script/condition/spell_condition.h"
#include "script/condition/subject_type_condition.h"
#include "script/condition/taxon_condition.h"
#include "script/condition/technology_condition.h"
#include "script/condition/terrain_condition.h"
#include "script/condition/tier_condition.h"
#include "script/condition/trait_condition.h"
#include "script/condition/war_condition.h"
#include "script/condition/wealth_inflated_condition.h"
#include "script/condition/year_condition.h"
#include "script/scope_traits.h"
#include "unit/military_unit.h"

namespace metternich {

template <typename scope_type>
std::unique_ptr<const condition_base<scope_type, read_only_context>> condition<scope_type>::from_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const gsml_operator condition_operator = property.get_operator();
	const std::string &value = property.get_value();

	if constexpr (std::is_same_v<scope_type, character>) {
		if (key == "age_category") {
			return std::make_unique<age_category_condition>(value, condition_operator);
		} else if (key == "age") {
			return std::make_unique<age_condition>(value, condition_operator);
		} else if (key == "can_gain_trait") {
			return std::make_unique<can_gain_trait_condition>(value, condition_operator);
		} else if (key == "caster_level") {
			return std::make_unique<caster_level_condition>(value, condition_operator);
		} else if (key == "character") {
			return std::make_unique<character_condition>(value, condition_operator);
		} else if (key == "character_class") {
			return std::make_unique<character_class_condition>(value, condition_operator);
		} else if (key == "class_skill") {
			return std::make_unique<class_skill_condition>(value, condition_operator);
		} else if (key == "divine_rank") {
			return std::make_unique<divine_rank_condition>(value, condition_operator);
		} else if (key == "immortal") {
			return std::make_unique<immortal_condition>(value, condition_operator);
		} else if (key == "level") {
			return std::make_unique<level_condition>(value, condition_operator);
		} else if (key == "major_divine_domain") {
			return std::make_unique<major_divine_domain_condition>(value, condition_operator);
		} else if (key == "minor_divine_domain") {
			return std::make_unique<minor_divine_domain_condition>(value, condition_operator);
		} else if (key == "mythic_path") {
			return std::make_unique<mythic_path_condition>(value, condition_operator);
		} else if (key == "office") {
			return std::make_unique<office_condition>(value, condition_operator);
		} else if (key == "primary_attribute") {
			return std::make_unique<primary_attribute_condition>(value, condition_operator);
		} else if (key == "reputation") {
			return std::make_unique<reputation_condition>(value, condition_operator);
		} else if (key == "skill_training") {
			return std::make_unique<skill_training_condition>(value, condition_operator);
		} else if (key == "spell") {
			return std::make_unique<spell_condition>(value, condition_operator);
		} else if (key == "trait") {
			return std::make_unique<trait_condition>(value, condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, domain>) {
		static const std::string population_scaled_commodity_prefix = "population_scaled_";

		if (key == "advisor") {
			return std::make_unique<advisor_condition>(value, condition_operator);
		} else if (key == "discovered_province") {
			return std::make_unique<discovered_province_condition>(value, condition_operator);
		} else if (key == "discovered_region") {
			return std::make_unique<discovered_region_condition>(value, condition_operator);
		} else if (key == "domain_type") {
			return std::make_unique<domain_type_condition>(value, condition_operator);
		} else if (key == "government_group") {
			return std::make_unique<government_group_condition>(value, condition_operator);
		} else if (key == "government_type") {
			return std::make_unique<government_type_condition>(value, condition_operator);
		} else if (key == "has_character") {
			return std::make_unique<has_character_condition>(value, condition_operator);
		} else if (key == "independent") {
			return std::make_unique<independent_condition>(value, condition_operator);
		} else if (key == "inflation") {
			return std::make_unique<inflation_condition>(value, condition_operator);
		} else if (key == "is_military_unit_category_available") {
			return std::make_unique<is_military_unit_category_available_condition>(value, condition_operator);
		} else if (key == "owns_province") {
			return std::make_unique<owns_province_condition>(value, condition_operator);
		} else if (key == "owns_site") {
			return std::make_unique<owns_site_condition>(value, condition_operator);
		} else if (key == "province_count") {
			return std::make_unique<province_count_condition>(value, condition_operator);
		} else if (key == "rank") {
			return std::make_unique<rank_condition>(value, condition_operator);
		} else if (key == "ruler") {
			return std::make_unique<ruler_condition>(value, condition_operator);
		} else if (key == "ruling_party_ideology") {
			return std::make_unique<ruling_party_ideology_condition>(value, condition_operator);
		} else if (key == "ruling_party_policy") {
			return std::make_unique<ruling_party_policy_condition>(value, condition_operator);
		} else if (key == "subject_type") {
			return std::make_unique<subject_type_condition>(value, condition_operator);
		} else if (key == "tier") {
			return std::make_unique<tier_condition>(value, condition_operator);
		} else if (key == "wealth_inflated") {
			return std::make_unique<wealth_inflated_condition>(value, condition_operator);
		} else if (domain_attribute::try_get(key) != nullptr) {
			return std::make_unique<domain_attribute_condition>(domain_attribute::get(key), value, condition_operator);
		} else if (key.starts_with(population_scaled_commodity_prefix) && commodity::try_get(key.substr(population_scaled_commodity_prefix.size(), key.size() - population_scaled_commodity_prefix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(population_scaled_commodity_prefix.size(), key.size() - population_scaled_commodity_prefix.size()));
			return std::make_unique<population_scaled_commodity_condition>(commodity, value, condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, military_unit>) {
		if (key == "artillery") {
			return std::make_unique<artillery_condition>(value, condition_operator);
		} else if (key == "cavalry") {
			return std::make_unique<cavalry_condition>(value, condition_operator);
		} else if (key == "infantry") {
			return std::make_unique<infantry_condition>(value, condition_operator);
		} else if (key == "military_unit_domain") {
			return std::make_unique<military_unit_domain_condition>(value, condition_operator);
		} else if (key == "military_unit_type") {
			return std::make_unique<military_unit_type_condition>(value, condition_operator);
		} else if (key == "promotion") {
			return std::make_unique<promotion_condition>(value, condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, population_unit>) {
		if (key == "consciousness") {
			return std::make_unique<consciousness_condition<scope_type>>(value, condition_operator);
		} else if (key == "ideology") {
			return std::make_unique<ideology_condition>(value, condition_operator);
		} else if (key == "militancy") {
			return std::make_unique<militancy_condition<scope_type>>(value, condition_operator);
		} else if (key == "population_type") {
			return std::make_unique<population_type_condition>(value, condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, province>) {
		if (key == "province_level") {
			return std::make_unique<province_level_condition>(value, condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, site>) {
		if (key == "available_employment") {
			return std::make_unique<available_employment_condition>(value, condition_operator);
		} else if (key == "can_gain_building_class") {
			return std::make_unique<can_gain_building_class_condition>(value, condition_operator);
		} else if (key == "holding_level") {
			return std::make_unique<holding_level_condition>(value, condition_operator);
		} else if (key == "holding_type") {
			return std::make_unique<holding_type_condition>(value, condition_operator);
		} else if (key == "resource") {
			return std::make_unique<resource_condition>(value, condition_operator);
		} else if (key == "river") {
			return std::make_unique<river_condition>(value, condition_operator);
		} else if (key == "site") {
			return std::make_unique<site_condition>(value, condition_operator);
		} else if (construction_type::try_get(key) != nullptr) {
			return std::make_unique<construction_level_condition>(construction_type::get(key), value, condition_operator);
		} else if (site_attribute::try_get(key) != nullptr) {
			return std::make_unique<site_attribute_condition>(site_attribute::get(key), value, condition_operator);
		}
	}
	
	if constexpr (std::is_same_v<scope_type, character> || std::is_same_v<scope_type, domain>) {
		if (key == "dynasty") {
			return std::make_unique<dynasty_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_flag") {
			return std::make_unique<has_flag_condition<scope_type>>(value, condition_operator);
		} else if (key == "item") {
			return std::make_unique<item_condition<scope_type>>(value, condition_operator);
		} else if (key == "playable") {
			return std::make_unique<playable_condition<scope_type>>(value, condition_operator);
		} else if (key == "war") {
			return std::make_unique<war_condition<scope_type>>(value, condition_operator);
		}
	}
	
	if constexpr (std::is_same_v<scope_type, character> || std::is_same_v<scope_type, military_unit>) {
		if (key == "military_unit_category") {
			return std::make_unique<military_unit_category_condition<scope_type>>(value, condition_operator);
		}
	}
	
	if constexpr (std::is_same_v<scope_type, character> || std::is_same_v<scope_type, population_unit>) {
		if (key == "species") {
			return std::make_unique<species_condition<scope_type>>(value, condition_operator);
		} else if (key == "taxon") {
			return std::make_unique<taxon_condition<scope_type>>(value, condition_operator);
		}
	}
	
	if constexpr (std::is_same_v<scope_type, character> || std::is_same_v<scope_type, domain> || std::is_same_v<scope_type, province> || std::is_same_v<scope_type, site>) {
		if (key == "scripted_modifier") {
			return std::make_unique<scripted_modifier_condition<scope_type>>(value, condition_operator);
		}
	}
	
	if constexpr (std::is_same_v<scope_type, domain> || std::is_same_v<scope_type, province>) {
		if (key == "can_gain_technology") {
			return std::make_unique<can_gain_technology_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_resource") {
			return std::make_unique<has_resource_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_terrain") {
			return std::make_unique<has_terrain_condition<scope_type>>(value, condition_operator);
		} else if (key == "produces_commodity") {
			return std::make_unique<produces_commodity_condition<scope_type>>(value, condition_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, domain> || std::is_same_v<scope_type, province> || std::is_same_v<scope_type, site>) {
		if (key == "average_consciousness") {
			return std::make_unique<consciousness_condition<scope_type>>(value, condition_operator);
		} else if (key == "average_militancy") {
			return std::make_unique<militancy_condition<scope_type>>(value, condition_operator);
		} else if (key == "capital") {
			return std::make_unique<capital_condition<scope_type>>(value, condition_operator);
		} else if (key == "coastal") {
			return std::make_unique<coastal_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_building") {
			return std::make_unique<has_building_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_building_class") {
			return std::make_unique<has_building_class_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_population_culture") {
			return std::make_unique<has_population_culture_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_population_ideology") {
			return std::make_unique<has_population_ideology_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_population_religion") {
			return std::make_unique<has_population_religion_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_population_type") {
			return std::make_unique<has_population_type_condition<scope_type>>(value, condition_operator);
		} else if (key == "population") {
			return std::make_unique<population_condition<scope_type>>(value, condition_operator);
		} else if (population_type::try_get(key) != nullptr) {
			return std::make_unique<population_type_percent_condition<scope_type>>(population_type::get(key), value, condition_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, domain> || std::is_same_v<scope_type, population_unit> || std::is_same_v<scope_type, province> || std::is_same_v<scope_type, site>) {
		if (key == "literacy_rate") {
			return std::make_unique<literacy_rate_condition<scope_type>>(value, condition_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, province> || std::is_same_v<scope_type, site>) {
		if (key == "core") {
			return std::make_unique<core_condition<scope_type>>(value, condition_operator);
		} else if (key == "feature") {
			return std::make_unique<feature_condition<scope_type>>(value, condition_operator);
		} else if (key == "has_route") {
			return std::make_unique<has_route_condition<scope_type>>(value, condition_operator);
		} else if (key == "near_water") {
			return std::make_unique<near_water_condition<scope_type>>(value, condition_operator);
		} else if (key == "pathway") {
			return std::make_unique<pathway_condition<scope_type>>(value, condition_operator);
		} else if (key == "provincial_capital") {
			return std::make_unique<provincial_capital_condition<scope_type>>(value, condition_operator);
		} else if (key == "region") {
			return std::make_unique<region_condition<scope_type>>(value, condition_operator);
		} else if (key == "terrain") {
			return std::make_unique<terrain_condition<scope_type>>(value, condition_operator);
		}
	}

	if constexpr (scope_has_events<scope_type>) {
		if (key == "event") {
			return std::make_unique<event_condition<scope_type>>(value, condition_operator);
		}
	}

	if (key == "cultural_group") {
		return std::make_unique<cultural_group_condition<scope_type>>(value, condition_operator);
	} else if (key == "culture" && condition_operator == gsml_operator::assignment) {
		return std::make_unique<culture_condition<scope_type>>(value, condition_operator);
	} else if (key == "domain") {
		return std::make_unique<domain_condition<scope_type>>(value, condition_operator);
	} else if (key == "domain_exists") {
		return std::make_unique<domain_exists_condition<scope_type>>(value, condition_operator);
	} else if (key == "dungeon") {
		return std::make_unique<dungeon_condition<scope_type>>(value, condition_operator);
	} else if (key == "game_rule") {
		return std::make_unique<game_rule_condition<scope_type>>(value, condition_operator);
	} else if (key == "law" && condition_operator == gsml_operator::assignment) {
		return std::make_unique<law_condition<scope_type>>(value, condition_operator);
	} else if (key == "month") {
		return std::make_unique<month_condition<scope_type>>(value, condition_operator);
	} else if (key == "random_chance") {
		return std::make_unique<random_chance_condition<scope_type>>(value, condition_operator);
	} else if (key == "realm") {
		return std::make_unique<realm_condition<scope_type>>(value, condition_operator);
	} else if (key == "religion" && condition_operator == gsml_operator::assignment) {
		return std::make_unique<religion_condition<scope_type>>(value, condition_operator);
	} else if (key == "religious_group") {
		return std::make_unique<religious_group_condition<scope_type>>(value, condition_operator);
	} else if (key == "root_character") {
		return std::make_unique<root_character_condition<scope_type>>(value, condition_operator);
	} else if (key == "scripted_condition") {
		return std::make_unique<scripted_condition_condition<scope_type>>(value, condition_operator);
	} else if (key == "source_character") {
		return std::make_unique<source_character_condition<scope_type>>(value, condition_operator);
	} else if (key == "source_site") {
		return std::make_unique<source_site_condition<scope_type>>(value, condition_operator);
	} else if (key == "technology") {
		return std::make_unique<technology_condition<scope_type>>(value, condition_operator);
	} else if (key == "year") {
		return std::make_unique<year_condition<scope_type>>(value, condition_operator);
	}

	if constexpr (std::is_same_v<scope_type, character>) {
		if (domain_skill::try_get(key) != nullptr) {
			return std::make_unique<domain_skill_condition>(domain_skill::get(key), value, condition_operator);
		} else if (skill::try_get(key) != nullptr) {
			return std::make_unique<skill_condition>(skill::get(key), value, condition_operator);
		} else if (character_stat::try_get_stat(key) != nullptr) {
			return std::make_unique<character_stat_condition>(character_stat::get_stat(key), value, condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, domain>) {
		if (commodity::try_get(key) != nullptr) {
			return std::make_unique<commodity_condition>(commodity::get(key), value, condition_operator);
		}
	}

	return condition_base<scope_type, read_only_context>::from_gsml_property(property);
}

template <typename scope_type>
std::unique_ptr<const condition_base<scope_type, read_only_context>> condition<scope_type>::from_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const gsml_operator condition_operator = scope.get_operator();
	std::unique_ptr<condition_base<scope_type, read_only_context>> condition;

	if constexpr (std::is_same_v<scope_type, character>) {
		if (tag == "character_class") {
			condition = std::make_unique<character_class_condition>(condition_operator);
		} else if (tag == "home_site") {
			condition = std::make_unique<home_site_scope_condition>(condition_operator);
		} else if (tag == "item") {
			condition = std::make_unique<item_condition<scope_type>>(condition_operator);
		} else if (tag == "stat_modifier") {
			condition = std::make_unique<character_stat_modifier_condition>(condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, domain>) {
		if (tag == "any_character") {
			condition = std::make_unique<any_character_condition>(condition_operator);
		} else if (tag == "any_known_domain") {
			condition = std::make_unique<any_known_domain_condition>(condition_operator);
		} else if (tag == "any_neighbor_country") {
			condition = std::make_unique<any_neighbor_country_condition>(condition_operator);
		} else if (tag == "any_subject_domain") {
			condition = std::make_unique<any_subject_domain_condition>(condition_operator);
		} else if (tag == "capital") {
			condition = std::make_unique<capital_scope_condition>(condition_operator);
		} else if (tag == "opinion") {
			condition = std::make_unique<opinion_condition>(condition_operator);
		} else if (tag == "overlord") {
			condition = std::make_unique<overlord_scope_condition>(condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, population_unit>) {
		if (tag == "site") {
			condition = std::make_unique<site_scope_condition>(condition_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, province>) {
		if (tag == "any_nearby_province") {
			condition = std::make_unique<any_nearby_province_condition>(condition_operator);
		} else if (tag == "any_neighbor_province") {
			condition = std::make_unique<any_neighbor_province_condition>(condition_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, character> || std::is_same_v<scope_type, domain>) {
		if (tag == "attribute_check_chance") {
			condition = std::make_unique<attribute_check_chance_condition<scope_type>>(condition_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, domain> || std::is_same_v<scope_type, province>) {
		if (tag == "any_holding") {
			condition = std::make_unique<any_holding_condition<scope_type>>(condition_operator);
		} else if (tag == "any_site") {
			condition = std::make_unique<any_site_condition<scope_type>>(condition_operator);
		} else if (tag == "ruler") {
			condition = std::make_unique<ruler_scope_condition<scope_type>>(condition_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, domain> || std::is_same_v<scope_type, province> || std::is_same_v<scope_type, site>) {
		if (tag == "any_population_unit") {
			condition = std::make_unique<any_population_unit_condition<scope_type>>(condition_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, population_unit> || std::is_same_v<scope_type, site>) {
		if (tag == "province") {
			condition = std::make_unique<province_condition<scope_type>>(condition_operator);
		}
	}

	if (tag == "attacking_commander") {
		condition = std::make_unique<attacking_commander_condition<scope_type>>(condition_operator);
	} else if (tag == "domain") {
		condition = std::make_unique<domain_scope_condition<scope_type>>(condition_operator);
	} else if (tag == "saved_building") {
		condition = std::make_unique<saved_building_condition<scope_type>>(condition_operator);
	} else if (tag == "saved_character_scope") {
		condition = std::make_unique<saved_scope_condition<scope_type, character, read_only_context, metternich::condition<character>>>(condition_operator);
	} else if (tag == "saved_domain_scope") {
		condition = std::make_unique<saved_scope_condition<scope_type, domain, read_only_context, metternich::condition<domain>>>(condition_operator);
	} else if (tag == "saved_province_scope") {
		condition = std::make_unique<saved_scope_condition<scope_type, province, read_only_context, metternich::condition<province>>>(condition_operator);
	} else if (tag == "saved_site_scope") {
		condition = std::make_unique<saved_scope_condition<scope_type, site, read_only_context, metternich::condition<site>>>(condition_operator);
	} else if (tag == "source_province") {
		condition = std::make_unique<source_province_scope_condition<scope_type>>(condition_operator);
	} else if (tag == "source_site") {
		condition = std::make_unique<source_site_scope_condition<scope_type>>(condition_operator);
	}

	if (condition != nullptr) {
		condition->process_gsml_data(scope);
		return condition;
	}

	return condition_base<scope_type, read_only_context>::template from_gsml_scope<metternich::condition<scope_type>>(scope);
}

template <typename scope_type>
const domain *condition<scope_type>::get_scope_domain(const scope_type *scope)
{
	if constexpr (std::is_same_v<scope_type, character>) {
		return scope->get_game_data()->get_domain();
	} else if constexpr (std::is_same_v<scope_type, domain>) {
		return scope;
	} else if constexpr (std::is_same_v<scope_type, military_unit>) {
		return scope->get_owner();
	} else if constexpr (std::is_same_v<scope_type, population_unit>) {
		return scope->get_domain();
	} else if constexpr (std::is_same_v<scope_type, province> || std::is_same_v<scope_type, site>) {
		return scope->get_game_data()->get_owner();
	}
}

template <typename scope_type>
const province *condition<scope_type>::get_scope_province(const scope_type *scope)
{
	if constexpr (std::is_same_v<scope_type, population_unit>) {
		return scope->get_province();
	} else if constexpr (std::is_same_v<scope_type, province>) {
		return scope;
	} else if constexpr (std::is_same_v<scope_type, site>) {
		return scope->get_game_data()->get_province();
	}
}

}
