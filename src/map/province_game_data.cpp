#include "metternich.h"

#include "map/province_game_data.h"

#include "character/domain_skill.h"
#include "culture/culture.h"
#include "database/defines.h"
#include "database/gsml_data.h"
#include "domain/domain.h"
#include "domain/domain_diplomacy.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/domain_military.h"
#include "domain/domain_technology.h"
#include "domain/domain_tier.h"
#include "domain/domain_turn_data.h"
#include "domain/government_type.h"
#include "economy/commodity.h"
#include "economy/commodity_container.h"
#include "economy/employment_capacity_type.h"
#include "economy/resource.h"
#include "engine_interface.h"
#include "game/event_trigger.h"
#include "game/game.h"
#include "game/province_event.h"
#include "infrastructure/holding_defines.h"
#include "infrastructure/holding_type.h"
#include "infrastructure/pathway.h"
#include "map/diplomatic_map_mode.h"
#include "map/map.h"
#include "map/province.h"
#include "map/province_defines.h"
#include "map/province_feature.h"
#include "map/province_loyalty_level.h"
#include "map/province_map_data.h"
#include "map/province_map_mode.h"
#include "map/province_task_type.h"
#include "map/route.h"
#include "map/route_game_data.h"
#include "map/site.h"
#include "map/site_feature.h"
#include "map/site_game_data.h"
#include "map/site_map_data.h"
#include "map/site_type.h"
#include "map/terrain_type.h"
#include "map/tile.h"
#include "population/population.h"
#include "population/population_defines.h"
#include "population/population_type.h"
#include "population/population_unit.h"
#include "religion/religion.h"
#include "script/condition/and_condition.h"
#include "script/modifier.h"
#include "script/scripted_province_modifier.h"
#include "technology/technology.h"
#include "technology/technology_category.h"
#include "ui/icon.h"
#include "ui/icon_container.h"
#include "ui/portrait.h"
#include "unit/army.h"
#include "unit/civilian_unit.h"
#include "unit/military_unit.h"
#include "unit/military_unit_category.h"
#include "unit/military_unit_domain.h"
#include "unit/military_unit_type.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/dice.h"
#include "util/exception_util.h"
#include "util/map_util.h"
#include "util/point_util.h"
#include "util/string_util.h"
#include "util/vector_random_util.h"
#include "util/vector_util.h"

namespace metternich {

province_game_data::province_game_data(const metternich::province *province)
	: province(province)
{
	connect(this, &province_game_data::provincial_capital_changed, this, &province_game_data::visible_sites_changed);

	this->province_loyalty = static_cast<int>(province_loyalty_level::loyal);

	connect(this, &province_game_data::owner_changed, this, &province_game_data::fortification_level_changed);

	connect(this, &province_game_data::owner_changed, this, &province_game_data::administrative_efficiency_changed);
	connect(this, &province_game_data::owner_changed, this, &province_game_data::taxation_efficiency_changed);
}

province_game_data::~province_game_data()
{
}

void province_game_data::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "domain") {
		this->owner = domain::get(value);
		QCoro::waitFor(this->get_population()->add_upper_population(this->owner->get_game_data()->get_country_population()));
	} else if (key == "culture") {
		this->culture = culture::get(value);
	} else if (key == "religion") {
		this->religion = religion::get(value);
	} else if (key == "trade_zone_domain") {
		this->trade_zone_domain = domain::get(value);
	} else if (key == "temple_domain") {
		this->temple_domain = domain::get(value);
	} else if (key == "cultural_society_domain") {
		this->cultural_society_domain = domain::get(value);
	} else if (key == "level") {
		this->level = std::stoi(value);
	} else if (key == "max_level") {
		this->max_level = std::stoi(value);
	} else if (key == "provincial_capital") {
		this->provincial_capital = site::get(value);
	} else if (key == "province_loyalty") {
		this->province_loyalty = std::stoi(value);
	} else if (key == "pathway") {
		this->pathway = pathway::get(value);
	} else if (key == "under_construction_pathway") {
		this->under_construction_pathway = pathway::get(value);
	} else if (key == "pathway_construction_progress") {
		this->pathway_construction_progress = decimillesimal_int(value);
	} else if (key == "fortification_defense_modifier") {
		this->fortification_defense_modifier = std::stoi(value);
	} else if (key == "holding_count") {
		this->holding_count = std::stoi(value);
	} else if (key == "total_holding_level") {
		this->total_holding_level = centesimal_int(value);
	} else if (key == "province_level_taxation") {
		this->province_level_taxation = decimillesimal_int(value);
	} else if (key == "tolls") {
		this->tolls = decimillesimal_int(value);
	} else if (key == "taxation_efficiency_modifier") {
		this->taxation_efficiency_modifier = std::stoi(value);
	} else if (key == "movement_speed_modifier") {
		this->movement_speed_modifier = std::stoi(value);
	} else if (
		!administrative_location::process_gsml_property(property)
		&& !population_holder::process_gsml_property(property)
		&& !production_location::process_gsml_property(property)
		&& !trade_location::process_gsml_property(property)
	) {
		throw std::runtime_error(std::format("Invalid province game data property: \"{}\".", key));
	}
}

void province_game_data::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "active_routes") {
		scope.to_vector(this->active_routes);
	} else if (tag == "features") {
		scope.to_set(this->features);
	} else if (tag == "technologies") {
		scope.to_set(this->technologies);
	} else if (tag == "scripted_modifiers") {
		scope.to_map(this->get_scripted_modifiers());
	} else if (tag == "population") {
		//add the game population as an upper population here, since when loading a game that won't be done during initialization
		QCoro::waitFor(this->get_population()->add_upper_population(game::get()->get_population()));

		scope.process(this->get_population());
	} else if (tag == "domain_skill_total_holding_levels") {
		scope.to_map(this->domain_skill_total_holding_levels);
	} else if (tag == "site_feature_counts") {
		scope.to_map(this->site_feature_counts);
	} else if (tag == "population_type_modifier_multipliers") {
		scope.to_map(this->population_type_modifier_multipliers);
	} else if (tag == "military_unit_category_counts") {
		scope.to_map(this->military_unit_category_counts);
	} else if (tag == "military_unit_recruitment_counts") {
		scope.to_map(this->military_unit_recruitment_counts);
	} else if (tag == "local_commodity_outputs") {
		scope.to_map(this->local_commodity_outputs);
	} else if (tag == "commodity_bonuses_for_holding_thresholds") {
		scope.to_map(this->commodity_bonuses_for_holding_thresholds);
	} else if (tag == "taxes_by_holding") {
		scope.to_map(this->taxes_by_holding);
	} else if (tag == "technology_category_spread_modifiers") {
		scope.to_map(this->technology_category_spread_modifiers);
	} else if (
		!population_holder::process_gsml_scope(scope)
		&& !production_location::process_gsml_scope(scope)
	) {
		throw std::runtime_error(std::format("Invalid province game data scope: \"{}\".", tag));
	}
}

gsml_data province_game_data::to_gsml_data() const
{
	gsml_data data(this->province->get_identifier());

	if (this->get_owner() != nullptr) {
		//this must be written before the population, since otherwise when adding the country's population as an upper population will duplicate the impact of this province's population on the country's
		data.add_property("domain", this->get_owner()->get_identifier());
	}

	if (this->get_culture() != nullptr) {
		data.add_property("culture", this->get_culture()->get_identifier());
	}

	if (this->get_religion() != nullptr) {
		data.add_property("religion", this->get_religion()->get_identifier());
	}

	if (this->get_trade_zone_domain() != nullptr) {
		data.add_property("trade_zone_domain", this->get_trade_zone_domain()->get_identifier());
	}
	if (this->get_temple_domain() != nullptr) {
		data.add_property("temple_domain", this->get_temple_domain()->get_identifier());
	}
	if (this->get_cultural_society_domain() != nullptr) {
		data.add_property("cultural_society_domain", this->get_cultural_society_domain()->get_identifier());
	}

	if (this->get_level() != 0) {
		data.add_property("level", std::to_string(this->get_level()));
	}

	if (this->get_max_level() != 0) {
		data.add_property("max_level", std::to_string(this->get_max_level()));
	}

	if (this->get_provincial_capital() != nullptr) {
		data.add_property("provincial_capital", this->get_provincial_capital()->get_identifier());
	}

	data.add_property("province_loyalty", std::to_string(this->get_province_loyalty()));

	if (this->get_pathway() != nullptr) {
		data.add_property("pathway", this->get_pathway()->get_identifier());
	}

	if (this->get_under_construction_pathway() != nullptr) {
		data.add_property("under_construction_pathway", this->get_under_construction_pathway()->get_identifier());
	}

	if (this->get_pathway_construction_progress() != 0) {
		data.add_property("pathway_construction_progress", this->get_pathway_construction_progress().to_string());
	}

	if (this->get_fortification_defense_modifier() != 0) {
		data.add_property("fortification_defense_modifier", std::to_string(this->get_fortification_defense_modifier()));
	}

	if (this->holding_count != 0) {
		data.add_property("holding_count", std::to_string(this->holding_count));
	}

	if (this->get_total_holding_level() != 0) {
		data.add_property("total_holding_level", this->get_total_holding_level().to_string());
	}

	data.add_property("province_level_taxation", this->province_level_taxation.to_string());
	data.add_property("tolls", this->tolls.to_string());

	if (this->get_taxation_efficiency_modifier() != 0) {
		data.add_property("taxation_efficiency_modifier", std::to_string(this->get_taxation_efficiency_modifier()));
	}

	if (this->get_movement_speed_modifier() != 0) {
		data.add_property("movement_speed_modifier", std::to_string(this->get_movement_speed_modifier()));
	}

	if (!this->get_active_routes().empty()) {
		data.add_child(gsml_data::from_container(this->get_active_routes(), "active_routes"));
	}

	if (!this->get_features().empty()) {
		data.add_child(gsml_data::from_container(this->get_features(), "features"));
	}

	if (!this->domain_skill_total_holding_levels.empty()) {
		data.add_child(gsml_data::from_map(this->domain_skill_total_holding_levels, "domain_skill_total_holding_levels"));
	}

	if (!this->site_feature_counts.empty()) {
		data.add_child(gsml_data::from_map(this->site_feature_counts, "site_feature_counts"));
	}

	if (!this->get_technologies().empty()) {
		data.add_child(gsml_data::from_container(this->get_technologies(), "technologies"));
	}

	if (!this->get_scripted_modifiers().empty()) {
		data.add_child(gsml_data::from_map(this->get_scripted_modifiers(), "scripted_modifiers"));
	}

	data.add_child(this->get_population()->to_gsml_data());

	if (!this->population_type_modifier_multipliers.empty()) {
		data.add_child(gsml_data::from_map(this->population_type_modifier_multipliers, "population_type_modifier_multipliers"));
	}

	if (!this->military_unit_category_counts.empty()) {
		data.add_child(gsml_data::from_map(this->military_unit_category_counts, "military_unit_category_counts"));
	}

	if (!this->military_unit_recruitment_counts.empty()) {
		data.add_child(gsml_data::from_map(this->military_unit_recruitment_counts, "military_unit_recruitment_counts"));
	}

	if (!this->local_commodity_outputs.empty()) {
		data.add_child(gsml_data::from_map(this->local_commodity_outputs, "local_commodity_outputs"));
	}

	if (!this->commodity_bonuses_for_holding_thresholds.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_bonuses_for_holding_thresholds, "commodity_bonuses_for_holding_thresholds"));
	}

	if (!this->taxes_by_holding.empty()) {
		data.add_child(gsml_data::from_map(this->taxes_by_holding, "taxes_by_holding"));
	}

	if (!this->technology_category_spread_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->technology_category_spread_modifiers, "technology_category_spread_modifiers"));
	}

	administrative_location::to_gsml_data(data);
	population_holder::to_gsml_data(data);
	production_location::to_gsml_data(data);
	trade_location::to_gsml_data(data);

	return data;
}

QCoro::Task<void> province_game_data::initialize()
{
	co_await this->get_population()->add_upper_population(game::get()->get_population());

	const terrain_type *terrain = this->get_terrain();
	if (terrain != nullptr && terrain->get_province_modifier() != nullptr) {
		co_await terrain->get_province_modifier()->apply(this->province);
	}

	if (this->is_coastal() && province_defines::get()->get_coastal_province_modifier() != nullptr) {
		co_await province_defines::get()->get_coastal_province_modifier()->apply(this->province);
	}

	co_await this->check_features();
}

QCoro::Task<void> province_game_data::do_turn()
{
	for (const site *site : this->get_sites()) {
		assert_throw(site->get_map_data()->is_on_map());
		co_await site->get_game_data()->do_turn();
	}

	co_await this->decrement_scripted_modifiers();
}

QCoro::Task<void> province_game_data::do_events()
{
	const bool is_last_turn_of_year = game::get()->is_last_turn_of_year();
	if (is_last_turn_of_year) {
		co_await province_event::check_events_for_scope(this->province, event_trigger::yearly_pulse);
	}

	const bool is_last_turn_of_quarter = game::get()->is_last_turn_of_quarter();
	if (is_last_turn_of_quarter) {
		co_await province_event::check_events_for_scope(this->province, event_trigger::quarterly_pulse);
	}

	co_await province_event::check_events_for_scope(this->province, event_trigger::per_turn_pulse);
}

