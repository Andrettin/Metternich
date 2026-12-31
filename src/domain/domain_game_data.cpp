#include "metternich.h"

#include "domain/domain_game_data.h"

#include "character/character.h"
#include "character/character_class.h"
#include "character/character_game_data.h"
#include "character/dynasty.h"
#include "character/monster_type.h"
#include "culture/culture.h"
#include "database/database.h"
#include "database/defines.h"
#include "domain/diplomacy_state.h"
#include "domain/domain.h"
#include "domain/domain_ai.h"
#include "domain/domain_attribute.h"
#include "domain/domain_diplomacy.h"
#include "domain/domain_economy.h"
#include "domain/domain_government.h"
#include "domain/domain_history.h"
#include "domain/domain_military.h"
#include "domain/domain_rank.h"
#include "domain/domain_technology.h"
#include "domain/domain_tier.h"
#include "domain/domain_tier_data.h"
#include "domain/domain_turn_data.h"
#include "domain/domain_type.h"
#include "domain/government_group.h"
#include "domain/government_type.h"
#include "domain/journal_entry.h"
#include "domain/law.h"
#include "domain/law_group.h"
#include "domain/office.h"
#include "domain/subject_type.h"
#include "economy/commodity.h"
#include "economy/employment_type.h"
#include "economy/income_transaction_type.h"
#include "economy/resource.h"
#include "engine_interface.h"
#include "game/domain_event.h"
#include "game/event_trigger.h"
#include "game/game.h"
#include "infrastructure/building_class.h"
#include "infrastructure/building_item_slot.h"
#include "infrastructure/building_slot.h"
#include "infrastructure/building_type.h"
#include "infrastructure/construction_type.h"
#include "infrastructure/holding_type.h"
#include "infrastructure/pathway.h"
#include "infrastructure/wonder.h"
#include "map/diplomatic_map_mode.h"
#include "map/map.h"
#include "map/province.h"
#include "map/province_feature.h"
#include "map/province_game_data.h"
#include "map/province_loyalty_level.h"
#include "map/province_map_data.h"
#include "map/region.h"
#include "map/site.h"
#include "map/site_attribute.h"
#include "map/site_feature.h"
#include "map/site_game_data.h"
#include "map/site_map_data.h"
#include "map/terrain_type.h"
#include "map/tile.h"
#include "population/population.h"
#include "population/population_defines.h"
#include "population/population_type.h"
#include "population/population_unit.h"
#include "religion/religion.h"
#include "script/condition/and_condition.h"
#include "script/effect/effect_list.h"
#include "script/factor.h"
#include "script/flag.h"
#include "script/modifier.h"
#include "script/scripted_domain_modifier.h"
#include "species/phenotype.h"
#include "technology/technology.h"
#include "ui/icon.h"
#include "ui/icon_container.h"
#include "ui/portrait.h"
#include "unit/army.h"
#include "unit/civilian_unit.h"
#include "unit/civilian_unit_type.h"
#include "unit/military_unit.h"
#include "unit/military_unit_type.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/date_util.h"
#include "util/gender.h"
#include "util/map_random_util.h"
#include "util/map_util.h"
#include "util/number_util.h"
#include "util/point_util.h"
#include "util/qunique_ptr.h"
#include "util/rect_util.h"
#include "util/set_util.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"
#include "util/vector_random_util.h"
#include "util/vector_util.h"

#include <magic_enum/magic_enum_utility.hpp>

namespace metternich {

domain_game_data::domain_game_data(metternich::domain *domain)
	: domain(domain), tier(domain_tier::none), culture(domain->get_default_culture()), religion(domain->get_default_religion())
{
	this->diplomacy = make_qunique<domain_diplomacy>(domain, this);
	this->economy = make_qunique<domain_economy>(domain, this);
	this->government = make_qunique<domain_government>(domain, this);
	this->military = make_qunique<domain_military>(domain);
	this->technology = make_qunique<domain_technology>(domain);

	connect(this, &domain_game_data::tier_changed, this, &domain_game_data::title_name_changed);
	connect(this, &domain_game_data::government_type_changed, this, &domain_game_data::title_name_changed);
	connect(this, &domain_game_data::culture_changed, this, &domain_game_data::title_name_changed);
	connect(this, &domain_game_data::religion_changed, this, &domain_game_data::title_name_changed);
	connect(this, &domain_game_data::rank_changed, this, &domain_game_data::type_name_changed);

	connect(this, &domain_game_data::tier_changed, this, &domain_game_data::flag_changed);
	connect(this, &domain_game_data::government_type_changed, this, &domain_game_data::flag_changed);
	connect(this, &domain_game_data::culture_changed, this, &domain_game_data::flag_changed);
	connect(this, &domain_game_data::religion_changed, this, &domain_game_data::flag_changed);
	connect(this, &domain_game_data::rank_changed, this, &domain_game_data::flag_changed);
	connect(this, &domain_game_data::capital_changed, this, &domain_game_data::flag_changed);

	connect(this->get_population(), &population::population_unit_gained, this, &domain_game_data::on_population_unit_gained);

	this->country_population = make_qunique<metternich::population>(this);
	this->realm_population = make_qunique<metternich::population>(this);
	QCoro::waitFor(this->get_country_population()->add_upper_population(this->get_realm_population()));

	connect(this, &domain_game_data::provinces_changed, this, &domain_game_data::maintenance_cost_changed);
	connect(this, &domain_game_data::sites_changed, this, &domain_game_data::maintenance_cost_changed);
	connect(this->get_military(), &domain_military::military_units_changed, this, &domain_game_data::maintenance_cost_changed);
	connect(this, &domain_game_data::maintenance_changed, this, &domain_game_data::maintenance_cost_changed);
}

domain_game_data::~domain_game_data()
{
}

void domain_game_data::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "tier") {
		this->tier = string::to_enum<domain_tier>(value);
	} else if (key == "culture") {
		this->culture = culture::get(value);
	} else if (key == "religion") {
		this->religion = religion::get(value);
	} else if (key == "government_type") {
		this->government_type = government_type::get(value);
	} else if (key == "capital") {
		this->capital = site::get(value);
	} else if (key == "holding_count") {
		this->holding_count = std::stoi(value);
	} else if (key == "maintenance") {
		this->maintenance = centesimal_int(value);
	} else if (key == "unrest") {
		this->unrest = std::stoi(value);
	} else if (key == "score") {
		this->score = std::stoi(value);
	} else if (key == "rank") {
		this->rank = domain_rank::get(value);
	} else if (key == "score_rank") {
		this->score_rank = std::stoi(value);
	} else if (key == "economic_score") {
		this->economic_score = std::stoi(value);
	} else if (key == "military_score") {
		this->military_score = std::stoi(value);
	} else if (key == "domain_size") {
		this->domain_size = std::stoi(value);
	} else if (key == "domain_power") {
		this->domain_power = std::stoi(value);
	} else if (key == "building_cost_efficiency_modifier") {
		this->building_cost_efficiency_modifier = std::stoi(value);
	} else if (!population_holder::process_gsml_property(property)) {
		throw std::runtime_error(std::format("Invalid domain game data property: \"{}\".", key));
	}
}

void domain_game_data::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "neighbor_countries") {
		scope.to_vector(this->neighbor_countries);
	} else if (tag == "attributes") {
		scope.to_map(this->attribute_values);
	} else if (tag == "attribute_check_chances") {
		scope.to_map(this->attribute_check_chances);
	} else if (tag == "site_attributes") {
		scope.to_map(this->site_attribute_values);
	} else if (tag == "provinces") {
		scope.to_vector(this->provinces);
	} else if (tag == "sites") {
		scope.to_vector(this->sites);
	} else if (tag == "characters") {
		for (const std::string &value : values) {
			this->characters.push_back(game::get()->get_character(value));
		}
	} else if (tag == "population") {
		scope.process(this->get_population());
	} else if (tag == "country_population") {
		scope.process(this->country_population.get());
	} else if (tag == "realm_population") {
		scope.process(this->realm_population.get());
	} else if (tag == "holding_building_counts") {
		scope.to_map(this->holding_building_counts);
	} else if (tag == "scripted_modifiers") {
		scope.to_map(this->get_scripted_modifiers());
	} else if (tag == "historical_rulers") {
		scope.for_each_property([this](const gsml_property &attribute_property) {
			this->historical_rulers[string::to_date(attribute_property.get_key())] = game::get()->get_character(attribute_property.get_value());
		});
	} else if (tag == "historical_monarchs") {
		scope.for_each_property([this](const gsml_property &attribute_property) {
			this->historical_monarchs[string::to_date(attribute_property.get_key())] = game::get()->get_character(attribute_property.get_value());
		});
	} else if (tag == "civilian_units") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			auto civilian_unit = make_qunique<metternich::civilian_unit>(child_scope);
			this->add_civilian_unit(std::move(civilian_unit));
		});
	} else if (tag == "population_type_modifier_multipliers") {
		scope.to_map(this->population_type_modifier_multipliers);
	} else if (tag == "building_class_cost_efficiency_modifiers") {
		scope.to_map(this->building_class_cost_efficiency_modifiers);
	} else if (tag == "naval_ranges_by_province") {
		scope.to_map(this->naval_ranges_by_province);
	} else if (tag == "naval_range_domains") {
		scope.to_vector(this->naval_range_domains);
	} else if (tag == "free_building_class_counts") {
		scope.to_map(this->free_building_class_counts);
	} else if (tag == "flags") {
		scope.to_set(this->flags);
	} else if (tag == "explored_provinces") {
		scope.to_set(this->explored_provinces);
	} else if (tag == "prospected_tiles") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			this->prospected_tiles.insert(child_scope.to_point());
		});
	} else if (tag == "active_journal_entries") {
		scope.to_vector(this->active_journal_entries);
	} else if (tag == "inactive_journal_entries") {
		scope.to_vector(this->inactive_journal_entries);
	} else if (tag == "finished_journal_entries") {
		scope.to_vector(this->finished_journal_entries);
	} else if (tag == "ai") {
		scope.process(this->get_ai());
	} else if (tag == "diplomacy") {
		scope.process(this->get_diplomacy());
	} else if (tag == "economy") {
		scope.process(this->get_economy());
	} else if (tag == "government") {
		scope.process(this->get_government());
	} else if (tag == "military") {
		scope.process(this->get_military());
	} else if (tag == "technology") {
		scope.process(this->get_technology());
	} else if (!population_holder::process_gsml_scope(scope)) {
		throw std::runtime_error(std::format("Invalid domain game data scope: \"{}\".", tag));
	}
}

gsml_data domain_game_data::to_gsml_data() const
{
	gsml_data data(this->domain->get_identifier());

	data.add_property("tier", std::string(magic_enum::enum_name(this->get_tier())));
	data.add_property("culture", this->get_culture()->get_identifier());
	data.add_property("religion", this->get_religion()->get_identifier());

	if (this->get_government_type() != nullptr) {
		data.add_property("government_type", this->get_government_type()->get_identifier());
	}

	if (this->get_capital() != nullptr) {
		data.add_property("capital", this->get_capital()->get_identifier());
	}

	data.add_property("holding_count", std::to_string(this->get_holding_count()));
	data.add_property("maintenance", this->get_maintenance().to_string());
	data.add_property("unrest", std::to_string(this->get_unrest()));
	data.add_property("score", std::to_string(this->score));

	if (this->rank != nullptr) {
		data.add_property("rank", this->rank->get_identifier());
	}

	data.add_property("score_rank", std::to_string(this->score_rank));
	data.add_property("economic_score", std::to_string(this->economic_score));
	data.add_property("military_score", std::to_string(this->military_score));
	data.add_property("domain_size", std::to_string(this->get_domain_size()));
	data.add_property("domain_power", std::to_string(this->get_domain_power()));
	data.add_property("building_cost_efficiency_modifier", std::to_string(this->building_cost_efficiency_modifier));

	if (!this->neighbor_countries.empty()) {
		data.add_child(gsml_data::from_container(this->neighbor_countries, "neighbor_countries"));
	}

	if (!this->attribute_values.empty()) {
		data.add_child(gsml_data::from_map(this->attribute_values, "attributes"));
	}

	if (!this->attribute_check_chances.empty()) {
		data.add_child(gsml_data::from_map(this->attribute_check_chances, "attribute_check_chances"));
	}

	if (!this->site_attribute_values.empty()) {
		data.add_child(gsml_data::from_map(this->site_attribute_values, "site_attributes"));
	}

	data.add_child(gsml_data::from_container(this->get_provinces(), "provinces"));
	data.add_child(gsml_data::from_container(this->get_sites(), "sites"));
	data.add_child(gsml_data::from_container(this->get_characters(), "characters"));

	if (!this->holding_building_counts.empty()) {
		data.add_child(gsml_data::from_map(this->holding_building_counts, "holding_building_counts"));
	}

	if (!this->get_scripted_modifiers().empty()) {
		data.add_child(gsml_data::from_map(this->get_scripted_modifiers(), "scripted_modifiers"));
	}

	if (!this->historical_rulers.empty()) {
		gsml_data historical_rulers_data("historical_rulers");
		for (const auto &[date, historical_ruler] : this->historical_rulers) {
			historical_rulers_data.add_property(date::to_string(date), historical_ruler->get_identifier());
		}
		data.add_child(std::move(historical_rulers_data));
	}

	if (!this->historical_monarchs.empty()) {
		gsml_data historical_monarchs_data("historical_monarchs");
		for (const auto &[date, historical_monarch] : this->historical_monarchs) {
			historical_monarchs_data.add_property(date::to_string(date), historical_monarch->get_identifier());
		}
		data.add_child(std::move(historical_monarchs_data));
	}

	if (!this->civilian_units.empty()) {
		gsml_data civilian_units_data("civilian_units");
		for (const auto &civilian_unit : this->civilian_units) {
			civilian_units_data.add_child(civilian_unit->to_gsml_data());
		}
		data.add_child(std::move(civilian_units_data));
	}

	if (!this->explored_provinces.empty()) {
		data.add_child(gsml_data::from_container(this->explored_provinces, "explored_provinces"));
	}

	if (!this->prospected_tiles.empty()) {
		gsml_data prospected_tiles_data("prospected_tiles");
		for (const QPoint &tile_pos : this->prospected_tiles) {
			prospected_tiles_data.add_child(gsml_data::from_point(tile_pos));
		}
		data.add_child(std::move(prospected_tiles_data));
	}

	if (!this->active_journal_entries.empty()) {
		data.add_child(gsml_data::from_container(this->active_journal_entries, "active_journal_entries"));
	}

	if (!this->inactive_journal_entries.empty()) {
		data.add_child(gsml_data::from_container(this->inactive_journal_entries, "inactive_journal_entries"));
	}

	if (!this->finished_journal_entries.empty()) {
		data.add_child(gsml_data::from_container(this->finished_journal_entries, "finished_journal_entries"));
	}

	if (!this->population_type_modifier_multipliers.empty()) {
		data.add_child(gsml_data::from_map(this->population_type_modifier_multipliers, "population_type_modifier_multipliers"));
	}

	if (!this->building_class_cost_efficiency_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->building_class_cost_efficiency_modifiers, "building_class_cost_efficiency_modifiers"));
	}

	if (!this->naval_ranges_by_province.empty()) {
		data.add_child(gsml_data::from_map(this->naval_ranges_by_province, "naval_ranges_by_province"));
	}

	if (!this->naval_range_domains.empty()) {
		data.add_child(gsml_data::from_container(this->naval_range_domains, "naval_range_domains"));
	}

	if (!this->free_building_class_counts.empty()) {
		data.add_child(gsml_data::from_map(this->free_building_class_counts, "free_building_class_counts"));
	}

	if (!this->flags.empty()) {
		data.add_child(gsml_data::from_container(this->flags, "flags"));
	}

	data.add_child(this->get_ai()->to_gsml_data());
	data.add_child(this->get_diplomacy()->to_gsml_data());
	data.add_child(this->get_economy()->to_gsml_data());
	data.add_child(this->get_government()->to_gsml_data());
	data.add_child(this->get_military()->to_gsml_data());
	data.add_child(this->get_technology()->to_gsml_data());

	//this needs to be loaded after the diplomacy data, to not affect the overlord's realm population twice
	data.add_child(this->get_population()->to_gsml_data());
	data.add_child(this->country_population->to_gsml_data("country_population"));
	data.add_child(this->realm_population->to_gsml_data("realm_population"));

	population_holder::to_gsml_data(data);

	return data;
}

QCoro::Task<void> domain_game_data::initialize()
{
	for (const domain_attribute *attribute : domain_attribute::get_all()) {
		const modifier<const metternich::domain> *check_chance_modifier = attribute->get_check_chance_modifier(0);
		if (check_chance_modifier != nullptr) {
			co_await check_chance_modifier->apply(this->domain);
		}
	}
}

QCoro::Task<void> domain_game_data::apply_history(const QDate &start_date)
{
	const domain_history *domain_history = this->domain->get_history();
	domain_economy *domain_economy = this->get_economy();
	domain_government *domain_government = this->get_government();
	domain_technology *domain_technology = this->get_technology();

	assert_throw(domain_history->get_owner() == nullptr);

	if (domain_history->get_tier() != domain_tier::none) {
		co_await this->set_tier(domain_history->get_tier());
	}

	if (domain_history->get_culture() != nullptr) {
		co_await this->set_culture(domain_history->get_culture());
	}

	if (domain_history->get_religion() != nullptr) {
		co_await this->set_religion(domain_history->get_religion());
	}

	const metternich::subject_type *subject_type = domain_history->get_subject_type();
	if (subject_type != nullptr) {
		co_await this->get_diplomacy()->set_subject_type(subject_type);
	}

	if (domain_history->get_government_type() != nullptr) {
		co_await this->set_government_type(domain_history->get_government_type());

		if (domain_history->get_government_type()->get_required_technology() != nullptr) {
			co_await domain_technology->add_technology_with_prerequisites(domain_history->get_government_type()->get_required_technology());
		}
	} else if (this->domain->get_default_government_type() != nullptr) {
		co_await this->set_government_type(this->domain->get_default_government_type());

		if (this->domain->get_default_government_type()->get_required_technology() != nullptr) {
			co_await domain_technology->add_technology_with_prerequisites(this->domain->get_default_government_type()->get_required_technology());
		}
	}

	for (const auto &[office, office_holder] : domain_history->get_office_holders()) {
		assert_throw(start_date >= office_holder->get_game_data()->get_start_date());
		if (office_holder->get_game_data()->get_death_date().isValid() && start_date >= office_holder->get_game_data()->get_death_date()) {
			continue;
		}

		character_game_data *office_holder_game_data = office_holder->get_game_data();

		if (office_holder_game_data->get_domain() != nullptr && office_holder_game_data->get_domain() != this->domain) {
			throw std::runtime_error(std::format("Cannot set \"{}\" as an office holder for \"{}\", as they are already assigned to another domain.", office_holder->get_identifier(), this->domain->get_identifier()));
		}

		co_await office_holder_game_data->set_domain(this->domain);
		co_await domain_government->set_office_holder(office, office_holder);
	}

	for (const metternich::technology *technology : domain_history->get_technologies()) {
		co_await domain_technology->add_technology_with_prerequisites(technology);
	}

	for (const auto &[law_group, law] : domain_history->get_laws()) {
		co_await domain_government->set_idea(law_group, law);

		if (law->get_required_technology() != nullptr) {
			co_await domain_technology->add_technology_with_prerequisites(law->get_required_technology());
		}
	}

	domain_economy->set_wealth(domain_history->get_wealth());
}

