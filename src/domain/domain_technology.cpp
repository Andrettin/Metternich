#include "metternich.h"

#include "domain/domain_technology.h"

#include "culture/culture.h"
#include "database/defines.h"
#include "domain/domain.h"
#include "domain/domain_ai.h"
#include "domain/domain_diplomacy.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/domain_turn_data.h"
#include "economy/commodity.h"
#include "economy/resource.h"
#include "engine_interface.h"
#include "game/game.h"
#include "game/province_event.h"
#include "map/map.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/province_map_data.h"
#include "map/site.h"
#include "map/site_feature.h"
#include "map/site_game_data.h"
#include "religion/religion.h"
#include "script/condition/and_condition.h"
#include "script/context.h"
#include "script/effect/effect_list.h"
#include "script/factor.h"
#include "script/modifier.h"
#include "technology/technology.h"
#include "technology/technology_category.h"
#include "technology/technology_subcategory.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/point_container.h"
#include "util/map_util.h"
#include "util/vector_util.h"
#include "util/vector_random_util.h"

namespace metternich {

domain_technology::domain_technology(const metternich::domain *domain)
	: domain(domain)
{
}

domain_technology::~domain_technology()
{
}

void domain_technology::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "max_current_researches") {
		this->max_current_researches = std::stoi(value);
	} else if (key == "free_technology_count") {
		this->free_technology_count = std::stoi(value);
	} else if (key == "research_speed_modifier") {
		this->research_speed_modifier = centesimal_int(value);
	} else if (key == "gain_technologies_known_by_others_count") {
		this->gain_technologies_known_by_others_count = std::stoi(value);
	} else {
		throw std::runtime_error(std::format("Invalid domain technology property: \"{}\".", key));
	}
}

void domain_technology::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "current_researches") {
		scope.to_set(this->current_researches);
	} else if (tag == "current_research_progresses") {
		scope.to_map(this->current_research_progresses);
	} else if (tag == "technology_category_research_speed_modifiers") {
		scope.to_map(this->technology_category_research_speed_modifiers);
	} else if (tag == "technology_subcategory_research_speed_modifiers") {
		scope.to_map(this->technology_subcategory_research_speed_modifiers);
	} else if (tag == "technology_category_quarterly_researches") {
		scope.to_map(this->technology_category_quarterly_researches);
	} else if (tag == "technology_category_spread_modifiers") {
		scope.to_map(this->technology_category_spread_modifiers);
	} else {
		throw std::runtime_error(std::format("Invalid domain technology scope: \"{}\".", tag));
	}
}

gsml_data domain_technology::to_gsml_data() const
{
	gsml_data data("technology");

	if (this->max_current_researches != 0) {
		data.add_property("max_current_researches", std::to_string(this->max_current_researches));
	}

	if (this->free_technology_count != 0) {
		data.add_property("free_technology_count", std::to_string(this->free_technology_count));
	}

	if (this->research_speed_modifier != 0) {
		data.add_property("research_speed_modifier", this->research_speed_modifier.to_string());
	}

	if (this->gain_technologies_known_by_others_count != 0) {
		data.add_property("gain_technologies_known_by_others_count", std::to_string(this->gain_technologies_known_by_others_count));
	}

	if (!this->current_researches.empty()) {
		data.add_child(gsml_data::from_container(this->current_researches, "current_researches"));
	}

	if (!this->current_research_progresses.empty()) {
		data.add_child(gsml_data::from_map(this->current_research_progresses, "current_research_progresses"));
	}

	if (!this->technology_category_research_speed_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->technology_category_research_speed_modifiers, "technology_category_research_speed_modifiers"));
	}

	if (!this->technology_subcategory_research_speed_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->technology_subcategory_research_speed_modifiers, "technology_subcategory_research_speed_modifiers"));
	}

	if (!this->technology_category_quarterly_researches.empty()) {
		data.add_child(gsml_data::from_map(this->technology_category_quarterly_researches, "technology_category_quarterly_researches"));
	}

	if (!this->technology_category_spread_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->technology_category_spread_modifiers, "technology_category_spread_modifiers"));
	}

	return data;
}

domain_game_data *domain_technology::get_game_data() const
{
	return this->domain->get_game_data();
}