void province_game_data::do_ai_turn()
{
	//visit visitable sites (if any) with military units of this province's owner
	if (this->get_owner() != nullptr && this->has_domain_military_unit(this->get_owner())) {
		for (const site *site : this->get_sites()) {
			site_game_data *site_game_data = site->get_game_data();
			if (!site_game_data->can_be_visited_by(this->get_owner())) {
				continue;
			}

			std::vector<military_unit *> military_units = this->get_military_units();

			std::erase_if(military_units, [this](const military_unit *military_unit) {
				if (military_unit->get_owner() != this->get_owner()) {
					return true;
				}

				if (military_unit->is_moving()) {
					return true;
				}

				if (!military_unit->get_type()->is_selectable()) {
					return true;
				}

				if (military_unit->get_domain() == military_unit_domain::water) {
					//ships shouldn't be used to visit sites
					return true;
				}

				return false;
			});

			if (!military_units.empty()) {
				//FIXME: only visit if the army is strong enough, or if the army's leader is of a high enough level
				auto army = make_qunique<metternich::army>(military_units, site);
				this->get_owner()->get_military()->add_army(std::move(army));
			}
			break;
		}
	}
}

QCoro::Task<void> province_game_data::do_military_unit_recruitment()
{
	if (this->get_owner() == nullptr) {
		co_return;
	}

	try {
		assert_throw(!this->get_owner()->get_game_data()->is_under_anarchy());

		const military_unit_type_map<int> recruitment_counts = this->military_unit_recruitment_counts;
		if (recruitment_counts.empty()) {
			co_return;
		}

		for (const auto &[military_unit_type, recruitment_count] : recruitment_counts) {
			assert_throw(recruitment_count > 0);

			for (int i = 0; i < recruitment_count; ++i) {
				const bool created = co_await this->get_owner()->get_military()->create_military_unit(military_unit_type, this->province, nullptr, {});
				const bool restore_costs = !created;
				this->change_military_unit_recruitment_count(military_unit_type, -1, restore_costs);
			}
		}

		assert_throw(this->military_unit_recruitment_counts.empty());

		if (this->get_owner() == game::get()->get_player_domain()) {
			std::string recruitment_counts_str;
			for (const auto &[military_unit_type, recruitment_count] : recruitment_counts) {
				recruitment_counts_str += std::format("\n{} {}", recruitment_count, military_unit_type->get_name());
			}

			const portrait *war_minister_portrait = this->get_owner()->get_government()->get_war_minister_portrait();

			engine_interface::get()->add_notification(std::format("Military Units Recruited in {}", this->get_current_cultural_name()), war_minister_portrait, std::format("{}, we have recruited new military units for our army in {}.\n{}", this->get_owner()->get_game_data()->get_form_of_address(), this->get_current_cultural_name(), recruitment_counts_str));
		}
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error doing military unit recruitment for domain \"{}\" in province \"{}\".", this->get_owner()->get_identifier(), this->province->get_identifier())));
	}
}

void province_game_data::do_population_literacy_change()
{
	if (this->get_population()->get_size() == 0) {
		return;
	}

	int64_t educator_size = 0;
	for (const auto &[population_type, population_type_size] : this->get_population()->get_type_sizes()) {
		if (population_type->is_educator()) {
			educator_size += population_type_size;
		}
	}

	const decimillesimal_int educator_percent = decimillesimal_int::min(decimillesimal_int(educator_size) * 100 / this->get_population()->get_size(), population_defines::get()->get_max_literacy_educator_percent() + population_defines::get()->get_base_literacy_educator_percent());

	const decimillesimal_int monthly_literacy_change_rate = (educator_percent - population_defines::get()->get_base_literacy_educator_percent()) * population_defines::get()->get_base_monthly_literacy_change_rate() / (population_defines::get()->get_max_literacy_educator_percent() - population_defines::get()->get_base_literacy_educator_percent());

	const decimillesimal_int literacy_change_rate = monthly_literacy_change_rate * game::get()->get_current_months_per_turn() / 100;

	for (population_unit *population_unit : this->get_population_units()) {
		population_unit->change_literacy_rate(literacy_change_rate);
	}
}

bool province_game_data::is_on_map() const
{
	return this->province->get_map_data()->is_on_map();
}

QCoro::Task<void> province_game_data::set_owner(const domain *domain)
{
	if (domain == this->get_owner()) {
		co_return;
	}

	const metternich::domain *old_owner = this->owner;

	for (const route *route : this->get_active_routes()) {
		if (route->is_trade_route()) {
			route->get_game_data()->apply_output(-1);
		}
	}

	this->owner = domain;

	for (const route *route : this->get_active_routes()) {
		if (route->is_trade_route()) {
			route->get_game_data()->apply_output(1);
		}
	}

	for (const site *site : this->get_sites()) {
		const metternich::domain *site_owner = site->get_game_data()->get_owner();
		if (site_owner == old_owner) {
			if (domain != nullptr && site->get_game_data()->get_holding_type() != nullptr && !domain->get_game_data()->get_government_type()->is_holding_type_allowed(site->get_game_data()->get_holding_type())) {
				continue;
			}

			co_await site->get_game_data()->set_owner(domain);
			site_owner = domain;
		}

		if (site->get_game_data()->is_capital() && site_owner != nullptr && site_owner->get_game_data()->is_unlanded()) {
			co_await site_owner->get_diplomacy()->check_unlanded_vassalage();
		}
	}

	if (old_owner != nullptr) {
		co_await this->get_population()->remove_upper_population(old_owner->get_game_data()->get_country_population());
		co_await old_owner->get_game_data()->remove_province(this->province);
	}

	if (this->get_owner() != nullptr) {
		co_await this->get_owner()->get_game_data()->add_province(this->province);
		co_await this->get_population()->add_upper_population(this->get_owner()->get_game_data()->get_country_population());

		if (this->get_population()->get_main_culture() == nullptr) {
			this->set_culture(this->get_owner()->get_game_data()->get_culture());
		}

		if (this->get_population()->get_main_religion() == nullptr) {
			co_await this->set_religion(this->get_owner()->get_game_data()->get_religion());
		}
	} else {
		//remove population if this province becomes unowned
		std::vector<population_unit *> population_units = this->population_units;
		for (population_unit *population_unit : population_units) {
			co_await population_unit->get_site()->get_game_data()->pop_population_unit(population_unit, true);
		}
	}

	//update province taxation, since the owner change might have resulted in a changed taxation efficiency
	this->update_province_level_taxation();

	//clear military unit recruitment if the owner changes
	this->clear_military_unit_recruitment_counts();

	if (game::get()->is_running()) {
		co_await this->check_routes();

		map::get()->update_minimap_rect(this->get_territory_rect());

		if (old_owner == nullptr) {
			co_await map::get()->create_empty_diplomatic_map_image();
			co_await map::get()->create_empty_terrain_diplomatic_map_image();
		}

		emit owner_changed();
		emit map_image_changed();
	}
}

bool province_game_data::is_capital() const
{
	if (this->get_owner() == nullptr) {
		return false;
	}

	return this->get_owner()->get_game_data()->get_capital_province() == this->province;
}

void province_game_data::set_culture(const metternich::culture *culture)
{
	if (culture == this->get_culture()) {
		return;
	}

	const technology_group *old_technology_group = this->get_culture() != nullptr ? this->get_culture()->get_technology_group() : nullptr;

	this->culture = culture;

	const technology_group *technology_group = this->get_culture() != nullptr ? this->get_culture()->get_technology_group() : nullptr;

	if (game::get()->is_running()) {
		emit map_mode_image_changed(QString::fromUtf8(magic_enum::enum_name(province_map_mode::cultural)));

		if (this->get_owner() != nullptr) {
			this->get_owner()->get_turn_data()->set_diplomatic_map_mode_dirty(diplomatic_map_mode::cultural);

			if (technology_group != old_technology_group) {
				this->get_owner()->get_turn_data()->set_diplomatic_map_mode_dirty(diplomatic_map_mode::technology_group);
			}
		}
	}

	emit culture_changed();

	for (const site *site : this->get_sites()) {
		if (!site->get_game_data()->can_have_population()) {
			site->get_game_data()->set_culture(culture);
		}
	}

	for (const site *site : this->get_sites()) {
		if (!site->get_game_data()->can_have_population()) {
			continue;
		}

		if (site->get_game_data()->get_population()->get_main_culture() == nullptr) {
			site->get_game_data()->set_culture(this->get_culture());
		}
	}

	if (game::get()->is_running()) {
		//cultural change can change the current cultural name, so the text rect needs to be recalculated
		this->calculate_text_rect();
	}
}

void province_game_data::on_population_main_culture_changed(const metternich::culture *culture)
{
	if (culture != nullptr) {
		this->set_culture(culture);
	} else if (this->get_owner() != nullptr) {
		this->set_culture(this->get_owner()->get_game_data()->get_culture());
	} else {
		this->set_culture(nullptr);
	}
}

QCoro::Task<void> province_game_data::set_religion(const metternich::religion *religion)
{
	if (religion == this->get_religion()) {
		co_return;
	}

	this->religion = religion;

	for (const site *site : this->get_sites()) {
		if (!site->get_game_data()->can_have_population()) {
			continue;
		}

		if (site->get_game_data()->get_population()->get_main_religion() == nullptr) {
			co_await site->get_game_data()->set_religion(this->get_religion());
		}
	}

	if (game::get()->is_running()) {
		emit map_mode_image_changed(QString::fromUtf8(magic_enum::enum_name(province_map_mode::religious)));

		if (this->get_owner() != nullptr) {
			this->get_owner()->get_turn_data()->set_diplomatic_map_mode_dirty(diplomatic_map_mode::religious);
		}
	}

	emit religion_changed();
}

QCoro::Task<void> province_game_data::on_population_main_religion_changed(const metternich::religion *religion)
{
	if (religion != nullptr) {
		co_await this->set_religion(religion);
	} else if (this->get_owner() != nullptr) {
		co_await this->set_religion(this->get_owner()->get_game_data()->get_religion());
	} else {
		co_await this->set_religion(nullptr);
	}
}

const std::string &province_game_data::get_current_cultural_name() const
{
	return this->province->get_cultural_name(this->get_culture());
}

const domain *province_game_data::get_tier_domain(const domain_tier tier) const
{
	const domain *domain = this->get_owner();
	if (domain != nullptr) {
		while (domain->get_game_data()->get_tier() < tier && domain->get_diplomacy()->get_overlord() != nullptr) {
			domain = domain->get_diplomacy()->get_overlord();
		}
	}

	return domain;
}

const metternich::domain *province_game_data::get_kingdom_domain() const
{
	return this->get_tier_domain(domain_tier::kingdom);
}

const metternich::domain *province_game_data::get_duchy_domain() const
{
	return this->get_tier_domain(domain_tier::duchy);
}

const metternich::domain *province_game_data::get_county_domain() const
{
	return this->get_tier_domain(domain_tier::county);
}

void province_game_data::set_trade_zone_domain(const metternich::domain *trade_zone_domain)
{
	if (trade_zone_domain == this->get_trade_zone_domain()) {
		return;
	}

	this->trade_zone_domain = trade_zone_domain;

	if (game::get()->is_running()) {
		emit map_mode_image_changed(QString::fromUtf8(magic_enum::enum_name(province_map_mode::trade_zone)));

		if (this->get_owner() != nullptr) {
			this->get_owner()->get_turn_data()->set_diplomatic_map_mode_dirty(diplomatic_map_mode::trade_zone);
		}
	}

	emit trade_zone_domain_changed();
}

void province_game_data::check_trade_zone_domain()
{
	if (this->province->is_water_zone()) {
		return;
	}

	domain_map<centesimal_int> domain_economic_holding_levels;
	for (const site *holding_site : this->get_holding_sites()) {
		const domain *holding_site_owner = holding_site->get_game_data()->get_owner();
		if (holding_site_owner == nullptr) {
			continue;
		}

		const holding_type *holding_type = holding_site->get_game_data()->get_holding_type();
		if (holding_type == nullptr || !holding_type->is_economic()) {
			continue;
		}

		if (!holding_site_owner->get_game_data()->get_government_type()->is_holding_type_allowed(holding_type)) {
			continue;
		}

		domain_economic_holding_levels[holding_site_owner] += holding_site->get_game_data()->get_holding_level();
	}

	if (domain_economic_holding_levels.empty()) {
		//if the province itself has no economic holdings, use those of neighboring provinces instead for this calculation

		for (const metternich::province *nearby_province : this->province->get_map_data()->get_nearby_provinces()) {
			if (nearby_province->get_game_data()->get_owner() == nullptr || !nearby_province->get_game_data()->get_owner()->get_game_data()->is_province_explored(this->province)) {
				continue;
			}

			for (const site *holding_site : nearby_province->get_game_data()->get_holding_sites()) {
				const domain *holding_site_owner = holding_site->get_game_data()->get_owner();
				if (holding_site_owner == nullptr) {
					continue;
				}

				const holding_type *holding_type = holding_site->get_game_data()->get_holding_type();
				if (holding_type == nullptr || !holding_type->is_economic()) {
					continue;
				}

				if (!holding_site_owner->get_game_data()->get_government_type()->is_holding_type_allowed(holding_type)) {
					continue;
				}

				domain_economic_holding_levels[holding_site_owner] += holding_site->get_game_data()->get_holding_level();
			}
		}
	}

	const std::optional<const domain *> best_domain = archimedes::map::get_highest_value_key(domain_economic_holding_levels);

	this->set_trade_zone_domain(best_domain.value_or(nullptr));
}