QCoro::Task<void> domain_game_data::apply_ruler_history(const QDate &start_date)
{
	const domain_history *domain_history = this->domain->get_history();

	this->historical_rulers = domain_history->get_historical_rulers();
	this->historical_monarchs = domain_history->get_historical_monarchs();
	for (const auto &[date, historical_ruler] : this->get_historical_rulers()) {
		co_await historical_ruler->get_game_data()->add_ruled_domain(this->domain);
	}
	for (const auto &[date, historical_monarch] : this->get_historical_monarchs()) {
		historical_monarch->get_game_data()->add_reigned_domain(this->domain);
	}

	//add inserted domain ruler histories to the domain ruler history, but not to ruled domains of the characters
	for (const auto &[other_domain, insertion_date] : domain_history->get_inserted_domain_ruler_histories(start_date)) {
		const metternich::domain_history *other_domain_history = other_domain->get_history();
		for (const auto &[date, historical_ruler] : other_domain_history->get_historical_rulers()) {
			if (date > insertion_date) {
				break;
			}

			this->historical_rulers[date] = historical_ruler;
		}

		for (const auto &[date, historical_monarch] : other_domain_history->get_historical_monarchs()) {
			if (date > insertion_date) {
				break;
			}

			this->historical_monarchs[date] = historical_monarch;
		}
	}
}

QCoro::Task<void> domain_game_data::do_turn()
{
	try {
		if (!this->is_alive()) {
			//the domain has disappeared in the meanwhile, e.g. due to being conquered
			co_return;
		}

		assert_throw(this->get_capital() != nullptr);

		for (const province *province : this->get_provinces()) {
			co_await province->get_game_data()->do_turn();
		}

		this->collect_regency();
		co_await this->get_economy()->do_production();
		co_await this->get_economy()->pay_maintenance();
		co_await this->get_government()->do_law_enforcement();

		for (const character *character : this->get_characters()) {
			if (!character->get_game_data()->is_ruler()) {
				character->get_game_data()->ply_trade();
			}

			co_await character->get_game_data()->do_crafting();

			if (character->get_game_data()->is_ai()) {
				co_await character->get_game_data()->ai_sell_items();
				co_await character->get_game_data()->ai_buy_items();
			}

			const int64_t turn_days = game::get()->get_days_until_next_turn();
			context ctx(this->domain);
			co_await character->get_game_data()->decrement_status_effect_durations(std::chrono::days(turn_days), ctx);

			co_await character->get_game_data()->decrement_scripted_modifiers();
		}

		//fill item slots after AI characters have bought items, so that the player has a chance to buy items before they are snatched up by AI characters
		this->check_item_slots();

		co_await this->get_military()->do_military_unit_recruitment();
		co_await this->get_technology()->do_research();
		co_await this->get_technology()->do_technology_spread();
		co_await this->do_exploration_spread();
		co_await this->do_population_growth();
		this->do_population_literacy_change();
		co_await this->do_population_cultural_change();
		co_await this->do_population_promotion();
		co_await this->do_population_employment();
		co_await this->do_population_ideological_change();

		for (const province *province : this->get_provinces()) {
			co_await province->get_game_data()->check_technologies();
		}

		std::vector<civilian_unit *> civilian_units;
		for (const qunique_ptr<civilian_unit> &civilian_unit : this->get_civilian_units()) {
			//create a local civilian units vector, since their turn processing can result in the civilian unit's disbandment
			civilian_units.push_back(civilian_unit.get());
		}
		for (civilian_unit *civilian_unit : civilian_units) {
			co_await civilian_unit->do_turn();
		}

		std::vector<military_unit *> military_units;
		for (const qunique_ptr<military_unit> &military_unit : this->get_military()->get_military_units()) {
			//create a local military units vector, since their turn processing can result in the military unit's destruction
			military_units.push_back(military_unit.get());
		}
		for (military_unit *military_unit : military_units) {
			co_await military_unit->do_turn();
		}

		for (const qunique_ptr<army> &army : this->get_military()->get_armies()) {
			co_await army->do_turn();
		}

		this->get_military()->clear_armies();

		co_await this->release_disallowed_holdings();
		co_await this->check_rebellions();

		co_await this->decrement_scripted_modifiers();
		this->get_diplomacy()->decrement_opinion_modifiers();

		co_await this->check_journal_entries();

		co_await this->check_government_type();
		co_await this->get_government()->check_ideas(true);
		co_await this->check_characters();
		co_await this->check_tier();
		co_await this->check_culture();
		co_await this->check_religion();
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Failed to process turn for domain \"{}\".", this->domain->get_identifier())));
	}
}

void domain_game_data::collect_regency()
{
	assert_throw(defines::get()->get_regency_commodity() != nullptr);

	if (this->get_government()->get_ruler() == nullptr) {
		return;
	}

	int collected_regency = 0;

	for (const province *province : this->get_provinces()) {
		collected_regency += province->get_game_data()->get_level();
	}

	data_entry_map<holding_type, centesimal_int> total_holding_type_levels;
	for (const site *site : this->get_sites()) {
		if (!site->is_holding() || site->get_holding_type() == nullptr) {
			continue;
		}

		total_holding_type_levels[site->get_holding_type()] += site->get_game_data()->get_holding_level();
	}

	const character_class *ruler_character_class = this->get_government()->get_ruler()->get_game_data()->get_character_class();
	if (ruler_character_class != nullptr) {
		for (const auto &[holding_type, total_level] : total_holding_type_levels) {
			if (ruler_character_class->is_holding_type_favored(holding_type)) {
				collected_regency += total_level.to_int();
			} else if (ruler_character_class->is_holding_type_allowed(holding_type)) {
				collected_regency += (total_level / 2).to_int();
			}
		}
	}

	if (collected_regency == 0) {
		return;
	}

	//limit the regency gain to the reputation score
	collected_regency = std::min(collected_regency, this->get_government()->get_ruler()->get_game_data()->get_reputation());

	this->get_economy()->add_tributable_commodity(defines::get()->get_regency_commodity(), decimillesimal_int(collected_regency), income_transaction_type::tribute);
}

void domain_game_data::check_item_slots()
{
	for (const site *holding_site : this->get_sites()) {
		if (!holding_site->is_holding() || !holding_site->get_game_data()->is_built()) {
			continue;
		}

		holding_site->get_game_data()->check_item_slots();
	}
}

QCoro::Task<void> domain_game_data::do_population_growth()
{
	try {
		for (const site *holding_site : this->get_sites()) {
			if (!holding_site->get_game_data()->is_built()) {
				continue;
			}

			co_await holding_site->get_game_data()->do_population_growth();
		}
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error doing population growth for domain \"{}\".", this->domain->get_identifier())));
	}
}

void domain_game_data::do_population_literacy_change()
{
	for (const province *province : this->get_provinces()) {
		province->get_game_data()->do_population_literacy_change();
	}
}

QCoro::Task<void> domain_game_data::do_population_cultural_change()
{
	const std::vector<population_unit *> population_units = this->get_population_units();
	for (population_unit *population_unit : population_units) {
		co_await population_unit->do_cultural_change();
	}
}

QCoro::Task<void> domain_game_data::do_population_promotion()
{
	const std::vector<population_unit *> population_units = this->get_population_units();
	for (population_unit *population_unit : population_units) {
		co_await population_unit->do_promotion();
	}
}

QCoro::Task<void> domain_game_data::do_population_employment()
{
	for (const site *site : this->get_sites()) {
		if (site->is_holding() && site->get_game_data()->is_built()) {
			co_await site->get_game_data()->check_employment();
		}
	}
}

QCoro::Task<void> domain_game_data::do_population_ideological_change()
{
	const std::vector<population_unit *> population_units = this->get_population_units();
	for (population_unit *population_unit : population_units) {
		co_await population_unit->do_consciousness_and_militancy_change();
		population_unit->check_ideologies();
		population_unit->check_issues();
	}
}

QCoro::Task<void> domain_game_data::do_events()
{
	assert_throw(!this->is_under_anarchy());

	const std::vector<const province *> provinces = this->get_provinces();
	for (const province *province : provinces) {
		co_await province->get_game_data()->do_events();
	}

	const std::vector<const site *> sites = this->get_sites();
	for (const site *site : sites) {
		co_await site->get_game_data()->do_events();
	}

	const bool is_last_turn_of_year = game::get()->is_last_turn_of_year();
	if (is_last_turn_of_year) {
		co_await domain_event::check_events_for_scope(this->domain, event_trigger::yearly_pulse);
	}

	const bool is_last_turn_of_quarter = game::get()->is_last_turn_of_quarter();
	if (is_last_turn_of_quarter) {
		co_await domain_event::check_events_for_scope(this->domain, event_trigger::quarterly_pulse);
	}

	co_await domain_event::check_events_for_scope(this->domain, event_trigger::per_turn_pulse);

	const std::vector<const character *> characters = this->get_characters();
	for (const character *character : characters) {
		co_await character->get_game_data()->do_events();
	}
}

bool domain_game_data::is_ai() const
{
	return this->domain != game::get()->get_player_domain();
}

domain_ai *domain_game_data::get_ai() const
{
	return this->domain->get_ai();
}

QCoro::Task<void> domain_game_data::set_tier(const domain_tier tier)
{
	if (tier == this->get_tier()) {
		co_return;
	}

	assert_throw(tier >= this->domain->get_min_tier());
	assert_throw(tier <= this->domain->get_max_tier());

	const domain_tier old_tier = this->get_tier();

	if (this->get_tier() != domain_tier::none) {
		const domain_tier_data *tier_data = domain_tier_data::get(this->get_tier());
		if (tier_data->get_modifier() != nullptr) {
			co_await tier_data->get_modifier()->remove(this->domain);
		}
	}

	const std::string &old_name = this->get_name();

	this->tier = tier;

	const std::string &new_name = this->get_name();

	if (this->get_tier() != domain_tier::none) {
		const domain_tier_data *tier_data = domain_tier_data::get(this->get_tier());
		if (tier_data->get_modifier() != nullptr) {
			co_await tier_data->get_modifier()->apply(this->domain);
		}
	}

	for (const site *site : this->get_sites()) {
		site->get_game_data()->update_holding_type_name();
	}

	if (tier < old_tier) {
		//if the domain's tier decreases to the point that it is no longer above the tier of any of its vassals, that vassal then becomes independent
		const std::vector<const metternich::domain *> vassals = this->get_diplomacy()->get_vassals();
		for (const metternich::domain *vassal : vassals) {
			if (this->get_tier() <= vassal->get_game_data()->get_tier()) {
				co_await this->get_diplomacy()->set_diplomacy_state(vassal, diplomacy_state::peace);
				co_await vassal->get_diplomacy()->set_diplomacy_state(this->domain, diplomacy_state::peace);

				if (this->domain == game::get()->get_player_domain()) {
					const portrait *foreign_minister_portrait = this->get_government()->get_foreign_minister_portrait();

					engine_interface::get()->add_notification("Vassal Breaks Free", foreign_minister_portrait, std::format("{}, due to the loss of standing incurred by our demotion to {} {}, our vassal, the {}, has decided to break free of our control!", this->get_form_of_address(), string::get_indefinite_article(this->get_title_name()), this->get_title_name(), vassal->get_game_data()->get_titled_name()));
				} else if (vassal == game::get()->get_player_domain()) {
					const portrait *foreign_minister_portrait = vassal->get_government()->get_foreign_minister_portrait();

					engine_interface::get()->add_notification("Independence!", foreign_minister_portrait, std::format("{}, due to the loss of standing incurred by the demotion of our overlord, the {}, to {} {}, we have managed to break free of their control!", vassal->get_game_data()->get_form_of_address(), this->get_titled_name(), string::get_indefinite_article(this->get_title_name()), this->get_title_name()));
				}
			}
		}

		if (this->is_unlanded() && this->get_diplomacy()->get_overlord() == nullptr) {
			//if the domain's tier decreased and it is unlanded, then check if it can become a vassal of the owner of its capital's province
			co_await this->get_diplomacy()->check_unlanded_vassalage();
		}
	} else if (tier > old_tier && this->get_diplomacy()->get_overlord() != nullptr && tier >= this->get_diplomacy()->get_overlord()->get_game_data()->get_tier()) {
		if (this->get_diplomacy()->get_overlord() == game::get()->get_player_domain()) {
			const portrait *foreign_minister_portrait = this->get_diplomacy()->get_overlord()->get_government()->get_foreign_minister_portrait();

			engine_interface::get()->add_notification("Vassal Breaks Free", foreign_minister_portrait, std::format("{}, due to the increase in standing incurred by the promotion of our vassal, the {}, to {} {}, they have decided to break free of our control!", this->get_diplomacy()->get_overlord()->get_game_data()->get_form_of_address(), this->get_titled_name(), string::get_indefinite_article(this->get_title_name()), this->get_title_name()));
		} else if (this->domain == game::get()->get_player_domain()) {
			const portrait *foreign_minister_portrait = this->get_government()->get_foreign_minister_portrait();

			engine_interface::get()->add_notification("Independence!", foreign_minister_portrait, std::format("{}, due to the increase in standing incurred by our promotion to {} {}, we have managed to break free of the control of our overlord, the {}!", this->get_form_of_address(), string::get_indefinite_article(this->get_title_name()), this->get_title_name(), this->get_diplomacy()->get_overlord()->get_game_data()->get_titled_name()));
		}

		co_await this->get_diplomacy()->get_overlord()->get_diplomacy()->set_diplomacy_state(this->domain, diplomacy_state::peace);
		co_await this->get_diplomacy()->set_diplomacy_state(this->get_diplomacy()->get_overlord(), diplomacy_state::peace);
	}

	if (game::get()->is_running()) {
		if (new_name != old_name) {
			this->calculate_text_rect();
			this->calculate_realm_text_rect();
		}

		emit tier_changed();
	}
}

QCoro::Task<void> domain_game_data::check_tier()
{
	assert_throw(!this->is_under_anarchy());

	const domain_tier current_tier = this->get_tier();
	const domain_tier_data *current_tier_data = domain_tier_data::get(current_tier);
	const int domain_size = this->get_holding_count_with_vassals();
	if (domain_size >= current_tier_data->get_min_domain_size() && domain_size <= current_tier_data->get_max_domain_size()) {
		co_return;
	}

	domain_tier new_tier = domain_tier::none;

	magic_enum::enum_for_each<domain_tier>([this, domain_size, &new_tier, current_tier](const domain_tier tier) {
		if (tier == domain_tier::none) {
			return;
		}

		const domain_tier_data *tier_data = domain_tier_data::get(tier);
		if (domain_size < tier_data->get_min_domain_size()) {
			return;
		}

		if (tier > current_tier) {
			//if the tier is higher than the current tier, only allow it if the tier would still be below that of the overlord (if any)
			if (this->get_diplomacy()->get_overlord() != nullptr && tier >= this->get_diplomacy()->get_overlord()->get_game_data()->get_tier()) {
				return;
			}

			//if the tier is higher than the current tier, require the domain to have the appropriate tier core provinces/holdings
			const std::vector<const province *> tier_core_provinces = this->domain->get_core_provinces_for_tier(tier);
			for (const province *core_province : tier_core_provinces) {
				if (core_province->get_game_data()->get_owner() != this->domain) {
					return;
				}
			}

			const std::vector<const site *> tier_core_holdings = this->domain->get_core_holdings_for_tier(tier);
			for (const site *core_holding : tier_core_holdings) {
				if (core_holding->get_game_data()->get_owner() != this->domain) {
					return;
				}
			}
		}

		new_tier = tier;
	});

	assert_throw(new_tier != domain_tier::none);
	assert_throw(new_tier != current_tier);

	//ensure that the tier will still be above that of all vassals (if any)
	domain_tier highest_vassal_tier = domain_tier::none;
	for (const metternich::domain *vassal : this->get_diplomacy()->get_vassals()) {
		highest_vassal_tier = std::max(highest_vassal_tier, vassal->get_game_data()->get_tier());
	}
	new_tier = std::max(new_tier, static_cast<domain_tier>(static_cast<int>(highest_vassal_tier) + 1));

	new_tier = std::max(new_tier, this->domain->get_min_tier());
	new_tier = std::min(new_tier, this->domain->get_max_tier());

	if (new_tier == current_tier) {
		co_return;
	}

	co_await this->set_tier(new_tier);

	if (this->domain == game::get()->get_player_domain()) {
		const portrait *interior_minister_portrait = this->get_government()->get_interior_minister_portrait();

		engine_interface::get()->add_notification(this->get_titled_name(), interior_minister_portrait, std::format("{}, due to its recent change in size, our domain is now known as {} {}!", this->get_form_of_address(), string::get_indefinite_article(this->get_title_name()), this->get_title_name()));
	}
}

const std::string &domain_game_data::get_name() const
{
	return this->domain->get_name(this->get_culture(), this->get_government_type(), this->get_tier());
}

std::string domain_game_data::get_titled_name() const
{
	return this->domain->get_titled_name(this->get_government_type(), this->get_tier(), this->get_culture(), this->get_religion());
}

const std::string &domain_game_data::get_title_name() const
{
	return this->domain->get_title_name(this->get_government_type(), this->get_tier(), this->get_culture(), this->get_religion());
}

const std::string &domain_game_data::get_form_of_address() const
{
	assert_throw(this->get_government_type() != nullptr);
	assert_throw(this->get_government()->get_ruler() != nullptr);

	return this->get_government_type()->get_form_of_address(this->get_tier(), this->get_government()->get_ruler()->get_gender());
}

bool domain_game_data::has_definite_article() const
{
	return this->domain->has_definite_article(this->get_culture(), this->get_government_type(), this->get_tier());
}

const std::string &domain_game_data::get_flag() const
{
	for (const auto &[conditional_flag, conditions] : this->domain->get_conditional_flags()) {
		assert_throw(conditions != nullptr);

		if (conditions->check(this->domain)) {
			return conditional_flag;
		}
	}

	if (this->domain->get_flag().empty()) {
		if (this->get_capital_province() != nullptr && this->get_capital_province()->get_game_data()->get_owner() == this->domain && !this->get_capital_province()->get_flag().empty()) {
			return this->get_capital_province()->get_flag();
		} else if (this->get_capital() != nullptr && !this->get_capital()->get_flag().empty()) {
			return this->get_capital()->get_flag();
		}
	}

	return this->domain->get_flag();
}

