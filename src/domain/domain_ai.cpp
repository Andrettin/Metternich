#include "metternich.h"

#include "domain/domain_ai.h"

#include "database/defines.h"
#include "database/gsml_data.h"
#include "database/gsml_property.h"
#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/domain_military.h"
#include "domain/institution.h"
#include "domain/institution_type.h"
#include "domain/journal_entry.h"
#include "domain/law.h"
#include "domain/law_group.h"
#include "domain/office.h"
#include "game/decision.h"
#include "infrastructure/building_slot.h"
#include "infrastructure/building_type.h"
#include "infrastructure/building_type_container.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "script/factor.h"
#include "technology/technology.h"
#include "unit/military_unit.h"
#include "util/assert_util.h"
#include "util/map_util.h"
#include "util/vector_util.h"
#include "util/vector_random_util.h"

namespace metternich {

domain_ai::domain_ai(const metternich::domain *domain) : domain(domain)
{
}

domain_ai::~domain_ai()
{
}

void domain_ai::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();

	throw std::runtime_error(std::format("Invalid domain AI property: \"{}\".", key));
}

void domain_ai::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "building_desire_modifiers") {
		scope.to_map(this->building_desire_modifiers);
	} else if (tag == "holding_building_desire_modifiers") {
		scope.to_map(this->holding_building_desire_modifiers);
	} else {
		throw std::runtime_error(std::format("Invalid domain AI scope: \"{}\".", tag));
	}
}

gsml_data domain_ai::to_gsml_data() const
{
	gsml_data data("ai");

	if (!this->building_desire_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->building_desire_modifiers, "building_desire_modifiers"));
	}

	if (!this->holding_building_desire_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->holding_building_desire_modifiers, "holding_building_desire_modifiers"));
	}

	return data;
}

domain_game_data *domain_ai::get_game_data() const
{
	return this->domain->get_game_data();
}

QCoro::Task<void> domain_ai::do_turn()
{
	assert_throw(this->get_game_data()->is_ai());

	this->appoint_office_holders();
	this->appoint_institutions();

	for (const province *province : this->get_game_data()->get_provinces()) {
		province->get_game_data()->do_ai_turn();
	}

	for (const qunique_ptr<military_unit> &military_unit : this->get_game_data()->get_military()->get_military_units()) {
		military_unit->do_ai_turn();
	}

	co_await this->do_construction();
	this->do_exploration();
	this->assign_trade_orders();

	this->enact_laws();
	co_await this->do_decisions();
}

const technology *domain_ai::get_research_choice(const data_entry_map<technology_category, const technology *> &research_choice_map) const
{
	assert_throw(this->get_game_data()->is_ai());

	std::vector<const technology *> preferred_technologies;

	int best_desire = 0;
	for (const auto &[category, technology] : research_choice_map) {
		int desire = 100 / (technology->get_total_prerequisite_depth() + 1);

		for (const journal_entry *journal_entry : this->get_game_data()->get_active_journal_entries()) {
			if (vector::contains(journal_entry->get_researched_technologies(), technology)) {
				desire += journal_entry::ai_technology_desire_modifier;
			}
		}

		assert_throw(desire > 0);

		if (desire > best_desire) {
			preferred_technologies.clear();
			best_desire = desire;
		}

		if (desire >= best_desire) {
			preferred_technologies.push_back(technology);
		}
	}

	assert_throw(!preferred_technologies.empty());

	const technology *chosen_technology = vector::get_random(preferred_technologies);
	return chosen_technology;
}

void domain_ai::appoint_office_holders()
{
	for (const office *office : this->domain->get_government()->get_available_offices()) {
		if (!office->is_appointable()) {
			continue;
		}

		if (this->domain->get_government()->get_office_holder(office) != nullptr) {
			continue;
		}

		if (this->domain->get_government()->get_appointed_office_holder(office) != nullptr) {
			continue;
		}

		const character *character = this->domain->get_government()->get_best_office_holder(office);
		if (character != nullptr) {
			this->domain->get_government()->set_appointed_office_holder(office, character);
		}
	}
}

void domain_ai::appoint_institutions()
{
	for (const institution *institution : institution::get_all()) {
		if (!this->domain->get_government()->can_appoint_institution(institution)) {
			continue;
		}

		const decimillesimal_int ai_chance = institution->calculate_ai_chance(this->domain);

		if (ai_chance <= 0) {
			continue;
		}

		const metternich::institution *current_appointed_institution = dynamic_cast<const metternich::institution *>(this->domain->get_government()->get_appointed_idea(institution->get_type()));
		const metternich::institution *current_institution = current_appointed_institution != nullptr ? current_appointed_institution : static_cast<const metternich::institution *>(this->domain->get_government()->get_idea(institution->get_type()));
		if (current_institution != nullptr && this->domain->get_government()->can_appoint_institution(current_institution)) {
			const decimillesimal_int current_institution_ai_chance = current_institution->calculate_ai_chance(this->domain);
			if (ai_chance <= current_institution_ai_chance) {
				continue;
			}
		}

		if (random::get()->generate(100ll * decimillesimal_int::divisor) >= ai_chance.get_value()) {
			continue;
		}

		this->domain->get_government()->appoint_institution(institution);
	}
}