void province_game_data::check_trade_zone_domain_for_province_and_neighbors()
{
	this->check_trade_zone_domain();

	for (const metternich::province *nearby_province : this->province->get_map_data()->get_nearby_provinces()) {
		if (this->get_owner() == nullptr || !this->get_owner()->get_game_data()->is_province_explored(nearby_province)) {
			continue;
		}

		nearby_province->get_game_data()->check_trade_zone_domain();
	}
}

void province_game_data::set_temple_domain(const metternich::domain *temple_domain)
{
	if (temple_domain == this->get_temple_domain()) {
		return;
	}

	this->temple_domain = temple_domain;

	if (game::get()->is_running()) {
		emit map_mode_image_changed(QString::fromUtf8(magic_enum::enum_name(province_map_mode::temple)));

		if (this->get_owner() != nullptr) {
			this->get_owner()->get_turn_data()->set_diplomatic_map_mode_dirty(diplomatic_map_mode::temple);
		}
	}

	emit temple_domain_changed();
}

void province_game_data::check_temple_domain()
{
	if (this->province->is_water_zone()) {
		return;
	}

	domain_map<centesimal_int> domain_religious_holding_levels;
	for (const site *holding_site : this->get_holding_sites()) {
		const domain *holding_site_owner = holding_site->get_game_data()->get_owner();
		if (holding_site_owner == nullptr) {
			continue;
		}

		const holding_type *holding_type = holding_site->get_game_data()->get_holding_type();
		if (holding_type == nullptr || !holding_type->is_religious()) {
			continue;
		}

		if (!holding_site_owner->get_game_data()->get_government_type()->is_holding_type_allowed(holding_type)) {
			continue;
		}

		domain_religious_holding_levels[holding_site->get_game_data()->get_owner()] += holding_site->get_game_data()->get_holding_level();
	}

	if (domain_religious_holding_levels.empty()) {
		//if the province itself has no religious holdings, use those of neighboring provinces instead for this calculation

		for (const metternich::province *nearby_province : this->province->get_map_data()->get_nearby_provinces()) {
			if (nearby_province->get_game_data()->get_owner() == nullptr || !nearby_province->get_game_data()->get_owner()->get_game_data()->is_province_explored(this->province)) {
				continue;
			}

			for (const site *holding_site : nearby_province->get_game_data()->get_holding_sites()) {
				const domain *holding_site_owner = holding_site->get_game_data()->get_owner();
				if (holding_site_owner == nullptr) {
					continue;
				}

				const holding_type *holding_type = holding_site->get_game_data()->get_holding_type();
				if (holding_type == nullptr || !holding_type->is_religious()) {
					continue;
				}

				if (!holding_site_owner->get_game_data()->get_government_type()->is_holding_type_allowed(holding_type)) {
					continue;
				}

				domain_religious_holding_levels[holding_site_owner] += holding_site->get_game_data()->get_holding_level();
			}
		}
	}

	const std::optional<const domain *> best_domain = archimedes::map::get_highest_value_key(domain_religious_holding_levels);

	this->set_temple_domain(best_domain.value_or(nullptr));
}

void province_game_data::check_temple_domain_for_province_and_neighbors()
{
	this->check_temple_domain();

	for (const metternich::province *nearby_province : this->province->get_map_data()->get_nearby_provinces()) {
		if (this->get_owner() == nullptr || !this->get_owner()->get_game_data()->is_province_explored(nearby_province)) {
			continue;
		}

		nearby_province->get_game_data()->check_temple_domain();
	}
}

void province_game_data::set_cultural_society_domain(const metternich::domain *cultural_society_domain)
{
	if (cultural_society_domain == this->get_cultural_society_domain()) {
		return;
	}

	this->cultural_society_domain = cultural_society_domain;

	if (game::get()->is_running()) {
		emit map_mode_image_changed(QString::fromUtf8(magic_enum::enum_name(province_map_mode::cultural_society)));

		if (this->get_owner() != nullptr) {
			this->get_owner()->get_turn_data()->set_diplomatic_map_mode_dirty(diplomatic_map_mode::cultural_society);
		}
	}

	emit cultural_society_domain_changed();
}

void province_game_data::check_cultural_society_domain()
{
	if (this->province->is_water_zone()) {
		return;
	}

	domain_map<centesimal_int> domain_cultural_holding_levels;
	for (const site *holding_site : this->get_holding_sites()) {
		const domain *holding_site_owner = holding_site->get_game_data()->get_owner();
		if (holding_site_owner == nullptr) {
			continue;
		}

		const holding_type *holding_type = holding_site->get_game_data()->get_holding_type();
		if (holding_type == nullptr || !holding_type->is_cultural()) {
			continue;
		}

		if (!holding_site_owner->get_game_data()->get_government_type()->is_holding_type_allowed(holding_type)) {
			continue;
		}

		domain_cultural_holding_levels[holding_site->get_game_data()->get_owner()] += holding_site->get_game_data()->get_holding_level();
	}

	if (domain_cultural_holding_levels.empty()) {
		//if the province itself has no cultural holdings, use those of neighboring provinces instead for this calculation

		for (const metternich::province *nearby_province : this->province->get_map_data()->get_nearby_provinces()) {
			if (nearby_province->get_game_data()->get_owner() == nullptr || !nearby_province->get_game_data()->get_owner()->get_game_data()->is_province_explored(this->province)) {
				continue;
			}

			for (const site *holding_site : nearby_province->get_game_data()->get_holding_sites()) {
				const domain *holding_site_owner = holding_site->get_game_data()->get_owner();
				if (holding_site_owner == nullptr) {
					continue;
				}

				const holding_type *holding_type = holding_site->get_game_data()->get_holding_type();
				if (holding_type == nullptr || !holding_type->is_cultural()) {
					continue;
				}

				if (!holding_site_owner->get_game_data()->get_government_type()->is_holding_type_allowed(holding_type)) {
					continue;
				}

				domain_cultural_holding_levels[holding_site_owner] += holding_site->get_game_data()->get_holding_level();
			}
		}
	}

	const std::optional<const domain *> best_domain = archimedes::map::get_highest_value_key(domain_cultural_holding_levels);

	this->set_cultural_society_domain(best_domain.value_or(nullptr));
}

void province_game_data::check_cultural_society_domain_for_province_and_neighbors()
{
	this->check_cultural_society_domain();

	for (const metternich::province *nearby_province : this->province->get_map_data()->get_nearby_provinces()) {
		if (this->get_owner() == nullptr || !this->get_owner()->get_game_data()->is_province_explored(nearby_province)) {
			continue;
		}

		nearby_province->get_game_data()->check_cultural_society_domain();
	}
}

void province_game_data::set_level(const int level)
{
	assert_throw(level >= 0);

	if (level == this->get_level()) {
		return;
	}

	if (level > this->get_max_level()) {
		this->set_level(this->get_max_level());
		return;
	}

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		holding_site->get_game_data()->change_population_capacity_level(-this->get_population_capacity_level_for_holding_level(holding_site->get_game_data()->get_holding_level()));
	}

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_game_data()->change_score(-this->get_level() * 100);
		this->get_owner()->get_game_data()->change_domain_power(-this->get_level());
	}

	this->level = level;

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_game_data()->change_score(this->get_level() * 100);
		this->get_owner()->get_game_data()->change_domain_power(this->get_level());
	}

	this->update_province_level_taxation();

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		holding_site->get_game_data()->change_population_capacity_level(this->get_population_capacity_level_for_holding_level(holding_site->get_game_data()->get_holding_level()));
		holding_site->get_game_data()->update_weighted_holding_level();
		holding_site->get_game_data()->update_holding_level_income();
	}

	if (game::get()->is_running()) {
		emit level_changed();
	}
}

void province_game_data::change_level(const int change)
{
	this->set_level(this->get_level() + change);
}

int province_game_data::get_max_level() const
{
	return this->max_level;
}

void province_game_data::set_max_level(const int level)
{
	assert_throw(level >= 0);

	if (level == this->get_max_level()) {
		return;
	}

	this->max_level = level;

	if (this->get_max_level() < this->get_level()) {
		this->set_level(this->get_max_level());
	} else if (this->get_max_level() > this->get_level()) {
		for (const auto &[domain_skill, domain_skill_total_holding_level] : this->domain_skill_total_holding_levels) {
			if (domain_skill_total_holding_level.to_int() > this->get_level()) {
				this->set_level(std::min(domain_skill_total_holding_level.to_int(), this->get_max_level()));

				if (this->get_level() == this->get_max_level()) {
					break;
				}
			}
		}
	}

	if (game::get()->is_running()) {
		emit max_level_changed();
	}
}

void province_game_data::change_max_level(const int change)
{
	this->set_max_level(this->get_max_level() + change);
}

bool province_game_data::is_coastal() const
{
	return this->province->get_map_data()->is_coastal();
}

bool province_game_data::is_near_water() const
{
	return this->province->get_map_data()->is_near_water();
}

const QRect &province_game_data::get_territory_rect() const
{
	return this->province->get_map_data()->get_territory_rect();
}

const QPoint &province_game_data::get_territory_centroid() const
{
	return this->province->get_map_data()->get_territory_centroid();
}

const std::vector<const metternich::province *> &province_game_data::get_neighbor_provinces() const
{
	return this->province->get_map_data()->get_neighbor_provinces();
}

bool province_game_data::is_country_border_province() const
{
	for (const metternich::province *neighbor_province : this->get_neighbor_provinces()) {
		const province_game_data *neighbor_province_game_data = neighbor_province->get_game_data();
		if (neighbor_province_game_data->get_owner() != this->get_owner()) {
			return true;
		}
	}

	return false;
}

const site *province_game_data::get_provincial_capital() const
{
	return this->provincial_capital;
}

void province_game_data::set_provincial_capital(const site *site)
{
	if (site == this->get_provincial_capital()) {
		return;
	}

	this->provincial_capital = site;

	if (game::get()->is_running()) {
		emit provincial_capital_changed();
	}
}

void province_game_data::choose_provincial_capital()
{
	if (this->get_owner() == nullptr) {
		return;
	}

	const government_type *government_type = this->get_owner()->get_game_data()->get_government_type();
	std::vector<const site *> potential_provincial_capitals;
	bool found_default_capital = false;
	bool found_default_provincial_capital = false;
	bool found_preferred_holding_type = false;
	bool found_allowed_holding_type = false;
	centesimal_int best_holding_level;

	for (const site *site : this->province->get_map_data()->get_holding_sites()) {
		if (!site->get_game_data()->is_built()) {
			continue;
		}

		if (site->get_game_data()->get_owner() != this->get_owner()) {
			continue;
		}

		const bool is_holding_type_allowed = government_type->is_holding_type_allowed(site->get_game_data()->get_holding_type());

		if (is_holding_type_allowed) {
			if (this->get_owner() != nullptr && site == this->get_owner()->get_game_data()->get_capital()) {
				potential_provincial_capitals = { site };
				break;
			} else if (this->get_owner() != nullptr && site == this->get_owner()->get_default_capital()) {
				potential_provincial_capitals = { site };
				found_default_capital = true;
				continue;
			} else if (site == this->province->get_default_provincial_capital() && !found_default_capital) {
				potential_provincial_capitals = { site };
				found_default_provincial_capital = true;
				continue;
			}
		}

		if (found_default_capital || found_default_provincial_capital) {
			continue;
		}

		if (found_allowed_holding_type) {
			if (!is_holding_type_allowed) {
				continue;
			}
		} else if (is_holding_type_allowed) {
			assert_throw(!found_preferred_holding_type);
			potential_provincial_capitals.clear();
			found_allowed_holding_type = true;
			best_holding_level = site->get_game_data()->get_holding_level();
		}

		if (found_preferred_holding_type) {
			if (!government_type->is_holding_type_preferred(site->get_game_data()->get_holding_type())) {
				continue;
			}
		} else if (government_type->is_holding_type_preferred(site->get_game_data()->get_holding_type())) {
			potential_provincial_capitals.clear();
			found_preferred_holding_type = true;
			best_holding_level = site->get_game_data()->get_holding_level();
		}

		if (site->get_game_data()->get_holding_level() > best_holding_level) {
			potential_provincial_capitals.clear();
			best_holding_level = site->get_game_data()->get_holding_level();
		} else if (site->get_game_data()->get_holding_level() < best_holding_level) {
			continue;
		}

		potential_provincial_capitals.push_back(site);
	}

	if (!potential_provincial_capitals.empty()) {
		this->set_provincial_capital(vector::get_random(potential_provincial_capitals));
	} else {
		this->set_provincial_capital(nullptr);
	}
}