QCoro::Task<void> domain_technology::do_research()
{
	try {
		assert_throw(!this->get_game_data()->is_under_anarchy());

		if (this->get_gain_technologies_known_by_others_count() > 0) {
			co_await this->gain_technologies_known_by_others();
		}

		assert_throw(this->free_technology_count >= 0);

		if (this->free_technology_count > 0) {
			co_await this->gain_free_technology();
		}

		const int available_current_research_slots = this->get_max_current_researches() - static_cast<int>(this->get_current_researches().size());
		for (int i = 0; i < available_current_research_slots; ++i) {
			co_await this->choose_current_research();
		}

		decimillesimal_int generated_research = this->get_game_data()->get_economy()->get_stored_commodity(defines::get()->get_default_research_commodity());
		this->get_game_data()->get_economy()->set_stored_commodity(defines::get()->get_default_research_commodity(), decimillesimal_int(0));

		data_entry_map<technology_category, decimillesimal_int> generated_research_per_category;
		for (const auto &[category, category_quarterly_research] : this->technology_category_quarterly_researches) {
			if (category_quarterly_research > 0) {
				generated_research_per_category[category] = decimillesimal_int(category_quarterly_research) * game::get()->get_current_quarters_per_turn();
			}
		}

		while (generated_research > 0 && !this->get_current_researches().empty()) {
			decimillesimal_int remaining_generated_research = generated_research;
			data_entry_map<technology_category, decimillesimal_int> remaining_generated_research_per_category = generated_research_per_category;

			const technology_set current_researches = this->get_current_researches();

			data_entry_map<technology_category, int> current_research_count_per_category;
			for (const technology *current_research : current_researches) {
				++current_research_count_per_category[current_research->get_category()];
			}

			for (const technology *current_research : current_researches) {
				const commodity_map<decimillesimal_int> commodity_costs = current_research->get_commodity_costs_for_domain(this->domain);
				if (!commodity_costs.contains(defines::get()->get_default_research_commodity())) {
					continue;
				}

				const decimillesimal_int research_cost = commodity_costs.find(defines::get()->get_default_research_commodity())->second;
				decimillesimal_int remaining_research = research_cost * (100 - this->get_current_research_progress(current_research)) / 100;

				const technology_category *category = current_research->get_category();
				decimillesimal_int category_research_for_progress(0);
				if (generated_research_per_category.contains(category)) {
					category_research_for_progress = decimillesimal_int::min(remaining_research, generated_research_per_category[category] / current_research_count_per_category[category]);
					remaining_research -= category_research_for_progress;

					remaining_generated_research_per_category[category] -= category_research_for_progress;
					assert_throw(remaining_generated_research_per_category[category] >= 0);
					if (remaining_generated_research_per_category[category] == 0) {
						remaining_generated_research_per_category.erase(category);
					}
				}

				const decimillesimal_int research_for_progress = decimillesimal_int::min(remaining_research, generated_research / current_researches.size());

				this->change_current_research_progress(current_research, (category_research_for_progress + research_for_progress) * 100 / research_cost);

				remaining_generated_research -= research_for_progress;

				if (this->get_current_research_progress(current_research) >= 100) {
					co_await this->on_technology_researched(current_research);
				}
			}

			generated_research = remaining_generated_research;
			generated_research_per_category = remaining_generated_research_per_category;
			if (!this->get_current_researches().empty() && (generated_research / this->get_current_researches().size()) == 0) {
				break;
			}
		}
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error doing research for domain \"{}\".", this->domain->get_identifier())));
	}
}