std::filesystem::path domain_game_data::get_flag_filepath() const
{
	const std::string &flag = this->get_flag();
	if (flag.empty()) {
		return {};
	}

	std::filesystem::path flag_filepath = database::get()->get_graphics_path(this->domain->get_flag_module()) / "flags" / (this->get_flag() + ".svg");
	if (!std::filesystem::exists(flag_filepath)) {
		flag_filepath = flag_filepath.replace_extension("png");
	}

	return flag_filepath;
}

QString domain_game_data::get_flag_filepath_qstring() const
{
	return QString::fromStdString(path::to_string(this->get_flag_filepath()));
}

QCoro::Task<void> domain_game_data::set_culture(const metternich::culture *culture)
{
	if (culture == this->get_culture()) {
		co_return;
	}

	if (!this->is_culture_allowed(culture)) {
		throw std::runtime_error(std::format("Tried to set culture \"{}\" for domain \"{}\", which does not have that culture as an allowed one.", culture->get_identifier(), this->domain->get_identifier()));
	}

	const std::string &old_name = this->get_name();

	this->culture = culture;

	const std::string &new_name = this->get_name();

	for (const province *province : this->get_provinces()) {
		if (province->get_game_data()->get_population()->get_main_culture() == nullptr) {
			province->get_game_data()->set_culture(this->get_culture());
		}
	}

	if (game::get()->is_running()) {
		if (new_name != old_name) {
			this->calculate_text_rect();
			this->calculate_realm_text_rect();
		}

		emit culture_changed();
	}
}

QCoro::Task<void> domain_game_data::check_culture()
{
	std::vector<const metternich::culture *> potential_cultures;

	if (this->get_government()->get_ruler() != nullptr && this->is_culture_allowed(this->get_government()->get_ruler()->get_culture())) {
		//use the ruler's culture for the domain if it is allowed for it
		potential_cultures = { this->get_government()->get_ruler()->get_culture() };
	} else if (!this->get_population()->get_culture_sizes().empty()) {
		//get the allowed culture with most population
		culture_map<int64_t> allowed_culture_sizes = this->get_population()->get_culture_sizes();
		std::erase_if(allowed_culture_sizes, [this](const auto &kv_pair) {
			return !this->is_culture_allowed(kv_pair.first);
		});
		potential_cultures = archimedes::map::get_highest_value_keys(allowed_culture_sizes);
	} else {
		for (const site *holding_site : this->get_sites()) {
			if (holding_site->get_game_data()->get_culture() == nullptr) {
				continue;
			}

			if (!holding_site->get_game_data()->is_built()) {
				continue;
			}

			const int weight = std::max(holding_site->get_game_data()->get_holding_level().to_int(), 1);
			for (int i = 0; i < weight; ++i) {
				potential_cultures.push_back(holding_site->get_game_data()->get_culture());
			}
		}
	}

	if (potential_cultures.empty()) {
		co_return;
	}

	if (vector::contains(potential_cultures, this->get_culture())) {
		co_return;
	}

	const metternich::culture *chosen_culture = vector::get_random(potential_cultures);

	co_await this->set_culture(chosen_culture);

	if (this->domain == game::get()->get_player_domain()) {
		const portrait *interior_minister_portrait = this->get_government()->get_interior_minister_portrait();

		engine_interface::get()->add_notification("New State Culture", interior_minister_portrait, std::format("{}, the {} culture has taken hold of our institutions, becoming our new state culture!", this->get_form_of_address(), chosen_culture->get_name()));
	}
}

bool domain_game_data::is_culture_allowed(const metternich::culture *culture) const
{
	assert_throw(culture != nullptr);

	if (this->domain->get_cultures().empty()) {
		//if the domain has no listed cultures, then any culture is allowed for it
		return true;
	}

	if (vector::contains(this->domain->get_cultures(), culture)) {
		//if this culture is part of the domain's listed cultures, then it is always allowed for it
		return true;
	}

	if (!this->domain->get_core_provinces().empty() || !this->domain->get_core_holdings().empty()) {
		if (this->has_domain_cores(this->domain, false, false)) {
			//if a domain has cores, and it owns those cores, then any culture is allowed for it
			return true;
		}
	}

	return false;
}

QCoro::Task<void> domain_game_data::set_religion(const metternich::religion *religion)
{
	if (religion == this->get_religion()) {
		co_return;
	}

	this->religion = religion;

	for (const province *province : this->get_provinces()) {
		if (province->get_game_data()->get_population()->get_main_religion() == nullptr) {
			co_await province->get_game_data()->set_religion(this->get_religion());
		}
	}

	if (game::get()->is_running()) {
		co_await this->get_government()->check_deities();

		emit religion_changed();
	}
}

QCoro::Task<void> domain_game_data::check_religion()
{
	std::vector<const metternich::religion *> potential_religions;

	if (this->get_government()->get_ruler() != nullptr) {
		//use the ruler's religion for the domain
		potential_religions = { this->get_government()->get_ruler()->get_religion() };
	} else if (!this->get_population()->get_religion_sizes().empty()) {
		//get the allowed culture with most population
		potential_religions = archimedes::map::get_highest_value_keys(this->get_population()->get_religion_sizes());
	} else {
		for (const site *holding_site : this->get_sites()) {
			if (holding_site->get_game_data()->get_religion() == nullptr) {
				continue;
			}

			if (!holding_site->get_game_data()->is_built()) {
				continue;
			}

			const int weight = std::max(holding_site->get_game_data()->get_holding_level().to_int(), 1);
			for (int i = 0; i < weight; ++i) {
				potential_religions.push_back(holding_site->get_game_data()->get_religion());
			}
		}
	}

	if (potential_religions.empty()) {
		co_return;
	}

	if (vector::contains(potential_religions, this->get_religion())) {
		co_return;
	}

	const metternich::religion *chosen_religion = vector::get_random(potential_religions);

	co_await this->set_religion(chosen_religion);

	if (this->domain == game::get()->get_player_domain()) {
		const portrait *interior_minister_portrait = this->get_government()->get_interior_minister_portrait();

		engine_interface::get()->add_notification("New State Religion", interior_minister_portrait, std::format("{}, the {} religion has taken hold of our institutions, becoming our new state religion!", this->get_form_of_address(), chosen_religion->get_name()));
	}
}

const metternich::domain *domain_game_data::get_realm() const
{
	if (this->get_diplomacy()->get_overlord() != nullptr) {
		return this->get_diplomacy()->get_overlord()->get_game_data()->get_realm();
	}

	return this->domain;
}

std::string domain_game_data::get_type_name() const
{
	switch (this->domain->get_type()) {
		case domain_type::polity:
			if (this->get_rank() != nullptr) {
				return this->get_rank()->get_name();
			}
		case domain_type::clade:
		case domain_type::tribe:
			return get_domain_type_name(this->domain->get_type());
		default:
			assert_throw(false);
	}

	return std::string();
}