const site *province_game_data::get_best_provincial_capital_slot(const bool allowed_only) const
{
	if (this->get_owner() == nullptr) {
		return nullptr;
	}

	assert_throw(this->get_provincial_capital() == nullptr || !this->get_owner()->get_game_data()->get_government_type()->is_holding_type_allowed(this->get_provincial_capital()->get_game_data()->get_holding_type()));

	const government_type *government_type = this->get_owner()->get_game_data()->get_government_type();
	std::vector<const site *> potential_provincial_capitals;
	bool found_default_provincial_capital = false;
	bool found_allowed_holding_type = false;
	bool found_preferred_holding_type = false;
	centesimal_int best_holding_level;

	for (const site *site : this->province->get_map_data()->get_holding_sites()) {
		if (site->get_game_data()->is_built()) {
			continue;
		}

		if (site->get_holding_type() == nullptr) {
			continue;
		}

		if (site->get_game_data()->get_owner() != this->get_owner()) {
			continue;
		}

		const bool is_holding_type_allowed = government_type->is_holding_type_allowed(site->get_holding_type());
		if (allowed_only && !is_holding_type_allowed) {
			continue;
		}

		if (is_holding_type_allowed) {
			if (this->get_owner() != nullptr && site == this->get_owner()->get_default_capital()) {
				potential_provincial_capitals = { site };
				break;
			} else if (site == this->province->get_default_provincial_capital()) {
				potential_provincial_capitals = { site };
				found_default_provincial_capital = true;
				continue;
			}
		}

		if (found_default_provincial_capital) {
			continue;
		}

		if (found_allowed_holding_type) {
			if (!is_holding_type_allowed) {
				continue;
			}
		} else if (is_holding_type_allowed) {
			assert_throw(!found_preferred_holding_type);
			potential_provincial_capitals.clear();
			found_allowed_holding_type = true;
			best_holding_level = site->get_game_data()->get_holding_level();
		}

		if (found_preferred_holding_type) {
			if (!government_type->is_holding_type_preferred(site->get_holding_type())) {
				continue;
			}
		} else if (government_type->is_holding_type_preferred(site->get_holding_type())) {
			potential_provincial_capitals.clear();
			found_preferred_holding_type = true;
			best_holding_level = site->get_game_data()->get_holding_level();
		}

		if (site->get_game_data()->get_holding_level() > best_holding_level) {
			potential_provincial_capitals.clear();
			best_holding_level = site->get_game_data()->get_holding_level();
		} else if (site->get_game_data()->get_holding_level() < best_holding_level) {
			continue;
		}

		potential_provincial_capitals.push_back(site);
	}

	if (!potential_provincial_capitals.empty()) {
		return vector::get_random(potential_provincial_capitals);
	} else {
		return nullptr;
	}
}

const QPoint &province_game_data::get_center_tile_pos() const
{
	return this->province->get_map_data()->get_center_tile_pos();
}

QCoro::Task<void> province_game_data::set_province_loyalty(const int province_loyalty)
{
	if (province_loyalty == this->get_province_loyalty()) {
		co_return;
	}

	const int change = province_loyalty - this->get_province_loyalty();

	this->province_loyalty = province_loyalty;

	if (this->get_owner() != nullptr) {
		//increasing province loyalty decreases unrest
		co_await this->get_owner()->get_game_data()->change_unrest(-change);
	}

	if (game::get()->is_running()) {
		emit province_loyalty_changed();
	}
}

QCoro::Task<void> province_game_data::change_province_loyalty(const int change)
{
	co_await this->set_province_loyalty(this->get_province_loyalty() + change);
}

province_loyalty_level province_game_data::get_province_loyalty_level() const
{
	const int province_loyalty = std::clamp(this->get_province_loyalty(), static_cast<int>(province_loyalty_level::rebellious), static_cast<int>(province_loyalty_level::loyal));
	return static_cast<province_loyalty_level>(province_loyalty);
}

QString province_game_data::get_province_loyalty_name() const
{
	try {
		return QString::fromStdString(std::string(get_province_loyalty_level_name(this->get_province_loyalty_level())));
	} catch (...) {
		exception::report(std::current_exception());
		return QString();
	}
}

int province_game_data::get_average_militancy_province_loyalty_modifier(const decimillesimal_int &average_militancy)
{
	return (average_militancy / 2).to_int() * -1;
}

int province_game_data::get_base_province_loyalty() const
{
	return this->get_province_loyalty() - province_game_data::get_average_militancy_province_loyalty_modifier(this->get_population()->get_average_militancy());
}

QCoro::Task<void> province_game_data::set_pathway(const metternich::pathway *pathway)
{
	if (pathway == this->get_pathway()) {
		co_return;
	}

	if (this->get_pathway() != nullptr) {
		if (this->get_pathway()->get_modifier() != nullptr) {
			co_await this->get_pathway()->get_modifier()->remove(this->province);
		}

		if (this->get_pathway()->get_domain_modifier() != nullptr && this->get_owner() != nullptr) {
			co_await this->get_pathway()->get_domain_modifier()->remove(this->get_owner());
		}
	}

	this->pathway = pathway;

	if (this->get_pathway() != nullptr) {
		if (this->get_pathway() != nullptr && this->get_pathway()->get_modifier() != nullptr) {
			co_await this->get_pathway()->get_modifier()->apply(this->province);
		}

		if (this->get_pathway()->get_domain_modifier() != nullptr && this->get_owner() != nullptr) {
			co_await this->get_pathway()->get_domain_modifier()->apply(this->get_owner());
		}
	}

	if (game::get()->is_running()) {
		co_await this->check_routes();

		emit pathway_changed();
	}
}

void province_game_data::set_under_construction_pathway(const metternich::pathway *pathway)
{
	if (pathway == this->get_under_construction_pathway()) {
		return;
	}

	this->under_construction_pathway = pathway;

	this->pathway_construction_progress = decimillesimal_int(0);

	if (game::get()->is_running()) {
		emit under_construction_pathway_changed();
	}
}

bool province_game_data::has_pathway_or_better(const metternich::pathway *pathway) const
{
	assert_throw(pathway != nullptr);

	if (this->get_pathway() == pathway) {
		return true;
	}

	if (this->get_pathway() == nullptr) {
		return false;
	}

	return this->get_pathway()->get_transport_level() >= pathway->get_transport_level();
}

bool province_game_data::can_build_pathway(const metternich::pathway *pathway, const bool check_commodity_storage, const bool check_available_builder, std::string *unbuildable_reason) const
{
	if (!pathway->is_buildable_in_province(this->province)) {
		return false;
	}

	if (this->get_owner() == nullptr) {
		return false;
	}

	const domain_economy *domain_economy = this->get_owner()->get_economy();

	if (check_commodity_storage) {
		for (const auto &[commodity, cost] : pathway->get_commodity_costs_for_province(this->province)) {
			if (cost > domain_economy->get_stored_commodity(commodity)) {
				if (unbuildable_reason != nullptr) {
					*unbuildable_reason = std::format("{} needed to build {} {}.", commodity->value_to_string(cost, true), string::get_indefinite_article(pathway->get_name()), pathway->get_name());
				}
				return false;
			}
		}
	}

	if (check_available_builder) {
		const character *builder_character = this->get_owner()->get_game_data()->get_best_civilian_unit_character(pathway->get_builder_civilian_unit_types(), pathway->get_construction_skill());
		if (builder_character == nullptr) {
			if (unbuildable_reason != nullptr) {
				*unbuildable_reason = std::format("No suitable courtier available to build {} {}.", string::get_indefinite_article(pathway->get_name()), pathway->get_name());
			}
			return false;
		}
	}

	return true;
}

QString province_game_data::can_build_pathway_qstring(const metternich::pathway *pathway, const bool check_commodity_storage, const bool check_available_builder) const
{
	std::string unbuildable_reason;
	const bool can_build = this->can_build_pathway(pathway, check_commodity_storage, check_available_builder, &unbuildable_reason);

	if (!can_build) {
		return QString::fromStdString(unbuildable_reason);
	}

	return QString();
}

QCoro::Task<void> province_game_data::build_pathway_coro(const metternich::pathway *pathway)
{
	if (this->get_owner() == nullptr) {
		co_return;
	}

	civilian_unit *builder = this->get_owner()->get_game_data()->create_civilian_unit(pathway->get_builder_civilian_unit_types(), this->province, pathway->get_construction_skill());
	if (builder == nullptr) {
		co_return;
	}

	if (this->get_under_construction_pathway() != nullptr) {
		co_await this->cancel_pathway_construction_coro();
	}

	builder->build_pathway(pathway);
}

QCoro::Task<void> province_game_data::cancel_pathway_construction_coro()
{
	if (this->get_under_construction_pathway() == nullptr) {
		co_return;
	}

	for (civilian_unit *civilian_unit : this->get_civilian_units()) {
		if (civilian_unit->get_under_construction_pathway() == this->get_under_construction_pathway()) {
			co_await civilian_unit->cancel_work(false);
			break;
		}
	}

	//emit again to cause property bindings to update properly while taking into consideration the civilian unit disbanding already
	emit under_construction_pathway_changed();
}

const pathway *province_game_data::get_buildable_pathway(const bool check_commodity_storage, const bool check_available_builder) const
{
	for (const metternich::pathway *pathway : pathway::get_all()) {
		if (!this->can_build_pathway(pathway, check_commodity_storage, check_available_builder)) {
			continue;
		}

		return pathway;
	}

	return nullptr;
}

const decimillesimal_int &province_game_data::get_pathway_construction_progress() const
{
	return this->pathway_construction_progress;
}

qint64 province_game_data::get_pathway_construction_progress_commodity_quantity() const
{
	return 0;
}

QString province_game_data::get_pathway_construction_progress_qstring() const
{
	return QString::fromStdString(std::to_string(this->get_pathway_construction_progress().to_int()));
}

void province_game_data::set_pathway_construction_progress(const decimillesimal_int &progress)
{
	if (progress == this->get_pathway_construction_progress()) {
		return;
	}

	this->pathway_construction_progress = progress;
	assert_throw(this->pathway_construction_progress >= 0);
}

QVariantList province_game_data::get_active_routes_qvariant_list() const
{
	return archimedes::container::to_qvariant_list(this->get_active_routes());
}

void province_game_data::add_active_route(const route *route)
{
	this->active_routes.push_back(route);

	emit active_routes_changed();
}

void province_game_data::remove_active_route(const route *route)
{
	std::erase(this->active_routes, route);

	emit active_routes_changed();
}

QCoro::Task<void> province_game_data::check_routes()
{
	for (const route *route : this->province->get_routes()) {
		co_await route->get_game_data()->check_active();
	}
}

centesimal_int province_game_data::get_fortification_level() const
{
	centesimal_int fortification_level;

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		if (holding_site->get_game_data()->get_owner() != this->get_owner()) {
			//only holdings owned by the province's owner count for its fortification level
			continue;
		}

		const centesimal_int &holding_fortification_level = holding_site->get_game_data()->get_construction_level(holding_defines::get()->get_fortification_construction_type());
		if (holding_fortification_level > fortification_level) {
			fortification_level = holding_fortification_level;
		}
	}

	return fortification_level;
}

int province_game_data::get_fortification_level_int() const
{
	return this->get_fortification_level().to_int();
}

int province_game_data::get_fortification_defense() const
{
	int fortification_defense_modifier = this->get_fortification_defense_modifier();
	if (this->get_owner() != nullptr) {
		fortification_defense_modifier += this->get_owner()->get_military()->get_fortification_defense_modifier();
	}

	return std::max((this->get_fortification_level() * (100 + fortification_defense_modifier) / 100).to_int(), 0);
}

void province_game_data::change_fortification_defense_modifier(const int change)
{
	if (change == 0) {
		return;
	}

	this->fortification_defense_modifier += change;
}

const std::vector<QPoint> &province_game_data::get_resource_tiles() const
{
	return this->province->get_map_data()->get_resource_tiles();
}

const std::vector<const site *> &province_game_data::get_sites() const
{
	return this->province->get_map_data()->get_sites();
}

const std::vector<const site *> &province_game_data::get_holding_sites() const
{
	return this->province->get_map_data()->get_holding_sites();
}

std::vector<const domain *> province_game_data::get_holding_domains() const
{
	std::vector<const domain *> holding_domains;

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		const domain *holding_owner = holding_site->get_game_data()->get_owner();
		if (holding_owner == nullptr) {
			continue;
		}

		if (vector::contains(holding_domains, holding_owner)) {
			continue;
		}

		holding_domains.push_back(holding_owner);
	}

	return holding_domains;
}

QVariantList province_game_data::get_features_qvariant_list() const
{
	return archimedes::container::to_qvariant_list(this->get_features());
}

bool province_game_data::can_have_feature(const province_feature *feature) const
{
	if (!this->province->can_have_feature(feature)) {
		return false;
	}

	if (feature->get_conditions() != nullptr && !feature->get_conditions()->check(this->province)) {
		return false;
	}

	return true;
}