QCoro::Task<void> domain_technology::do_technology_spread()
{
	for (const province *province : this->get_game_data()->get_provinces()) {
		technology_map<decimillesimal_int> technology_spread_bonuses;

		//add bonus from other provinces in the same domain
		for (const metternich::province *domain_province : this->get_game_data()->get_provinces()) {
			if (domain_province == province) {
				continue;
			}

			for (const technology *technology : domain_province->get_game_data()->get_technologies()) {
				if (!province->get_game_data()->can_gain_technology(technology)) {
					continue;
				}

				technology_spread_bonuses[technology] += 6 * decimillesimal_int(domain_province->get_game_data()->get_extra_technology(technology) + 1);
			}
		}
		for (auto &[technology, spread_bonus] : technology_spread_bonuses) {
			//the maximum bonus from provinces in the same domain is 30%
			spread_bonus = decimillesimal_int::min(spread_bonus, 30);
		}

		//add neighbor bonus
		for (const metternich::province *nearby_province : province->get_map_data()->get_nearby_provinces()) {
			if (nearby_province->get_game_data()->get_owner() == nullptr) {
				continue;
			}

			if (!this->get_game_data()->is_province_explored(nearby_province)) {
				continue;
			}

			for (const technology *technology : nearby_province->get_game_data()->get_technologies()) {
				if (!province->get_game_data()->can_gain_technology(technology)) {
					continue;
				}

				decimillesimal_int neighbor_technology_bonus = 6 * decimillesimal_int(nearby_province->get_game_data()->get_extra_technology(technology) + 1);
				if (nearby_province->get_game_data()->get_religion()->get_group() != province->get_game_data()->get_religion()->get_group() && nearby_province->get_game_data()->get_culture()->get_technology_group() != province->get_game_data()->get_culture()->get_technology_group()) {
					//the bonus is halved for neighbor provinces which neither share a religion group nor a technology group
					neighbor_technology_bonus /= 2;
				}
				technology_spread_bonuses[technology] += neighbor_technology_bonus;
			}
		}

		for (auto &[technology, spread_bonus] : technology_spread_bonuses) {
			const int spread_modifier = province->get_game_data()->get_total_technology_category_spread_modifier(technology->get_category());
			if (spread_modifier != 0) {
				spread_bonus *= std::max(100 + spread_modifier, 0);
				spread_bonus /= 100;
			}
		}

		for (const auto &[technology, spread_bonus] : technology_spread_bonuses) {
			if (spread_bonus <= 0) {
				continue;
			}

			if (technology->get_spread_event() != nullptr) {
				//this technology already has a spread event, so we don't need to use spread mechanics
				continue;
			}

			static const decimillesimal_int base_spread_years(10);
			static const decimillesimal_int base_spread_months = base_spread_years * 12;
			decimillesimal_int mtth = base_spread_months / game::get()->get_current_months_per_turn();
			mtth *= 100;
			mtth /= spread_bonus;

			if (technology->get_spread_mean_time_to_happen_factor() != nullptr) {
				mtth = technology->get_spread_mean_time_to_happen_factor()->calculate(province, mtth);
			}

			bool should_spread = false;

			if (mtth <= 1) {
				should_spread = true;
			} else {
				const int64_t spread_chance = (decimillesimal_int(1) / mtth).get_value();
				assert_throw(spread_chance > 0);
				should_spread = random::get()->generate(10000ll) < spread_chance;
			}

			if (should_spread) {
				co_await province->get_game_data()->add_technology(technology);

				this->domain->get_turn_data()->add_province_spread_technology(province, technology);

				if (province->get_game_data()->is_capital()) {
					if (this->get_current_researches().contains(technology)) {
						this->remove_current_research(technology, false, false);
					}

					emit technology_researched(technology);
				}
			}
		}
	}
}

const technology_set &domain_technology::get_technologies() const
{
	if (this->get_game_data()->get_capital_province() != nullptr) {
		return this->get_game_data()->get_capital_province()->get_game_data()->get_technologies();
	} else if (this->domain->get_default_capital()->get_game_data()->is_on_map() && this->domain->get_default_capital()->get_game_data()->get_province()->get_game_data()->is_on_map()) {
		return this->domain->get_default_capital()->get_game_data()->get_province()->get_game_data()->get_technologies();
	}

	static const technology_set empty_set;
	return empty_set;
}

QVariantList domain_technology::get_technologies_qvariant_list() const
{
	return container::to_qvariant_list(this->get_technologies());
}

QCoro::Task<void> domain_technology::add_technology(const technology *technology)
{
	if (this->get_game_data()->get_capital_province() != nullptr) {
		co_await this->get_game_data()->get_capital_province()->get_game_data()->add_technology(technology);
	} else if (this->domain->get_default_capital()->get_game_data()->is_on_map() && this->domain->get_default_capital()->get_game_data()->get_province()->get_game_data()->is_on_map()) {
		co_await this->domain->get_default_capital()->get_game_data()->get_province()->get_game_data()->add_technology(technology);
	}
}