QCoro::Task<void> domain_game_data::set_government_type(const metternich::government_type *government_type)
{
	if (government_type == this->get_government_type()) {
		co_return;
	}

	const metternich::government_type *old_government_type = this->get_government_type();

	if (government_type != nullptr) {
		if (this->domain->is_tribe() && !government_type->get_group()->is_tribal()) {
			throw std::runtime_error(std::format("Tried to set a non-tribal government type (\"{}\") for a tribal domain (\"{}\").", government_type->get_identifier(), this->domain->get_identifier()));
		}

		if (this->domain->is_clade() && !government_type->get_group()->is_clade()) {
			throw std::runtime_error(std::format("Tried to set a non-clade government type (\"{}\") for a clade domain (\"{}\").", government_type->get_identifier(), this->domain->get_identifier()));
		}
	}

	if (this->get_government_type() != nullptr && this->get_government_type()->get_modifier() != nullptr) {
		co_await this->get_government_type()->get_modifier()->apply(this->domain, -1);
	}

	if (this->get_diplomacy()->get_overlord() != nullptr) {
		const int tribute_rate = this->get_economy()->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
		this->get_diplomacy()->get_overlord()->get_game_data()->change_economic_score(-this->get_economic_score() * tribute_rate / 100);
	}

	const std::string &old_name = this->get_name();

	this->government_type = government_type;

	const std::string &new_name = this->get_name();

	if (this->get_diplomacy()->get_overlord() != nullptr) {
		const int tribute_rate = this->get_economy()->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
		this->get_diplomacy()->get_overlord()->get_game_data()->change_economic_score(this->get_economic_score() * tribute_rate / 100);
	}

	if (this->get_government_type() != nullptr && this->get_government_type()->get_modifier() != nullptr) {
		co_await this->get_government_type()->get_modifier()->apply(this->domain, 1);
	}

	if ((old_government_type == nullptr || !old_government_type->has_regnal_numbering()) && this->get_government_type() != nullptr && this->get_government_type()->has_regnal_numbering() && this->get_government()->get_ruler() != nullptr) {
		this->historical_monarchs[game::get()->get_date()] = this->get_government()->get_ruler();
		this->get_government()->get_ruler()->get_game_data()->add_reigned_domain(this->domain);
	}

	for (const site *site : this->get_sites()) {
		site->get_game_data()->update_holding_type_name();
	}

	this->domain->get_turn_data()->set_diplomatic_map_mode_dirty(diplomatic_map_mode::government_type);

	if (this->domain == game::get()->get_player_domain() && government_type != nullptr && game::get()->is_running()) {
		const portrait *interior_minister_portrait = this->domain->get_government()->get_interior_minister_portrait();
		const std::string modifier_string = government_type->get_modifier_string(this->domain, false);

		engine_interface::get()->add_notification(std::format("{} Established", government_type->get_name()), interior_minister_portrait, std::format("{}, our government is now {} {}!{}{}", this->get_form_of_address(), string::get_indefinite_article(government_type->get_name()), government_type->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
	}

	if (game::get()->is_running()) {
		if (new_name != old_name) {
			this->calculate_text_rect();
			this->calculate_realm_text_rect();
		}

		emit government_type_changed();
	}
}

bool domain_game_data::can_have_government_type(const metternich::government_type *government_type) const
{
	if (government_type->get_required_technology() != nullptr && !this->domain->get_technology()->has_technology(government_type->get_required_technology())) {
		return false;
	}

	for (const law *forbidden_law : government_type->get_forbidden_laws()) {
		if (this->get_government()->has_idea(forbidden_law)) {
			return false;
		}
	}

	if (government_type->get_conditions() != nullptr && !government_type->get_conditions()->check(this->domain)) {
		return false;
	}

	for (const site *core_holding : this->domain->get_core_holdings()) {
		if (!government_type->is_holding_type_allowed(core_holding->get_holding_type())) {
			return false;
		}
	}

	return true;
}

QCoro::Task<void> domain_game_data::check_government_type()
{
	if (this->get_government_type() != nullptr && this->can_have_government_type(this->get_government_type())) {
		co_return;
	}

	std::vector<const metternich::government_type *> potential_government_types;

	for (const metternich::government_type *government_type : government_type::get_all()) {
		if (this->can_have_government_type(government_type)) {
			potential_government_types.push_back(government_type);
		}
	}

	assert_throw(!potential_government_types.empty());

	co_await this->set_government_type(vector::get_random(potential_government_types));
}

bool domain_game_data::is_tribal() const
{
	return this->get_government_type()->get_group()->is_tribal();
}

bool domain_game_data::is_clade() const
{
	return this->get_government_type()->get_group()->is_clade();
}

const dynasty *domain_game_data::get_dynasty() const
{
	if (this->get_government()->get_ruler() == nullptr) {
		return nullptr;
	}

	return this->get_government()->get_ruler()->get_dynasty();
}

QVariantList domain_game_data::get_provinces_qvariant_list() const
{
	return container::to_qvariant_list(this->get_provinces());
}

QCoro::Task<void> domain_game_data::add_province(const province *province)
{
	const bool was_alive = this->is_alive();

	co_await this->on_province_explored(province);

	this->provinces.push_back(province);

	co_await this->on_province_gained(province, 1);

	const province_game_data *province_game_data = province->get_game_data();

	for (const QPoint &tile_pos : province_game_data->get_resource_tiles()) {
		const site *site = map::get()->get_tile_site(tile_pos);
		assert_throw(site != nullptr);

		const resource *resource = site->get_game_data()->get_resource();

		if (resource != nullptr) {
			if (!site->get_game_data()->is_resource_discovered() && !resource->is_prospectable()) {
				assert_throw(resource->get_required_technology() != nullptr);

				if (this->get_technology()->has_technology(resource->get_required_technology())) {
					co_await map::get()->set_tile_resource_discovered(tile_pos, true);
				}
			}
		}
	}

	if (province_game_data->is_country_border_province()) {
		this->border_provinces.push_back(province);
	}

	for (const metternich::province *neighbor_province : province_game_data->get_neighbor_provinces()) {
		const metternich::province_game_data *neighbor_province_game_data = neighbor_province->get_game_data();
		if (neighbor_province_game_data->get_owner() != this->domain) {
			continue;
		}

		//province ceased to be a country border province, remove it from the list
		if (vector::contains(this->get_border_provinces(), neighbor_province) && !neighbor_province_game_data->is_country_border_province()) {
			std::erase(this->border_provinces, neighbor_province);
		}
	}

	if (game::get()->is_running()) {
		this->update_neighbor_countries(true);
	}

	if (game::get()->is_loaded()) {
		this->calculate_territory_rect(true);
	}

	if (this->get_provinces().size() == 1) {
		game::get()->add_country(this->domain);
	}

	if (this->is_alive() && !was_alive) {
		game::get()->add_domain(this->domain);
	}

	for (const metternich::domain *domain : game::get()->get_domains()) {
		if (domain == this->domain) {
			continue;
		}

		if (!domain->get_diplomacy()->is_domain_known(this->domain) && domain->get_game_data()->is_province_discovered(province)) {
			co_await domain->get_diplomacy()->add_known_domain(this->domain);
		}
	}

	if (this->get_capital() == nullptr) {
		co_await this->choose_capital();
	}

	if (game::get()->is_running()) {
		emit provinces_changed();
	}
}

QCoro::Task<void> domain_game_data::remove_province(const province *province)
{
	std::erase(this->provinces, province);

	//also choose the capital here if the capital province is null, to handle the case of the domain losing its last province, but still having holdings outside of it
	if (this->get_capital_province() == province || this->get_capital_province() == nullptr) {
		co_await this->choose_capital();
	}

	co_await this->on_province_gained(province, -1);

	const province_game_data *province_game_data = province->get_game_data();

	std::erase(this->border_provinces, province);

	for (const metternich::province *neighbor_province : province_game_data->get_neighbor_provinces()) {
		const metternich::province_game_data *neighbor_province_game_data = neighbor_province->get_game_data();
		if (neighbor_province_game_data->get_owner() != this->domain) {
			continue;
		}

		//province has become a country border province, add it to the list
		if (neighbor_province_game_data->is_country_border_province() && !vector::contains(this->get_border_provinces(), neighbor_province)) {
			this->border_provinces.push_back(neighbor_province);
		}
	}

	if (game::get()->is_running()) {
		this->update_neighbor_countries(true);
	}

	if (game::get()->is_loaded()) {
		this->calculate_territory_rect(true);
	}

	//remove this as a known domain for other domains, if they no longer have explored tiles in this domain's territory
	for (const metternich::domain *domain : game::get()->get_domains()) {
		if (domain == this->domain) {
			continue;
		}

		if (!domain->get_diplomacy()->is_domain_known(this->domain)) {
			continue;
		}

		if (!domain->get_game_data()->is_province_discovered(province)) {
			//the other domain didn't have this province discovered, so its removal from this domain's territory couldn't have impacted its knowability to them anyway
			continue;
		}

		bool known_province = false;
		for (const metternich::province *loop_province : this->get_provinces()) {
			if (domain->get_game_data()->is_province_discovered(loop_province)) {
				known_province = true;
				break;
			}
		}

		bool known_site = false;
		for (const metternich::site *loop_site : this->get_sites()) {
			if (domain->get_game_data()->is_province_discovered(loop_site->get_map_data()->get_province())) {
				known_site = true;
				break;
			}
		}

		if (!known_province && !known_site) {
			domain->get_diplomacy()->remove_known_domain(this->domain);
		}
	}

	if (this->get_provinces().empty()) {
		game::get()->remove_country(this->domain);

		if (this->is_alive()) {
			co_await this->get_diplomacy()->check_unlanded_vassalage();
		}
	}

	if (!this->is_alive()) {
		co_await game::get()->remove_domain(this->domain);
	}

	if (game::get()->is_running()) {
		emit provinces_changed();
	}
}

QCoro::Task<void> domain_game_data::on_province_gained(const province *province, const int multiplier)
{
	province_game_data *province_game_data = province->get_game_data();

	if (province_game_data->is_coastal()) {
		this->coastal_province_count += 1 * multiplier;
	}

	this->change_score(province_game_data->get_level() * 100 * multiplier);
	this->change_domain_size(1 * multiplier);
	this->change_domain_power(province_game_data->get_level() * multiplier);
	co_await this->change_unrest((static_cast<int>(province_loyalty_level::loyal) - province_game_data->get_province_loyalty()) * multiplier);

	this->get_economy()->change_commodity_output(defines::get()->get_wealth_commodity(), province_game_data->get_province_level_taxation() * multiplier);
	this->get_economy()->change_commodity_output(defines::get()->get_wealth_commodity(), province_game_data->get_tolls() * multiplier);
	
	if (province_game_data->get_pathway() != nullptr && province_game_data->get_pathway()->get_domain_modifier() != nullptr) {
		co_await province_game_data->get_pathway()->get_domain_modifier()->apply(this->domain, multiplier);
	}

	province_game_data->change_trade_efficiency_modifier(this->get_economy()->get_trade_efficiency_modifier() * multiplier);

	for (const province_feature *feature : province_game_data->get_features()) {
		if (feature->get_domain_modifier() != nullptr) {
			co_await feature->get_domain_modifier()->apply(this->domain, multiplier);
		}
	}

	for (const auto &[resource, count] : province_game_data->get_resource_counts()) {
		this->get_economy()->change_resource_count(resource, count * multiplier);

		if (this->get_diplomacy()->get_overlord() != nullptr) {
			this->get_diplomacy()->get_overlord()->get_economy()->change_vassal_resource_count(resource, count * multiplier);
		}
	}

	this->change_tile_terrain_count(province_game_data->get_terrain(), static_cast<int>(province->get_map_data()->get_tile_indices().size() - province->get_map_data()->get_sites().size()) * multiplier);

	for (const auto &[commodity, threshold_map] : this->get_economy()->get_commodity_bonuses_for_holding_thresholds()) {
		for (const auto &[threshold, value] : threshold_map) {
			province_game_data->change_commodity_bonus_for_holding_threshold(commodity, threshold, value * multiplier);
		}
	}
}

province_set domain_game_data::get_holding_provinces() const
{
	//get provinces in which this domain has holdings
	province_set holding_provinces;

	for (const site *site : this->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		const province *site_province = site->get_game_data()->get_province();
		holding_provinces.insert(site_province);
	}

	return holding_provinces;
}

province_set domain_game_data::get_accessible_provinces() const
{
	//get provinces in which this domain has holdings, plus all provinces accessible to vassals
	province_set accessible_provinces = this->get_holding_provinces();

	for (const metternich::domain *vassal : this->get_diplomacy()->get_vassals()) {
		const province_set vassal_accessible_provinces = vassal->get_game_data()->get_accessible_provinces();
		set::merge(accessible_provinces, vassal_accessible_provinces);
	}

	return accessible_provinces;
}

bool domain_game_data::is_province_accessible(const province *province) const
{
	for (const site *site : province->get_map_data()->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		const metternich::domain *site_owner = site->get_game_data()->get_owner();
		if (site_owner == nullptr) {
			continue;
		}

		if (site_owner == this->domain || site_owner->get_diplomacy()->is_any_vassal_of(this->domain)) {
			return true;
		}
	}

	return false;
}

QVariantList domain_game_data::get_sites_qvariant_list() const
{
	return container::to_qvariant_list(this->get_sites());
}

QCoro::Task<void> domain_game_data::add_site(const site *site)
{
	const bool was_alive = this->is_alive();

	const province *site_province = site->get_map_data()->get_province();
	co_await this->on_province_explored(site_province);

	this->sites.push_back(site);

	if (this->is_alive() && !was_alive) {
		game::get()->add_domain(this->domain);
	}

	co_await this->on_site_gained(site, 1);

	if (site->is_holding() && site->get_game_data()->is_built()) {
		if (this->is_better_capital(site)) {
			co_await this->set_capital(site);
		}

		//discoveries are applied to all provinces in which a domain has holdings
		const technology_set technologies = this->get_technology()->get_technologies();
		for (const metternich::technology *technology : technologies) {
			if (!technology->is_discovery()) {
				continue;
			}

			province_game_data *province_game_data = site_province->get_game_data();
			if (province_game_data->can_gain_technology(technology)) {
				co_await province_game_data->add_technology(technology);
			}
		}
	}

	if (game::get()->is_running()) {
		this->get_economy()->update_tradeable_domains();
	}

	if (game::get()->is_running()) {
		emit sites_changed();
	}
}

QCoro::Task<void> domain_game_data::remove_site(const site *site)
{
	std::erase(this->sites, site);

	if (this->get_capital() == site) {
		co_await this->choose_capital();
	}

	co_await this->on_site_gained(site, -1);

	//remove this as a known domain for other domains, if they no longer have explored tiles in this domain's territory
	for (const metternich::domain *domain : game::get()->get_domains()) {
		if (domain == this->domain) {
			continue;
		}

		if (!domain->get_diplomacy()->is_domain_known(this->domain)) {
			continue;
		}

		if (!domain->get_game_data()->is_province_discovered(site->get_map_data()->get_province())) {
			//the other domain didn't have this province discovered, so its removal from this domain's territory couldn't have impacted its knowability to them anyway
			continue;
		}

		bool known_province = false;
		for (const metternich::province *loop_province : this->get_provinces()) {
			if (domain->get_game_data()->is_province_discovered(loop_province)) {
				known_province = true;
				break;
			}
		}

		bool known_site = false;
		for (const metternich::site *loop_site : this->get_sites()) {
			if (domain->get_game_data()->is_province_discovered(loop_site->get_map_data()->get_province())) {
				known_site = true;
				break;
			}
		}

		if (!known_province && !known_site) {
			domain->get_diplomacy()->remove_known_domain(this->domain);
		}
	}

	if (game::get()->is_running()) {
		this->get_economy()->update_tradeable_domains();
	}

	if (!this->is_alive()) {
		co_await game::get()->remove_domain(this->domain);
	}

	if (game::get()->is_running()) {
		emit sites_changed();
	}
}

QCoro::Task<void> domain_game_data::on_site_gained(const site *site, const int multiplier)
{
	const site_game_data *site_game_data = site->get_game_data();

	site->get_game_data()->change_population_capacity_modifier(this->get_population_capacity_modifier() * multiplier);

	if (site->is_holding() && site_game_data->is_built()) {
		co_await this->change_holding_count(1 * multiplier);
		this->change_score((site_game_data->get_holding_level() * 100).to_int() * multiplier);
		this->change_domain_power(site_game_data->get_holding_level().to_int() * multiplier);

		for (const auto &[construction_type, construction_level] : site_game_data->get_construction_levels()) {
			const modifier<const metternich::domain> *construction_level_modifier = construction_type->get_level_domain_modifier(construction_level.to_int());
			if (construction_level_modifier != nullptr) {
				co_await construction_level_modifier->apply(this->domain, multiplier);
			}
		}

		for (const auto &[attribute, value] : this->get_site_attribute_values()) {
			co_await site->get_game_data()->change_attribute_value(attribute, value * multiplier);
		}

		for (const site_feature *feature : site_game_data->get_features()) {
			if (feature->get_domain_modifier() != nullptr) {
				co_await feature->get_domain_modifier()->apply(this->domain, multiplier);
			}
		}

		for (const qunique_ptr<building_slot> &building_slot : site_game_data->get_building_slots()) {
			const building_type *building = building_slot->get_building();
			if (building != nullptr) {
				co_await this->change_holding_building_count(building, 1 * multiplier);
			}

			const wonder *wonder = building_slot->get_wonder();
			if (wonder != nullptr) {
				co_await this->on_wonder_gained(wonder, multiplier);
			}
		}

		for (const auto &[employment_type, employment_size] : site->get_game_data()->get_employment_sizes()) {
			if (employment_type->get_domain_modifier() != nullptr) {
				co_await employment_type->get_domain_modifier()->apply(this->domain, (decimillesimal_int(employment_size) / employment_type->get_base_employment_size()) * multiplier);
			}
		}
	}

	site->get_game_data()->change_trade_efficiency_modifier(this->get_economy()->get_trade_efficiency_modifier() * multiplier);
	site->get_game_data()->change_trade_power_modifier(this->get_economy()->get_trade_power_modifier() * multiplier);

	const resource *site_resource = site->get_game_data()->get_resource();
	if (site_resource != nullptr) {
		if (site_resource->get_domain_modifier() != nullptr) {
			co_await site_resource->get_domain_modifier()->apply(this->domain, multiplier);
		}
	}

	this->change_tile_terrain_count(site->get_map_data()->get_terrain(), 1 * multiplier);
}

QCoro::Task<void> domain_game_data::set_capital(const site *capital)
{
	if (capital == this->get_capital()) {
		co_return;
	}

	if (capital != nullptr) {
		assert_throw(capital->get_game_data()->can_be_capital(false));
		assert_throw(capital->get_game_data()->get_owner() == this->domain);
	}

	const site *old_capital = this->get_capital();
	const province *old_capital_province = this->get_capital_province();

	this->capital = capital;

	if (capital != nullptr) {
		capital->get_game_data()->calculate_commodity_outputs();
		co_await capital->get_game_data()->check_building_conditions();
		if (!capital->get_game_data()->is_provincial_capital()) {
			capital->get_map_data()->get_province()->get_game_data()->choose_provincial_capital();
		}

		if (game::get()->is_running()) {
			//check whether the new capital can gain any free-in-capital buildings
			co_await capital->get_game_data()->check_free_buildings();
		}

		if (game::get()->is_loaded()) {
			this->calculate_text_rect();
			this->calculate_realm_text_rect();
		}
	}

	if (old_capital != nullptr) {
		old_capital->get_game_data()->calculate_commodity_outputs();
		co_await old_capital->get_game_data()->check_building_conditions();
		if (old_capital->get_game_data()->is_provincial_capital()) {
			old_capital->get_map_data()->get_province()->get_game_data()->choose_provincial_capital();
		}
	}

	const province *capital_province = this->get_capital_province();

	if (old_capital_province != capital_province) {
		const technology_set old_capital_technologies = old_capital_province != nullptr ? old_capital_province->get_game_data()->get_technologies() : technology_set();
		const technology_set new_capital_technologies = capital_province != nullptr ? capital_province->get_game_data()->get_technologies() : technology_set();

		for (const metternich::technology *technology : old_capital_technologies) {
			if (!new_capital_technologies.contains(technology)) {
				co_await this->get_technology()->on_technology_lost(technology);
			}
		}

		for (const metternich::technology *technology : new_capital_technologies) {
			if (!old_capital_technologies.contains(technology)) {
				co_await this->get_technology()->on_technology_added(technology);
			}
		}

		if (this->is_unlanded() && capital_province != nullptr) {
			co_await this->get_diplomacy()->check_unlanded_vassalage();
		}
	}

	emit capital_changed();
}

QCoro::Task<void> domain_game_data::choose_capital()
{
	const site *best_capital = nullptr;

	for (const site *site : this->get_sites()) {
		if (this->is_better_capital_than(site, best_capital, true)) {
			best_capital = site;
		}
	}

	co_await this->set_capital(best_capital);
}

bool domain_game_data::is_better_capital_than(const site *site, const metternich::site *other_site, const bool consider_holding_level) const
{
	assert_throw(site->get_map_data()->is_on_map());

	if (!site->is_holding()) {
		return false;
	}

	if (!site->get_game_data()->is_built()) {
		return false;
	}

	if (!site->get_game_data()->can_be_capital(false)) {
		return false;
	}

	if (other_site == nullptr) {
		return true;
	}

	assert_throw(other_site->get_map_data()->is_on_map());

	if (this->get_government_type() != nullptr) {
		const holding_type *site_holding_type = site->get_game_data()->get_holding_type();
		const holding_type *other_holding_type = other_site->get_game_data()->get_holding_type();

		if (this->is_holding_allowed(site) && !this->is_holding_allowed(other_site)) {
			return true;
		} else if (!this->is_holding_allowed(site) && this->is_holding_allowed(other_site)) {
			return false;
		}

		if (this->get_government_type()->is_holding_type_preferred(site_holding_type) && !this->get_government_type()->is_holding_type_preferred(other_holding_type)) {
			return true;
		} else if (!this->get_government_type()->is_holding_type_preferred(site_holding_type) && this->get_government_type()->is_holding_type_preferred(other_holding_type)) {
			return false;
		}
	}

	const metternich::site *default_capital = this->domain->get_default_capital();
	if (site == default_capital) {
		return true;
	} else if (other_site == default_capital) {
		return false;
	}

	const province *default_capital_province = default_capital->get_game_data()->get_province();
	if (site->get_game_data()->get_province() == default_capital_province && other_site->get_game_data()->get_province() != default_capital_province) {
		return true;
	} else if (site->get_game_data()->get_province() != default_capital_province && other_site->get_game_data()->get_province() == default_capital_province) {
		return false;
	}

	//prefer sites which are the default provincial capital of their province
	const bool is_default_provincial_capital = (site->get_game_data()->get_province()->get_default_provincial_capital() == site);
	const bool is_other_default_provincial_capital = (other_site->get_game_data()->get_province()->get_default_provincial_capital() == other_site);
	if (is_default_provincial_capital != is_other_default_provincial_capital) {
		return is_default_provincial_capital;
	}

	if (consider_holding_level && site->get_game_data()->get_holding_level() != other_site->get_game_data()->get_holding_level()) {
		return site->get_game_data()->get_holding_level() > other_site->get_game_data()->get_holding_level();
	}

	return false;
}

bool domain_game_data::is_better_capital(const site *site) const
{
	return this->is_better_capital_than(site, this->get_capital(), false);
}

const province *domain_game_data::get_capital_province() const
{
	if (this->get_capital() != nullptr) {
		return this->get_capital()->get_game_data()->get_province();
	}

	return nullptr;
}

QCoro::Task<void> domain_game_data::change_holding_count(const int change)
{
	if (change == 0) {
		co_return;
	}

	const int old_holding_count = this->get_holding_count();

	this->holding_count += change;

	for (const domain_attribute *attribute : domain_attribute::get_all()) {
		const int new_check_chance = this->calculate_attribute_check_chance(attribute);
		co_await this->change_attribute_check_chance(attribute, new_check_chance - this->get_attribute_check_chance(attribute));
	}

	for (const auto &[building, count] : this->holding_building_counts) {
		if (building->get_weighted_domain_modifier() != nullptr) {
			co_await building->get_weighted_domain_modifier()->apply(this->domain, decimillesimal_int(-count) / old_holding_count);
		}
	}

	if (this->get_holding_count() != 0) {
		for (const auto &[building, count] : this->holding_building_counts) {
			if (building->get_weighted_domain_modifier() != nullptr) {
				//reapply the holding building's weighted domain modifier with the updated holding count
				co_await building->get_weighted_domain_modifier()->apply(this->domain, decimillesimal_int(count) / this->get_holding_count());
			}
		}
	}

	this->change_domain_size(change);

	//the holding count can affect attribute taxation (via the attribute check control modifier)
	this->get_economy()->update_attribute_taxation();

	if (game::get()->is_running()) {
		emit holding_count_changed();
	}
}

int domain_game_data::get_holding_count_with_vassals() const
{
	int holding_count = this->get_holding_count();

	for (const metternich::domain *vassal : this->get_diplomacy()->get_vassals()) {
		holding_count += vassal->get_game_data()->get_holding_count_with_vassals();
	}

	return holding_count;
}

bool domain_game_data::is_playable() const
{
	if (this->get_government()->get_ruler() == nullptr) {
		return false;
	}

	if (!this->get_government()->get_ruler()->get_game_data()->is_playable()) {
		return false;
	}

	if (!this->is_alive()) {
		return false;
	}

	assert_throw(!this->is_under_anarchy());

	return this->domain->get_type() != domain_type::tribe;
}

QString domain_game_data::get_unplayable_reason() const
{
	if (this->get_government()->get_ruler() == nullptr) {
		return "You cannot play as a domain without a ruler";
	}

	if (!this->get_government()->get_ruler()->get_game_data()->is_playable()) {
		return this->get_government()->get_ruler()->get_game_data()->get_unplayable_reason();
	}

	if (this->domain->get_type() == domain_type::tribe) {
		return "You cannot play as an inherently tribal domain";
	}

	if (!this->is_alive()) {
		return "You cannot play as a domain without any holdings or provinces.";
	}

	return QString();
}

void domain_game_data::calculate_territory_rect(const bool update_overlord_territory_rect)
{
	QRect territory_rect;
	this->contiguous_territory_rects.clear();

	for (const province *province : this->get_provinces()) {
		const province_game_data *province_game_data = province->get_game_data();

		if (territory_rect.isNull()) {
			territory_rect = province_game_data->get_territory_rect();
		} else {
			territory_rect = territory_rect.united(province_game_data->get_territory_rect());
		}

		this->contiguous_territory_rects.push_back(province_game_data->get_territory_rect());
	}

	bool changed = true;
	while (changed) {
		changed = false;

		for (size_t i = 0; i < this->contiguous_territory_rects.size(); ++i) {
			QRect &first_territory_rect = this->contiguous_territory_rects.at(i);

			for (size_t j = i + 1; j < this->contiguous_territory_rects.size();) {
				const QRect &second_territory_rect = this->contiguous_territory_rects.at(j);

				if (first_territory_rect.intersects(second_territory_rect) || rect::is_adjacent_to(first_territory_rect, second_territory_rect)) {
					first_territory_rect = first_territory_rect.united(second_territory_rect);
					this->contiguous_territory_rects.erase(this->contiguous_territory_rects.begin() + j);
					changed = true;
				} else {
					++j;
				}
			}
		}
	}

	this->territory_rect = territory_rect;

	const QPoint &capital_pos = this->get_capital() ? this->get_capital()->get_game_data()->get_tile_pos() : this->domain->get_default_capital()->get_game_data()->get_tile_pos();
	int best_distance = std::numeric_limits<int>::max();
	for (const QRect &contiguous_territory_rect : this->get_contiguous_territory_rects()) {
		if (contiguous_territory_rect.contains(capital_pos)) {
			this->main_contiguous_territory_rect = contiguous_territory_rect;
			break;
		}

		int distance = rect::distance_to(contiguous_territory_rect, capital_pos);

		if (distance < best_distance) {
			best_distance = distance;
			this->main_contiguous_territory_rect = contiguous_territory_rect;
		}
	}

	if (!this->get_territory_rect().isNull()) {
		this->calculate_territory_centroid();
		this->calculate_center_tile_pos();
		this->calculate_text_rect();
	}

	if (game::get()->is_running()) {
		this->domain->get_turn_data()->set_diplomatic_map_dirty(true);
	}

	if (!this->get_territory_rect().isNull()) {
		this->calculate_realm_territory_rect(update_overlord_territory_rect);
	}
}

void domain_game_data::calculate_territory_centroid()
{
	if (this->get_provinces().empty()) {
		return;
	}

	int64_t sum_x = 0;
	int64_t sum_y = 0;
	int tile_count = 0;

	for (const province *province : this->get_provinces()) {
		const province_map_data *province_map_data = province->get_map_data();
		if (!this->get_main_contiguous_territory_rect().contains(province_map_data->get_territory_rect())) {
			continue;
		}

		const int province_tile_count = static_cast<int>(province_map_data->get_tile_indices().size());
		sum_x += static_cast<int64_t>(province_map_data->get_territory_centroid().x()) * province_tile_count;
		sum_y += static_cast<int64_t>(province_map_data->get_territory_centroid().y()) * province_tile_count;
		tile_count += province_tile_count;
	}

	this->territory_centroid = QPoint(static_cast<int>(sum_x / tile_count), static_cast<int>(sum_y / tile_count));
}


void domain_game_data::calculate_center_tile_pos()
{
	if (this->get_provinces().empty()) {
		return;
	}

	this->center_tile_pos = this->get_territory_centroid();

	assert_throw(this->get_center_tile_pos() != QPoint(-1, -1));

	if (map::get()->get_tile(this->get_center_tile_pos())->get_owner() != this->domain) {
		//if the center pos is not in the domain, set it to the nearest tile that is actually in the domain instead

		const QRect map_rect(QPoint(0, 0), map::get()->get_size());
		bool found_pos = false;
		int64_t best_distance = std::numeric_limits<int64_t>::max();
		QPoint best_tile_pos = this->get_center_tile_pos();

		const int max_range = std::max(16, std::max(this->get_main_contiguous_territory_rect().width(), this->get_main_contiguous_territory_rect().height()));
		for (int i = 1; i <= max_range; ++i) {
			const QRect rect(this->get_center_tile_pos() - QPoint(i, i), this->get_center_tile_pos() + QPoint(i, i));

			bool checked_on_map = false;

			rect::for_each_edge_point(rect, [this, &map_rect, &found_pos, &best_distance, &best_tile_pos, &checked_on_map](const QPoint &checked_pos) {
				if (!map_rect.contains(checked_pos)) {
					return;
				}

				checked_on_map = true;

				const metternich::domain *tile_domain = map::get()->get_tile(checked_pos)->get_owner();
				if (tile_domain != this->domain) {
					return;
				}

				const int64_t distance = point::square_distance_to(this->get_center_tile_pos(), checked_pos);
				if (distance < best_distance) {
					best_distance = distance;
					best_tile_pos = checked_pos;
					found_pos = true;
				}
			});

			if (found_pos) {
				break;
			}

			if (!checked_on_map) {
				break;
			}
		}

		if (!found_pos) {
			throw std::runtime_error(std::format("No position found for the center tile pos of domain \"{}\".", this->domain->get_identifier()));
		}

		this->center_tile_pos = best_tile_pos;
	}

	assert_throw(map::get()->get_tile(this->get_center_tile_pos())->get_owner() == this->domain);
}

QVariantList domain_game_data::get_contiguous_territory_rects_qvariant_list() const
{
	return container::to_qvariant_list(this->get_contiguous_territory_rects());
}

void domain_game_data::calculate_text_rect()
{
	this->text_rect = QRect();

	if (!this->is_alive()) {
		return;
	}

	const map *map = map::get();

	const QRect calculated_rect = map->calculate_text_rect(this->main_contiguous_territory_rect, this->get_territory_centroid(), this->get_name_qstring(), nullptr, [this, map](const QPoint &tile_pos) {
		return map->get_tile(tile_pos)->get_owner() == this->domain;
	});

	if (!calculated_rect.isNull()) {
		this->text_rect = calculated_rect;
	} else {
		this->text_rect = QRect(this->get_center_tile_pos(), QSize(1, 1));
	}
}

void domain_game_data::calculate_realm_territory_rect(const bool update_overlord_territory_rect)
{
	if (this->get_territory_rect().isNull()) {
		//if the territory rect hasn't been calculated yet, do so
		this->calculate_territory_rect(update_overlord_territory_rect);
		return; //we can return here, since the territory rect calculation will trigger a further realm territory rect calculation by itself
	}

	QRect territory_rect = this->get_territory_rect();
	this->realm_contiguous_territory_rects = this->get_contiguous_territory_rects();

	for (const metternich::domain *vassal : this->get_diplomacy()->get_vassals()) {
		if (vassal->get_game_data()->get_realm_territory_rect().isNull()) {
			continue;
		}

		if (territory_rect.isNull()) {
			territory_rect = vassal->get_game_data()->get_realm_territory_rect();
		} else {
			territory_rect = territory_rect.united(vassal->get_game_data()->get_realm_territory_rect());
		}

		vector::merge(this->realm_contiguous_territory_rects, vassal->get_game_data()->get_realm_contiguous_territory_rects());
	}

	bool changed = true;
	while (changed) {
		changed = false;

		for (size_t i = 0; i < this->realm_contiguous_territory_rects.size(); ++i) {
			QRect &first_territory_rect = this->realm_contiguous_territory_rects.at(i);

			for (size_t j = i + 1; j < this->realm_contiguous_territory_rects.size();) {
				const QRect &second_territory_rect = this->realm_contiguous_territory_rects.at(j);

				if (first_territory_rect.intersects(second_territory_rect) || rect::is_adjacent_to(first_territory_rect, second_territory_rect)) {
					first_territory_rect = first_territory_rect.united(second_territory_rect);
					this->realm_contiguous_territory_rects.erase(this->realm_contiguous_territory_rects.begin() + j);
					changed = true;
				} else {
					++j;
				}
			}
		}
	}

	this->realm_territory_rect = territory_rect;

	const QPoint &capital_pos = this->get_capital() ? this->get_capital()->get_game_data()->get_tile_pos() : this->domain->get_default_capital()->get_game_data()->get_tile_pos();
	int best_distance = std::numeric_limits<int>::max();
	for (const QRect &contiguous_territory_rect : this->get_realm_contiguous_territory_rects()) {
		if (contiguous_territory_rect.contains(capital_pos)) {
			this->main_realm_contiguous_territory_rect = contiguous_territory_rect;
			break;
		}

		int distance = rect::distance_to(contiguous_territory_rect, capital_pos);

		if (distance < best_distance) {
			best_distance = distance;
			this->main_realm_contiguous_territory_rect = contiguous_territory_rect;
		}
	}

	this->calculate_realm_text_rect();

	if (game::get()->is_running() && this->get_diplomacy()->is_independent()) {
		this->domain->get_turn_data()->set_realm_diplomatic_map_dirty(true);
	}

	if (this->get_diplomacy()->get_overlord() != nullptr && update_overlord_territory_rect) {
		this->get_diplomacy()->get_overlord()->get_game_data()->calculate_realm_territory_rect(update_overlord_territory_rect);
	}
}

void domain_game_data::calculate_realm_text_rect()
{
	this->realm_text_rect = QRect();

	if (!this->is_alive() || !this->get_diplomacy()->is_independent()) {
		return;
	}

	const map *map = map::get();

	const QRect calculated_rect = map->calculate_text_rect(this->main_realm_contiguous_territory_rect, this->get_territory_centroid(), this->get_name_qstring(), nullptr, [this, map](const QPoint &tile_pos) {
		return map->get_tile(tile_pos)->get_realm() == this->domain;
	});

	if (!calculated_rect.isNull()) {
		this->realm_text_rect = calculated_rect;
	} else {
		this->realm_text_rect = QRect(this->get_center_tile_pos(), QSize(1, 1));
	}
}

QVariantList domain_game_data::get_tile_terrain_counts_qvariant_list() const
{
	QVariantList counts = archimedes::map::to_qvariant_list(this->get_tile_terrain_counts());
	std::sort(counts.begin(), counts.end(), [](const QVariant &lhs, const QVariant &rhs) {
		return lhs.toMap().value("value").toInt() > rhs.toMap().value("value").toInt();
	});
	return counts;
}

const std::vector<const metternich::domain *> &domain_game_data::get_neighbor_countries() const
{
	return this->neighbor_countries;
}

void domain_game_data::update_neighbor_countries(const bool update_others)
{
	const std::vector<const metternich::domain *> old_neighbor_countries = update_others ? this->get_neighbor_countries() : std::vector<const metternich::domain *>();

	std::vector<const metternich::domain *> neighbor_countries;

	for (const province *province : this->get_border_provinces()) {
		for (const metternich::province *neighbor_province : province->get_game_data()->get_neighbor_provinces()) {
			const metternich::province_game_data *neighbor_province_game_data = neighbor_province->get_game_data();
			if (neighbor_province_game_data->get_owner() == this->domain) {
				continue;
			}

			if (neighbor_province_game_data->get_owner() == nullptr) {
				continue;
			}

			if (vector::contains(neighbor_countries, neighbor_province_game_data->get_owner())) {
				continue;
			}

			neighbor_countries.push_back(neighbor_province_game_data->get_owner());
		}
	}

	this->neighbor_countries = std::move(neighbor_countries);

	this->get_economy()->update_tradeable_domains();

	if (update_others) {
		const std::vector<const metternich::domain *> neighbor_countries_to_update = vector::non_intersected(old_neighbor_countries, this->get_neighbor_countries());
		for (const metternich::domain *neighbor_country : neighbor_countries_to_update) {
			neighbor_country->get_game_data()->update_neighbor_countries(false);
		}
	}
}

QVariantList domain_game_data::get_attribute_values_qvariant_list() const
{
	return archimedes::map::to_int_qvariant_list(this->get_attribute_values(), true);
}

const decimillesimal_int &domain_game_data::get_attribute_value(const domain_attribute *attribute) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->attribute_values, attribute, zero);
}