QCoro::Task<void> province_game_data::add_feature(const province_feature *feature)
{
	assert_throw(!this->has_feature(feature));

	this->features.insert(feature);

	if (feature->get_modifier() != nullptr) {
		co_await feature->get_modifier()->apply(this->province);
	}

	if (feature->get_domain_modifier() != nullptr && this->get_owner() != nullptr) {
		co_await feature->get_domain_modifier()->apply(this->get_owner());
	}

	if (game::get()->is_running()) {
		emit features_changed();
	}
}

QCoro::Task<void> province_game_data::remove_feature(const province_feature *feature)
{
	assert_throw(this->has_feature(feature));

	this->features.erase(feature);

	if (feature->get_modifier() != nullptr) {
		co_await feature->get_modifier()->remove(this->province);
	}

	if (feature->get_domain_modifier() != nullptr && this->get_owner() != nullptr) {
		co_await feature->get_domain_modifier()->remove(this->get_owner());
	}

	if (game::get()->is_running()) {
		emit features_changed();
	}
}

QCoro::Task<void> province_game_data::check_features()
{
	//remove features that this province can no longer have
	const data_entry_set<province_feature> features = this->get_features();
	for (const province_feature *feature : features) {
		if (!this->can_have_feature(feature)) {
			co_await this->remove_feature(feature);
		}
	}

	//add features that this province can now have
	for (const province_feature *feature : this->province->get_features()) {
		if (!this->has_feature(feature) && this->can_have_feature(feature)) {
			co_await this->add_feature(feature);
		}
	}
}

const QColor &province_game_data::get_map_color() const
{
	if (this->get_owner() != nullptr) {
		return this->get_owner()->get_diplomacy()->get_diplomatic_map_color();
	}

	if (this->province->is_water_zone()) {
		return defines::get()->get_ocean_color();
	} else {
		return defines::get()->get_map_blank_color();
	}
}

QColor province_game_data::get_technology_map_color() const
{
	if (this->province->is_water_zone()) {
		return this->get_map_color();
	}

	const int province_technology_count = static_cast<int>(this->get_technologies().size());
	const int total_technology_count = static_cast<int>(technology::get_all().size());
	const QColor &min_technology_color = defines::get()->get_map_blank_color();
	static const QColor max_technology_color(Qt::darkBlue);

	assert_throw(min_technology_color.red() >= max_technology_color.red());
	assert_throw(min_technology_color.green() >= max_technology_color.green());
	assert_throw(min_technology_color.blue() >= max_technology_color.blue());

	QColor province_color;
	province_color.setRed(max_technology_color.red() + (min_technology_color.red() - max_technology_color.red()) * (total_technology_count - province_technology_count) / total_technology_count);
	province_color.setGreen(max_technology_color.green() + (min_technology_color.green() - max_technology_color.green()) * (total_technology_count - province_technology_count) / total_technology_count);
	province_color.setBlue(max_technology_color.blue() + (min_technology_color.blue() - max_technology_color.blue()) * (total_technology_count - province_technology_count) / total_technology_count);
	return province_color;
}

const QColor &province_game_data::get_minimap_color() const
{
	if (!game::get()->get_player_domain()->get_game_data()->is_province_explored(this->province)) {
		return defines::get()->get_unexplored_terrain()->get_color();
	}

	if (this->province->is_water_zone()) {
		return defines::get()->get_minimap_ocean_color();
	}

	const domain *domain = this->get_owner();
	if (domain != nullptr) {
		return domain->get_diplomacy()->get_diplomatic_map_color();
	}

	return defines::get()->get_map_blank_color();
}

void province_game_data::check_potential_text_rect(const QRect &rect, const QSize &label_size, QRect &best_rect, int64_t &best_score, int64_t &best_centroid_distance) const
{
	const int64_t label_width = label_size.width();
	const int64_t label_height = label_size.height();

	const int64_t fit_score = std::min(static_cast<int64_t>(rect.width()) * label_height, static_cast<int64_t>(rect.height()) * label_width);

	const int64_t comfortable_score = label_width * label_height * 150 / 100;
	const int64_t score = std::min(fit_score, comfortable_score);

	if (score < best_score) {
		return;
	}

	const QPoint &territory_centroid = this->get_territory_centroid();

	const int placed_width = std::min(rect.width(), label_size.width());
	const int placed_height = std::min(rect.height(), label_size.height());

	static constexpr int extra_clearance = 4;
	const int clearance_x = std::min((rect.width() - placed_width) / 2, extra_clearance);
	const int clearance_y = std::min((rect.height() - placed_height) / 2, extra_clearance);
	const QRect placement_area = rect.adjusted(clearance_x, clearance_y, -clearance_x, -clearance_y);

	const int placed_left = std::clamp(territory_centroid.x() - placed_width / 2, placement_area.left(), placement_area.right() - placed_width + 1);
	const int placed_top = std::clamp(territory_centroid.y() - placed_height / 2, placement_area.top(), placement_area.bottom() - placed_height + 1);
	const QRect placed_rect(placed_left, placed_top, placed_width, placed_height);

	const int64_t centroid_distance = point::square_distance_to(placed_rect.center(), territory_centroid);

	if (score > best_score || (score == best_score && centroid_distance < best_centroid_distance)) {
		best_score = score;
		best_centroid_distance = centroid_distance;
		best_rect = placed_rect;
	}
}

void province_game_data::calculate_text_rect()
{
	const map *map = map::get();

	QRect best_rect;
	int64_t best_score = -1;
	int64_t best_centroid_distance = std::numeric_limits<int64_t>::max();

	const QRect &territory_rect = this->get_territory_rect();
	const int territory_tile_width = territory_rect.width();

	std::vector<int> heights(territory_tile_width, 0);
	std::vector<int> column_index_stack;
	column_index_stack.reserve(territory_tile_width + 1);

	static constexpr int font_pixel_size = 8;
	static constexpr int text_line_pixel_height = 10;
	static constexpr int label_icon_row_pixel_height = 8 + 2;
	QSize label_tile_size = QSize(static_cast<int>(this->get_current_cultural_name_qstring().size()) * font_pixel_size * 60 / 100, text_line_pixel_height + label_icon_row_pixel_height) / province_defines::get()->get_province_map_tile_scale();

	static constexpr int site_icon_area_pixel_size = 8 + 2;
	const int tile_scale = province_defines::get()->get_province_map_tile_scale();
	const int site_icon_tile_radius = (site_icon_area_pixel_size / 2 + tile_scale - 1) / tile_scale;
	label_tile_size += QSize(2 * site_icon_tile_radius, 2 * site_icon_tile_radius);
	const size_t province_index = this->province->get_index();

	std::vector<bool> site_tiles;
	site_tiles.resize(static_cast<size_t>(territory_rect.width()) * static_cast<size_t>(territory_rect.height()), false);
	for (const site *site : this->province->get_map_data()->get_sites()) {
		const QPoint &site_pos = site->get_map_data()->get_tile_pos();
		if (territory_rect.contains(site_pos)) {
			const QPoint relative_site_pos = site_pos - territory_rect.topLeft();
			site_tiles[point::to_index(relative_site_pos, territory_rect.width())] = true;
		}
	}

	for (int y = territory_rect.top(); y <= territory_rect.bottom(); ++y) {
		for (int i = 0; i < territory_tile_width; ++i) {
			const int x = territory_rect.left() + i;
			const QPoint tile_pos(x, y);
			const QPoint relative_tile_pos = tile_pos - territory_rect.topLeft();

			const bool tile_usable = map->get_tile(tile_pos)->get_province_index() == province_index && !site_tiles[point::to_index(relative_tile_pos, territory_rect.width())];

			heights[i] = tile_usable ? heights[i] + 1 : 0;
		}

		column_index_stack.clear();

		for (int i = 0; i <= territory_tile_width; ++i) {
			const int current_height = i < territory_tile_width ? heights[i] : 0;

			while (!column_index_stack.empty() && heights[column_index_stack.back()] >= current_height) {
				const int rect_height = heights[column_index_stack.back()];
				column_index_stack.pop_back();

				if (rect_height == 0) {
					continue;
				}

				const int left = column_index_stack.empty() ? 0 : column_index_stack.back() + 1;
				const int rect_width = i - left;

				const QRect rect(territory_rect.left() + left, y - rect_height + 1, rect_width, rect_height);
				this->check_potential_text_rect(rect, label_tile_size, best_rect, best_score, best_centroid_distance);
			}

			column_index_stack.push_back(i);
		}
	}

	if (!best_rect.isNull()) {
		this->text_rect = best_rect;
	} else {
		this->text_rect = QRect(this->get_center_tile_pos(), QSize(1, 1));
	}

	emit text_rect_changed();
}

void province_game_data::change_holding_count(const int change)
{
	if (change == 0) {
		return;
	}

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		holding_site->get_game_data()->change_population_capacity_level(-this->get_population_capacity_level_for_holding_level(holding_site->get_game_data()->get_holding_level()));
		holding_site->get_game_data()->change_free_food_consumption(-this->get_free_food_consumption_for_holding_level(holding_site->get_game_data()->get_holding_level()));
	}

	this->holding_count += change;

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		holding_site->get_game_data()->change_population_capacity_level(this->get_population_capacity_level_for_holding_level(holding_site->get_game_data()->get_holding_level()));
		holding_site->get_game_data()->change_free_food_consumption(this->get_free_food_consumption_for_holding_level(holding_site->get_game_data()->get_holding_level()));
	}
}

std::vector<const site *> province_game_data::get_visible_sites() const
{
	std::vector<const site *> visible_sites = this->province->get_map_data()->get_sites();

	std::erase_if(visible_sites, [](const site *site) {
		if (site->get_type() == site_type::holding) {
			return false;
		}

		return !site->get_game_data()->is_built();
	});

	std::sort(visible_sites.begin(), visible_sites.end(), [](const site *lhs, const site *rhs) {
		if (lhs->get_game_data()->is_provincial_capital() != rhs->get_game_data()->is_provincial_capital()) {
			return lhs->get_game_data()->is_provincial_capital();
		}

		if (lhs->get_game_data()->is_used() != rhs->get_game_data()->is_used()) {
			return lhs->get_game_data()->is_used();
		}

		if (lhs->get_type() != rhs->get_type()) {
			return lhs->get_type() < rhs->get_type();
		}

		return lhs->get_identifier() < rhs->get_identifier();
	});

	return visible_sites;
}

QVariantList province_game_data::get_visible_sites_qvariant_list() const
{
	return container::to_qvariant_list(this->get_visible_sites());
}

QVariantList province_game_data::get_ruin_sites_qvariant_list() const
{
	std::vector<const site *> ruin_sites;

	for (const site *site : this->province->get_map_data()->get_sites()) {
		if (site->get_game_data()->is_ruin()) {
			ruin_sites.push_back(site);
		}
	}

	return container::to_qvariant_list(ruin_sites);
}

void province_game_data::change_total_holding_level(const centesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const centesimal_int old_total_holding_level = this->get_total_holding_level();

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		holding_site->get_game_data()->change_population_capacity_level(-this->get_population_capacity_level_for_holding_level(holding_site->get_game_data()->get_holding_level()));
		holding_site->get_game_data()->change_free_food_consumption(-this->get_free_food_consumption_for_holding_level(holding_site->get_game_data()->get_holding_level()));
	}

	this->total_holding_level += change;

	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		holding_site->get_game_data()->change_population_capacity_level(this->get_population_capacity_level_for_holding_level(holding_site->get_game_data()->get_holding_level()));
		holding_site->get_game_data()->change_free_food_consumption(this->get_free_food_consumption_for_holding_level(holding_site->get_game_data()->get_holding_level()));
	}
}

const centesimal_int &province_game_data::get_domain_skill_total_holding_level(const domain_skill *domain_skill) const
{
	static const centesimal_int zero;
	return archimedes::map::get_or_default(this->domain_skill_total_holding_levels, domain_skill, zero);
}

void province_game_data::change_domain_skill_total_holding_level(const domain_skill *domain_skill, const centesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const centesimal_int &new_value = (this->domain_skill_total_holding_levels[domain_skill] += change);

	if (new_value == 0) {
		this->domain_skill_total_holding_levels.erase(domain_skill);
	}


	for (const site *holding_site : this->get_holding_sites()) {
		if (!holding_site->get_game_data()->is_built()) {
			continue;
		}

		if (holding_site->get_game_data()->get_holding_type()->get_domain_skill() != domain_skill) {
			continue;
		}

		holding_site->get_game_data()->update_weighted_holding_level();
	}
}

decimillesimal_int province_game_data::get_population_capacity_level_for_holding_level(const int population_capacity_level, const centesimal_int &holding_level) const
{
	const decimillesimal_int divisor = decimillesimal_int::max(decimillesimal_int::max(decimillesimal_int(this->get_total_holding_level()), this->get_holding_count()), 1);
	assert_throw(divisor > 0);

	return decimillesimal_int(population_capacity_level) * centesimal_int::max(holding_level, 1) / divisor;
}