QCoro::Task<void> domain_technology::add_technology_with_prerequisites(const technology *technology)
{
	co_await this->add_technology(technology);

	for (const metternich::technology *prerequisite : technology->get_prerequisites()) {
		co_await this->add_technology_with_prerequisites(prerequisite);
	}
}

QCoro::Task<void> domain_technology::on_technology_added(const technology *technology)
{
	if (technology->get_domain_modifier() != nullptr) {
		co_await technology->get_domain_modifier()->apply(this->domain, 1);
	}

	if (!technology->get_shared_commodities().empty() && !this->get_game_data()->get_provinces().empty()) {
		for (const auto &[commodity, value] : technology->get_shared_commodities_for_domain(this->domain)) {
			this->get_game_data()->get_economy()->change_stored_commodity(commodity, value);
		}
	}

	for (const commodity *enabled_commodity : technology->get_enabled_commodities()) {
		if (!enabled_commodity->is_enabled()) {
			continue;
		}

		this->domain->get_economy()->add_available_commodity(enabled_commodity);

		if (enabled_commodity->is_tradeable()) {
			this->domain->get_economy()->add_tradeable_commodity(enabled_commodity);
		}
	}

	for (const resource *discovered_resource : technology->get_enabled_resources()) {
		if (discovered_resource->is_prospectable()) {
			const point_set prospected_tiles = this->get_game_data()->get_prospected_tiles();
			for (const QPoint &tile_pos : prospected_tiles) {
				const site *site = map::get()->get_tile_site(tile_pos);
				assert_throw(site != nullptr);

				if (site->get_game_data()->is_resource_discovered()) {
					continue;
				}

				if (!vector::contains(discovered_resource->get_terrain_types(), site->get_game_data()->get_province()->get_game_data()->get_terrain())) {
					continue;
				}

				this->get_game_data()->reset_tile_prospection(tile_pos);
			}
		} else {
			for (const province *province : this->get_game_data()->get_provinces()) {
				const province_game_data *province_game_data = province->get_game_data();

				if (!province_game_data->get_resource_counts().contains(discovered_resource)) {
					continue;
				}

				for (const QPoint &tile_pos : province_game_data->get_resource_tiles()) {
					const site *site = map::get()->get_tile_site(tile_pos);
					assert_throw(site != nullptr);

					const resource *site_resource = site->get_game_data()->get_resource();

					if (site_resource != discovered_resource) {
						continue;
					}

					if (!site->get_game_data()->is_resource_discovered()) {
						co_await map::get()->set_tile_resource_discovered(tile_pos, true);
					}
				}
			}
		}
	}

	if (technology->is_discovery()) {
		//discoveries apply to all provinces in which the domain owns a holding
		const province_set holding_provinces = this->get_game_data()->get_holding_provinces();
		for (const province *province : holding_provinces) {
			if (province->get_game_data()->can_gain_technology(technology)) {
				co_await province->get_game_data()->add_technology(technology);
			}
		}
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
		for (const province *province : this->get_game_data()->get_explored_provinces()) {
			const province_game_data *province_game_data = province->get_game_data();

			const data_entry_map<site_feature, int> site_feature_counts = province_game_data->get_site_feature_counts();
			for (const auto &[site_feature, count] : site_feature_counts) {
				if (site_feature->get_discovery_technology() == nullptr) {
					continue;
				}

				if (this->can_gain_technology(site_feature->get_discovery_technology())) {
					co_await this->add_technology(site_feature->get_discovery_technology());

					if (game::get()->is_running()) {
						emit technology_researched(site_feature->get_discovery_technology());
					}
				}
			}
		}
	}

	if (game::get()->is_running()) {
		if (!technology->get_enabled_ideas().empty()) {
			co_await this->domain->get_government()->check_ideas(false);
		} else if (!technology->get_disabled_institutions().empty() || !technology->get_enabled_institution_traits().empty()) {
			co_await this->domain->get_government()->check_institutions();
		}

		emit technologies_changed();
	}
}

QCoro::Task<void> domain_technology::remove_technology(const technology *technology)
{
	assert_throw(technology != nullptr);

	co_await this->get_game_data()->get_capital_province()->get_game_data()->remove_technology(technology);
}