int domain_game_data::get_attribute_value_int(const metternich::domain_attribute *attribute) const
{
	return this->get_attribute_value(attribute).to_int();
}

QCoro::Task<void> domain_game_data::change_attribute_value(const domain_attribute *attribute, const decimillesimal_int &change)
{
	if (change == 0) {
		co_return;
	}

	const decimillesimal_int old_value = this->get_attribute_value(attribute);

	const decimillesimal_int new_value = (this->attribute_values[attribute] += change);
	if (new_value == 0) {
		this->attribute_values.erase(attribute);
	}

	const int new_check_chance = this->calculate_attribute_check_chance(attribute);
	co_await this->change_attribute_check_chance(attribute, new_check_chance - this->get_attribute_check_chance(attribute));

	const int int_change = new_value.to_int() - old_value.to_int();
	this->change_score(int_change * 10);

	const int old_value_int = old_value.to_int();
	const int new_value_int = new_value.to_int();

	if (change > 0) {
		for (int i = old_value_int + 1; i <= new_value_int; ++i) {
			const modifier<const metternich::domain> *value_modifier = attribute->get_value_modifier(i);
			if (value_modifier != nullptr) {
				co_await value_modifier->apply(this->domain);
			}
		}
	} else {
		for (int i = old_value_int; i > new_value_int; --i) {
			const modifier<const metternich::domain> *value_modifier = attribute->get_value_modifier(i);
			if (value_modifier != nullptr) {
				co_await value_modifier->remove(this->domain);
			}
		}
	}

	if (attribute->is_taxable()) {
		this->get_economy()->update_attribute_taxation();
	}

	emit attribute_values_changed();
}

int domain_game_data::get_attribute_check_chance(const domain_attribute *attribute) const
{
	return archimedes::map::get_or_default(this->attribute_check_chances, attribute);
}

QCoro::Task<void> domain_game_data::change_attribute_check_chance(const domain_attribute *attribute, const int change)
{
	if (change == 0) {
		co_return;
	}

	const int old_value = this->get_attribute_check_chance(attribute);

	const int new_value = (this->attribute_check_chances[attribute] += change);
	if (new_value == 0) {
		this->attribute_check_chances.erase(attribute);
	}

	if (attribute->has_check_chance_modifiers()) {
		if (change > 0) {
			for (int i = old_value + 1; i <= new_value; ++i) {
				const modifier<const metternich::domain> *check_chance_modifier = attribute->get_check_chance_modifier(i);
				if (check_chance_modifier != nullptr) {
					co_await check_chance_modifier->apply(this->domain);
				}
			}
		} else {
			for (int i = old_value; i > new_value; --i) {
				const modifier<const metternich::domain> *check_chance_modifier = attribute->get_check_chance_modifier(i);
				if (check_chance_modifier != nullptr) {
					co_await check_chance_modifier->remove(this->domain);
				}
			}
		}
	}
}

bool domain_game_data::do_attribute_check(const domain_attribute *attribute, const int roll_modifier, int *roll_result_output) const
{
	const dice &check_dice = attribute->get_check_dice();

	const int roll_result = random::get()->roll_dice(check_dice);

	if (roll_result_output != nullptr) {
		*roll_result_output = roll_result;
	}

	//there should always be at least a 5% chance of failure and a 5% chance of success
	if (roll_result == check_dice.get_sides()) {
		//e.g. if a 20 is rolled for a d20 roll
		return false;
	} else if (roll_result == 1) {
		return true;
	}

	const int attribute_check_target = this->get_attribute_check_target(attribute, roll_modifier);
	return roll_result <= attribute_check_target;
}

int domain_game_data::get_attribute_check_target(const domain_attribute *attribute, const int roll_modifier) const
{
	const int attribute_value = this->get_attribute_value(attribute).to_int();
	const int modified_attribute_value = attribute_value + roll_modifier + this->get_attribute_check_control_modifier() - this->get_effective_unrest();
	return modified_attribute_value;
}

int domain_game_data::calculate_attribute_check_chance(const domain_attribute *attribute, const int roll_modifier) const
{
	assert_throw(attribute != nullptr);

	const dice &check_dice = attribute->get_check_dice();

	int chance = this->get_attribute_check_target(attribute, roll_modifier);

	if (check_dice.get_sides() != 100) {
		chance *= 100;
		chance /= check_dice.get_sides();
	}

	chance = std::min(chance, 95);
	chance = std::max(chance, 5);

	return chance;
}

int domain_game_data::get_attribute_check_control_modifier() const
{
	const int holding_count = this->get_holding_count();
	return -holding_count;
}

QString domain_game_data::get_attribute_modifier_string(const metternich::domain_attribute *attribute) const
{
	std::vector<std::pair<const modifier_effect<const metternich::domain> *, decimillesimal_int>> merged_effects;

	const int attribute_value = this->get_attribute_value(attribute).to_int();
	for (int i = 1; i <= attribute_value; ++i) {
		const modifier<const metternich::domain> *value_modifier = attribute->get_value_modifier(i);
		if (value_modifier != nullptr) {
			value_modifier->merge_effects(merged_effects, this->domain);
		}
	}

	const int check_chance = this->get_attribute_check_chance(attribute);
	for (int i = 0; i <= check_chance; ++i) {
		const modifier<const metternich::domain> *check_chance_modifier = attribute->get_check_chance_modifier(i);
		if (check_chance_modifier != nullptr) {
			check_chance_modifier->merge_effects(merged_effects, this->domain);
		}
	}

	const std::string str = modifier<const metternich::domain>::get_merged_effects_string(merged_effects, this->domain, 0, true, ", ");
	return QString::fromStdString(str);
}

QVariantList domain_game_data::get_site_attribute_values_qvariant_list() const
{
	return archimedes::map::to_int_qvariant_list(this->get_site_attribute_values(), true);
}

const decimillesimal_int &domain_game_data::get_site_attribute_value(const site_attribute *attribute) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->site_attribute_values, attribute, zero);
}

QCoro::Task<void> domain_game_data::change_site_attribute_value(const site_attribute *attribute, const decimillesimal_int &change)
{
	if (change == 0) {
		co_return;
	}

	const decimillesimal_int new_value = (this->site_attribute_values[attribute] += change);

	if (new_value == 0) {
		this->site_attribute_values.erase(attribute);
	}

	for (const site *site : this->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		co_await site->get_game_data()->change_attribute_value(attribute, change);
	}

	if (game::get()->is_running()) {
		emit site_attribute_values_changed();
	}
}

void domain_game_data::set_maintenance(const centesimal_int &maintenance)
{
	if (maintenance == this->get_maintenance()) {
		return;
	}

	this->maintenance = maintenance;

	emit maintenance_changed();
}

QCoro::Task<void> domain_game_data::set_unrest(const int unrest)
{
	if (unrest == this->get_unrest()) {
		co_return;
	}

	this->unrest = unrest;

	for (const domain_attribute *attribute : domain_attribute::get_all()) {
		const int new_check_chance = this->calculate_attribute_check_chance(attribute);
		co_await this->change_attribute_check_chance(attribute, new_check_chance - this->get_attribute_check_chance(attribute));
	}

	//unrest can affect attribute taxation
	this->get_economy()->update_attribute_taxation();

	emit unrest_changed();
}

QCoro::Task<void> domain_game_data::change_unrest(const int change)
{
	co_await this->set_unrest(this->get_unrest() + change);
}

QCoro::Task<void> domain_game_data::change_province_loyalty(const int change)
{
	if (change == 0) {
		co_return;
	}

	std::vector<const province *> provinces = this->get_provinces();
	if (change >= 1) {
		std::erase_if(provinces, [this](const province *province) {
			return province->get_game_data()->get_base_province_loyalty() >= static_cast<int>(province_loyalty_level::loyal);
		});
	} else if (change <= -1) {
		std::erase_if(provinces, [this](const province *province) {
			return province->get_game_data()->get_base_province_loyalty() <= static_cast<int>(province_loyalty_level::rebellious);
		});
	}

	const int abs_change = std::abs(change);
	for (int i = 0; i < abs_change; ++i) {
		if (provinces.empty()) {
			co_return;
		}

		const province *chosen_province = vector::take_random(provinces);
		co_await chosen_province->get_game_data()->change_province_loyalty(number::sign(change));
	}
}

QCoro::Task<void> domain_game_data::check_rebellions()
{
	if (this->get_provinces().empty()) {
		co_return;
	}

	//check if any rebellions can trigger
	std::vector<const province *> rebellious_provinces = this->get_provinces();
	std::erase_if(rebellious_provinces, [this](const province *province) {
		return province->get_game_data()->get_province_loyalty_level() != province_loyalty_level::rebellious;
	});

	//domains which can rebel against us
	domain_map<std::vector<const province *>> rebellion_domain_provinces;

	for (const province *province : rebellious_provinces) {
		if (!this->domain->is_clade()) {
			for (const metternich::domain *core_domain : province->get_core_domains()) {
				if (!vector::contains(rebellion_domain_provinces[core_domain], province)) {
					rebellion_domain_provinces[core_domain].push_back(province);
				}
			}
		}

		const metternich::domain *culture_primary_domain = province->get_game_data()->get_culture()->get_primary_domain();
		if (culture_primary_domain != nullptr) {
			if (!vector::contains(rebellion_domain_provinces[culture_primary_domain], province)) {
				rebellion_domain_provinces[culture_primary_domain].push_back(province);
			}
		}
	}

	std::vector<const metternich::domain *> rebellion_domains = archimedes::map::get_keys(rebellion_domain_provinces);

	while (!rebellion_domains.empty()) {
		std::erase_if(rebellion_domains, [this](const metternich::domain *other_domain) {
			if (other_domain == this->domain) {
				return true;
			}

			if (!other_domain->get_game_data()->is_alive() && !this->can_release_domain(other_domain, true, false)) {
				return true;
			}

			return false;
		});

		if (rebellion_domains.empty()) {
			break;
		}

		const metternich::domain *rebellion_domain = vector::take_random(rebellion_domains);
		if (rebellion_domain->get_game_data()->is_alive()) {
			for (const province *province : rebellion_domain_provinces[rebellion_domain]) {
				co_await province->get_game_data()->set_owner(rebellion_domain);
			}
			//FIXME: add notification that some of this domain's provinces have defected to another domain
		} else {
			co_await this->release_domain(rebellion_domain, true, false);
			//FIXME: make the domain that is declaring independence be at war with this domain
			//FIXME: add notification that a domain has declared independence
		}

		//restore loyalty to the maximum after rebellion
		for (const province *province : rebellion_domain_provinces[rebellion_domain]) {
			province_game_data *province_game_data = province->get_game_data();
			co_await province_game_data->change_province_loyalty(static_cast<int>(province_loyalty_level::loyal) - province_game_data->get_base_province_loyalty());
		}
	}
}

void domain_game_data::change_score(const int change)
{
	if (change == 0) {
		return;
	}

	this->score += change;

	emit score_changed();
}

void domain_game_data::change_economic_score(const int change)
{
	if (change == 0) {
		return;
	}

	if (this->get_diplomacy()->get_overlord() != nullptr) {
		const int tribute_rate = this->get_economy()->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
		this->get_diplomacy()->get_overlord()->get_game_data()->change_economic_score(-this->get_economic_score() * tribute_rate / 100);
	}

	this->economic_score += change;

	this->change_score(change);

	if (this->get_diplomacy()->get_overlord() != nullptr) {
		const int tribute_rate = this->get_economy()->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
		this->get_diplomacy()->get_overlord()->get_game_data()->change_economic_score(this->get_economic_score() * tribute_rate / 100);
	}
}

void domain_game_data::change_military_score(const int change)
{
	if (change == 0) {
		return;
	}

	this->military_score += change;

	this->change_score(change);
}