decimillesimal_int province_game_data::get_population_capacity_level_for_holding_level(const centesimal_int &holding_level) const
{
	return this->get_population_capacity_level_for_holding_level(std::max(province_defines::get()->get_province_population_capacity_level_per_level() * this->get_level(), 1), holding_level);
}

decimillesimal_int province_game_data::get_free_food_consumption_for_holding_level(const centesimal_int &holding_level) const
{
	//use a similar formular for calculating free food consumption as for calculating population capacity
	return this->get_population_capacity_level_for_holding_level(province_defines::get()->get_free_food_consumption_per_province(), holding_level);
}

const resource_map<int> &province_game_data::get_resource_counts() const
{
	return this->province->get_map_data()->get_resource_counts();
}

QCoro::Task<void> province_game_data::change_site_feature_count(const site_feature *feature, const int change)
{
	if (change == 0) {
		co_return;
	}

	const int new_value = (this->site_feature_counts[feature] += change);

	if (new_value == 0) {
		this->site_feature_counts.erase(feature);
	}

	const int old_value = new_value - change;
	const bool had_feature = old_value > 0;
	const bool has_feature = new_value > 0;

	if (!had_feature && has_feature && feature->get_discovery_technology() != nullptr) {
		for (const domain *domain : game::get()->get_domains()) {
			domain_game_data *domain_game_data = domain->get_game_data();
			domain_technology *domain_technology = domain->get_technology();

			if (!domain_game_data->is_province_explored(this->province)) {
				continue;
			}

			if (domain_technology->can_gain_technology(feature->get_discovery_technology())) {
				co_await domain_technology->add_technology(feature->get_discovery_technology());

				if (game::get()->is_running()) {
					emit domain_technology->technology_researched(feature->get_discovery_technology());
				}
			}
		}

		//do this after, so that the technology_researched signal above will still be emitted if this happens to be the capital province of a domain that is getting the technology this way
		if (this->can_gain_technology(feature->get_discovery_technology())) {
			co_await this->add_technology(feature->get_discovery_technology());
		}
	}
}

//the province resource counts, with the resources already applied removed from them
data_entry_map<site_feature, int> province_game_data::get_available_resource_counts() const
{
	data_entry_map<site_feature, int> resource_counts = this->province->get_resource_counts();
	if (resource_counts.empty()) {
		return resource_counts;
	}

	//remove the already-existing resource sites from the counts
	for (const auto &[resource, count] : this->get_site_feature_counts()) {
		resource_counts[resource] -= count;
	}

	return resource_counts;
}

const terrain_type *province_game_data::get_terrain() const
{
	return this->province->get_map_data()->get_terrain();
}

bool province_game_data::produces_commodity(const commodity *commodity) const
{
	for (const site *site : this->province->get_map_data()->get_holding_sites()) {
		if (!site->get_game_data()->is_built()) {
			continue;
		}

		if (site->get_game_data()->produces_commodity(commodity)) {
			return true;
		}
	}

	return false;
}

QVariantList province_game_data::get_technologies_qvariant_list() const
{
	return container::to_qvariant_list(this->get_technologies());
}

QCoro::Task<void> province_game_data::add_technology(const technology *technology)
{
	if (this->has_technology(technology)) {
		co_return;
	}

	this->technologies.insert(technology);

	co_await this->on_technology_gained(technology, 1);

	for (const site *holding_site : this->get_holding_sites()) {
		if (holding_site->get_game_data()->is_capital()) {
			co_await holding_site->get_game_data()->get_owner()->get_technology()->on_technology_added(technology);
		}
	}

	if (technology->get_discovery_event() != nullptr) {
		//ensure that a technology's discovery event is in the list of fired events if someone has that technology
		game::get()->add_fired_event(technology->get_discovery_event());
	}

	//check if any discoveries can now be triggered, if they required this technology
	bool leads_to_discovery = false;
	for (const metternich::technology *requiring_technology : technology->get_leads_to()) {
		if (requiring_technology->is_discovery()) {
			leads_to_discovery = true;
			break;
		}
	}

	if (leads_to_discovery) {
		const data_entry_map<site_feature, int> site_feature_counts = this->get_site_feature_counts();
		for (const auto &[site_feature, count] : site_feature_counts) {
			if (site_feature->get_discovery_technology() == nullptr) {
				continue;
			}

			if (this->can_gain_technology(site_feature->get_discovery_technology())) {
				co_await this->add_technology(site_feature->get_discovery_technology());
			}
		}
	}

	if (game::get()->is_running()) {
		emit technologies_changed();

		emit map_mode_image_changed(QString::fromUtf8(magic_enum::enum_name(province_map_mode::technology)));
	}
}

QCoro::Task<void> province_game_data::add_technology_with_prerequisites(const technology *technology)
{
	co_await this->add_technology(technology);

	for (const metternich::technology *prerequisite : technology->get_prerequisites()) {
		co_await this->add_technology_with_prerequisites(prerequisite);
	}
}

QCoro::Task<void> province_game_data::remove_technology(const technology *technology)
{
	assert_throw(technology != nullptr);

	if (!this->has_technology(technology)) {
		co_return;
	}

	this->technologies.erase(technology);

	co_await this->on_technology_gained(technology, -1);

	for (const site *holding_site : this->get_holding_sites()) {
		if (holding_site->get_game_data()->is_capital()) {
			co_await holding_site->get_game_data()->get_owner()->get_technology()->on_technology_lost(technology);
		}
	}

	//remove any technologies requiring this one as well
	for (const metternich::technology *requiring_technology : technology->get_leads_to()) {
		co_await this->remove_technology(requiring_technology);
	}

	if (game::get()->is_running()) {
		emit technologies_changed();

		emit map_mode_image_changed(QString::fromUtf8(magic_enum::enum_name(province_map_mode::technology)));
	}
}

bool province_game_data::can_have_technology(const technology *technology) const
{
	assert_throw(technology != nullptr);

	if (!technology->get_cultures().empty() || !technology->get_cultural_groups().empty() || !technology->get_religions().empty() || !technology->get_religious_groups().empty()) {
		for (const site *holding_site : this->get_holding_sites()) {
			const site_game_data *holding_game_data = holding_site->get_game_data();

			if (!holding_game_data->is_built()) {
				continue;
			}

			const metternich::culture *holding_culture = holding_game_data->get_culture();
			const metternich::culture *holding_owner_culture = holding_game_data->get_owner()->get_game_data()->get_culture();

			if (technology->get_cultures().contains(holding_culture) || technology->get_cultures().contains(holding_owner_culture)) {
				return true;
			}

			for (const cultural_group *cultural_group : technology->get_cultural_groups()) {
				if (holding_culture->is_part_of_group(cultural_group) || holding_owner_culture->is_part_of_group(cultural_group)) {
					return true;
				}
			}

			const metternich::religion *holding_religion = holding_game_data->get_religion();
			const metternich::religion *holding_owner_religion = holding_game_data->get_owner()->get_game_data()->get_religion();

			if (technology->get_religions().contains(holding_religion) || technology->get_religions().contains(holding_owner_religion)) {
				return true;
			}

			if (vector::contains(technology->get_religious_groups(), holding_religion->get_group()) || vector::contains(technology->get_religious_groups(), holding_owner_religion->get_group())) {
				return true;
			}
		}

		return false;
	}

	return true;
}

bool province_game_data::can_gain_technology(const technology *technology) const
{
	assert_throw(technology != nullptr);

	if (this->has_technology(technology)) {
		return false;
	}

	for (const metternich::technology *prerequisite : technology->get_prerequisites()) {
		if (!this->has_technology(prerequisite)) {
			return false;
		}
	}

	return this->can_have_technology(technology);
}

QCoro::Task<void> province_game_data::on_technology_gained(const technology *technology, const int multiplier)
{
	if (technology->get_modifier() != nullptr) {
		co_await technology->get_modifier()->apply(this->province, multiplier);
	}
}

centesimal_int province_game_data::get_extra_technology(const technology *technology) const
{
	centesimal_int extra_technology;

	if (!this->has_technology(technology)) {
		return extra_technology;
	}

	//check technologies which have this one as their prerequisite
	for (const metternich::technology *requiring_technology : technology->get_leads_to()) {
		if (!this->has_technology(requiring_technology)) {
			continue;
		}

		extra_technology = centesimal_int::max(this->get_extra_technology(requiring_technology) + 1, extra_technology);
	}

	return extra_technology;
}

QCoro::Task<void> province_game_data::check_technologies()
{
	const technology_set technologies = this->get_technologies();

	for (const technology *technology : technologies) {
		if (!this->has_technology(technology)) {
			//the technology might already have been removed due to the removal of a prerequisite
			continue;
		}

		if (!this->can_have_technology(technology)) {
			co_await this->remove_technology(technology);
		}
	}
}

QCoro::Task<void> province_game_data::apply_modifier(const modifier<const metternich::province> *modifier, const int multiplier)
{
	assert_throw(modifier != nullptr);

	co_await modifier->apply(this->province, multiplier);
}

void province_game_data::add_population_unit(population_unit *population_unit)
{
	this->population_units.push_back(population_unit);

	if (game::get()->is_running()) {
		emit population_units_changed();
	}
}

void province_game_data::remove_population_unit(population_unit *population_unit)
{
	std::erase(this->population_units, population_unit);

	if (game::get()->is_running()) {
		emit population_units_changed();
	}
}

void province_game_data::clear_population_units()
{
	this->population_units.clear();
}

QCoro::Task<void> province_game_data::on_population_type_size_changed(const population_type *population_type, const int64_t change)
{
	if (population_type->get_province_modifier() != nullptr) {
		const int64_t new_population_type_size = this->get_population()->get_type_size(population_type);
		const int64_t old_population_type_size = new_population_type_size - change;
		const centesimal_int population_type_modifier_multiplier = this->get_population_type_modifier_multiplier(population_type);

		const decimillesimal_int old_multiplier = decimillesimal_int::min(decimillesimal_int(old_population_type_size) / population_type->get_base_modifier_population_size() * population_type_modifier_multiplier, decimillesimal_int(population_type->get_max_modifier_multiplier()));
		const decimillesimal_int new_multiplier = decimillesimal_int::min(decimillesimal_int(new_population_type_size) / population_type->get_base_modifier_population_size() * population_type_modifier_multiplier, decimillesimal_int(population_type->get_max_modifier_multiplier()));

		co_await population_type->get_province_modifier()->apply(this->province,  -old_multiplier);
		co_await population_type->get_province_modifier()->apply(this->province, new_multiplier);
	}
}

QCoro::Task<void> province_game_data::on_average_militancy_changed(const decimillesimal_int &old_average_militancy, const decimillesimal_int &new_average_militancy)
{
	const int old_loyalty_modifier = province_game_data::get_average_militancy_province_loyalty_modifier(old_average_militancy);
	const int new_loyalty_modifier = province_game_data::get_average_militancy_province_loyalty_modifier(new_average_militancy);
	co_await this->change_province_loyalty(new_loyalty_modifier - old_loyalty_modifier);
}

void province_game_data::on_population_capacity_modifier_changed(const centesimal_int &old_value, const centesimal_int &new_value)
{
	const centesimal_int change = new_value - old_value;

	for (const site *site : this->get_sites()) {
		site->get_game_data()->change_population_capacity_modifier(change);
	}
}

const centesimal_int &province_game_data::get_population_type_modifier_multiplier(const population_type *population_type) const
{
	static const centesimal_int one(1);
	return archimedes::map::get_or_default(this->population_type_modifier_multipliers, population_type, one);
}

QCoro::Task<void> province_game_data::set_population_type_modifier_multiplier(const population_type *population_type, const centesimal_int &value)
{
	const centesimal_int old_value = this->get_population_type_modifier_multiplier(population_type);

	if (value == old_value) {
		co_return;
	}

	assert_throw(population_type->get_province_modifier() != nullptr);

	if (value == 1) {
		this->population_type_modifier_multipliers.erase(population_type);
	} else {
		this->population_type_modifier_multipliers[population_type] = value;
	}

	const int64_t population_type_size = this->get_population()->get_type_size(population_type);

	const decimillesimal_int old_multiplier = decimillesimal_int::min(decimillesimal_int(population_type_size) / population_type->get_base_modifier_population_size() * old_value, decimillesimal_int(population_type->get_max_modifier_multiplier()));
	const decimillesimal_int new_multiplier = decimillesimal_int::min(decimillesimal_int(population_type_size) / population_type->get_base_modifier_population_size() * value, decimillesimal_int(population_type->get_max_modifier_multiplier()));

	co_await population_type->get_province_modifier()->apply(this->province, -old_multiplier);
	co_await population_type->get_province_modifier()->apply(this->province, new_multiplier);
}

void province_game_data::on_employment_capacity_modifier_changed(const employment_capacity_type *capacity_type)
{
	//recalculate the affected employment capacity for holdings in this province
	for (const site *site : this->get_holding_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		site->get_game_data()->calculate_employment_capacity(capacity_type);
	}
}

QVariantList province_game_data::get_military_units_qvariant_list() const
{
	return container::to_qvariant_list(this->get_military_units());
}