QCoro::Task<void> domain_technology::on_technology_lost(const technology *technology)
{
	if (technology->get_domain_modifier() != nullptr) {
		co_await technology->get_domain_modifier()->apply(this->domain, -1);
	}

	for (const commodity *enabled_commodity : technology->get_enabled_commodities()) {
		if (!enabled_commodity->is_enabled()) {
			continue;
		}

		this->domain->get_economy()->remove_available_commodity(enabled_commodity);

		if (enabled_commodity->is_tradeable()) {
			this->domain->get_economy()->remove_tradeable_commodity(enabled_commodity);
		}
	}

	if (game::get()->is_running()) {
		if (!technology->get_enabled_ideas().empty()) {
			co_await this->domain->get_government()->check_ideas(false);
		} else if (!technology->get_disabled_institutions().empty() || !technology->get_enabled_institution_traits().empty()) {
			co_await this->domain->get_government()->check_institutions();
		}
	}

	if (game::get()->is_running()) {
		emit technology_lost(technology);

		emit technologies_changed();
	}
}

bool domain_technology::can_gain_technology(const technology *technology) const
{
	assert_throw(technology != nullptr);

	if (this->get_game_data()->get_capital_province() == nullptr) {
		return false;
	}

	return this->get_game_data()->get_capital_province()->get_game_data()->can_gain_technology(technology);
}

bool domain_technology::can_research_technology(const technology *technology) const
{
	if (!this->can_gain_technology(technology)) {
		return false;
	}

	for (const auto &[commodity, cost] : technology->get_commodity_costs_for_domain(this->domain)) {
		if (commodity == defines::get()->get_default_research_commodity()) {
			continue;
		}

		if (cost > this->domain->get_economy()->get_stored_commodity(commodity)) {
			return false;
		}
	}

	return true;
}

std::vector<const technology *> domain_technology::get_available_technologies() const
{
	std::vector<const technology *> available_technologies;

	for (const technology *technology : this->domain->get_available_technologies()) {
		if (technology->get_discovery_event() != nullptr) {
			if (this->get_game_data()->get_capital_province() == nullptr) {
				continue;
			}

			if (!technology->get_discovery_event()->can_fire(this->get_game_data()->get_capital_province(), read_only_context(this->get_game_data()->get_capital_province()))) {
				continue;
			}
		} else if (!this->is_technology_researchable(technology)) {
			continue;
		}

		available_technologies.push_back(technology);
	}

	std::sort(available_technologies.begin(), available_technologies.end(), technology_compare());

	return available_technologies;
}

QVariantList domain_technology::get_available_technologies_qvariant_list() const
{
	return container::to_qvariant_list(this->get_available_technologies());
}

std::vector<const technology *> domain_technology::get_researchable_technologies() const
{
	std::vector<const technology *> researchable_technologies;

	for (const technology *technology : this->domain->get_available_technologies()) {
		if (!this->is_technology_researchable(technology)) {
			continue;
		}

		researchable_technologies.push_back(technology);
	}

	std::sort(researchable_technologies.begin(), researchable_technologies.end(), technology_compare());

	return researchable_technologies;
}

QVariantList domain_technology::get_researchable_technologies_qvariant_list() const
{
	return container::to_qvariant_list(this->get_researchable_technologies());
}

bool domain_technology::is_technology_researchable(const technology *technology) const
{
	if (technology->is_discovery()) {
		return false;
	}

	const province *capital_province = this->get_game_data()->get_capital_province();
	if (capital_province == nullptr) {
		return false;
	}

	if (technology->get_discovery_conditions() != nullptr && !technology->get_discovery_conditions()->check(capital_province)) {
		return false;
	}

	if (technology->get_commodity_costs().empty()) {
		return false;
	}

	return this->can_gain_technology(technology);
}

QString domain_technology::get_technology_discovery_chance_string(const metternich::technology *technology) const
{
	if (technology->get_discovery_event() == nullptr) {
		return QString();
	}

	if (this->get_game_data()->get_capital_province() == nullptr) {
		return QString();
	}

	if (!technology->get_discovery_event()->can_fire(this->get_game_data()->get_capital_province(), read_only_context(this->get_game_data()->get_capital_province()))) {
		return QString();
	}

	const std::optional<decimillesimal_int> mtth = technology->get_discovery_event()->calculate_mean_time_to_happen(this->get_game_data()->get_capital_province());

	decimillesimal_int discovery_chance;
	if (!mtth.has_value()) {
		discovery_chance = decimillesimal_int(0);
	} else if (mtth.value() <= 1) {
		discovery_chance = decimillesimal_int(100);
	} else {
		discovery_chance = decimillesimal_int(1) / mtth.value() * 100;
	}

	const std::string str = std::format("{}%", discovery_chance.to_string());
	return QString::fromStdString(str);
}