void domain_game_data::change_domain_size(const int change)
{
	if (change == 0) {
		return;
	}

	const centesimal_int old_domain_maintenance_cost(this->get_domain_maintenance_cost());

	this->domain_size += change;

	const centesimal_int new_domain_maintenance_cost(this->get_domain_maintenance_cost());

	if (new_domain_maintenance_cost != old_domain_maintenance_cost) {
		this->change_maintenance((new_domain_maintenance_cost - old_domain_maintenance_cost) / defines::get()->get_domain_income_unit_value());
	}

	if (game::get()->is_running()) {
		emit domain_size_changed();
	}
}

void domain_game_data::change_domain_power(const int change)
{
	if (change == 0) {
		return;
	}

	this->domain_power += change;

	if (game::get()->is_running()) {
		emit domain_power_changed();
	}
}

const population_class *domain_game_data::get_default_population_class() const
{
	if (this->is_tribal() || this->is_clade()) {
		return population_defines::get()->get_default_tribal_population_class();
	} else {
		return population_defines::get()->get_default_population_class();
	}
}

void domain_game_data::add_population_unit(population_unit *population_unit)
{
	this->population_units.push_back(population_unit);

	if (game::get()->is_running()) {
		emit population_units_changed();
	}
}

void domain_game_data::remove_population_unit(population_unit *population_unit)
{
	std::erase(this->population_units, population_unit);

	if (game::get()->is_running()) {
		emit population_units_changed();
	}
}

void domain_game_data::on_population_unit_gained(const population_unit *population_unit, const int multiplier)
{
	Q_UNUSED(population_unit);
	Q_UNUSED(multiplier);

	/*
	if (type->get_domain_modifier() != nullptr) {
		const int population_type_count = this->get_population()->get_type_count(type);
		const int old_population_type_count = population_type_count - change;
		const centesimal_int &type_modifier_multiplier = this->get_population_type_modifier_multiplier(type);
		const centesimal_int &max_total_modifier_multiplier = type->get_max_modifier_multiplier();

		type->get_domain_modifier()->apply(this->domain, -centesimal_int::min(old_population_type_count * type_modifier_multiplier, max_total_modifier_multiplier));
		type->get_domain_modifier()->apply(this->domain, centesimal_int::min(population_type_count * type_modifier_multiplier, max_total_modifier_multiplier));
	}
	*/
}

phenotype_map<int64_t> domain_game_data::get_phenotype_weights() const
{
	phenotype_map<int64_t> phenotype_weights = this->get_population()->get_phenotype_sizes_for_culture(this->get_culture());

	if (phenotype_weights.empty()) {
		phenotype_weights = this->get_culture()->get_phenotype_weights();
	}

	return phenotype_weights;
}

const icon *domain_game_data::get_population_type_small_icon(const population_type *type) const
{
	icon_map<int> icon_counts;

	for (const auto &population_unit : this->population_units) {
		if (population_unit->get_type() != type) {
			continue;
		}

		++icon_counts[population_unit->get_small_icon()];
	}

	const std::optional<const icon *> best_icon = archimedes::map::get_highest_value_key(icon_counts);
	assert_throw(best_icon.has_value() && best_icon.value() != nullptr);

	return best_icon.value();
}

bool domain_game_data::has_building(const building_type *building) const
{
	return this->get_holding_building_count(building) > 0;
}

bool domain_game_data::has_building_or_better(const building_type *building) const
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

int domain_game_data::get_holding_building_count(const building_type *building) const
{
	return archimedes::map::get_or_default(this->holding_building_counts, building);
}

QCoro::Task<void> domain_game_data::change_holding_building_count(const building_type *building, const int change)
{
	if (change == 0) {
		co_return;
	}

	const int old_count = this->get_holding_building_count(building);

	const int count = (this->holding_building_counts[building] += change);

	if (count < 0) {
		throw std::runtime_error(std::format("The holding building count for domain \"{}\" for building \"{}\" is negative ({}).", this->domain->get_identifier(), building->get_identifier(), change));
	}

	if (count == 0) {
		this->holding_building_counts.erase(building);
	}

	if (building->get_weighted_domain_modifier() != nullptr && this->get_holding_count() != 0) {
		//reapply the holding building's weighted domain modifier with the updated count
		co_await building->get_weighted_domain_modifier()->apply(this->domain, decimillesimal_int(-old_count) / this->get_holding_count());
		co_await building->get_weighted_domain_modifier()->apply(this->domain, decimillesimal_int(count) / this->get_holding_count());
	}

	if (building->get_domain_modifier() != nullptr) {
		co_await building->get_domain_modifier()->apply(this->domain, change);
	}

	if (game::get()->is_running()) {
		emit holding_building_counts_changed();
	}
}

QCoro::Task<void> domain_game_data::on_wonder_gained(const wonder *wonder, const int multiplier)
{
	if (wonder->get_domain_modifier() != nullptr) {
		co_await wonder->get_domain_modifier()->apply(this->domain, multiplier);
	}
}

std::vector<building_item_slot *> domain_game_data::get_item_slots() const
{
	std::vector<building_item_slot *> item_slots;

	for (const province *accessible_province : this->get_accessible_provinces()) {
		for (const site *site : accessible_province->get_game_data()->get_holding_sites()) {
			vector::merge(item_slots, site->get_game_data()->get_item_slots());
		}
	}

	return item_slots;
}

QVariantList domain_game_data::get_item_slots_qvariant_list() const
{
	return building_item_slot::item_slots_to_qvariant_list(this->get_item_slots());
}

QCoro::Task<void> domain_game_data::apply_modifier(const modifier<const metternich::domain> *modifier, const int multiplier)
{
	assert_throw(modifier != nullptr);

	co_await modifier->apply(this->domain, multiplier);
}

const std::vector<const character *> &domain_game_data::get_characters() const
{
	return this->characters;
}

QVariantList domain_game_data::get_characters_qvariant_list() const
{
	return container::to_qvariant_list(this->get_characters());
}

void domain_game_data::add_character(const character *character)
{
	assert_throw(character->get_game_data()->get_domain() == this->domain);
	assert_throw(!vector::contains(this->get_characters(), character));
	this->characters.push_back(character);

	if (game::get()->is_running()) {
		emit characters_changed();
	}
}

void domain_game_data::remove_character(const character *character)
{
	assert_throw(character->get_game_data()->get_domain() == this->domain);
	assert_throw(vector::contains(this->get_characters(), character));
	std::erase(this->characters, character);

	if (game::get()->is_running()) {
		emit characters_changed();
	}
}

QCoro::Task<void> domain_game_data::check_characters()
{
	const QDate &current_date = game::get()->get_next_date();

	for (const site *site : this->get_sites()) {
		for (const character *site_character : site->get_game_data()->get_homed_characters()) {
			if (site_character->get_game_data()->get_start_date() > current_date) {
				continue;
			}

			if (site_character->get_game_data()->is_dead()) {
				continue;
			}

			if (!site_character->is_immortal() && site_character->get_game_data()->get_death_date() <= current_date) {
				//set the character as dead (which makes them be considered as having existed) even if they don't exist in one of the game's domains, since they might be relevant for family trees or as apotheotic deities
				co_await site_character->get_game_data()->die();
				continue;
			}

			if (site_character->get_game_data()->get_domain() != nullptr) {
				continue;
			}

			const metternich::population *home_province_population = site->get_map_data()->get_province()->get_game_data()->get_population();

			//the character's culture must be present in their home province's population
			if (!home_province_population->get_culture_sizes().contains(site_character->get_culture())) {
				continue;
			}

			//the character's religion must be present in their home province's population
			if (!home_province_population->get_religion_sizes().contains(site_character->get_religion())) {
				continue;
			}

			if (!site->get_game_data()->can_generate_character_of_class(site_character->get_game_data()->get_character_class())) {
				continue;
			}

			co_await site_character->get_game_data()->set_domain(this->domain);

			if (this->domain == game::get()->get_player_domain()) {
				engine_interface::get()->add_notification(std::format("{} Joined Us", site_character->get_game_data()->get_full_name()), site_character, std::format("{} has joined our domain!", site_character->get_game_data()->get_full_name()));
			}

			co_await on_character_recruited(site_character);
		}
	}

	for (const character *character : this->get_characters()) {
		character_game_data *character_game_data = character->get_game_data();

		//recover health and mana
		assert_throw(character_game_data->get_health() > 0);
		co_await character_game_data->fully_recover();

		//check if the portrait is still valid, or should change (e.g. due to aging)
		character_game_data->check_portrait();
	}

	const std::vector<const character *> characters = this->get_characters();
	for (const character *character : characters) {
		if (character->is_immortal()) {
			continue;
		}

		assert_throw(character->get_game_data()->get_death_date().isValid());

		if (character->get_game_data()->get_death_date() > current_date) {
			continue;
		}

		co_await character->get_game_data()->die();
	}

	co_await this->get_government()->check_office_holders();
}

QCoro::Task<void> domain_game_data::on_character_recruited(const character *character)
{
	context ctx(this->domain);
	ctx.source_scope = character;
	co_await domain_event::check_events_for_scope(this->domain, event_trigger::character_recruited, ctx);
}

QCoro::Task<const character *> domain_game_data::generate_character(const std::vector<const character_class *> &allowed_character_classes, const std::vector<const monster_type *> &allowed_monster_types, const int level, const gender gender)
{
	assert_throw(!allowed_character_classes.empty() || !allowed_monster_types.empty());
	assert_throw(level >= 1);

	std::vector<const species *> species_list;

	const int64_t population_culture_size = this->get_population()->get_culture_size(this->get_culture());
	if (population_culture_size == 0 || this->get_culture()->get_species().size() == 1) {
		species_list = this->get_culture()->get_species();
	} else {
		species_list.reserve(static_cast<size_t>(population_culture_size));

		//use weighted species by population
		const phenotype_map<int64_t> phenotype_sizes = this->get_population()->get_phenotype_sizes_for_culture(this->get_culture());
		assert_throw(!phenotype_sizes.empty());

		for (const auto &[phenotype, phenotype_size] : phenotype_sizes) {
			for (int64_t i = 0; i < phenotype_size; ++i) {
				species_list.push_back(phenotype->get_species());
			}
		}
	}

	assert_throw(!species_list.empty());

	using character_type_variant = std::variant<const character_class *, const monster_type *>;

	const species *species = nullptr;
	std::vector<character_type_variant> potential_character_types;

	const site *capital = this->get_capital();
	assert_throw(capital != nullptr);

	while (potential_character_types.empty() && !species_list.empty()) {
		species = vector::take_random(species_list);

		//remove duplicates (which could be present due to population-weighting)
		std::erase(species_list, species);

		for (const character_class *character_class : allowed_character_classes) {
			if (!character_class->is_allowed_for_species(species)) {
				continue;
			}

			if (!character_class->is_allowed_for_culture(this->get_culture())) {
				continue;
			}

			if (!capital->get_game_data()->can_generate_character_of_class(character_class)) {
				continue;
			}

			potential_character_types.push_back(character_class);
		}

		for (const monster_type *monster_type : allowed_monster_types) {
			if (monster_type->get_species() != species) {
				continue;
			}

			potential_character_types.push_back(monster_type);
		}
	}

	assert_throw(species != nullptr);
	assert_throw(!potential_character_types.empty());

	const character_type_variant character_type = vector::get_random(potential_character_types);

	const character *generated_character = nullptr;

	if (std::holds_alternative<const character_class *>(character_type)) {
		const character_class *character_class = std::get<const metternich::character_class *>(character_type);
		generated_character = co_await character::generate(species, character_class, level, nullptr, this->get_culture(), this->get_religion(), this->get_capital(), {}, 0, {}, false, gender, false);
	} else {
		const monster_type *monster_type = std::get<const metternich::monster_type *>(character_type);
		generated_character = co_await character::generate(monster_type, this->get_culture(), this->get_religion(), this->get_capital(), 0, {}, false, false);
	}

	assert_throw(generated_character != nullptr);

	co_return generated_character;
}

QCoro::Task<void> domain_game_data::generate_ruler()
{
	const metternich::government_type *government_type = this->get_government_type();
	assert_throw(government_type != nullptr);

	std::vector<const character_class *> ruler_character_classes;
	for (const character_class *character_class : character_class::get_all()) {
		if (character_class->get_min_level() != 0) {
			continue;
		}

		if (!character_class->is_government_type_allowed(government_type)) {
			continue;
		}

		ruler_character_classes.push_back(character_class);
	}

	assert_throw(!ruler_character_classes.empty() || !government_type->get_ruler_monster_types().empty());

	const character *ruler = co_await this->generate_character(ruler_character_classes, government_type->get_ruler_monster_types(), 1, gender::none);
	co_await ruler->get_game_data()->set_domain(this->domain);

	co_await this->on_character_recruited(ruler);
	co_await this->get_government()->set_office_holder(defines::get()->get_ruler_office(), ruler);
}

QVariantList domain_game_data::get_historical_rulers_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_historical_rulers());
}

QCoro::Task<void> domain_game_data::add_historical_ruler(const character *character)
{
	assert_throw(character != nullptr);

	const QDate current_date = game::get()->get_date();
	this->historical_rulers[current_date] = character;
	co_await character->get_game_data()->add_ruled_domain(this->domain);

	if (this->get_government_type() != nullptr && this->get_government_type()->has_regnal_numbering()) {
		this->historical_monarchs[current_date] = character;
		character->get_game_data()->add_reigned_domain(this->domain);
	}
}

QDate domain_game_data::get_historical_ruler_start_date(const character *character) const
{
	for (const auto &[date, historical_ruler] : this->historical_rulers) {
		if (historical_ruler == character) {
			return date;
		}
	}

	assert_throw(false);
	return QDate();
}

QDate domain_game_data::get_historical_ruler_end_date(const character *character) const
{
	QDate end_date;
	for (auto it = this->historical_rulers.rbegin(); it != this->historical_rulers.rend(); ++it) {
		const auto &[date, historical_ruler] = *it;

		if (historical_ruler == character) {
			return end_date;
		}


		end_date = date;
	}

	return QDate();
}

QVariantList domain_game_data::get_civilian_units_qvariant_list() const
{
	return container::to_qvariant_list(this->get_civilian_units());
}

const character *domain_game_data::get_best_civilian_unit_character(std::vector<const civilian_unit_type *> civilian_unit_types, const skill *task_skill) const
{
	if (this->is_under_anarchy()) {
		return nullptr;
	}

	std::erase_if(civilian_unit_types, [this](const civilian_unit_type *civilian_unit_type) {
		return !this->can_gain_civilian_unit(civilian_unit_type);
	});

	if (civilian_unit_types.empty()) {
		return nullptr;
	}

	std::vector<const character *> potential_characters;
	int best_skill = std::numeric_limits<int>::min();
	bool found_non_office_civilian_unit_type = false;

	for (const character *character : this->get_characters()) {
		if (!vector::contains(civilian_unit_types, character->get_game_data()->get_deployable_civilian_unit_type())) {
			continue;
		}

		if (character->get_game_data()->is_deployed()) {
			continue;
		}

		if (character->get_game_data()->is_dead()) {
			continue;
		}

		if (character->get_conditions() != nullptr && !character->get_conditions()->check(this->domain)) {
			continue;
		}

		if (task_skill != nullptr) {
			const int character_skill_value = character->get_game_data()->get_skill_value(task_skill);
			if (character_skill_value < best_skill) {
				continue;
			} else if (character_skill_value > best_skill) {
				best_skill = character_skill_value;
				potential_characters.clear();
				found_non_office_civilian_unit_type = false;
			}
		}

		if (character->get_game_data()->get_office() == nullptr || character->get_game_data()->get_office()->get_civilian_unit_class() == nullptr) {
			found_non_office_civilian_unit_type = true;
		}

		potential_characters.push_back(character);
	}

	if (potential_characters.empty()) {
		return nullptr;
	}

	if (found_non_office_civilian_unit_type) {
		std::erase_if(potential_characters, [](const character *character) {
			return character->get_game_data()->get_office() != nullptr && character->get_game_data()->get_office()->get_civilian_unit_class() != nullptr;
		});

		assert_throw(!potential_characters.empty());
	}

	return vector::get_random(potential_characters);
}

civilian_unit *domain_game_data::create_civilian_unit(const std::vector<const civilian_unit_type *> &civilian_unit_types, const province *deployment_province, const skill *task_skill)
{
	assert_throw(!this->is_under_anarchy());

	if (deployment_province == nullptr) {
		deployment_province = this->get_capital_province();
	}

	assert_throw(deployment_province != nullptr);

	const character *chosen_character = this->get_best_civilian_unit_character(civilian_unit_types, task_skill);

	qunique_ptr<civilian_unit> civilian_unit = make_qunique<metternich::civilian_unit>(chosen_character->get_game_data()->get_deployable_civilian_unit_type(), this->domain, chosen_character);

	assert_throw(civilian_unit != nullptr);

	civilian_unit->set_province(deployment_province);

	metternich::civilian_unit *civilian_unit_ptr = civilian_unit.get();
	this->add_civilian_unit(std::move(civilian_unit));

	return civilian_unit_ptr;
}

void domain_game_data::add_civilian_unit(qunique_ptr<civilian_unit> &&civilian_unit)
{
	this->civilian_units.push_back(std::move(civilian_unit));

	if (game::get()->is_running()) {
		emit civilian_units_changed();
	}
}

void domain_game_data::remove_civilian_unit(civilian_unit *civilian_unit)
{
	assert_throw(civilian_unit != nullptr);

	for (size_t i = 0; i < this->civilian_units.size(); ++i) {
		if (this->civilian_units[i].get() == civilian_unit) {
			this->civilian_units.erase(this->civilian_units.begin() + i);
			break;
		}
	}

	if (game::get()->is_running()) {
		emit civilian_units_changed();
	}
}

bool domain_game_data::can_gain_civilian_unit(const civilian_unit_type *civilian_unit_type) const
{
	if (civilian_unit_type->get_required_technology() != nullptr && !this->get_technology()->has_technology(civilian_unit_type->get_required_technology())) {
		return false;
	}

	if (this->get_culture()->get_civilian_class_unit_type(civilian_unit_type->get_unit_class()) != civilian_unit_type) {
		return false;
	}

	return true;
}

void domain_game_data::on_population_capacity_modifier_changed(const centesimal_int &old_value, const centesimal_int &new_value)
{
	const centesimal_int change = new_value - old_value;

	for (const site *site : this->get_sites()) {
		site->get_game_data()->change_population_capacity_modifier(change);
	}
}

const centesimal_int &domain_game_data::get_population_type_modifier_multiplier(const population_type *type) const
{
	static const centesimal_int one(1);
	return archimedes::map::get_or_default(this->population_type_modifier_multipliers, type, one);
}