std::vector<military_unit *> province_game_data::get_domain_military_units(const domain *domain) const
{
	std::vector<military_unit *> domain_military_units = this->get_military_units();

	std::erase_if(domain_military_units, [domain](const military_unit *military_unit) {
		return military_unit->get_owner() != domain;
	});

	return domain_military_units;
}

QVariantList province_game_data::get_domain_military_units_qvariant_list(const domain *domain) const
{
	return container::to_qvariant_list(this->get_domain_military_units(domain));
}

void province_game_data::add_military_unit(military_unit *military_unit, const bool update_count)
{
	this->military_units.push_back(military_unit);

	if (update_count && !military_unit->is_moving()) {
		this->change_military_unit_category_count(military_unit->get_category(), 1);
	}

	if (game::get()->is_running()) {
		emit military_units_changed();
	}
}

void province_game_data::remove_military_unit(military_unit *military_unit)
{
	std::erase(this->military_units, military_unit);

	if (!military_unit->is_moving()) {
		this->change_military_unit_category_count(military_unit->get_category(), -1);
	}

	if (game::get()->is_running()) {
		emit military_units_changed();
	}
}

void province_game_data::clear_military_units()
{
	this->military_units.clear();
	this->military_unit_category_counts.clear();
}

QVariantList province_game_data::get_military_unit_category_counts_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->military_unit_category_counts);
}

int province_game_data::get_military_unit_category_count(const metternich::military_unit_category category) const
{
	return archimedes::map::get_or_default(this->military_unit_category_counts, category);
}

void province_game_data::change_military_unit_category_count(const military_unit_category category, const int change)
{
	if (change == 0) {
		return;
	}

	const int count = (this->military_unit_category_counts[category] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->military_unit_category_counts.erase(category);
	}

	if (game::get()->is_running()) {
		emit military_unit_category_counts_changed();
	}
}

bool province_game_data::has_domain_military_unit(const domain *domain) const
{
	for (const military_unit *military_unit : this->get_military_units()) {
		if (military_unit->get_owner() == domain) {
			return true;
		}
	}

	return false;
}

QVariantList province_game_data::get_domain_military_unit_category_counts(metternich::domain *domain) const
{
	std::map<military_unit_category, int> counts;

	for (const military_unit *military_unit : this->get_domain_military_units(domain)) {
		if (!military_unit->is_moving()) {
			++counts[military_unit->get_category()];
		}
	}

	return archimedes::map::to_qvariant_list(counts);
}

int province_game_data::get_domain_military_unit_category_count(const metternich::military_unit_category category, metternich::domain *domain) const
{
	int count = 0;

	for (const military_unit *military_unit : this->get_military_units()) {
		if (military_unit->get_category() == category && military_unit->get_owner() == domain && !military_unit->is_moving()) {
			++count;
		}
	}

	return count;
}

const icon *province_game_data::get_military_unit_icon() const
{
	icon_map<int> icon_counts;

	for (const military_unit *military_unit : this->get_military_units()) {
		if (!military_unit->is_moving()) {
			++icon_counts[military_unit->get_icon()];
		}
	}

	const std::optional<const icon *> best_icon = archimedes::map::get_highest_value_key(icon_counts);
	assert_throw(best_icon.has_value() && best_icon.value() != nullptr);

	return best_icon.value();
}

const icon *province_game_data::get_military_unit_category_icon(const military_unit_category category) const
{
	icon_map<int> icon_counts;

	for (const military_unit *military_unit : this->military_units) {
		if (military_unit->get_category() != category) {
			continue;
		}

		++icon_counts[military_unit->get_icon()];
	}

	const std::optional<const icon *> best_icon = archimedes::map::get_highest_value_key(icon_counts);
	assert_throw(best_icon.has_value() && best_icon.value() != nullptr);

	return best_icon.value();
}

QString province_game_data::get_military_unit_category_name(const military_unit_category category) const
{
	std::map<QString, int> name_counts;

	for (const military_unit *military_unit : this->military_units) {
		if (military_unit->get_category() != category) {
			continue;
		}

		++name_counts[military_unit->get_type()->get_name_qstring()];
	}

	const std::optional<QString> best_name = archimedes::map::get_highest_value_key(name_counts);
	assert_throw(best_name.has_value() && !best_name.value().isEmpty());

	return best_name.value();
}

const icon *province_game_data::get_domain_military_unit_icon(metternich::domain *domain) const
{
	icon_map<int> icon_counts;

	for (const military_unit *military_unit : this->get_military_units()) {
		if (military_unit->get_owner() == domain && !military_unit->is_moving()) {
			++icon_counts[military_unit->get_icon()];
		}
	}

	const std::optional<const icon *> best_icon = archimedes::map::get_highest_value_key(icon_counts);
	assert_throw(best_icon.has_value() && best_icon.value() != nullptr);

	return best_icon.value();
}

QVariantList province_game_data::get_entering_armies_qvariant_list() const
{
	return container::to_qvariant_list(this->get_entering_armies());
}

const std::vector<military_unit_category> &province_game_data::get_recruitable_military_unit_categories() const
{
	static const std::vector<military_unit_category> recruitable_military_unit_categories{
		military_unit_category::light_infantry,
		military_unit_category::regular_infantry,
		military_unit_category::heavy_infantry,
		military_unit_category::mace_infantry,
		military_unit_category::blade_infantry,
		military_unit_category::spear_infantry,
		military_unit_category::bowmen,
		military_unit_category::light_cavalry,
		military_unit_category::heavy_cavalry,
		military_unit_category::spear_cavalry,
		military_unit_category::light_artillery,
		military_unit_category::heavy_artillery
	};

	return recruitable_military_unit_categories;
}

QVariantList province_game_data::get_recruitable_military_unit_categories_qvariant_list() const
{
	return container::to_qvariant_list(this->get_recruitable_military_unit_categories());
}

const military_unit_type_map<int> &province_game_data::get_military_unit_recruitment_counts() const
{
	return this->military_unit_recruitment_counts;
}

QVariantList province_game_data::get_military_unit_recruitment_counts_qvariant_list() const
{
	return container::to_qvariant_list(this->get_military_unit_recruitment_counts());
}

int province_game_data::get_military_unit_recruitment_count(const metternich::military_unit_type *military_unit_type) const
{
	return archimedes::map::get_or_default(this->military_unit_recruitment_counts, military_unit_type);
}

void province_game_data::change_military_unit_recruitment_count(const military_unit_type *military_unit_type, const int change, const bool change_input_storage)
{
	if (change == 0) {
		return;
	}

	const int count = (this->military_unit_recruitment_counts[military_unit_type] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->military_unit_recruitment_counts.erase(military_unit_type);
	}

	if (change_input_storage) {
		assert_throw(this->get_owner() != nullptr);

		const int old_count = count - change;
		const commodity_map<decimillesimal_int> old_commodity_costs = this->get_owner()->get_military()->get_military_unit_type_commodity_costs(military_unit_type, old_count);
		const commodity_map<decimillesimal_int> new_commodity_costs = this->get_owner()->get_military()->get_military_unit_type_commodity_costs(military_unit_type, count);

		for (const auto &[commodity, cost] : new_commodity_costs) {
			assert_throw(commodity->is_storable());

			const decimillesimal_int cost_change = cost - old_commodity_costs.find(commodity)->second;

			this->get_owner()->get_economy()->change_stored_commodity(commodity, -cost_change);
		}
	}

	if (game::get()->is_running()) {
		emit military_unit_recruitment_counts_changed();
	}
}

bool province_game_data::can_increase_military_unit_recruitment(const military_unit_type *military_unit_type) const
{
	if (this->get_owner() == nullptr) {
		return false;
	}

	if (this->get_owner()->get_military()->get_best_military_unit_category_type(military_unit_type->get_category()) != military_unit_type) {
		return false;
	}

	const int old_count = this->get_military_unit_recruitment_count(military_unit_type);
	const int new_count = old_count + 1;
	const commodity_map<decimillesimal_int> old_commodity_costs = this->get_owner()->get_military()->get_military_unit_type_commodity_costs(military_unit_type, old_count);
	const commodity_map<decimillesimal_int> new_commodity_costs = this->get_owner()->get_military()->get_military_unit_type_commodity_costs(military_unit_type, new_count);

	for (const auto &[commodity, cost] : new_commodity_costs) {
		assert_throw(commodity->is_storable());

		const decimillesimal_int cost_change = cost - old_commodity_costs.find(commodity)->second;

		if (this->get_owner()->get_economy()->get_stored_commodity(commodity) < cost_change) {
			return false;
		}
	}

	return true;
}

void province_game_data::increase_military_unit_recruitment(const military_unit_type *military_unit_type)
{
	try {
		assert_throw(this->can_increase_military_unit_recruitment(military_unit_type));

		this->change_military_unit_recruitment_count(military_unit_type, 1);
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error increasing recruitment of the \"{}\" military unit type for domain \"{}\" in province \"{}\".", military_unit_type->get_identifier(), this->get_owner()->get_identifier(), this->province->get_identifier())));
	}
}

bool province_game_data::can_decrease_military_unit_recruitment(const military_unit_type *military_unit_type) const
{
	if (this->get_military_unit_recruitment_count(military_unit_type) == 0) {
		return false;
	}

	return true;
}

void province_game_data::decrease_military_unit_recruitment(const military_unit_type *military_unit_type, const bool restore_inputs)
{
	try {
		assert_throw(this->can_decrease_military_unit_recruitment(military_unit_type));

		this->change_military_unit_recruitment_count(military_unit_type, -1, restore_inputs);
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error decreasing recruitment of the \"{}\" military unit type for domain \"{}\" in province \"{}\".", military_unit_type->get_identifier(), this->get_owner()->get_identifier(), this->province->get_identifier())));
	}
}

void province_game_data::clear_military_unit_recruitment_counts()
{
	this->military_unit_recruitment_counts.clear();
	emit military_unit_recruitment_counts_changed();
}

const std::vector<civilian_unit *> &province_game_data::get_civilian_units() const
{
	return this->civilian_units;
}

QVariantList province_game_data::get_civilian_units_qvariant_list() const
{
	return container::to_qvariant_list(this->get_civilian_units());
}

void province_game_data::add_civilian_unit(civilian_unit *civilian_unit)
{
	this->civilian_units.push_back(civilian_unit);

	emit civilian_units_changed();
}

void province_game_data::remove_civilian_unit(civilian_unit *civilian_unit)
{
	std::erase(this->civilian_units, civilian_unit);

	emit civilian_units_changed();
	emit tasks_changed();
}

void province_game_data::calculate_site_commodity_outputs()
{
	for (const site *site : this->get_sites()) {
		if (!site->is_holding() && site->get_type() != site_type::resource && site->get_type() != site_type::celestial_body) {
			continue;
		}

		site->get_game_data()->calculate_commodity_outputs();
	}
}

void province_game_data::calculate_site_commodity_output(const commodity *commodity)
{
	for (const site *site : this->get_sites()) {
		if (!site->is_holding() && site->get_type() != site_type::resource && site->get_type() != site_type::celestial_body) {
			continue;
		}

		if (!site->get_game_data()->produces_commodity(commodity) && !site->get_game_data()->get_base_commodity_outputs().contains(commodity)) {
			continue;
		}

		site->get_game_data()->calculate_commodity_outputs();
	}
}

const decimillesimal_int &province_game_data::get_local_commodity_output(const commodity *commodity) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->local_commodity_outputs, commodity, zero);
}

void province_game_data::change_local_commodity_output(const commodity *commodity, const decimillesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const decimillesimal_int &output = (this->local_commodity_outputs[commodity] += change);

	if (output == 0) {
		this->local_commodity_outputs.erase(commodity);
	}
}

void province_game_data::on_throughput_modifier_changed()
{
	this->calculate_site_commodity_outputs();
}

void province_game_data::on_commodity_throughput_modifier_changed(const commodity *commodity)
{
	this->calculate_site_commodity_output(commodity);
}

const std::map<int, int> &province_game_data::get_commodity_bonus_for_holding_threshold_map(const commodity *commodity) const
{
	static const std::map<int, int> empty_map;
	return archimedes::map::get_or_default(this->commodity_bonuses_for_holding_thresholds, commodity, empty_map);
}

int province_game_data::get_commodity_bonus_for_holding_threshold(const commodity *commodity, const int threshold) const
{
	const std::map<int, int> &threshold_map = this->get_commodity_bonus_for_holding_threshold_map(commodity);
	return archimedes::map::get_or_default(threshold_map, threshold);
}

void province_game_data::set_commodity_bonus_for_holding_threshold(const commodity *commodity, const int threshold, const int value)
{
	const int old_value = this->get_commodity_bonus_for_holding_threshold(commodity, threshold);

	if (value == old_value) {
		return;
	}

	if (value == 0) {
		this->commodity_bonuses_for_holding_thresholds[commodity].erase(threshold);

		if (this->commodity_bonuses_for_holding_thresholds[commodity].empty()) {
			this->commodity_bonuses_for_holding_thresholds.erase(commodity);
		}
	} else {
		this->commodity_bonuses_for_holding_thresholds[commodity][threshold] = value;
	}

	this->calculate_site_commodity_output(commodity);
}