QVariantList domain_technology::get_future_technologies_qvariant_list() const
{
	std::vector<const technology *> future_technologies = this->domain->get_available_technologies();
	std::erase_if(future_technologies, [this](const technology *technology) {
		if (this->has_technology(technology)) {
			return true;
		}

		bool has_all_prerequisites = true;
		for (const metternich::technology *prerequisite : technology->get_prerequisites()) {
			if (!this->has_technology(prerequisite)) {
				has_all_prerequisites = false;
			}
		}
		if (has_all_prerequisites) {
			if (this->is_technology_researchable(technology)) {
				return true;
			}

			if (technology->get_discovery_event() != nullptr) {
				if (this->get_game_data()->get_capital_province() != nullptr && technology->get_discovery_event()->can_fire(this->get_game_data()->get_capital_province(), read_only_context(this->get_game_data()->get_capital_province()))) {
					return true;
				}
			}
		}

		return false;
	});

	std::sort(future_technologies.begin(), future_technologies.end(), technology_compare());

	return container::to_qvariant_list(future_technologies);
}

QVariantList domain_technology::get_current_researches_qvariant_list() const
{
	return container::to_qvariant_list(this->get_current_researches());
}

void domain_technology::add_current_research(const technology *technology)
{
	assert_throw(this->can_research_technology(technology));

	for (const auto &[commodity, cost] : technology->get_commodity_costs_for_domain(this->domain)) {
		if (commodity == defines::get()->get_default_research_commodity()) {
			continue;
		}

		this->domain->get_economy()->change_stored_commodity(commodity, -cost);
	}

	this->current_researches.insert(technology);
	if (!this->current_research_progresses.contains(technology)) {
		this->current_research_progresses[technology] = decimillesimal_int(0);
	}
	emit current_researches_changed();

	if (this->technology_chosen_promise != nullptr) {
		this->technology_chosen_promise->finish();
	}
}

void domain_technology::remove_current_research(const technology *technology, const bool restore_costs, const bool preserve_progress)
{
	assert_throw(this->get_current_researches().contains(technology));

	if (restore_costs) {
		for (const auto &[commodity, cost] : technology->get_commodity_costs_for_domain(this->domain)) {
			if (commodity == defines::get()->get_default_research_commodity()) {
				continue;
			}

			this->domain->get_economy()->change_stored_commodity(commodity, cost * (decimillesimal_int(100) - this->get_current_research_progress(technology)) / 100);
		}
	}

	this->current_researches.erase(technology);
	if (!preserve_progress) {
		this->current_research_progresses.erase(technology);
	}
	emit current_researches_changed();
}

const decimillesimal_int &domain_technology::get_current_research_progress(const technology *technology) const
{
	const auto find_iterator = this->current_research_progresses.find(technology);

	assert_throw(find_iterator != this->current_research_progresses.end());

	return find_iterator->second;
}

qint64 domain_technology::get_current_research_progress_commodity_quantity(const technology *technology) const
{
	const commodity_map<decimillesimal_int> commodity_costs = technology->get_commodity_costs_for_domain(this->domain);
	if (!commodity_costs.contains(defines::get()->get_default_research_commodity())) {
		return 0;
	}

	return (commodity_costs.find(defines::get()->get_default_research_commodity())->second * this->get_current_research_progress(technology) / 100).to_int64();
}

QString domain_technology::get_current_research_progress_qstring(const technology *technology) const
{
	return QString::fromStdString(std::to_string(this->get_current_research_progress(technology).to_int()));
}

void domain_technology::change_current_research_progress(const technology *technology, const decimillesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const decimillesimal_int &new_value = (this->current_research_progresses[technology] += change);
	assert_throw(new_value >= 0);
	if (new_value == 0) {
		this->current_research_progresses.erase(technology);
	}
}