QCoro::Task<void> domain_game_data::set_population_type_modifier_multiplier(const population_type *type, const centesimal_int &value)
{
	const centesimal_int old_value = this->get_population_type_modifier_multiplier(type);

	if (value == old_value) {
		co_return;
	}

	assert_throw(type->get_domain_modifier() != nullptr);

	if (value == 1) {
		this->population_type_modifier_multipliers.erase(type);
	} else {
		this->population_type_modifier_multipliers[type] = value;
	}

	//const int population_type_count = this->get_population()->get_type_count(type);
	//const centesimal_int &max_modifier_multiplier = type->get_max_modifier_multiplier();

	//type->get_domain_modifier()->apply(this->domain, -centesimal_int::min(population_type_count * old_value, max_modifier_multiplier));
	//type->get_domain_modifier()->apply(this->domain, centesimal_int::min(population_type_count * value, max_modifier_multiplier));
}

int domain_game_data::get_building_class_cost_efficiency_modifier(const building_class *building_class) const
{
	return archimedes::map::get_or_default(this->building_class_cost_efficiency_modifiers, building_class);
}

void domain_game_data::set_building_class_cost_efficiency_modifier(const building_class *building_class, const int value)
{
	if (value == this->get_building_class_cost_efficiency_modifier(building_class)) {
		return;
	}

	if (value == 0) {
		this->building_class_cost_efficiency_modifiers.erase(building_class);
	} else {
		this->building_class_cost_efficiency_modifiers[building_class] = value;
	}
}

bool domain_game_data::is_tile_explored(const QPoint &tile_pos) const
{
	if (!defines::get()->is_exploration_enabled()) {
		return true;
	}

	const tile *tile = map::get()->get_tile(tile_pos);

	if (tile->get_province() != nullptr && this->explored_provinces.contains(tile->get_province())) {
		return true;
	}

	return false;
}

bool domain_game_data::is_province_discovered(const province *province) const
{
	//get whether the province has been at least partially explored
	const province_map_data *province_map_data = province->get_map_data();
	if (!province_map_data->is_on_map()) {
		return false;
	}

	if (this->is_province_explored(province)) {
		return true;
	}

	return false;
}

int domain_game_data::get_explored_province_count() const
{
	return static_cast<int>(this->get_explored_provinces().size());
}

bool domain_game_data::is_province_explored(const metternich::province *province) const
{
	if (!defines::get()->is_exploration_enabled()) {
		return true;
	}

	//get whether the province has been fully explored
	return this->explored_provinces.contains(province);
}

bool domain_game_data::is_region_discovered(const region *region) const
{
	for (const province *province : region->get_provinces()) {
		const province_game_data *province_game_data = province->get_game_data();
		if (!province_game_data->is_on_map()) {
			continue;
		}

		if (this->is_province_explored(province)) {
			return true;
		}
	}

	return false;
}

bool domain_game_data::can_explore_province(const province *province, const bool check_available_builder, std::string *unexplorable_reason) const
{
	if (!this->is_province_explored(province)) {
		//can only explore already-explored provinces which border non-explored ones
		return false;
	}

	if (province->is_water_zone()) {
		//water zones cannot be explored via exploration interactions (that is done via ships instead)
		return false;
	}

	if (province->get_game_data()->get_owner() == nullptr) {
		//unowned provinces cannot be explored
		return false;
	}

	if (!this->is_province_accessible(province)) {
		//cannot explore provinces where the domain or any of its vassals don't have holdings
		return false;
	}

	//at least one adjacent province must be unexplored
	bool adjacent_unexplored = false;
	for (const metternich::province *neighbor_province : province->get_map_data()->get_neighbor_provinces()) {
		if (!this->is_province_explored(neighbor_province)) {
			adjacent_unexplored = true;
			break;
		}
	}
	if (!adjacent_unexplored) {
		return false;
	}

	if (check_available_builder) {
		const character *explorer_character = this->get_best_civilian_unit_character(civilian_unit_type::get_explorer_civilian_unit_types(), defines::get()->get_exploration_skill());
		if (explorer_character == nullptr) {
			if (unexplorable_reason != nullptr) {
				*unexplorable_reason = "No suitable courtier available to explore.";
			}
			return false;
		}
	}

	return true;
}

void domain_game_data::explore_province(const province *province)
{
	civilian_unit *explorer = this->create_civilian_unit(civilian_unit_type::get_explorer_civilian_unit_types(), province, defines::get()->get_exploration_skill());
	if (explorer == nullptr) {
		return;
	}

	explorer->explore();
}

QCoro::Task<void> domain_game_data::on_province_explored(const province *province)
{
	if (this->explored_provinces.contains(province)) {
		co_return;
	}

	const province_map_data *province_map_data = province->get_map_data();
	assert_throw(province_map_data->is_on_map());

	const province_game_data *province_game_data = province->get_game_data();
	const metternich::domain *province_owner = province_game_data->get_owner();

	if (province_owner != nullptr && province_owner != this->domain && !this->get_diplomacy()->is_domain_known(province_owner)) {
		co_await this->get_diplomacy()->add_known_domain(province_owner);
	}

	for (const site *site : province_game_data->get_sites()) {
		const metternich::domain *site_owner = site->get_game_data()->get_owner();

		if (site_owner != nullptr && site_owner != this->domain && !this->get_diplomacy()->is_domain_known(site_owner)) {
			co_await this->get_diplomacy()->add_known_domain(site_owner);
		}
	}

	this->explored_provinces.insert(province);

	if (this->domain == game::get()->get_player_domain()) {
		map::get()->update_minimap_rect(province_map_data->get_territory_rect());
		game::get()->set_exploration_changed();
	}

	const data_entry_map<site_feature, int> site_feature_counts = province_game_data->get_site_feature_counts();
	for (const auto &[site_feature, count] : site_feature_counts) {
		if (site_feature->get_discovery_technology() != nullptr) {
			if (this->get_technology()->can_gain_technology(site_feature->get_discovery_technology())) {
				co_await this->get_technology()->add_technology(site_feature->get_discovery_technology());

				if (game::get()->is_running()) {
					emit get_technology()->technology_researched(site_feature->get_discovery_technology());
				}
			}
		}
	}

	if (game::get()->is_running()) {
		emit explored_provinces_changed();
	}
}

QCoro::Task<void> domain_game_data::do_exploration_spread()
{
	if (!defines::get()->is_exploration_enabled()) {
		co_return;
	}

	province_set religion_explored_provinces;
	province_set technology_group_explored_provinces;

	for (const metternich::domain *known_domain : this->get_diplomacy()->get_known_domains()) {
		if (this->get_religion() != nullptr && known_domain->get_game_data()->get_religion() == this->get_religion()) {
			for (const province *province : known_domain->get_game_data()->get_explored_provinces()) {
				if (!this->is_province_explored(province)) {
					religion_explored_provinces.insert(province);
				}
			}
		}

		if (this->get_culture() != nullptr && this->get_culture()->get_technology_group() != nullptr && known_domain->get_game_data()->get_culture() != nullptr && known_domain->get_game_data()->get_culture()->get_technology_group() == this->get_culture()->get_technology_group()) {
			for (const province *province : known_domain->get_game_data()->get_explored_provinces()) {
				if (!this->is_province_explored(province)) {
					technology_group_explored_provinces.insert(province);
				}
			}
		}
	}

	const decimillesimal_int religion_exploration_spread_mtth = decimillesimal_int(defines::get()->get_exploration_spread_religion_mtth().count()) / game::get()->get_current_months_per_turn();
	co_await this->do_exploration_spread(religion_explored_provinces, religion_exploration_spread_mtth);

	const decimillesimal_int technology_group_exploration_spread_mtth = decimillesimal_int(defines::get()->get_exploration_spread_technology_group_mtth().count()) / game::get()->get_current_months_per_turn();
	co_await this->do_exploration_spread(technology_group_explored_provinces, technology_group_exploration_spread_mtth);
}

QCoro::Task<void> domain_game_data::do_exploration_spread(const province_set &provinces, const decimillesimal_int &exploration_spread_mtth)
{
	for (const province *province : provinces) {
		bool should_spread = false;

		if (exploration_spread_mtth <= 1) {
			should_spread = true;
		} else {
			const int64_t spread_chance = std::max<int64_t>((decimillesimal_int(1) / exploration_spread_mtth).get_value(), 1);
			assert_throw(spread_chance > 0);
			should_spread = random::get()->generate(10000ll) < spread_chance;
		}

		if (should_spread) {
			co_await this->on_province_explored(province);
		}
	}
}

QCoro::Task<void> domain_game_data::prospect_tile(const QPoint &tile_pos)
{
	this->prospected_tiles.insert(tile_pos);

	const site *site = map::get()->get_tile_site(tile_pos);
	assert_throw(site != nullptr);

	const resource *site_resource = site->get_game_data()->get_resource();

	if (site_resource != nullptr) {
		if (!site->get_game_data()->is_resource_discovered() && (site_resource->get_required_technology() == nullptr || this->get_technology()->has_technology(site_resource->get_required_technology()))) {
			co_await map::get()->set_tile_resource_discovered(tile_pos, true);
		}
	}

	emit prospected_tiles_changed();

	if (this->domain == game::get()->get_player_domain()) {
		emit map::get()->tile_prospection_changed(tile_pos);
	}
}

void domain_game_data::reset_tile_prospection(const QPoint &tile_pos)
{
	this->prospected_tiles.erase(tile_pos);

	emit prospected_tiles_changed();

	if (this->domain == game::get()->get_player_domain()) {
		emit map::get()->tile_prospection_changed(tile_pos);
	}
}

const province_map<int> &domain_game_data::get_naval_ranges_by_province() const
{
	return this->naval_ranges_by_province;
}

int domain_game_data::get_naval_range_for_province(const province *province) const
{
	//a negative value means that the province cannot be reached by naval range
	return archimedes::map::get_or_default(this->naval_ranges_by_province, province, std::numeric_limits<int>::min());
}

int domain_game_data::get_effective_naval_range_for_province(const province *province) const
{
	int naval_range = this->get_naval_range_for_province(province);

	//vassal naval range also counts for the overlord
	for (const metternich::domain *vassal : this->get_diplomacy()->get_vassals()) {
		naval_range = std::max(naval_range, vassal->get_game_data()->get_effective_naval_range_for_province(province));
	}

	return naval_range;
}

bool domain_game_data::is_province_within_naval_range(const province *province) const
{
	return this->get_effective_naval_range_for_province(province) >= 0;
}

void domain_game_data::calculate_naval_range()
{
	this->naval_ranges_by_province.clear();

	std::vector<const province *> coastal_provinces;

	const province_set holding_provinces = this->get_holding_provinces();
	for (const province *province : holding_provinces) {
		if (!province->get_map_data()->is_coastal()) {
			continue;
		}

		coastal_provinces.push_back(province);
	}

	this->spread_naval_range_from(coastal_provinces);
}

int domain_game_data::calculate_naval_range_for_coastal_province(const province *province) const
{
	if (!province->get_map_data()->is_coastal()) {
		return 0;
	}

	int naval_range = 0;
	for (const site *holding_site : province->get_game_data()->get_holding_sites()) {
		if (holding_site->get_game_data()->get_owner() != this->domain) {
			continue;
		}

		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		naval_range = std::max(naval_range, holding_site->get_game_data()->get_naval_range());
	}

	return naval_range;
}

void domain_game_data::spread_naval_range_from(const std::vector<const province *> &coastal_provinces)
{
	using queue_entry = std::pair<int, const province *>; //naval range and province
	std::priority_queue<queue_entry> queue; //priority queue of provinces, ordered by naval range

	for (const province *province : coastal_provinces) {
		if (!province->is_water_zone()) {
			//calculate the naval range for the coastal province
			assert_throw(province->get_map_data()->is_coastal());

			const int naval_range = this->calculate_naval_range_for_coastal_province(province);
			this->naval_ranges_by_province[province] = naval_range;
			queue.emplace(naval_range, province);
		}
	}

	while (!queue.empty()) {
		const auto [naval_range, province] = queue.top();
		queue.pop();

		if (naval_range < this->get_naval_range_for_province(province)) {
			//the province was updated to have a greater naval range after this was pushed to the queue
			continue;
		}

		assert_throw(naval_range > std::numeric_limits<int>::min());
		const int spread_naval_range = naval_range - 1;

		//spread naval range to adjacent water zones
		for (const metternich::province *neighbor_province : province->get_map_data()->get_neighbor_provinces()) {
			int province_spread_naval_range = spread_naval_range;

			//non-water zones can only have naval range spread to them as a measure of whether they are reachable by water
			if (!neighbor_province->is_water_zone()) {
				if (!province->is_water_zone()) {
					//can only spread naval range from water zones to land provinces
					continue;
				}
				if (naval_range < 0) {
					continue;
				}

				//always spread naval range to coastal provinces as being at least slightly out of range
				province_spread_naval_range = std::min(province_spread_naval_range, -1);
			}

			const int neighbor_naval_range = this->get_naval_range_for_province(neighbor_province);
			if (province_spread_naval_range > neighbor_naval_range) {
				this->naval_ranges_by_province[neighbor_province] = province_spread_naval_range;

				if (neighbor_province->is_water_zone()) {
					queue.emplace(province_spread_naval_range, neighbor_province);
				}
			}
		}
	}

	if (game::get()->is_running()) {
		this->update_naval_range_domains(true);
	}
}

void domain_game_data::on_coastal_province_naval_range_changed(const province *province, const int change)
{
	if (change == 0) {
		return;
	}

	if (change > 0) {
		//if the naval range is increasing, we don't need to re-run the calculation for the whole domain, but instead only need to spread the increased naval range from that province
		this->spread_naval_range_from({ province });
	} else {
		//if the naval range is decreasing, then we do need to recalculate the naval range entirely
		this->calculate_naval_range();
	}
}

const std::vector<const domain *> &domain_game_data::get_naval_range_domains() const
{
	return this->naval_range_domains;
}

void domain_game_data::update_naval_range_domains(const bool update_overlord)
{
	std::vector<const metternich::domain *> naval_range_domains;

	for (const metternich::domain *vassal : this->get_diplomacy()->get_vassals()) {
		for (const metternich::domain *naval_range_domain : vassal->get_game_data()->get_naval_range_domains()) {
			if (naval_range_domain == this->domain) {
				continue;
			}

			if (!vector::contains(naval_range_domains, naval_range_domain)) {
				naval_range_domains.push_back(naval_range_domain);
			}
		}
	}

	for (const auto &[province, naval_range] : this->get_naval_ranges_by_province()) {
		if (!province->is_water_zone()) {
			for (const metternich::domain *holding_domain : province->get_game_data()->get_holding_domains()) {
				if (holding_domain == this->domain) {
					continue;
				}

				if (!vector::contains(naval_range_domains, holding_domain)) {
					naval_range_domains.push_back(holding_domain);
				}
			}
		}
	}

	this->naval_range_domains = std::move(naval_range_domains);

	if (this->get_diplomacy()->get_overlord() != nullptr && update_overlord) {
		this->get_diplomacy()->get_overlord()->get_game_data()->update_naval_range_domains(update_overlord);
	}
}

QVariantList domain_game_data::get_active_journal_entries_qvariant_list() const
{
	return container::to_qvariant_list(this->get_active_journal_entries());
}

QCoro::Task<void> domain_game_data::add_active_journal_entry(const journal_entry *journal_entry)
{
	this->active_journal_entries.push_back(journal_entry);

	if (journal_entry->get_active_modifier() != nullptr) {
		co_await journal_entry->get_active_modifier()->apply(this->domain);
	}

	for (const building_type *building : journal_entry->get_built_buildings_with_requirements()) {
		this->get_ai()->change_building_desire_modifier(building, journal_entry::ai_building_desire_modifier);
	}

	for (const auto &[holding, buildings] : journal_entry->get_built_holding_buildings_with_requirements()) {
		for (const building_type *building : buildings) {
			this->get_ai()->change_holding_building_desire_modifier(holding, building, journal_entry::ai_building_desire_modifier);
		}
	}
}

QCoro::Task<void> domain_game_data::remove_active_journal_entry(const journal_entry *journal_entry)
{
	std::erase(this->active_journal_entries, journal_entry);

	if (journal_entry->get_active_modifier() != nullptr) {
		co_await journal_entry->get_active_modifier()->remove(this->domain);
	}

	for (const building_type *building : journal_entry->get_built_buildings_with_requirements()) {
		this->get_ai()->change_building_desire_modifier(building, -journal_entry::ai_building_desire_modifier);
	}

	for (const auto &[holding, buildings] : journal_entry->get_built_holding_buildings_with_requirements()) {
		for (const building_type *building : buildings) {
			this->get_ai()->change_holding_building_desire_modifier(holding, building, -journal_entry::ai_building_desire_modifier);
		}
	}
}

QVariantList domain_game_data::get_inactive_journal_entries_qvariant_list() const
{
	return container::to_qvariant_list(this->get_inactive_journal_entries());
}

QVariantList domain_game_data::get_finished_journal_entries_qvariant_list() const
{
	return container::to_qvariant_list(this->get_finished_journal_entries());
}

QCoro::Task<void> domain_game_data::check_journal_entries(const bool ignore_effects, const bool ignore_random_chance)
{
	const read_only_context ctx(this->domain);

	bool changed = false;

	//check if any journal entry has become potentially available
	if (this->check_potential_journal_entries()) {
		changed = true;
	}

	if (co_await this->check_inactive_journal_entries()) {
		changed = true;
	}

	if (co_await this->check_active_journal_entries(ctx, ignore_effects, ignore_random_chance)) {
		changed = true;
	}

	if (changed) {
		emit journal_entries_changed();
	}
}

bool domain_game_data::check_potential_journal_entries()
{
	bool changed = false;

	for (const journal_entry *journal_entry : journal_entry::get_all()) {
		if (vector::contains(this->get_active_journal_entries(), journal_entry)) {
			continue;
		}

		if (vector::contains(this->get_inactive_journal_entries(), journal_entry)) {
			continue;
		}

		if (vector::contains(this->get_finished_journal_entries(), journal_entry)) {
			continue;
		}

		if (!journal_entry->check_preconditions(this->domain)) {
			continue;
		}

		this->inactive_journal_entries.push_back(journal_entry);
		changed = true;
	}

	return changed;
}

QCoro::Task<bool> domain_game_data::check_inactive_journal_entries()
{
	bool changed = false;

	const std::vector<const journal_entry *> inactive_entries = this->get_inactive_journal_entries();

	for (const journal_entry *journal_entry : inactive_entries) {
		if (!journal_entry->check_preconditions(this->domain)) {
			std::erase(this->inactive_journal_entries, journal_entry);
			changed = true;
			continue;
		}

		if (!journal_entry->check_conditions(this->domain)) {
			continue;
		}

		std::erase(this->inactive_journal_entries, journal_entry);

		co_await this->add_active_journal_entry(journal_entry);

		changed = true;
	}

	co_return changed;
}

