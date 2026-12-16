#pragma once

#include "script/effect/effect.h"

#include "character/character.h"
#include "character/character_game_data.h"
#include "domain/domain.h"
#include "domain/office.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "population/population_unit.h"
#include "script/effect/add_building_class_effect.h"
#include "script/effect/any_known_domain_effect.h"
#include "script/effect/any_neighbor_country_effect.h"
#include "script/effect/any_population_unit_effect.h"
#include "script/effect/attribute_check_effect.h"
#include "script/effect/battle_effect.h"
#include "script/effect/buildings_effect.h"
#include "script/effect/capital_effect.h"
#include "script/effect/change_opinion_effect.h"
#include "script/effect/clear_flag_effect.h"
#include "script/effect/commodity_effect.h"
#include "script/effect/commodity_percent_effect.h"
#include "script/effect/consciousness_effect.h"
#include "script/effect/create_character_effect.h"
#include "script/effect/create_enemy_effect.h"
#include "script/effect/create_military_unit_effect.h"
#include "script/effect/damage_effect.h"
#include "script/effect/delayed_effect.h"
#include "script/effect/domain_scope_effect.h"
#include "script/effect/effect_branch_type.h"
#include "script/effect/else_effect.h"
#include "script/effect/else_if_effect.h"
#include "script/effect/event_effect.h"
#include "script/effect/event_group_effect.h"
#include "script/effect/experience_effect.h"
#include "script/effect/explore_dungeon_effect.h"
#include "script/effect/for_effect.h"
#include "script/effect/free_technologies_effect.h"
#include "script/effect/gain_item_effect.h"
#include "script/effect/healing_effect.h"
#include "script/effect/hidden_effect.h"
#include "script/effect/if_effect.h"
#include "script/effect/inflation_effect.h"
#include "script/effect/location_effect.h"
#include "script/effect/lose_item_effect.h"
#include "script/effect/militancy_effect.h"
#include "script/effect/office_holder_effect.h"
#include "script/effect/opinion_modifiers_effect.h"
#include "script/effect/population_scaled_commodity_effect.h"
#include "script/effect/random_effect.h"
#include "script/effect/random_holding_effect.h"
#include "script/effect/random_known_domain_effect.h"
#include "script/effect/random_list_effect.h"
#include "script/effect/random_neighbor_country_effect.h"
#include "script/effect/save_scope_as_effect.h"
#include "script/effect/save_string_as_effect.h"
#include "script/effect/saved_scope_effect.h"
#include "script/effect/scaled_militancy_effect.h"
#include "script/effect/scripted_effect_effect.h"
#include "script/effect/scripted_modifiers_effect.h"
#include "script/effect/set_flag_effect.h"
#include "script/effect/skill_check_effect.h"
#include "script/effect/source_site_effect.h"
#include "script/effect/status_effect_effect.h"
#include "script/effect/technologies_effect.h"
#include "script/effect/tooltip_effect.h"
#include "script/effect/traits_effect.h"
#include "script/effect/wealth_inflated_effect.h"
#include "script/scope_traits.h"
#include "unit/military_unit.h"
#include "util/assert_util.h"

namespace metternich {

template <typename scope_type>
std::unique_ptr<effect<scope_type>> effect<scope_type>::from_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const gsml_operator effect_operator = property.get_operator();
	const std::string &value = property.get_value();