QCoro::Task<void> domain_technology::choose_current_research()
{
	const data_entry_map<technology_category, const technology *> research_choice_map = this->get_research_choice_map(false);

	if (research_choice_map.empty()) {
		co_return;
	}

	if (this->get_game_data()->is_ai()) {
		const technology *chosen_technology = this->get_game_data()->get_ai()->get_research_choice(research_choice_map);

		if (chosen_technology != nullptr) {
			this->domain->get_technology()->add_current_research(chosen_technology);
		}
	} else {
		this->technology_chosen_promise = std::make_unique<QPromise<void>>();
		const QFuture<void> future = this->technology_chosen_promise->future();
		this->technology_chosen_promise->start();

		const std::vector<const technology *> potential_technologies = archimedes::map::get_values(research_choice_map);
		emit engine_interface::get()->technology_choosable(container::to_qvariant_list(potential_technologies));
		co_await future;
	}
}

void domain_technology::set_max_current_researches(const int max)
{
	if (max == this->get_max_current_researches()) {
		return;
	}

	this->max_current_researches = max;

	while (static_cast<int>(this->get_current_researches().size()) > this->get_max_current_researches()) {
		this->remove_current_research(*this->get_current_researches().rbegin(), true, true);
	}

	emit max_current_researches_changed();
}

QCoro::Task<void> domain_technology::on_technology_researched(const technology *technology)
{
	if (this->get_current_researches().contains(technology)) {
		this->remove_current_research(technology, false, false);
	}

	co_await this->add_technology(technology);

	const province *capital_province = this->get_game_data()->get_capital_province();
	assert_throw(capital_province != nullptr);
	if (technology->get_discovery_effects() != nullptr) {
		context ctx(capital_province);
		co_await technology->get_discovery_effects()->do_effects(capital_province, ctx);
	}

	if (technology->get_free_technologies() > 0) {
		bool first_to_research = true;

		//technology grants a free technology for the first one to research it
		for (const metternich::domain *domain : game::get()->get_domains()) {
			if (domain == this->domain) {
				continue;
			}

			if (domain->get_technology()->has_technology(technology)) {
				first_to_research = false;
				break;
			}
		}

		if (first_to_research) {
			co_await this->gain_free_technologies(technology->get_free_technologies());
		}
	}

	emit technology_researched(technology);
}

data_entry_map<technology_category, const technology *> domain_technology::get_research_choice_map(const bool is_free) const
{
	const std::vector<const technology *> researchable_technologies = this->get_researchable_technologies();

	if (researchable_technologies.empty()) {
		return {};
	}

	data_entry_map<technology_category, std::vector<const technology *>> potential_technologies_per_category;

	data_entry_set<technology_category> current_research_categories;
	for (const technology *current_research : this->get_current_researches()) {
		current_research_categories.insert(current_research->get_category());
	}

	for (const technology *technology : researchable_technologies) {
		if (!is_free) {
			if (current_research_categories.contains(technology->get_category())) {
				continue;
			}

			if (!this->can_research_technology(technology)) {
				continue;
			}
		}

		std::vector<const metternich::technology *> &category_technologies = potential_technologies_per_category[technology->get_category()];

		const int base_weight = (technology::get_max_level() + 1 - technology->get_level()) * 100;
		const int weight = technology->get_weight_factor() != nullptr ? technology->get_weight_factor()->calculate(this->domain, decimillesimal_int(base_weight)).to_int() : base_weight;
		for (int i = 0; i < weight; ++i) {
			category_technologies.push_back(technology);
		}
	}

	if (is_free) {
		assert_throw(!potential_technologies_per_category.empty());
	}

	if (potential_technologies_per_category.empty()) {
		return {};
	}

	data_entry_map<technology_category, const technology *> research_choice_map;
	const std::vector<const technology_category *> potential_categories = archimedes::map::get_keys(potential_technologies_per_category);

	for (const technology_category *category : potential_categories) {
		research_choice_map[category] = vector::get_random(potential_technologies_per_category[category]);
	}

	return research_choice_map;
}