QCoro::Task<void> domain_ai::do_construction()
{
	for (const province *province : this->get_game_data()->get_provinces()) {
		if (province->get_game_data()->get_under_construction_pathway() != nullptr) {
			continue;
		}

		const pathway *buildable_pathway = province->get_game_data()->get_buildable_pathway(true, true);
		if (buildable_pathway == nullptr) {
			continue;
		}

		co_await province->get_game_data()->build_pathway_coro(buildable_pathway);
	}

	std::vector<std::pair<building_slot *, const building_type *>> buildable_slots;
	for (const site *site : this->get_game_data()->get_sites()) {
		if (site->is_holding() && site->get_game_data()->is_built()) {
			for (const auto &building_slot : site->get_game_data()->get_building_slots()) {
				if (!building_slot->is_available()) {
					continue;
				}

				if (building_slot->get_under_construction_building() != nullptr) {
					continue;
				}

				const building_type *buildable_building = building_slot->get_buildable_building(true, true);
				if (buildable_building == nullptr) {
					continue;
				}

				buildable_slots.emplace_back(building_slot.get(), buildable_building);
			}
		}
	}

	while (!buildable_slots.empty()) {
		const auto [building_slot, buildable_building] = vector::take_random(buildable_slots);

		if (!building_slot->can_build_building(buildable_building, true, true)) {
			//the building could no longer be buildable due to previous constructions having exhausted required resources
			continue;
		}

		co_await building_slot->build_building_coro(buildable_building);
	}
}

void domain_ai::do_exploration()
{
	if (!defines::get()->is_exploration_enabled()) {
		return;
	}

	std::vector<const province *> explorable_provinces;

	for (const province *province : this->get_game_data()->get_accessible_provinces()) {
		if (this->get_game_data()->can_explore_province(province, true)) {
			explorable_provinces.push_back(province);
		}
	}

	while (!explorable_provinces.empty()) {
		const province *province = vector::take_random(explorable_provinces);

		if (!this->get_game_data()->can_explore_province(province, true)) {
			//the province could no longer be explorable due to previous explorations having exhausted required courtiers
			continue;
		}

		this->get_game_data()->explore_province(province);
	}
}

void domain_ai::assign_trade_orders()
{
	assert_throw(this->get_game_data()->is_ai());

	domain_economy *domain_economy = this->get_game_data()->get_economy();

	domain_economy->clear_bids();
	domain_economy->clear_offers();

	assert_throw(!this->get_game_data()->is_under_anarchy());

	for (const auto &[commodity, value] : domain_economy->get_stored_commodities()) {
		if (!domain_economy->can_trade_commodity(commodity)) {
			continue;
		}

		const int need = domain_economy->get_commodity_need(commodity);

		if (value > need) {
			domain_economy->set_offer(commodity, value);
		}
	}

	for (const commodity *commodity : domain_economy->get_tradeable_commodities()) {
		domain_economy->set_default_min_commodity_storage(commodity);
		domain_economy->set_default_max_commodity_storage(commodity);
	}
}

void domain_ai::enact_laws()
{
	for (const law *law : law::get_all()) {
		if (!this->domain->get_government()->can_enact_law(law)) {
			continue;
		}

		const decimillesimal_int ai_chance = law->calculate_ai_chance(this->domain);

		if (ai_chance <= 0) {
			continue;
		}

		const metternich::law *current_appointed_law = dynamic_cast<const metternich::law *>(this->domain->get_government()->get_appointed_idea(law->get_group()));
		const metternich::law *current_law = current_appointed_law != nullptr ? current_appointed_law : static_cast<const metternich::law *>(this->domain->get_government()->get_idea(law->get_group()));
		if (current_law != nullptr && this->domain->get_government()->can_gain_law(current_law)) {
			const decimillesimal_int current_law_ai_chance = current_law->calculate_ai_chance(this->domain);
			if (ai_chance <= current_law_ai_chance) {
				//do not enact a law if the AI chance for it is not greater than the AI chance for the current law, if the current law would still be a selectable option for the domain even if it were not already enacted
				continue;
			}
		}

		if (random::get()->generate(100ll * decimillesimal_int::divisor) >= ai_chance.get_value()) {
			continue;
		}

		this->domain->get_government()->enact_law(law);
	}
}

QCoro::Task<void> domain_ai::do_decisions()
{
	for (const decision *decision : decision::get_all()) {
		if (!decision->can_be_enacted_by(this->domain)) {
			continue;
		}

		decimillesimal_int ai_chance;

		if (decision->get_ai_chance() != nullptr) {
			ai_chance = decision->get_ai_chance()->calculate(this->domain);
		}

		if (ai_chance <= 0) {
			continue;
		}

		if (random::get()->generate(100ll * decimillesimal_int::divisor) >= ai_chance.get_value()) {
			continue;
		}

		co_await decision->enact_for_coro(this->domain);
	}
}

int domain_ai::get_building_desire_modifier(const building_type *building) const
{
	return archimedes::map::get_or_default(this->building_desire_modifiers, building);
}

int domain_ai::get_holding_building_desire_modifier(const site *holding, const building_type *building) const
{
	const auto find_iterator = this->holding_building_desire_modifiers.find(holding);

	if (find_iterator != this->holding_building_desire_modifiers.end()) {
		return archimedes::map::get_or_default(find_iterator->second, building);
	}

	return 0;
}

}

#include "moc_domain_ai.cpp"