int province_game_data::get_administrative_efficiency() const
{
	return 100 + this->get_administrative_efficiency_modifier() + (this->get_owner() != nullptr ? this->get_owner()->get_government()->get_administrative_efficiency_modifier() : 0);
}

void province_game_data::on_administrative_efficiency_modifier_changed(const int old_value, const int new_value)
{
	this->change_taxation_efficiency_modifier(new_value - old_value);

	emit administrative_efficiency_changed();
}

QString province_game_data::get_province_level_taxation_qstring() const
{
	if (this->get_province_level_taxation() == 0) {
		return QString();
	}

	return defines::get()->get_wealth_commodity()->value_to_qstring(this->get_province_level_taxation());
}

void province_game_data::update_province_level_taxation()
{
	if (this->get_owner() == nullptr) {
		return;
	}

	this->get_owner()->get_economy()->change_commodity_output(defines::get()->get_wealth_commodity(), -this->province_level_taxation);

	for (const auto &[taxing_holding, taxes] : this->taxes_by_holding) {
		taxing_holding->get_game_data()->change_base_commodity_output(defines::get()->get_wealth_commodity(), -taxes);
	}

	//update taxation from the province level
	this->province_level_taxation = decimillesimal_int(0);
	this->taxes_by_holding.clear();

	assert_throw(this->get_owner() != nullptr);

	const dice &taxation_dice = province_defines::get()->get_province_taxation_for_level(this->get_owner()->get_economy()->get_province_taxation_type(), this->get_level());
	const decimillesimal_int average_result = taxation_dice.get_average(defines::get()->get_domain_income_unit_value());

	if (average_result < 0) {
		//ignore negative results
		emit province_level_taxation_changed();
		return;
	}

	const decimillesimal_int income = average_result * this->get_taxation_efficiency() / 100;
	const decimillesimal_int taxed_income = this->process_taxable_target_income(income, this->get_level(), this->taxes_by_holding);

	this->province_level_taxation = taxed_income;

	this->get_owner()->get_economy()->change_commodity_output(defines::get()->get_wealth_commodity(), this->province_level_taxation);

	for (const auto &[taxing_holding, taxes] : this->taxes_by_holding) {
		taxing_holding->get_game_data()->change_base_commodity_output(defines::get()->get_wealth_commodity(), taxes);
	}

	emit province_level_taxation_changed();
}

decimillesimal_int province_game_data::process_taxable_target_income(const decimillesimal_int &income, const int target_level, site_map<decimillesimal_int> &taxes_by_holding) const
{
	const int income_in_domain_units = (income / defines::get()->get_domain_income_unit_value()).to_int();

	if (income_in_domain_units <= 0) {
		return income;
	}

	decimillesimal_int taxed_income = income;

	for (const metternich::site *holding : this->get_holding_sites()) {
		if (!holding->get_game_data()->is_built()) {
			continue;
		}

		const metternich::holding_type *holding_type = holding->get_game_data()->get_holding_type();
		if (!holding_type->can_tax()) {
			continue;
		}

		const dice &holding_taxation_dice = holding_type->get_taxation(holding->get_game_data()->get_weighted_holding_level().to_int() - target_level, income_in_domain_units);

		const decimillesimal_int holding_taxation = holding_taxation_dice.get_average(defines::get()->get_domain_income_unit_value());

		if (holding_taxation <= 0) {
			continue;
		}

		taxes_by_holding[holding] = holding_taxation;
		taxed_income -= holding_taxation;
	}

	taxed_income = decimillesimal_int::max(taxed_income, decimillesimal_int(0));

	return taxed_income;
}

QString province_game_data::get_tolls_qstring() const
{
	if (this->get_tolls() == 0) {
		return QString();
	}

	return defines::get()->get_wealth_commodity()->value_to_qstring(this->get_tolls());
}

void province_game_data::change_tolls(const decimillesimal_int &change)
{
	if (change == 0) {
		return;
	}

	this->tolls += change;

	if (this->get_owner() != nullptr) {
		this->get_owner()->get_economy()->change_commodity_output(defines::get()->get_wealth_commodity(), change);
	}

	if (game::get()->is_running()) {
		emit tolls_changed();
	}
}

int province_game_data::get_taxation_efficiency() const
{
	return 100 + this->get_taxation_efficiency_modifier() + (this->get_owner() != nullptr ? this->get_owner()->get_economy()->get_taxation_efficiency_modifier() : 0);
}

void province_game_data::change_taxation_efficiency_modifier(const int change)
{
	if (change == 0) {
		return;
	}

	this->taxation_efficiency_modifier += change;

	this->update_province_level_taxation();

	for (const domain *holding_domain : this->get_holding_domains()) {
		holding_domain->get_economy()->update_attribute_taxation();
	}

	emit taxation_efficiency_changed();
}

int province_game_data::get_trade_efficiency() const
{
	return 100 + this->get_trade_efficiency_modifier();
}

void province_game_data::on_trade_efficiency_modifier_about_to_change()
{
	for (const route *route : this->get_active_routes()) {
		if (route->is_trade_route()) {
			route->get_game_data()->apply_output(-1);
		}
	}
}

void province_game_data::on_trade_efficiency_modifier_changed(const int old_value, const int new_value)
{
	Q_UNUSED(old_value);
	Q_UNUSED(new_value);

	for (const route *route : this->get_active_routes()) {
		if (route->is_trade_route()) {
			route->get_game_data()->apply_output(1);
		}
	}

	emit trade_efficiency_changed();

	for (const site *holding_site : this->get_holding_sites()) {
		if (holding_site->get_game_data()->get_holding_type() != nullptr && holding_site->get_game_data()->get_holding_type()->is_economic()) {
			emit holding_site->get_game_data()->trade_efficiency_changed();
		}
	}
}

void province_game_data::on_trade_power_modifier_changed(const int old_value, const int new_value)
{
	const int change = new_value - old_value;

	for (const site *site : this->get_sites()) {
		site->get_game_data()->change_trade_power_modifier(change);
	}
}

int province_game_data::get_technology_category_spread_modifier(const technology_category *category) const
{
	return archimedes::map::get_or_default(this->technology_category_spread_modifiers, category);
}

int province_game_data::get_total_technology_category_spread_modifier(const technology_category *category) const
{
	return this->get_technology_category_spread_modifier(category) + (this->get_owner() != nullptr ? this->get_owner()->get_technology()->get_technology_category_spread_modifier(category) : 0);
}

decimillesimal_int province_game_data::get_movement_cost() const
{
	decimillesimal_int movement_cost = decimillesimal_int(this->get_terrain()->get_movement_cost());

	movement_cost *= 100;
	movement_cost /= std::max(100 + this->get_movement_speed_modifier(), 1);

	return decimillesimal_int::max(movement_cost, decimillesimal_int::from_value(1));
}

bool province_game_data::can_produce_commodity(const commodity *commodity) const
{
	assert_throw(commodity != nullptr);

	for (const QPoint &tile_pos : this->get_resource_tiles()) {
		const site *site = map::get()->get_tile_site(tile_pos);
		const metternich::resource *site_resource = site->get_game_data()->get_resource();
		const metternich::commodity *site_resource_commodity = site_resource->get_commodity();

		if (site_resource_commodity == commodity) {
			return true;
		}
	}

	return false;
}

bool province_game_data::can_potentially_do_task(const province_task_type task_type, const domain *domain) const
{
	switch (task_type) {
		case province_task_type::pathway_construction:
		{
			if (domain != this->get_owner()) {
				return false;
			}

			const metternich::pathway *pathway = this->get_buildable_pathway(false, false);
			return pathway != nullptr;
		}
		case province_task_type::exploration:
			return domain->get_game_data()->can_explore_province(this->province, false);
		default:
			break;
	}

	return false;
}

bool province_game_data::can_potentially_do_task(const int task_type, const domain *domain) const
{
	return this->can_potentially_do_task(static_cast<province_task_type>(task_type), domain);
}

bool province_game_data::can_do_task(const province_task_type task_type, const domain *domain, std::string &undoable_reason) const
{
	switch (task_type) {
		case province_task_type::pathway_construction:
		{
			if (domain != this->get_owner()) {
				return false;
			}

			const metternich::pathway *pathway = this->get_buildable_pathway(false, false);
			if (pathway == nullptr) {
				return false;
			}

			return this->can_build_pathway(pathway, true, true, &undoable_reason);
		}
		case province_task_type::exploration:
			return domain->get_game_data()->can_explore_province(this->province, true, &undoable_reason);
		default:
			break;
	}

	return false;
}

QString province_game_data::can_do_task(const int task_type, const domain *domain) const
{
	std::string undoable_reason;
	const bool can_do_task = this->can_do_task(static_cast<province_task_type>(task_type), domain, undoable_reason);

	if (!can_do_task) {
		assert_log(!undoable_reason.empty());
		return QString::fromStdString(undoable_reason);
	}

	return QString();
}

QCoro::Task<void> province_game_data::do_task_coro(const province_task_type task_type, const domain *domain)
{
	switch (task_type) {
		case province_task_type::pathway_construction:
		{
			const metternich::pathway *pathway = this->get_buildable_pathway(false, false);
			if (pathway == nullptr) {
				co_return;
			}

			co_await this->build_pathway_coro(pathway);
			break;
		}
		case province_task_type::exploration:
			domain->get_game_data()->explore_province(this->province);
			break;
		default:
			break;
	}

	emit tasks_changed();
}

QCoro::QmlTask province_game_data::do_task(const int task_type, const domain *domain)
{
	return this->do_task_coro(static_cast<province_task_type>(task_type), domain);
}

bool province_game_data::is_task_underway(const province_task_type task_type, const domain *domain) const
{
	switch (task_type) {
		case province_task_type::pathway_construction:
			if (domain != this->get_owner()) {
				return false;
			}

			return this->get_under_construction_pathway() != nullptr;
		case province_task_type::exploration:
		{
			for (const civilian_unit *civilian_unit : this->get_civilian_units()) {
				if (civilian_unit->is_exploring() && civilian_unit->get_owner() == domain) {
					return true;
				}
			}
			return false;
		}
		default:
			break;
	}

	return false;
}

bool province_game_data::is_task_underway(const int task_type, const domain *domain) const
{
	return this->is_task_underway(static_cast<province_task_type>(task_type), domain);
}

QCoro::Task<void> province_game_data::cancel_task_coro(const province_task_type task_type, const domain *domain)
{
	switch (task_type) {
		case province_task_type::pathway_construction:
			co_await this->cancel_pathway_construction_coro();
			break;
		case province_task_type::exploration:
			for (civilian_unit *civilian_unit : this->get_civilian_units()) {
				if (civilian_unit->is_exploring() && civilian_unit->get_owner() == domain) {
					co_await civilian_unit->cancel_work(false);
					break;
				}
			}
			break;
		default:
			break;
	}

	emit tasks_changed();
}

QCoro::QmlTask province_game_data::cancel_task(const int task_type, const domain *domain)
{
	return this->cancel_task_coro(static_cast<province_task_type>(task_type), domain);
}

const icon *province_game_data::get_task_icon(const province_task_type task_type) const
{
	switch (task_type) {
		case province_task_type::pathway_construction:
		{
			const metternich::pathway *pathway = this->get_buildable_pathway(false, false);
			if (pathway != nullptr) {
				return pathway->get_icon();
			}
			break;
		}
		case province_task_type::exploration:
			return defines::get()->get_exploration_icon();
		default:
			break;
	}

	return nullptr;
}

const icon *province_game_data::get_task_icon(const int task_type) const
{
	return this->get_task_icon(static_cast<province_task_type>(task_type));
}

std::string province_game_data::get_task_string(const province_task_type task_type) const
{
	switch (task_type) {
		case province_task_type::pathway_construction:
		{
			const metternich::pathway *pathway = this->get_buildable_pathway(false, false);
			if (pathway != nullptr) {
				return std::format("Build {}\t\t{}\t\t{}", pathway->get_name(), pathway->get_commodity_costs_string_for_province(this->province, true), pathway->get_modifier_string(this->province, true));
			}
			break;
		}
		case province_task_type::exploration:
			return "Explore";
		default:
			break;
	}

	return std::string();
}

QString province_game_data::get_task_string(const int task_type) const
{
	return QString::fromStdString(this->get_task_string(static_cast<province_task_type>(task_type)));
}

std::string province_game_data::get_task_cancellation_string(const province_task_type task_type) const
{
	switch (task_type) {
		case province_task_type::pathway_construction:
		{
			if (this->get_under_construction_pathway() != nullptr) {
				return std::format("Cancel {} construction", this->get_under_construction_pathway()->get_name());
			}
			break;
		}
		case province_task_type::exploration:
			return "Cancel Exploration";
		default:
			break;
	}

	return std::string();
}

QString province_game_data::get_task_cancellation_string(const int task_type) const
{
	return QString::fromStdString(this->get_task_cancellation_string(static_cast<province_task_type>(task_type)));
}

}

#include "moc_province_game_data.cpp"