QCoro::Task<void> domain_technology::gain_free_technology()
{
	const data_entry_map<technology_category, const technology *> research_choice_map = this->get_research_choice_map(true);

	if (research_choice_map.empty()) {
		co_return;
	}

	if (this->get_game_data()->is_ai()) {
		const technology *chosen_technology = this->domain->get_ai()->get_research_choice(research_choice_map);
		co_await this->gain_free_technology_coro(chosen_technology);
	} else {
		this->technology_chosen_promise = std::make_unique<QPromise<void>>();
		const QFuture<void> future = this->technology_chosen_promise->future();
		this->technology_chosen_promise->start();

		const std::vector<const technology *> potential_technologies = archimedes::map::get_values(research_choice_map);
		emit engine_interface::get()->free_technology_choosable(container::to_qvariant_list(potential_technologies));
		co_await future;
	}
}

QCoro::Task<void> domain_technology::gain_free_technologies(const int count)
{
	assert_throw(count > 0);

	this->free_technology_count += count;
	co_await this->gain_free_technology();
}

QCoro::Task<void> domain_technology::gain_technologies_known_by_others()
{
	static constexpr int min_realms = 2;

	technology_map<int> technology_known_counts;

	for (const metternich::domain *known_domain : this->domain->get_diplomacy()->get_known_domains()) {
		//only check whether known countries have the technology, not other domains
		if (!known_domain->get_game_data()->is_country()) {
			continue;
		}

		//only check independent countries, i.e. realms
		if (!known_domain->get_diplomacy()->is_independent()) {
			continue;
		}

		for (const technology *technology : known_domain->get_technology()->get_technologies()) {
			++technology_known_counts[technology];
		}
	}

	for (const auto &[technology, known_count] : technology_known_counts) {
		if (known_count < min_realms) {
			continue;
		}

		if (this->has_technology(technology)) {
			continue;
		}

		co_await this->on_technology_researched(technology);
	}
}

const centesimal_int &domain_technology::get_technology_category_research_speed_modifier(const technology_category *category) const
{
	static const centesimal_int zero;
	return archimedes::map::get_or_default(this->technology_category_research_speed_modifiers, category, zero);
}

void domain_technology::set_technology_category_research_speed_modifier(const technology_category *category, const centesimal_int &value)
{
	if (value == this->get_technology_category_research_speed_modifier(category)) {
		return;
	}

	if (value == 0) {
		this->technology_category_research_speed_modifiers.erase(category);
	} else {
		this->technology_category_research_speed_modifiers[category] = value;
	}
}

const centesimal_int &domain_technology::get_technology_subcategory_research_speed_modifier(const technology_subcategory *subcategory) const
{
	static const centesimal_int zero;
	return archimedes::map::get_or_default(this->technology_subcategory_research_speed_modifiers, subcategory, zero);
}

void domain_technology::set_technology_subcategory_research_speed_modifier(const technology_subcategory *subcategory, const centesimal_int &value)
{
	if (value == this->get_technology_subcategory_research_speed_modifier(subcategory)) {
		return;
	}

	if (value == 0) {
		this->technology_subcategory_research_speed_modifiers.erase(subcategory);
	} else {
		this->technology_subcategory_research_speed_modifiers[subcategory] = value;
	}
}

centesimal_int domain_technology::get_research_speed_modifier_for_technology(const technology *technology) const
{
	return this->get_research_speed_modifier() + this->get_technology_category_research_speed_modifier(technology->get_category()) + this->get_technology_subcategory_research_speed_modifier(technology->get_subcategory());
}

QCoro::Task<void> domain_technology::set_gain_technologies_known_by_others_count(const int value)
{
	const int old_value = this->get_gain_technologies_known_by_others_count();
	if (value == old_value) {
		co_return;
	}

	assert_throw(value >= 0);

	this->gain_technologies_known_by_others_count = value;

	if (old_value == 0) {
		co_await this->gain_technologies_known_by_others();
	}
}

int64_t domain_technology::get_technology_category_quarterly_research(const technology_category *category) const
{
	return archimedes::map::get_or_default(this->technology_category_quarterly_researches, category);
}

void domain_technology::set_technology_category_quarterly_research(const technology_category *category, const int64_t value)
{
	if (value == this->get_technology_category_quarterly_research(category)) {
		return;
	}

	if (value == 0) {
		this->technology_category_quarterly_researches.erase(category);
	} else {
		this->technology_category_quarterly_researches[category] = value;
	}
}

int domain_technology::get_technology_category_spread_modifier(const technology_category *category) const
{
	return archimedes::map::get_or_default(this->technology_category_spread_modifiers, category);
}

}

#include "moc_domain_technology.cpp"