	if constexpr (std::is_same_v<scope_type, const character>) {
		if (key == "damage") {
			return std::make_unique<damage_effect>(value, effect_operator);
		} else if (key == "experience") {
			return std::make_unique<experience_effect>(value, effect_operator);
		} else if (key == "healing") {
			return std::make_unique<healing_effect>(value, effect_operator);
		} else if (key == "status_effect") {
			return std::make_unique<status_effect_effect>(value, effect_operator);
		} else if (key == "traits") {
			return std::make_unique<traits_effect>(value, effect_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, const domain>) {
		static const std::string percent_suffix = "_percent";
		static const std::string population_scaled_commodity_prefix = "population_scaled_";

		if (key == "create_military_unit") {
			return std::make_unique<create_military_unit_effect>(value, effect_operator);
		} else if (key == "explore_dungeon") {
			return std::make_unique<explore_dungeon_effect>(value, effect_operator);
		} else if (key == "free_technologies") {
			return std::make_unique<free_technologies_effect>(value, effect_operator);
		} else if (key == "inflation") {
			return std::make_unique<inflation_effect>(value, effect_operator);
		} else if (key == "wealth_inflated") {
			return std::make_unique<wealth_inflated_effect>(value, effect_operator);
		} else if (commodity::try_get(key) != nullptr) {
			return std::make_unique<commodity_effect>(commodity::get(key), value, effect_operator);
		} else if (key.starts_with(population_scaled_commodity_prefix) && commodity::try_get(key.substr(population_scaled_commodity_prefix.size(), key.size() - population_scaled_commodity_prefix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(population_scaled_commodity_prefix.size(), key.size() - population_scaled_commodity_prefix.size()));
			return std::make_unique<population_scaled_commodity_effect>(commodity, value, effect_operator);
		} else if (key.ends_with(percent_suffix) && commodity::try_get(key.substr(0, key.size() - percent_suffix.size())) != nullptr) {
			const commodity *commodity = commodity::get(key.substr(0, key.size() - percent_suffix.size()));
			return std::make_unique<commodity_percent_effect>(commodity, value, effect_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, population_unit>) {
		if (key == "consciousness") {
			return std::make_unique<consciousness_effect>(value, effect_operator);
		} else if (key == "militancy") {
			return std::make_unique<militancy_effect>(value, effect_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, const site>) {
		if (key == "add_building_class") {
			return std::make_unique<add_building_class_effect>(value, effect_operator);
		} else if (key == "buildings") {
			return std::make_unique<buildings_effect>(value, effect_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, const character> || std::is_same_v<scope_type, const domain>) {
		if (key == "gain_item") {
			return std::make_unique<gain_item_effect<scope_type>>(value, effect_operator);
		} else if (key == "clear_flag") {
			return std::make_unique<clear_flag_effect<scope_type>>(value, effect_operator);
		} else if (key == "lose_item") {
			return std::make_unique<lose_item_effect<scope_type>>(value, effect_operator);
		} else if (key == "set_flag") {
			return std::make_unique<set_flag_effect<scope_type>>(value, effect_operator);
		}
	}

	if constexpr (scope_has_scripted_modifiers<scope_type>) {
		if (key == "scripted_modifiers") {
			assert_throw(effect_operator == gsml_operator::subtraction);
			return std::make_unique<scripted_modifiers_effect<scope_type>>(value, effect_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const province>) {
		if (key == "technologies") {
			return std::make_unique<technologies_effect<scope_type>>(value, effect_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const site>) {
		if (key == "capital") {
			return std::make_unique<capital_effect<scope_type>>(value, effect_operator);
		}
	}

	if constexpr (scope_has_events<scope_type>) {
		if (key == "event") {
			return std::make_unique<event_effect<scope_type>>(value, effect_operator);
		} else if (key == "event_group") {
			return std::make_unique<event_group_effect<scope_type>>(value, effect_operator);
		}
	}

	if (key == "save_scope_as") {
		return std::make_unique<save_scope_as_effect<scope_type>>(value, effect_operator);
	} else if (key == "scripted_effect") {
		return std::make_unique<scripted_effect_effect<scope_type>>(value, effect_operator);
	} else if (key == "tooltip") {
		return std::make_unique<tooltip_effect<scope_type>>(value, effect_operator);
	}

	throw std::runtime_error(std::format("Invalid property effect: \"{}\".", key));
}

template <typename scope_type>
std::unique_ptr<effect<scope_type>> effect<scope_type>::from_gsml_scope(const gsml_data &scope, const effect *previous_effect)
{
	const std::string &effect_identifier = scope.get_tag();
	const gsml_operator effect_operator = scope.get_operator();
	std::unique_ptr<effect> effect;

	if constexpr (std::is_same_v<scope_type, const character>) {
		if (effect_identifier == "damage") {
			effect = std::make_unique<damage_effect>(effect_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, const domain>) {
		if (effect_identifier == "any_known_domain") {
			effect = std::make_unique<any_known_domain_effect>(effect_operator);
		} else if (effect_identifier == "any_neighbor_country") {
			effect = std::make_unique<any_neighbor_country_effect>(effect_operator);
		} else if (effect_identifier == "battle") {
			effect = std::make_unique<battle_effect>(effect_operator);
		} else if (effect_identifier == "change_opinion") {
			effect = std::make_unique<change_opinion_effect<scope_type>>(effect_operator);
		} else if (effect_identifier == "create_character") {
			effect = std::make_unique<create_character_effect>(effect_operator);
		} else if (effect_identifier == "create_enemy") {
			effect = std::make_unique<create_enemy_effect>(effect_operator);
		} else if (effect_identifier == "create_military_unit") {
			effect = std::make_unique<create_military_unit_effect>(effect_operator);
		} else if (effect_identifier == "opinion_modifiers") {
			effect = std::make_unique<opinion_modifiers_effect<scope_type>>(effect_operator);
		} else if (effect_identifier == "random_holding") {
			effect = std::make_unique<random_holding_effect>(effect_operator);
		} else if (effect_identifier == "random_known_domain") {
			effect = std::make_unique<random_known_domain_effect>(effect_operator);
		} else if (effect_identifier == "random_neighbor_country") {
			effect = std::make_unique<random_neighbor_country_effect>(effect_operator);
		} else if (office::try_get(effect_identifier) != nullptr) {
			effect = std::make_unique<office_holder_effect>(office::get(effect_identifier), effect_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, population_unit>) {
		if (effect_identifier == "scaled_militancy") {
			effect = std::make_unique<scaled_militancy_effect>(effect_operator);
		}
	} else if constexpr (std::is_same_v<scope_type, const site>) {
		if (effect_identifier == "location") {
			effect = std::make_unique<location_effect<scope_type>>(effect_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, const character> || std::is_same_v<scope_type, const domain>) {
		if (effect_identifier == "attribute_check") {
			effect = std::make_unique<attribute_check_effect<scope_type>>(effect_operator);
		} else if (effect_identifier == "delayed") {
			effect = std::make_unique<delayed_effect<scope_type>>(effect_operator);
		} else if (effect_identifier == "gain_item") {
			effect = std::make_unique<gain_item_effect<scope_type>>(effect_operator);
		} else if (effect_identifier == "lose_item") {
			effect = std::make_unique<lose_item_effect<scope_type>>(effect_operator);
		} else if (effect_identifier == "skill_check") {
			effect = std::make_unique<skill_check_effect<scope_type>>(effect_operator);
		}
	}

	if constexpr (std::is_same_v<scope_type, const domain> || std::is_same_v<scope_type, const province> || std::is_same_v<scope_type, const site>) {
		if (effect_identifier == "any_population_unit") {
			effect = std::make_unique<any_population_unit_effect<scope_type>>(effect_operator);
		}
	}

	if constexpr (scope_has_scripted_modifiers<scope_type>) {
		if (effect_identifier == "scripted_modifiers") {
			effect = std::make_unique<scripted_modifiers_effect<scope_type>>(effect_operator);
		}
	}

	if (effect_identifier == "domain") {
		effect = std::make_unique<domain_scope_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "for") {
		effect = std::make_unique<for_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "hidden") {
		effect = std::make_unique<hidden_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "if") {
		effect = std::make_unique<if_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "else") {
		effect = std::make_unique<else_effect<scope_type>>(effect_operator, previous_effect);
	} else if (effect_identifier == "else_if") {
		effect = std::make_unique<else_if_effect<scope_type>>(effect_operator, previous_effect);
	} else if (effect_identifier == "random") {
		effect = std::make_unique<random_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "random_list") {
		effect = std::make_unique<random_list_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "save_string_as") {
		effect = std::make_unique<save_string_as_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "saved_character_scope") {
		effect = std::make_unique<saved_scope_effect<scope_type, const character>>(effect_operator);
	} else if (effect_identifier == "saved_domain_scope") {
		effect = std::make_unique<saved_scope_effect<scope_type, const domain>>(effect_operator);
	} else if (effect_identifier == "saved_population_unit_scope") {
		effect = std::make_unique<saved_scope_effect<scope_type, population_unit>>(effect_operator);
	} else if (effect_identifier == "saved_province_scope") {
		effect = std::make_unique<saved_scope_effect<scope_type, const province>>(effect_operator);
	} else if (effect_identifier == "saved_site_scope") {
		effect = std::make_unique<saved_scope_effect<scope_type, const site>>(effect_operator);
	} else if (effect_identifier == "source_site") {
		effect = std::make_unique<source_site_effect<scope_type>>(effect_operator);
	} else if (effect_identifier == "tooltip") {
		effect = std::make_unique<tooltip_effect<scope_type>>(effect_operator);
	}

	if (effect == nullptr) {
		throw std::runtime_error(std::format("Invalid scope effect: \"{}\".", effect_identifier));
	}

	scope.process(effect.get());

	return effect;
}

template <typename scope_type>
const domain *effect<scope_type>::get_scope_domain(const scope_type *scope)
{
	if constexpr (std::is_same_v<scope_type, const character>) {
		return scope->get_game_data()->get_domain();
	} else if constexpr (std::is_same_v<scope_type, const domain>) {
		return scope;
	} else if constexpr (std::is_same_v<scope_type, military_unit>) {
		return scope->get_owner();
	} else if constexpr (std::is_same_v<scope_type, population_unit>) {
		return scope->get_domain();
	} else if constexpr (std::is_same_v<scope_type, const province> || std::is_same_v<scope_type, const site>) {
		return scope->get_game_data()->get_owner();
	}
}

template <typename scope_type>
const province *effect<scope_type>::get_scope_province(const scope_type *scope)
{
	if constexpr (std::is_same_v<scope_type, const province>) {
		return scope;
	} else if constexpr (std::is_same_v<scope_type, const site>) {
		return scope->get_game_data()->get_province();
	} else {
		assert_throw(false);
		return nullptr;
	}
}

template <typename scope_type>
effect_branch_type effect<scope_type>::get_branch_type() const
{
	return effect_branch_type::none;
}

template <typename scope_type>
QCoro::Task<bool> effect<scope_type>::do_branch_effect(scope_type *scope, context &ctx, const bool previous_branch_taken) const
{
	Q_UNUSED(scope);
	Q_UNUSED(ctx);
	Q_UNUSED(previous_branch_taken);

	throw std::runtime_error(std::format("Branch processing is not supported for \"{}\" effects.", this->get_class_identifier()));
}

}