QCoro::Task<bool> domain_game_data::check_active_journal_entries(const read_only_context &ctx, const bool ignore_effects, const bool ignore_random_chance)
{
	bool changed = false;

	const std::vector<const journal_entry *> active_entries = this->get_active_journal_entries();

	for (const journal_entry *journal_entry : active_entries) {
		if (!journal_entry->check_preconditions(this->domain)) {
			co_await this->remove_active_journal_entry(journal_entry);
			changed = true;
			continue;
		}

		if (!journal_entry->check_conditions(this->domain)) {
			co_await this->remove_active_journal_entry(journal_entry);
			this->inactive_journal_entries.push_back(journal_entry);
			changed = true;
			continue;
		}

		if (journal_entry->check_completion_conditions(this->domain, ignore_random_chance)) {
			co_await this->remove_active_journal_entry(journal_entry);
			this->finished_journal_entries.push_back(journal_entry);
			if (!ignore_effects) {
				if (journal_entry->get_completion_effects() != nullptr) {
					context effects_ctx(this->domain);
					co_await journal_entry->get_completion_effects()->do_effects(this->domain, effects_ctx);
				}

				if (game::get()->is_running()) {
					emit journal_entry_completed(journal_entry);
				}
			}

			if (journal_entry->get_completion_modifier() != nullptr) {
				co_await journal_entry->get_completion_modifier()->apply(this->domain);
			}

			changed = true;
		} else if (journal_entry->get_failure_conditions() != nullptr && journal_entry->get_failure_conditions()->check(this->domain, ctx)) {
			co_await this->remove_active_journal_entry(journal_entry);
			this->finished_journal_entries.push_back(journal_entry);
			if (journal_entry->get_failure_effects() != nullptr && !ignore_effects) {
				context effects_ctx(this->domain);
				co_await journal_entry->get_failure_effects()->do_effects(this->domain, effects_ctx);

				if (this->domain == game::get()->get_player_domain()) {
					engine_interface::get()->add_notification(journal_entry->get_name(), journal_entry->get_portrait(), std::format("{}{}{}", journal_entry->get_description(), (!journal_entry->get_description().empty() ? "\n\n" : ""), journal_entry->get_failure_effects()->get_effects_string(this->domain, ctx)));
				}
			}
			changed = true;
		}
	}

	co_return changed;
}

int domain_game_data::get_free_building_class_count(const building_class *building_class) const
{
	return archimedes::map::get_or_default(this->free_building_class_counts, building_class);
}

QCoro::Task<void> domain_game_data::set_free_building_class_count(const building_class *building_class, const int value)
{
	const int old_value = this->get_free_building_class_count(building_class);
	if (value == old_value) {
		co_return;
	}

	assert_throw(value >= 0);

	if (value == 0) {
		this->free_building_class_counts.erase(building_class);
	} else if (old_value == 0) {
		this->free_building_class_counts[building_class] = value;

		for (const site *site : this->get_sites()) {
			if (!site->is_holding() || !site->get_game_data()->is_built()) {
				continue;
			}

			co_await site->get_game_data()->check_free_buildings();
		}
	}
}

decimillesimal_int domain_game_data::get_domain_maintenance_cost() const
{
	const int domain_size = this->get_domain_size();

	if (domain_size == 0) {
		return decimillesimal_int(0);
	}

	return defines::get()->get_domain_maintenance_cost_for_domain_size(domain_size);
}

decimillesimal_int domain_game_data::get_maintenance_cost() const
{
	const int effective_maintenance = std::max(this->get_maintenance_int(), 0);
	decimillesimal_int maintenance_cost = effective_maintenance * defines::get()->get_domain_income_unit_value();

	for (const qunique_ptr<military_unit> &military_unit : this->get_military()->get_military_units()) {
		const auto find_iterator = military_unit->get_type()->get_maintenance_commodity_costs().find(defines::get()->get_wealth_commodity());
		if (find_iterator != military_unit->get_type()->get_maintenance_commodity_costs().end()) {
			maintenance_cost += find_iterator->second;
		}
	}

	return maintenance_cost;
}

QString domain_game_data::get_maintenance_cost_qstring() const
{
	return defines::get()->get_wealth_commodity()->value_to_qstring(this->get_maintenance_cost());
}

bool domain_game_data::can_form_domain(const metternich::domain *other) const
{
	if (vector::contains(game::get()->get_domains(), other)) {
		return false;
	}

	if (this->can_form_domain_by_culture(other)) {
		return true;
	}

	if (this->can_form_domain_by_territory(other)) {
		return true;
	}

	return false;
}

bool domain_game_data::can_form_domain_by_culture(const metternich::domain *other) const
{
	if (!vector::contains(other->get_cultures(), this->get_culture()) && !other->is_derived_cultural_domain_of(this->get_culture())) {
		return false;
	}

	if (this->get_province_count() == 0) {
		//only for domains with provinces
		return false;
	}

	//allow forming the primary domain of our culture or one of its cultural unions if we own the majority of the population for that culture/group, and if we aren't already the cultural union of an upper group

	//also allow forming domains of a culture derived from ours, if we both own the majority of the population for the culture/group, and more of our population belongs to that culture/group than our current culture

	int64_t formable_domain_culture_population = 0;
	const int64_t country_current_culture_population = this->get_realm_population()->get_culture_size(this->get_culture());
	int64_t total_culture_population = 0;

	for (const metternich::culture *culture : other->get_cultures()) {
		total_culture_population += game::get()->get_population()->get_culture_size(culture);
		formable_domain_culture_population += this->get_realm_population()->get_culture_size(culture);
	}

	if (!vector::contains(other->get_cultures(), this->get_culture()) && other->is_derived_cultural_domain_of(this->get_culture())) {
		//for forming a domain of a culture derived from ours, more of our population needs to belong to that culture than our own
		if (formable_domain_culture_population <= country_current_culture_population) {
			return false;
		}
	}

	if (total_culture_population == 0 || (formable_domain_culture_population * 100 / total_culture_population) < 50) {
		return false;
	}

	return true;
}

bool domain_game_data::can_form_domain_by_territory(const metternich::domain *other) const
{
	if (other->get_core_provinces().empty() && other->get_core_holdings().empty()) {
		return false;
	}

	//to form a domain by core provinces/holdings, the formable domain must have a higher maximum tier than our current domain
	if (other->get_max_tier() <= this->domain->get_max_tier()) {
		return false;
	}

	return this->has_domain_cores(other, false, false);
}

bool domain_game_data::can_release_domain(const metternich::domain *other, const bool count_only_rebellious_provinces, const bool count_only_disallowed_holdings) const
{
	if (vector::contains(game::get()->get_domains(), other)) {
		return false;
	}

	if (!other->get_cultures().empty() && this->get_culture()->get_primary_domain() != other && !other->is_cultural_union_of(this->get_culture()) && !count_only_disallowed_holdings) {
		//allow releasing the primary domain of a culture or cultural group if our provinces have a majority of the population for that culture/group
		int64_t releasable_domain_culture_population = 0;
		int64_t total_culture_population = 0;

		for (const metternich::culture *culture : other->get_cultures()) {
			total_culture_population += game::get()->get_population()->get_culture_size(culture);
		}

		for (const province *province : this->get_provinces()) {
			if (count_only_rebellious_provinces && province->get_game_data()->get_province_loyalty_level() != province_loyalty_level::rebellious) {
				continue;
			}

			if (vector::contains(other->get_cultures(), province->get_game_data()->get_culture())) {
				//only count provinces with a majority of that culture, since they will be the ones getting released
				for (const metternich::culture *culture : other->get_cultures()) {
					releasable_domain_culture_population += province->get_game_data()->get_population()->get_culture_size(culture);
				}
			}
		}

		if (total_culture_population > 0 && (releasable_domain_culture_population * 100 / total_culture_population) >= 50) {
			return true;
		}
	}

	if (!other->get_core_provinces().empty() || !other->get_core_holdings().empty()) {
		if (!this->has_domain_cores(other, count_only_rebellious_provinces, count_only_disallowed_holdings)) {
			return false;
		}

		//they must not have a core on our capital or its province
		if (vector::contains(other->get_core_provinces(), this->get_capital_province())) {
			return false;
		}
		if (vector::contains(other->get_core_holdings(), this->get_capital())) {
			return false;
		}

		//to release a domain via ownership of their core provinces/holdings, there must be no intersection between their cores and our own
		if (vector::intersects(this->domain->get_core_provinces(), other->get_core_provinces())) {
			return false;
		}

		if (vector::intersects(this->domain->get_core_holdings(), other->get_core_holdings())) {
			return false;
		}

		return true;
	}

	return false;
}

QCoro::Task<void> domain_game_data::release_domain(const metternich::domain *releasable_domain, const bool include_only_rebellious_provinces, const bool include_only_disallowed_holdings)
{
	for (const site *holding_site : releasable_domain->get_core_holdings()) {
		if (holding_site->get_game_data()->get_owner() != this->domain) {
			continue;
		}

		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		if (include_only_disallowed_holdings && this->is_holding_allowed(holding_site)) {
			continue;
		}

		co_await holding_site->get_game_data()->set_owner(releasable_domain);
	}

	for (const province *province : releasable_domain->get_core_provinces()) {
		if (province->get_game_data()->get_owner() != this->domain) {
			continue;
		}

		if (include_only_rebellious_provinces && province->get_game_data()->get_province_loyalty_level() != province_loyalty_level::rebellious) {
			continue;
		}

		if (include_only_disallowed_holdings) {
			continue;
		}

		co_await province->get_game_data()->set_owner(releasable_domain);
	}

	//if the release domain is a cultural union or a culture's primary domain, transfer all provinces with the appropriate cultures to it
	if (!releasable_domain->get_cultures().empty() && !include_only_disallowed_holdings) {
		const std::vector<const province *> provinces = this->get_provinces();
		for (const province *province : provinces) {
			if (include_only_rebellious_provinces && province->get_game_data()->get_province_loyalty_level() != province_loyalty_level::rebellious) {
				continue;
			}

			if (!vector::contains(releasable_domain->get_cultures(), province->get_game_data()->get_culture())) {
				continue;
			}

			co_await province->get_game_data()->set_owner(releasable_domain);
		}
	}

	//the released domain should get the same explored provinces as its previous owner
	for (const province *explored_province : this->get_explored_provinces()) {
		co_await releasable_domain->get_game_data()->on_province_explored(explored_province);
	}

	//ensure the released domain has an appropriate government, culture, religion and ruler
	co_await releasable_domain->get_game_data()->check_government_type();
	co_await releasable_domain->get_game_data()->check_culture();
	co_await releasable_domain->get_game_data()->check_religion();
	co_await releasable_domain->get_government()->check_office_holder(defines::get()->get_ruler_office());

	//FIXME: ensure the released domain has a religion that exists in the world when it is released
	//FIXME: move any characters which have their home site in the released domain to it?

	if (this->domain == game::get()->get_player_domain()) {
		const portrait *foreign_minister_portrait = this->get_government()->get_foreign_minister_portrait();

		engine_interface::get()->add_notification(std::format("Independence Granted to {}{}", releasable_domain->get_game_data()->has_definite_article() ? "the " : "", releasable_domain->get_game_data()->get_name()), foreign_minister_portrait, std::format("{}, we have granted independence to the {}!", this->get_form_of_address(), releasable_domain->get_game_data()->get_titled_name()));
	}
}

bool domain_game_data::has_domain_cores(const metternich::domain *other, const bool count_only_rebellious_provinces, const bool count_only_disallowed_holdings) const
{
	if (!other->get_core_provinces().empty() || !other->get_core_holdings().empty()) {
		for (const province *province : other->get_core_provinces()) {
			if (count_only_disallowed_holdings) {
				return false;
			}

			if (province->get_game_data()->get_owner() != this->domain) {
				return false;
			}

			if (count_only_rebellious_provinces && province->get_game_data()->get_province_loyalty_level() != province_loyalty_level::rebellious) {
				return false;
			}
		}

		for (const site *holding : other->get_core_holdings()) {
			if (!holding->get_game_data()->is_built()) {
				return false;
			}

			if (holding->get_game_data()->get_owner() != this->domain) {
				return false;
			}

			if (count_only_disallowed_holdings && this->is_holding_allowed(holding)) {
				return false;
			}
		}

		return true;
	}

	return false;
}

bool domain_game_data::is_holding_allowed(const site *holding_site, const bool check_slot) const
{
	const site_game_data *site_game_data = holding_site->get_game_data();

	const holding_type *holding_type = check_slot ? holding_site->get_holding_type() : site_game_data->get_holding_type();
	assert_throw(holding_type != nullptr);

	if (!this->get_government_type()->is_holding_type_allowed(holding_type)) {
		return false;
	}

	if (holding_type->is_domicile()) {
		//if this holding is a domicile, only consider it allowed if the domain does not own another domicile that is better for it than this one
		for (const site *owned_site : this->get_sites()) {
			if (owned_site == holding_site) {
				continue;
			}

			if (!owned_site->is_holding() || !owned_site->get_game_data()->is_built()) {
				continue;
			}

			if (!owned_site->get_game_data()->get_holding_type()->is_domicile()) {
				continue;
			}

			if (!this->is_better_domicile_than(holding_site, owned_site)) {
				return false;
			}
		}
	}

	return true;
}

bool domain_game_data::is_better_domicile_than(const site *site, const metternich::site *other_site) const
{
	assert_throw(site->get_holding_type()->is_domicile());
	assert_throw(other_site->get_holding_type()->is_domicile());

	const holding_type *site_holding_type = site->get_holding_type();
	const holding_type *other_holding_type = other_site->get_holding_type();

	if (this->get_government_type()->is_holding_type_allowed(site_holding_type) && !this->get_government_type()->is_holding_type_allowed(other_holding_type)) {
		return true;
	} else if (!this->get_government_type()->is_holding_type_allowed(site_holding_type) && this->get_government_type()->is_holding_type_allowed(other_holding_type)) {
		return false;
	}

	if (this->get_government_type()->is_holding_type_preferred(site_holding_type) && !this->get_government_type()->is_holding_type_preferred(other_holding_type)) {
		return true;
	} else if (!this->get_government_type()->is_holding_type_preferred(site_holding_type) && this->get_government_type()->is_holding_type_preferred(other_holding_type)) {
		return false;
	}

	const metternich::site *default_capital = this->domain->get_default_capital();
	if (site == default_capital) {
		return true;
	} else if (other_site == default_capital) {
		return false;
	}

	const dynasty *dynasty = this->get_dynasty();
	if (dynasty != nullptr && dynasty->get_domicile_site() != nullptr) {
		if (site == dynasty->get_domicile_site()) {
			return true;
		} else if (other_site == dynasty->get_domicile_site()) {
			return false;
		}
	}

	if (!site->get_game_data()->is_built()) {
		return false;
	}

	const province *default_capital_province = default_capital->get_game_data()->get_province();
	if (site->get_game_data()->get_province() == default_capital_province && other_site->get_game_data()->get_province() != default_capital_province) {
		return true;
	} else if (site->get_game_data()->get_province() != default_capital_province && other_site->get_game_data()->get_province() == default_capital_province) {
		return false;
	}

	//prefer sites which are the default provincial capital of their province
	const bool is_default_provincial_capital = (site->get_game_data()->get_province()->get_default_provincial_capital() == site);
	const bool is_other_default_provincial_capital = (other_site->get_game_data()->get_province()->get_default_provincial_capital() == other_site);
	if (is_default_provincial_capital != is_other_default_provincial_capital) {
		return is_default_provincial_capital;
	}

	if (site->get_game_data()->get_holding_level() != other_site->get_game_data()->get_holding_level()) {
		return site->get_game_data()->get_holding_level() > other_site->get_game_data()->get_holding_level();
	}

	if (site->get_game_data()->get_owner() != this->domain) {
		return false;
	}

	//if the two domiciles are fully tied, use their indices to break the tie
	return site->get_index() < other_site->get_index();
}

QCoro::Task<bool> domain_game_data::release_disallowed_holdings()
{
	bool released_holding = false;

	std::vector<const site *> sites = this->get_sites();
	for (const site *site : sites) {
		site_game_data *site_game_data = site->get_game_data();

		if (site_game_data->get_owner() != this->domain) {
			//already released to a different domain together with another holding
			continue;
		}

		if (site_game_data->get_holding_type() == nullptr) {
			continue;
		}

		if (this->is_holding_allowed(site)) {
			continue;
		}

		//release holdings that this domain cannot hold as their own domains, if any is available
		std::vector<const metternich::domain *> releasable_domains;
		for (const metternich::domain *core_domain : site->get_core_domains()) {
			if (!this->can_release_domain(core_domain, false, true)) {
				continue;
			}

			releasable_domains.push_back(core_domain);
		}

		if (!releasable_domains.empty()) {
			co_await this->release_domain(vector::get_random(releasable_domains), false, true);
			released_holding = true;
			continue;
		}

		//for e.g. economic holding types, if the holding type is not allowed for the domain, see if the province already has a calculated trade zone domain which can be used for this
		const province *site_province = site->get_map_data()->get_province();
		const metternich::domain *province_trade_zone_domain = site_province->get_game_data()->get_trade_zone_domain();
		const metternich::domain *province_temple_domain = site_province->get_game_data()->get_temple_domain();
		const metternich::domain *province_cultural_society_domain = site_province->get_game_data()->get_cultural_society_domain();
		const metternich::domain *new_owner = nullptr;

		if (province_trade_zone_domain != nullptr && site_game_data->get_holding_type()->is_economic() && province_trade_zone_domain->get_game_data()->is_holding_allowed(site)) {
			new_owner = province_trade_zone_domain;
		} else if (province_temple_domain != nullptr && site_game_data->get_holding_type()->is_religious() && province_temple_domain->get_game_data()->is_holding_allowed(site)) {
			new_owner = province_temple_domain;
		} else if (province_cultural_society_domain != nullptr && site_game_data->get_holding_type()->is_cultural() && province_cultural_society_domain->get_game_data()->is_holding_allowed(site)) {
			new_owner = province_cultural_society_domain;
		}

		if (new_owner != nullptr) {
			co_await site_game_data->set_owner(new_owner);
			released_holding = true;

			if (this->domain == game::get()->get_player_domain()) {
				const portrait *foreign_minister_portrait = this->get_government()->get_foreign_minister_portrait();

				engine_interface::get()->add_notification(std::format("{} Granted to {}{}", site_game_data->get_current_cultural_name(), new_owner->get_game_data()->has_definite_article() ? "the " : "", new_owner->get_game_data()->get_name()), foreign_minister_portrait, std::format("{}, we have granted our {} of {} to the {}!", this->get_form_of_address(), string::lowered(site_game_data->get_holding_type_name()), site_game_data->get_current_cultural_name(), new_owner->get_game_data()->get_titled_name()));
			}
		}
	}

	co_return released_holding;
}

bool domain_game_data::can_visit_site(const metternich::site *site) const
{
	//a site can be visited if either this domain owns the site or its province, or if it owns any site within the province

	const province *site_province = site->get_game_data()->get_province();
	if (site->get_game_data()->get_owner() == this->domain || site_province->get_game_data()->get_owner() == this->domain) {
		return true;
	}

	for (const metternich::site *province_site : site_province->get_game_data()->get_sites()) {
		if (province_site->get_game_data()->get_owner() == this->domain) {
			return true;
		}
	}

	return false;
}

}

#include "moc_domain_game_data.cpp"
