#include "metternich.h"

#include "domain/domain_economy.h"

#include "character/character.h"
#include "character/character_game_data.h"
#include "database/defines.h"
#include "database/gsml_data.h"
#include "domain/domain.h"
#include "domain/domain_attribute.h"
#include "domain/domain_diplomacy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/domain_military.h"
#include "domain/domain_turn_data.h"
#include "domain/subject_type.h"
#include "economy/commodity.h"
#include "economy/employment_type.h"
#include "economy/expense_transaction_type.h"
#include "economy/food_type.h"
#include "economy/income_transaction_type.h"
#include "economy/province_taxation_type.h"
#include "economy/resource.h"
#include "game/game.h"
#include "infrastructure/building_type.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/route.h"
#include "map/route_game_data.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "population/population.h"
#include "population/population_strata.h"
#include "population/population_type.h"
#include "population/population_unit.h"
#include "unit/military_unit.h"
#include "unit/military_unit_type.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/exception_util.h"
#include "util/log_util.h"
#include "util/map_util.h"
#include "util/string_conversion_util.h"
#include "util/vector_random_util.h"
#include "util/vector_util.h"

namespace metternich {

domain_economy::domain_economy(const metternich::domain *domain, const domain_game_data *game_data)
	: domain(domain), province_taxation_type(province_taxation_type::no_taxation)
{
	connect(game_data, &domain_game_data::provinces_changed, this, &domain_economy::resource_counts_changed);
	connect(game_data->get_diplomacy(), &domain_diplomacy::diplomacy_states_changed, this, &domain_economy::vassal_resource_counts_changed);

	for (const commodity *commodity : commodity::get_all()) {
		if (!commodity->is_enabled()) {
			continue;
		}

		if (commodity->get_required_technology() != nullptr) {
			continue;
		}

		this->add_available_commodity(commodity);

		if (commodity->is_tradeable()) {
			this->add_tradeable_commodity(commodity);
		}
	}
}

domain_economy::~domain_economy()
{
}

void domain_economy::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "inflation") {
		this->inflation = decimillesimal_int(value);
	} else if (key == "inflation_change") {
		this->inflation_change = decimillesimal_int(value);
	} else if (key == "storage_capacity") {
		this->storage_capacity = std::stoll(value);
	} else if (key == "province_taxation_type") {
		this->province_taxation_type = string::to_enum<metternich::province_taxation_type>(value);
	} else if (key == "attribute_taxation") {
		this->attribute_taxation = decimillesimal_int(value);
	} else if (key == "toll_rate") {
		this->toll_rate = std::stoi(value);
	} else if (key == "taxation_efficiency_modifier") {
		this->taxation_efficiency_modifier = std::stoi(value);
	} else if (
		!production_location::process_gsml_property(property)
		&& !trade_location::process_gsml_property(property)
	) {
		throw std::runtime_error(std::format("Invalid domain economy property: \"{}\".", key));
	}
}

void domain_economy::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "available_commodities") {
		this->available_commodities.clear();
		scope.to_set(this->available_commodities);
	} else if (tag == "tradeable_commodities") {
		this->tradeable_commodities.clear();
		scope.to_set(this->tradeable_commodities);
	} else if (tag == "stored_commodities") {
		scope.to_map(this->stored_commodities);
	} else if (tag == "commodity_storage_capacities") {
		scope.to_map(this->commodity_storage_capacities);
	} else if (tag == "commodity_inputs") {
		scope.to_map(this->commodity_inputs);
	} else if (tag == "commodity_outputs") {
		scope.to_map(this->commodity_outputs);
	} else if (tag == "min_commodity_storages") {
		scope.to_map(this->min_commodity_storages);
	} else if (tag == "max_commodity_storages") {
		scope.to_map(this->max_commodity_storages);
	} else if (tag == "tradeable_domains") {
		scope.to_vector(this->tradeable_domains);
	} else if (tag == "population_strata_tax_rates") {
		scope.to_map(this->population_strata_tax_rates);
	} else if (tag == "vassal_commodity_tribute_rates") {
		scope.to_map(this->vassal_commodity_tribute_rates);
	} else if (tag == "overlord_commodity_tribute_rate_modifiers") {
		scope.to_map(this->overlord_commodity_tribute_rate_modifiers);
	} else if (tag == "capital_commodity_output_modifiers") {
		scope.to_map(this->capital_commodity_output_modifiers);
	} else if (tag == "building_commodity_bonuses") {
		scope.to_map(this->building_commodity_bonuses);
	} else if (tag == "commodity_bonuses_for_tile_thresholds") {
		scope.to_map(this->commodity_bonuses_for_tile_thresholds);
	} else if (tag == "commodity_bonuses_per_population") {
		scope.to_map(this->commodity_bonuses_per_population);
	} else if (tag == "holding_commodity_bonuses") {
		scope.to_map(this->holding_commodity_bonuses);
	} else if (tag == "capital_commodity_bonuses") {
		scope.to_map(this->capital_commodity_bonuses);
	} else if (tag == "capital_commodity_bonuses_per_population") {
		scope.to_map(this->capital_commodity_bonuses_per_population);
	} else if (!production_location::process_gsml_scope(scope)) {
		throw std::runtime_error(std::format("Invalid domain economy scope: \"{}\".", tag));
	}
}

gsml_data domain_economy::to_gsml_data() const
{
	gsml_data data("economy");

	data.add_property("inflation", this->inflation.to_string());
	data.add_property("inflation_change", this->inflation_change.to_string());
	data.add_property("storage_capacity", std::to_string(this->get_storage_capacity()));
	data.add_property("province_taxation_type", std::string(magic_enum::enum_name(this->get_province_taxation_type())));
	data.add_property("attribute_taxation", this->attribute_taxation.to_string());

	if (!this->available_commodities.empty()) {
		data.add_child(gsml_data::from_container(this->available_commodities, "available_commodities"));
	}

	if (!this->tradeable_commodities.empty()) {
		data.add_child(gsml_data::from_container(this->tradeable_commodities, "tradeable_commodities"));
	}

	if (!this->stored_commodities.empty()) {
		data.add_child(gsml_data::from_map(this->stored_commodities, "stored_commodities"));
	}

	if (!this->commodity_storage_capacities.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_storage_capacities, "commodity_storage_capacities"));
	}

	if (!this->commodity_inputs.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_inputs, "commodity_inputs"));
	}

	if (!this->commodity_outputs.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_outputs, "commodity_outputs"));
	}

	if (!this->min_commodity_storages.empty()) {
		data.add_child(gsml_data::from_map(this->min_commodity_storages, "min_commodity_storages"));
	}

	if (!this->max_commodity_storages.empty()) {
		data.add_child(gsml_data::from_map(this->max_commodity_storages, "max_commodity_storages"));
	}

	if (!this->tradeable_domains.empty()) {
		data.add_child(gsml_data::from_container(this->tradeable_domains, "tradeable_domains"));
	}

	if (!this->population_strata_tax_rates.empty()) {
		data.add_child(gsml_data::from_map(this->population_strata_tax_rates, "population_strata_tax_rates"));
	}

	if (!this->vassal_commodity_tribute_rates.empty()) {
		data.add_child(gsml_data::from_map(this->vassal_commodity_tribute_rates, "vassal_commodity_tribute_rates"));
	}

	if (!this->overlord_commodity_tribute_rate_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->overlord_commodity_tribute_rate_modifiers, "overlord_commodity_tribute_rate_modifiers"));
	}

	if (this->get_toll_rate() != 0) {
		data.add_property("toll_rate", std::to_string(this->get_toll_rate()));
	}

	if (!this->capital_commodity_output_modifiers.empty()) {
		data.add_child(gsml_data::from_map(this->capital_commodity_output_modifiers, "capital_commodity_output_modifiers"));
	}

	if (!this->building_commodity_bonuses.empty()) {
		data.add_child(gsml_data::from_map(this->building_commodity_bonuses, "building_commodity_bonuses"));
	}

	if (!this->commodity_bonuses_for_tile_thresholds.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_bonuses_for_tile_thresholds, "commodity_bonuses_for_tile_thresholds"));
	}

	if (!this->commodity_bonuses_per_population.empty()) {
		data.add_child(gsml_data::from_map(this->commodity_bonuses_per_population, "commodity_bonuses_per_population"));
	}

	if (!this->holding_commodity_bonuses.empty()) {
		data.add_child(gsml_data::from_map(this->holding_commodity_bonuses, "holding_commodity_bonuses"));
	}

	if (!this->capital_commodity_bonuses.empty()) {
		data.add_child(gsml_data::from_map(this->capital_commodity_bonuses, "capital_commodity_bonuses"));
	}

	if (!this->capital_commodity_bonuses_per_population.empty()) {
		data.add_child(gsml_data::from_map(this->capital_commodity_bonuses_per_population, "capital_commodity_bonuses_per_population"));
	}

	if (this->get_taxation_efficiency_modifier() != 0) {
		data.add_property("taxation_efficiency_modifier", std::to_string(this->get_taxation_efficiency_modifier()));
	}

	production_location::to_gsml_data(data);
	trade_location::to_gsml_data(data);

	return data;
}

domain_game_data *domain_economy::get_game_data() const
{
	return this->domain->get_game_data();
}

QCoro::Task<void> domain_economy::do_production()
{
	try {
		for (const auto &[commodity, output] : this->get_commodity_outputs()) {
			if (!commodity->is_storable()) {
				assert_throw(output >= 0);
				continue;
			}

			if (commodity->is_wealth()) {
				this->add_tributable_commodity(commodity, output, income_transaction_type::treasure_fleet);
				this->domain->get_turn_data()->add_income_transaction(income_transaction_type::income, output, nullptr, decimillesimal_int(0), this->domain);
			} else {
				this->change_stored_commodity(commodity, decimillesimal_int(output));
			}
		}

		//recover manpower
		for (const auto &[commodity, storage_capacity] : this->get_commodity_storage_capacities()) {
			if (!commodity->is_manpower()) {
				continue;
			}

			assert_throw(commodity->is_storable());

			const int64_t monthly_recovery = std::max(storage_capacity / 120, 100ll);
			const int64_t recovery_per_turn = monthly_recovery * game::get()->get_current_months_per_turn();
			this->change_stored_commodity(commodity, decimillesimal_int(recovery_per_turn));
		}

		const commodity_map<decimillesimal_int> commodity_inputs = this->get_commodity_inputs();
		for (const auto &[commodity, input] : commodity_inputs) {
			if (!commodity->is_storable()) {
				continue;
			}

			while (this->get_stored_commodity(commodity) < this->get_commodity_input(commodity)) {
				co_await this->decrease_commodity_input(commodity, this->get_commodity_input(commodity) - this->get_stored_commodity(commodity));
			}
			assert_throw(this->get_stored_commodity(commodity) >= this->get_commodity_input(commodity));
		}

		//reduce inputs from the storage for the next turn (for production this turn it had already been subtracted)
		for (const auto &[commodity, input] : this->get_commodity_inputs()) {
			try {
				if (!commodity->is_storable()) {
					const decimillesimal_int output = this->get_commodity_output(commodity);
					if (input > output) {
						throw std::runtime_error(std::format("Input for non-storable commodity \"{}\" ({}) is greater than its output ({}).", commodity->get_identifier(), input.to_string(), output.to_string()));
					}
					continue;
				}
				
				assert_throw(this->get_stored_commodity(commodity) >= input);

				this->change_stored_commodity(commodity, -input);
			} catch (...) {
				std::throw_with_nested(std::runtime_error("Error processing input storage reduction for commodity \"" + commodity->get_identifier() + "\"."));
			}
		}
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error doing production for domain \"{}\".", this->domain->get_identifier())));
	}
}

QCoro::Task<void> domain_economy::pay_maintenance()
{
	const int effective_consumption = std::max(this->get_game_data()->get_consumption_int(), 0);
	const decimillesimal_int base_consumption_cost = decimillesimal_int(effective_consumption) * defines::get()->get_domain_income_unit_value();
	const decimillesimal_int consumption_cost = this->get_inflated_value(base_consumption_cost);
	const decimillesimal_int paid_consumption_cost = decimillesimal_int::min(consumption_cost, this->get_stored_commodity(defines::get()->get_wealth_commodity()));
	if (paid_consumption_cost != 0) {
		this->change_stored_commodity(defines::get()->get_wealth_commodity(), -paid_consumption_cost);

		this->domain->get_turn_data()->add_expense_transaction(expense_transaction_type::consumption, paid_consumption_cost, nullptr, decimillesimal_int(0), this->domain);
	}

	std::vector<military_unit *> military_units_to_disband;

	if (paid_consumption_cost < consumption_cost) {
		//increase unrest if the domain cannot pay for its consumption
		//increase unrest by decreasing province loyalty
		co_await this->get_game_data()->change_province_loyalty(-2);

		decimillesimal_int remaining_unpaid_consumption_cost = this->get_deinflated_value(consumption_cost - paid_consumption_cost) / defines::get()->get_domain_income_unit_value();

		for (auto iterator = this->domain->get_military()->get_military_units().rbegin(); iterator != this->domain->get_military()->get_military_units().rend(); ++iterator) {
			const qunique_ptr<military_unit> &military_unit = *iterator;
			if (military_unit->get_type()->get_consumption() > 0) {
				military_units_to_disband.push_back(military_unit.get());
				remaining_unpaid_consumption_cost -= decimillesimal_int(military_unit->get_type()->get_consumption());

				if (remaining_unpaid_consumption_cost <= 0) {
					break;
				}
			}
		}
	}

	for (const qunique_ptr<military_unit> &military_unit : this->domain->get_military()->get_military_units()) {
		if (vector::contains(military_units_to_disband, military_unit.get())) {
			continue;
		}

		for (const auto &[commodity, base_maintenance_cost] : military_unit->get_type()->get_maintenance_commodity_costs()) {
			const decimillesimal_int maintenance_cost = commodity->is_wealth() ? this->get_inflated_value(base_maintenance_cost) : base_maintenance_cost;
			if (this->get_stored_commodity(commodity) >= maintenance_cost) {
				this->change_stored_commodity(commodity, -maintenance_cost);

				if (commodity == defines::get()->get_wealth_commodity()) {
					this->domain->get_turn_data()->add_expense_transaction(expense_transaction_type::military_maintenance, maintenance_cost, nullptr, decimillesimal_int(0), this->domain);
				} else {
					this->domain->get_turn_data()->add_expense_transaction(expense_transaction_type::military_maintenance, decimillesimal_int(0), commodity, maintenance_cost, this->domain);
				}
			} else {
				military_units_to_disband.push_back(military_unit.get());
			}
		}
	}

	for (military_unit *military_unit : military_units_to_disband) {
		this->domain->get_turn_data()->add_disbanded_military_unit(military_unit->get_type());
		co_await military_unit->disband(false);
	}
}

void domain_economy::do_trade()
{
	try {
		assert_throw(!this->get_game_data()->is_under_anarchy());

		const std::vector<const metternich::domain *> trade_domains = this->get_trade_domains_by_priority();

		commodity_map<decimillesimal_int> offers = this->get_offers();
		for (auto &[commodity, offer] : offers) {
			const decimillesimal_int price = game::get()->get_price(commodity);

			for (const metternich::domain *other_domain : trade_domains) {
				domain_economy *other_domain_economy = other_domain->get_economy();

				const decimillesimal_int bid = other_domain_economy->get_bid(commodity);
				if (bid != 0) {
					decimillesimal_int sold_quantity = decimillesimal_int::min(offer, bid);
					sold_quantity = decimillesimal_int::min(sold_quantity, (other_domain_economy->get_wealth() / other_domain_economy->get_inflated_value(price)));

					if (sold_quantity > 0) {
						this->do_sale(other_domain, commodity, sold_quantity, true, true);

						offer -= sold_quantity;

						if (offer == 0) {
							break;
						}
					}
				}
			}
		}
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error doing trade for domain \"{}\".", this->domain->get_identifier())));
	}
}

QCoro::Task<void> domain_economy::do_population_needs_purchasing(commodity_map<decimillesimal_int> &remaining_demands, const std::map<food_type, std::vector<const commodity *>> &food_type_commodities, const std::vector<const commodity *> &food_commodities, const std::map<luxury_type, std::vector<const commodity *>> &luxury_type_commodities)
{
	assert_throw(!this->get_game_data()->is_under_anarchy());

	std::vector<const metternich::domain *> trade_domains = { this->domain };
	vector::merge(trade_domains, this->get_trade_domains_by_priority());

	const std::vector<population_unit *> &domain_population_units = this->get_game_data()->get_population_units();

	std::vector<population_unit *> sorted_population_units = domain_population_units;

	//shuffle the population units, so that for the same strata, population unit starvation effects will be randomized
	vector::shuffle(sorted_population_units);

	std::stable_sort(sorted_population_units.begin(), sorted_population_units.end(), [](const population_unit *lhs, const population_unit *rhs) {
		//higher stratas consume food first
		return lhs->get_type()->get_strata() > rhs->get_type()->get_strata();
	});

	std::unordered_map<const site *, decimillesimal_int> remaining_free_food_consumption_per_holding;
	for (const site *site : this->get_game_data()->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		remaining_free_food_consumption_per_holding[site] = site->get_game_data()->get_free_food_consumption();
	}

	for (population_unit *population_unit : sorted_population_units) {
		co_await population_unit->consume_food(food_type_commodities, food_commodities, remaining_free_food_consumption_per_holding, trade_domains, remaining_demands);
	}

	for (population_unit *population_unit : domain_population_units) {
		population_unit->purchase_needs(luxury_type_commodities, trade_domains, remaining_demands);
	}
}

void domain_economy::do_inflation()
{
	try {
		if (this->get_game_data()->is_under_anarchy()) {
			return;
		}

		this->domain->get_turn_data()->calculate_inflation();
		this->change_inflation(this->domain->get_turn_data()->get_total_inflation_change());

		this->change_inflation(this->get_inflation_change());
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Error doing inflation for domain \"{}\".", this->domain->get_identifier())));
	}
}

QVariantList domain_economy::get_resource_counts_qvariant_list() const
{
	return archimedes::map::to_value_sorted_qvariant_list(this->get_resource_counts());
}

QVariantList domain_economy::get_vassal_resource_counts_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_vassal_resource_counts());
}

const decimillesimal_int &domain_economy::get_wealth() const
{
	return this->get_stored_commodity(defines::get()->get_wealth_commodity());
}

void domain_economy::set_wealth(const decimillesimal_int &wealth)
{
	this->set_stored_commodity(defines::get()->get_wealth_commodity(), wealth);
}

void domain_economy::set_inflation(const decimillesimal_int &inflation)
{
	if (inflation == this->get_inflation()) {
		return;
	}

	if (inflation < 0) {
		this->set_inflation(decimillesimal_int(0));
		return;
	}

	this->inflation = inflation;

	emit inflation_changed();
}

decimillesimal_int domain_economy::get_inflated_value(const decimillesimal_int &value) const
{
	return value * (decimillesimal_int(100) + this->get_inflation()) / 100;
}

decimillesimal_int domain_economy::get_deinflated_value(const decimillesimal_int &value) const
{
	return value * 100 / decimillesimal_int::max((decimillesimal_int(100) + this->get_inflation()), 1);
}

void domain_economy::apply_inflation_to_costs(commodity_map<decimillesimal_int> &costs) const
{
	auto find_iterator = costs.find(defines::get()->get_wealth_commodity());
	if (find_iterator != costs.end()) {
		find_iterator->second = this->get_inflated_value(find_iterator->second);
	}
}

void domain_economy::set_inflation_change(const decimillesimal_int &inflation_change)
{
	if (inflation_change == this->get_inflation_change()) {
		return;
	}

	this->inflation_change = inflation_change;
}

QVariantList domain_economy::get_available_commodities_qvariant_list() const
{
	return container::to_qvariant_list(this->get_available_commodities());
}

QVariantList domain_economy::get_tradeable_commodities_qvariant_list() const
{
	std::vector<const commodity *> tradeable_commodities = container::to_vector(this->get_tradeable_commodities());

	std::sort(tradeable_commodities.begin(), tradeable_commodities.end(), [](const commodity *lhs, const commodity *rhs) {
		if (lhs->get_base_price() != rhs->get_base_price()) {
			return lhs->get_base_price() > rhs->get_base_price();
		}

		return lhs->get_identifier() < rhs->get_identifier();
	});

	return container::to_qvariant_list(tradeable_commodities);
}

void domain_economy::add_tradeable_commodity(const commodity *commodity)
{
	this->tradeable_commodities.insert(commodity);

	this->set_default_min_commodity_storage(commodity);
	this->set_default_max_commodity_storage(commodity);

	emit tradeable_commodities_changed();
}

void domain_economy::remove_tradeable_commodity(const commodity *commodity)
{
	this->set_min_commodity_storage(commodity, 0);
	this->set_max_commodity_storage(commodity, 0);
	this->set_bid(commodity, decimillesimal_int(0));
	this->set_offer(commodity, decimillesimal_int(0));

	this->tradeable_commodities.erase(commodity);

	emit tradeable_commodities_changed();
}

bool domain_economy::can_trade_luxury_type(const luxury_type luxury_type) const
{
	for (const commodity *commodity : commodity::get_luxury_type_commodities(luxury_type)) {
		if (this->can_trade_commodity(commodity)) {
			return true;
		}
	}
	
	return false;
}

QVariantList domain_economy::get_stored_commodities_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_stored_commodities());
}

const decimillesimal_int &domain_economy::get_stored_commodity(const metternich::commodity *commodity) const
{
	assert_throw(commodity != nullptr);

	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->stored_commodities, commodity, zero);
}

QString domain_economy::get_stored_commodity_qstring(const metternich::commodity *commodity) const
{
	assert_throw(commodity != nullptr);

	return commodity->value_to_qstring(this->get_stored_commodity(commodity));
}

qint64 domain_economy::get_stored_commodity_int(const commodity *commodity) const
{
	return this->get_stored_commodity(commodity).to_int64();
}

const commodity_unit *domain_economy::get_stored_commodity_unit(const metternich::commodity *commodity) const
{
	assert_throw(commodity != nullptr);

	return commodity->get_unit(this->get_stored_commodity(commodity));
}

void domain_economy::set_stored_commodity(const commodity *commodity, const decimillesimal_int &value)
{
	if (!commodity->is_enabled()) {
		return;
	}

	if (value == this->get_stored_commodity(commodity)) {
		return;
	}

	if (value < 0 && !commodity->is_negative_allowed()) {
		throw std::runtime_error(std::format("Tried to set the storage of commodity \"{}\" for domain \"{}\" to a negative number.", commodity->get_identifier(), this->domain->get_identifier()));
	}

	if (commodity->is_convertible_to_wealth()) {
		assert_throw(value > 0);
		const decimillesimal_int wealth_conversion_income = commodity->get_wealth_value() * value;
		const decimillesimal_int gained_wealth = this->add_population_wealth(wealth_conversion_income);
		this->add_tributable_commodity(defines::get()->get_wealth_commodity(), gained_wealth, income_transaction_type::treasure_fleet);
		this->domain->get_turn_data()->add_income_transaction(income_transaction_type::liquidated_riches, gained_wealth, commodity, value);
		return;
	}

	if (!commodity->is_abstract() || commodity->has_special_storage_capacity()) {
		const int64_t storage_capacity = this->get_storage_capacity_for_commodity(commodity);
		if (value > decimillesimal_int(storage_capacity)) {
			this->set_stored_commodity(commodity, decimillesimal_int(storage_capacity));
			return;
		}
	}

	if (value == 0) {
		this->stored_commodities.erase(commodity);
	} else {
		this->stored_commodities[commodity] = value;
	}

	if (this->can_trade_commodity(commodity)) {
		if (this->get_offer(commodity) > value) {
			this->set_offer(commodity, decimillesimal_int::max(decimillesimal_int(0), value));
		}
	}

	if (commodity == defines::get()->get_wealth_commodity() && this->domain->get_government()->get_ruler() != nullptr) {
		emit this->domain->get_government()->get_ruler()->get_game_data()->wealth_changed();
	}

	if (game::get()->is_running()) {
		emit stored_commodities_changed();
	}
}

void domain_economy::add_tributable_commodity(const commodity *commodity, const decimillesimal_int &tributable_quantity, const income_transaction_type tribute_income_type)
{
	assert_throw(commodity != nullptr);
	assert_throw(tributable_quantity >= 0);
	assert_throw(tribute_income_type == income_transaction_type::tariff || tribute_income_type == income_transaction_type::treasure_fleet || tribute_income_type == income_transaction_type::tribute);

	if (tributable_quantity == 0) {
		return;
	}

	const metternich::domain *overlord = this->domain->get_diplomacy()->get_overlord();
	if (overlord == nullptr) {
		this->change_stored_commodity(commodity, tributable_quantity);
		return;
	}

	assert_throw(this->domain->get_diplomacy()->get_subject_type() != nullptr);

	const int tribute_rate = this->get_overlord_commodity_tribute_rate(commodity);

	if (tribute_rate == 0) {
		this->change_stored_commodity(commodity, decimillesimal_int(tributable_quantity));
		return;
	}

	const decimillesimal_int tribute = tributable_quantity * tribute_rate / 100;
	const decimillesimal_int tributed_quantity = tributable_quantity - tribute;

	overlord->get_economy()->add_tributable_commodity(commodity, tribute, tribute_income_type);

	this->change_stored_commodity(commodity, tributed_quantity);

	if (tribute != 0 && commodity == defines::get()->get_wealth_commodity()) {
		overlord->get_turn_data()->add_income_transaction(tribute_income_type, tribute, nullptr, decimillesimal_int(0), this->domain);
		this->domain->get_turn_data()->add_expense_transaction(expense_transaction_type::tribute, tribute, nullptr, decimillesimal_int(0), overlord);
	}
}

decimillesimal_int domain_economy::add_population_wealth(const decimillesimal_int & wealth)
{
	const int64_t weighted_population_size = this->get_game_data()->get_population()->get_weighted_size();

	if (weighted_population_size == 0) {
		return wealth;
	}
	
	decimillesimal_int remaining_wealth = wealth;

	for (population_unit *population_unit : this->get_game_data()->get_population_units()) {
		const population_strata population_unit_strata = population_unit->get_type()->get_strata();
		const int64_t population_unit_weighted_size = population_unit->get_weighted_size();
		const decimillesimal_int population_unit_income = wealth * population_unit_weighted_size / weighted_population_size;
		const decimillesimal_int taxed_population_unit_income = population_unit_income * (100 - this->get_population_strata_tax_rate(population_unit_strata)) / 100;
		population_unit->change_wealth(taxed_population_unit_income);
		remaining_wealth -= taxed_population_unit_income;
	}

	assert_throw(remaining_wealth >= 0);

	return remaining_wealth;
}

void domain_economy::set_storage_capacity(const int64_t capacity)
{
	if (capacity == this->get_storage_capacity()) {
		return;
	}

	const int64_t old_capacity = this->get_storage_capacity();

	this->storage_capacity = capacity;

	const commodity_map<int64_t> max_commodity_storages_copy = this->get_max_commodity_storages();
	for (auto &[commodity, max_storage] : max_commodity_storages_copy) {
		if (max_storage == old_capacity) {
			this->set_max_commodity_storage(commodity, std::max(capacity, 0ll));
		}
	}

	if (game::get()->is_running()) {
		emit storage_capacity_changed();
	}
}

QVariantList domain_economy::get_commodity_storage_capacities_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_commodity_storage_capacities());
}

qint64 domain_economy::get_commodity_storage_capacity(const commodity *commodity) const
{
	return archimedes::map::get_or_default(this->commodity_storage_capacities, commodity);
}

QCoro::Task<void> domain_economy::set_commodity_storage_capacity(const commodity *commodity, const int64_t capacity)
{
	assert_throw(commodity->has_special_storage_capacity());

	const int64_t old_capacity = this->get_commodity_storage_capacity(commodity);
	if (capacity == old_capacity) {
		co_return;
	}

	this->commodity_storage_capacities[commodity] = capacity;

	if (commodity->is_manpower() && capacity < 0) {
		co_await this->decrease_manpower_commodity_usage(commodity);
		co_return;
	}

	assert_throw(capacity >= 0);

	if (capacity == 0) {
		this->commodity_storage_capacities.erase(commodity);
	}

	const int64_t change = capacity - old_capacity;
	if (change < 0 && this->get_stored_commodity(commodity) > decimillesimal_int(capacity)) {
		this->set_stored_commodity(commodity, decimillesimal_int(capacity));
	}

	if (game::get()->is_running()) {
		emit commodity_storage_capacities_changed();
	}
}

QCoro::Task<void> domain_economy::change_commodity_storage_capacity(const commodity *commodity, const int64_t change)
{
	co_await this->set_commodity_storage_capacity(commodity, this->get_commodity_storage_capacity(commodity) + change);
}

QCoro::Task<void> domain_economy::update_regency_storage_capacity()
{
	const character *ruler = this->domain->get_government()->get_ruler();
	if (ruler == nullptr) {
		//do not update the regency capacity when the domain has no ruler, since this may be a transitional state between rulers
		co_return;
	}

	//the maximum possible stored regency is 2x the reputation of the ruler
	co_await this->set_commodity_storage_capacity(defines::get()->get_regency_commodity(), ruler->get_game_data()->get_reputation() * 2);
}

int64_t domain_economy::get_storage_capacity_for_commodity(const commodity *commodity) const
{
	if (commodity->has_special_storage_capacity()) {
		return this->get_commodity_storage_capacity(commodity);
	}

	return this->get_storage_capacity();
}

QCoro::Task<void> domain_economy::decrease_manpower_commodity_usage(const commodity *commodity)
{
	assert_throw(commodity->is_manpower());

	std::vector<military_unit *> military_units;
	for (const auto &military_unit : this->get_game_data()->get_military()->get_military_units()) {
		if (military_unit->get_type()->get_commodity_costs().contains(commodity)) {
			this->domain->get_turn_data()->add_disbanded_military_unit(military_unit->get_type());
			co_await military_unit->disband(false);
			co_return;
		}
	}

	assert_throw(false);
}

QVariantList domain_economy::get_commodity_inputs_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_commodity_inputs());
}

const decimillesimal_int &domain_economy::get_commodity_input(const commodity *commodity) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->commodity_inputs, commodity, zero);
}

int domain_economy::get_commodity_input(const QString &commodity_identifier) const
{
	return this->get_commodity_input(commodity::get(commodity_identifier.toStdString())).to_int();
}

void domain_economy::change_commodity_input(const commodity *commodity, const decimillesimal_int &change, const bool change_input_storage)
{
	if (change == 0) {
		return;
	}

	const decimillesimal_int old_input = this->get_commodity_input(commodity);

	if (commodity->is_storable() && change_input_storage) {
		this->change_stored_commodity(commodity, old_input);
	}

	const decimillesimal_int new_input = (this->commodity_inputs[commodity] += change);

	assert_throw(new_input >= 0);

	if (new_input == 0) {
		this->commodity_inputs.erase(commodity);
	}

	if (commodity->is_storable() && change_input_storage) {
		this->change_stored_commodity(commodity, -new_input);
	}

	if (game::get()->is_running()) {
		emit commodity_inputs_changed();
	}
}

bool domain_economy::can_change_commodity_input(const commodity *commodity, const decimillesimal_int &change) const
{
	if (change <= 0) {
		return true;
	}

	if (commodity->is_storable()) {
		if (this->get_stored_commodity(commodity) < change) {
			return false;
		}
	} else {
		//for non-storable commodities, the commodity output is used directly instead of storage
		if (this->get_net_commodity_output(commodity) < change) {
			return false;
		}
	}

	return true;
}

QCoro::Task<void> domain_economy::decrease_commodity_input(const commodity *commodity, decimillesimal_int decrease)
{
	assert_throw(decrease >= 0);

	for (const site *site : this->get_game_data()->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		const data_entry_map<employment_type, int64_t> employment_sizes = site->get_game_data()->get_effective_employment_sizes();
		for (const auto &[employment_type, employment_size] : employment_sizes) {
			if (!employment_type->get_input_commodities().contains(commodity)) {
				continue;
			}

			const int throughput_modifier = employment_type->get_output_commodity() ? site->get_game_data()->get_total_commodity_throughput_modifier(employment_type->get_output_commodity()) : 0;
			const decimillesimal_int employment_input = employment_type->get_input_for_employment_size(commodity, employment_size, throughput_modifier);

			decimillesimal_int employment_input_decrease;
			int64_t unemployment_size = 0;
			if (employment_input <= decrease) {
				unemployment_size = employment_size;
				employment_input_decrease = employment_input;
			} else {
				const int64_t new_employment_size = employment_type->get_employment_size_for_input(commodity, employment_input - decrease, throughput_modifier);
				unemployment_size = employment_size - new_employment_size;
				employment_input_decrease = employment_input - employment_type->get_input_for_employment_size(commodity, new_employment_size, throughput_modifier);
				assert_throw(unemployment_size > 0);
				assert_throw(employment_input_decrease >= 0);
			}

			co_await site->get_game_data()->decrease_employment(employment_type, unemployment_size, false, true);
			decrease -= employment_input_decrease;

			if (decrease <= 0) {
				break;
			}
		}

		if (decrease <= 0) {
			break;
		}
	}

	assert_throw(decrease <= 0);
}

QVariantList domain_economy::get_commodity_outputs_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_commodity_outputs());
}

const decimillesimal_int &domain_economy::get_commodity_output(const commodity *commodity) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->commodity_outputs, commodity, zero);
}

qint64 domain_economy::get_commodity_output_int(const commodity *commodity) const
{
	return this->get_commodity_output(commodity).to_int64();
}

QString domain_economy::get_commodity_output_qstring(const metternich::commodity *commodity) const
{
	assert_throw(commodity != nullptr);

	return QString::fromStdString(commodity->value_to_string(this->get_commodity_output(commodity), false));
}

QString domain_economy::get_commodity_output_wealth_value_qstring(const metternich::commodity *commodity) const
{
	assert_throw(commodity != nullptr);

	return defines::get()->get_wealth_commodity()->value_to_qstring(this->get_commodity_output(commodity) * commodity->get_wealth_value());
}

void domain_economy::change_commodity_output(const commodity *commodity, const decimillesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const decimillesimal_int old_output = this->get_commodity_output(commodity);

	const decimillesimal_int &new_output = (this->commodity_outputs[commodity] += change);

	assert_throw(new_output >= 0);

	if (new_output == 0) {
		this->commodity_outputs.erase(commodity);
	}

	if (game::get()->is_running()) {
		emit commodity_outputs_changed();
	}
}

void domain_economy::calculate_site_commodity_outputs()
{
	for (const site *site : this->get_game_data()->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		site->get_game_data()->calculate_commodity_outputs();
	}
}

void domain_economy::calculate_site_commodity_output(const commodity *commodity)
{
	for (const site *site : this->get_game_data()->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		if (!site->get_game_data()->produces_commodity(commodity) && !site->get_game_data()->get_base_commodity_outputs().contains(commodity)) {
			continue;
		}

		site->get_game_data()->calculate_commodity_outputs();
	}
}

int domain_economy::get_food_output() const
{
	int food_output = 0;

	for (const auto &[commodity, output] : this->get_commodity_outputs()) {
		if (commodity->is_food()) {
			food_output += output.to_int();
		}
	}

	return food_output;
}

bool domain_economy::produces_commodity(const commodity *commodity) const
{
	if (this->get_commodity_output(commodity).to_int() > 0) {
		return true;
	}

	for (const province *province : this->get_game_data()->get_provinces()) {
		if (province->get_game_data()->produces_commodity(commodity)) {
			return true;
		}
	}

	return false;
}

QString domain_economy::get_food_type_consumption_qstring(const QString &food_type_identifier) const
{
	try {
		const food_type food_type = string::to_enum<metternich::food_type>(food_type_identifier.toStdString());

		decimillesimal_int total_food_type_consumption;

		for (const site *site : this->get_game_data()->get_sites()) {
			if (!site->is_holding() || !site->get_game_data()->is_built()) {
				continue;
			}

			const std::map<metternich::food_type, decimillesimal_int> holding_food_consumption = site->get_game_data()->get_food_consumption();
			const auto find_iterator = holding_food_consumption.find(food_type);
			if (find_iterator != holding_food_consumption.end()) {
				total_food_type_consumption += find_iterator->second;
			}
		}

		return QString::fromStdString(total_food_type_consumption.to_formatted_string(true));
	} catch (...) {
		exception::report(std::current_exception());
		return QString();
	}
}

void domain_economy::set_province_taxation_type(const metternich::province_taxation_type province_taxation_type)
{
	assert_throw(province_taxation_type != province_taxation_type::none);

	if (province_taxation_type == this->get_province_taxation_type()) {
		return;
	}

	this->province_taxation_type = province_taxation_type;

	for (const province *province : this->get_game_data()->get_provinces()) {
		province->get_game_data()->update_province_level_taxation();
	}
}

void domain_economy::update_attribute_taxation()
{
	this->change_commodity_output(defines::get()->get_wealth_commodity(), -this->attribute_taxation);

	int taxation_efficiency_modifier = this->get_taxation_efficiency_modifier();
	if (this->get_game_data()->get_holding_count() > 0) {
		int holding_average_taxation_efficiency_modifier = 0;
		for (const site *site : this->get_game_data()->get_sites()) {
			if (!site->is_holding() || !site->get_game_data()->is_built()) {
				continue;
			}

			holding_average_taxation_efficiency_modifier += site->get_game_data()->get_province()->get_game_data()->get_taxation_efficiency_modifier();
		}
		holding_average_taxation_efficiency_modifier /= this->get_game_data()->get_holding_count();
		taxation_efficiency_modifier += holding_average_taxation_efficiency_modifier;
	}

	//update wealth income from attributes
	this->attribute_taxation = decimillesimal_int(0);

	for (const auto &[attribute, attribute_value] : this->get_game_data()->get_attribute_values()) {
		if (!attribute->is_taxable()) {
			continue;
		}

		const dice &check_dice = attribute->get_check_dice();

		decimillesimal_int average_result = check_dice.get_average(defines::get()->get_domain_income_unit_value());

		average_result += attribute_value.to_int() * defines::get()->get_domain_income_unit_value();
		average_result -= this->get_game_data()->get_effective_unrest() * defines::get()->get_domain_income_unit_value();
		average_result /= 3;

		average_result *= this->get_game_data()->get_attribute_check_chance(attribute);
		average_result /= 100;

		if (taxation_efficiency_modifier != 0) {
			average_result *= 100 + taxation_efficiency_modifier;
			average_result /= 100;
		}

		if (average_result < 0) {
			continue;
		}

		this->attribute_taxation += average_result;
	}

	this->change_commodity_output(defines::get()->get_wealth_commodity(), this->attribute_taxation);
}

QVariantList domain_economy::get_min_commodity_storages_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_min_commodity_storages());
}

qint64 domain_economy::get_min_commodity_storage(const metternich::commodity *commodity) const
{
	return archimedes::map::get_or_default(this->min_commodity_storages, commodity);
}

void domain_economy::set_min_commodity_storage(const commodity *commodity, const int64_t value)
{
	if (value == this->get_min_commodity_storage(commodity)) {
		return;
	}

	assert_throw(this->can_trade_commodity(commodity));

	if (value == 0) {
		this->min_commodity_storages.erase(commodity);
	} else {
		this->min_commodity_storages[commodity] = value;
	}

	emit min_commodity_storages_changed();
}

QVariantList domain_economy::get_max_commodity_storages_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_max_commodity_storages());
}

qint64 domain_economy::get_max_commodity_storage(const metternich::commodity *commodity) const
{
	return archimedes::map::get_or_default(this->max_commodity_storages, commodity);
}

void domain_economy::set_max_commodity_storage(const commodity *commodity, const int64_t value)
{
	if (value == this->get_max_commodity_storage(commodity)) {
		return;
	}

	assert_throw(this->can_trade_commodity(commodity));
	assert_throw(value >= 0);

	if (value == 0) {
		this->max_commodity_storages.erase(commodity);
	} else {
		this->max_commodity_storages[commodity] = value;
	}

	emit max_commodity_storages_changed();
}

QVariantList domain_economy::get_bids_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_bids());
}

const decimillesimal_int &domain_economy::get_bid(const commodity *commodity) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->bids, commodity, zero);
}

void domain_economy::set_bid(const commodity *commodity, const decimillesimal_int &value)
{
	if (value == this->get_bid(commodity)) {
		return;
	}

	assert_throw(this->can_trade_commodity(commodity));
	assert_throw(value >= 0);

	if (value == 0) {
		this->bids.erase(commodity);
	} else {
		this->set_offer(commodity, decimillesimal_int(0));
		this->bids[commodity] = value;
	}

	if (game::get()->is_running()) {
		emit bids_changed();
	}
}

void domain_economy::prepare_bids()
{
	for (const auto &[commodity, min_storage] : this->get_min_commodity_storages()) {
		const decimillesimal_int stored_quantity = this->get_stored_commodity(commodity);
		if (stored_quantity < decimillesimal_int(min_storage)) {
			const decimillesimal_int bid_quantity = decimillesimal_int(min_storage) - stored_quantity;
			log_trace(std::format("Domain \"{}\" is bidding for {} of the \"{}\" commodity, since the stored amount of {} is lower than the minimum storage of {}.", this->domain->get_identifier(), bid_quantity.to_string(), commodity->get_identifier(), stored_quantity.to_string(), min_storage));
			this->set_bid(commodity, bid_quantity);
		}
	}
}

QVariantList domain_economy::get_offers_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_offers());
}

const decimillesimal_int &domain_economy::get_offer(const commodity *commodity) const
{
	static constexpr decimillesimal_int zero;
	return archimedes::map::get_or_default(this->offers, commodity, zero);
}

void domain_economy::set_offer(const commodity *commodity, const decimillesimal_int &value)
{
	if (value == this->get_offer(commodity)) {
		return;
	}

	assert_throw(this->can_trade_commodity(commodity));
	assert_throw(value >= 0);

	if (value > this->get_stored_commodity(commodity)) {
		this->set_offer(commodity, this->get_stored_commodity(commodity));
		return;
	}

	if (value == 0) {
		this->offers.erase(commodity);
	} else {
		this->set_bid(commodity, decimillesimal_int(0));
		this->offers[commodity] = value;
	}

	if (game::get()->is_running()) {
		emit offers_changed();
	}
}

void domain_economy::prepare_offers()
{
	for (const auto &[commodity, stored_quantity] : this->get_stored_commodities()) {
		if (!this->can_trade_commodity(commodity)) {
			continue;
		}

		const decimillesimal_int max_storage = decimillesimal_int(this->get_max_commodity_storage(commodity));
		if (stored_quantity > max_storage) {
			const decimillesimal_int offered_quantity = stored_quantity - max_storage;
			log_trace(std::format("Domain \"{}\" is offering {} of the \"{}\" commodity, since the stored amount of {} is higher than the maximum storage of {}.", this->domain->get_identifier(), offered_quantity.to_string(), commodity->get_identifier(), stored_quantity.to_string(), max_storage.to_string()));
			this->set_offer(commodity, offered_quantity);
		}
	}
}

bool domain_economy::can_trade_with(const metternich::domain *other_domain) const
{
	if (other_domain == this->domain) {
		return true;
	}

	if (vector::contains(this->get_tradeable_domains(), other_domain)) {
		return true;
	}

	return false;
}

const std::vector<const domain *> &domain_economy::get_tradeable_domains() const
{
	return this->tradeable_domains;
}

void domain_economy::update_tradeable_domains()
{
	std::vector<const metternich::domain *> tradeable_domains;

	for (const province *border_province : this->get_game_data()->get_border_provinces()) {
		for (const metternich::province *neighbor_province : border_province->get_game_data()->get_neighbor_provinces()) {
			const metternich::province_game_data *neighbor_province_game_data = neighbor_province->get_game_data();
			if (neighbor_province_game_data->get_owner() == this->domain || neighbor_province_game_data->get_owner() == nullptr) {
				continue;
			}

			if (!vector::contains(tradeable_domains, neighbor_province_game_data->get_owner())) {
				tradeable_domains.push_back(neighbor_province_game_data->get_owner());
			}
		}
	}

	for (const province *province : this->get_game_data()->get_holding_provinces()) {
		for (const metternich::domain *holding_domain : province->get_game_data()->get_holding_domains()) {
			if (holding_domain == this->domain) {
				continue;
			}

			if (!vector::contains(tradeable_domains, holding_domain)) {
				tradeable_domains.push_back(holding_domain);
			}
		}

		//allow domains to trade with any other domain that they share an active trade route with
		for (const route *route : province->get_game_data()->get_active_routes()) {
			if (!route->is_trade_route()) {
				continue;
			}

			for (const metternich::province *route_province : route->get_path_provinces()) {
				if (route_province == province) {
					continue;
				}

				for (const metternich::domain *holding_domain : route_province->get_game_data()->get_holding_domains()) {
					if (holding_domain == this->domain) {
						continue;
					}

					if (!vector::contains(tradeable_domains, holding_domain)) {
						tradeable_domains.push_back(holding_domain);
					}
				}
			}
		}
	}

	if (this->get_game_data()->is_coastal()) {
		//allow trading by sea if within naval range
		for (const province *province : this->get_game_data()->get_naval_range_coastal_provinces()) {
			for (const metternich::domain *holding_domain : province->get_game_data()->get_holding_domains()) {
				if (holding_domain == this->domain) {
					continue;
				}

				if (!vector::contains(tradeable_domains, holding_domain)) {
					tradeable_domains.push_back(holding_domain);
				}
			}
		}
	}

	this->tradeable_domains = std::move(tradeable_domains);
}

std::vector<const domain *> domain_economy::get_trade_domains_by_priority() const
{
	//get the known domains and sort them by priority
	std::vector<const metternich::domain *> domains = container::to_vector(this->domain->get_diplomacy()->get_known_domains());

	std::erase_if(domains, [this](const metternich::domain *domain) {
		return !this->can_trade_with(domain) && !domain->get_economy()->can_trade_with(this->domain);
	});

	std::sort(domains.begin(), domains.end(), [this](const metternich::domain *lhs, const metternich::domain *rhs) {
		if (this->domain->get_diplomacy()->is_vassal_of(lhs) != this->domain->get_diplomacy()->is_vassal_of(rhs)) {
			return this->domain->get_diplomacy()->is_vassal_of(lhs);
		}

		if (this->domain->get_diplomacy()->is_any_vassal_of(lhs) != this->domain->get_diplomacy()->is_any_vassal_of(rhs)) {
			return this->domain->get_diplomacy()->is_any_vassal_of(lhs);
		}

		//give trade priority by opinion
		const int lhs_opinion = this->domain->get_diplomacy()->get_opinion_of(lhs);
		const int rhs_opinion = this->domain->get_diplomacy()->get_opinion_of(rhs);

		if (lhs_opinion != rhs_opinion) {
			return lhs_opinion > rhs_opinion;
		}

		return lhs->get_identifier() < rhs->get_identifier();
	});

	return domains;
}

void domain_economy::do_sale(const metternich::domain *other_domain, const commodity *commodity, const decimillesimal_int &sold_quantity, const bool state_purchase, const bool is_bid)
{
	this->change_offer(commodity, -sold_quantity);
	this->change_stored_commodity(commodity, -sold_quantity);

	const decimillesimal_int price = game::get()->get_price(commodity);
	const decimillesimal_int sale_income = price * sold_quantity;
	const decimillesimal_int gained_wealth = this->add_population_wealth(sale_income);
	this->add_tributable_commodity(defines::get()->get_wealth_commodity(), gained_wealth, income_transaction_type::tariff);
	this->domain->get_turn_data()->add_income_transaction(income_transaction_type::sale, gained_wealth, commodity, sold_quantity, other_domain != this->domain ? other_domain : nullptr);

	domain_diplomacy *other_domain_diplomacy = other_domain->get_diplomacy();
	domain_economy *other_domain_economy = other_domain->get_economy();

	if (state_purchase) {
		other_domain_economy->change_stored_commodity(commodity, sold_quantity);

		//inflation affects the expense, but not the gained wealth by the seller, because it represents monetary inflation causing economic costs
		const decimillesimal_int purchase_expense = other_domain_economy->get_inflated_value(price) * sold_quantity;

		other_domain_economy->change_wealth(-purchase_expense);
		other_domain->get_turn_data()->add_expense_transaction(expense_transaction_type::purchase, purchase_expense, commodity, sold_quantity, this->domain);

		if (is_bid) {
			other_domain_economy->change_bid(commodity, -sold_quantity);
		}
	}

	//improve relations between the two domains after they traded (even if it was not a state purchase)
	if (this->domain != other_domain) {
		this->domain->get_diplomacy()->change_base_opinion(other_domain, 1);
		other_domain_diplomacy->change_base_opinion(this->domain, 1);
	}
}

int domain_economy::get_commodity_need(const metternich::commodity *commodity) const
{
	return archimedes::map::get_or_default(this->commodity_needs, commodity);
}

void domain_economy::calculate_commodity_needs()
{
	this->commodity_needs.clear();
}

int domain_economy::get_population_strata_tax_rate(const population_strata strata) const
{
	return archimedes::map::get_or_default(this->population_strata_tax_rates, strata);
}

void domain_economy::set_population_strata_tax_rate(const population_strata strata, const int value)
{
	if (value == this->get_population_strata_tax_rate(strata)) {
		return;
	}

	assert_throw(value >= 0);
	assert_throw(value <= 100);

	if (value == 0) {
		this->population_strata_tax_rates.erase(strata);
	} else {
		this->population_strata_tax_rates[strata] = value;
	}
}

int domain_economy::get_vassal_commodity_tribute_rate(const government_type *government_type, const commodity *commodity) const
{
	const auto find_iterator = this->vassal_commodity_tribute_rates.find(government_type);

	if (find_iterator != this->vassal_commodity_tribute_rates.end()) {
		return archimedes::map::get_or_default(find_iterator->second, commodity);
	}

	return 0;
}

void domain_economy::change_vassal_commodity_tribute_rate(const government_type *government_type, const commodity *commodity, const int change)
{
	if (change == 0) {
		return;
	}

	for (const metternich::domain *vassal : this->domain->get_diplomacy()->get_vassals()) {
		if (vassal->get_game_data()->get_government_type() == government_type) {
			const int tribute_rate = vassal->get_economy()->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
			this->get_game_data()->change_economic_score(-vassal->get_game_data()->get_economic_score() * tribute_rate / 100);
		}
	}

	const int new_value = (this->vassal_commodity_tribute_rates[government_type][commodity] += change);

	if (new_value == 0) {
		this->vassal_commodity_tribute_rates[government_type].erase(commodity);

		if (this->vassal_commodity_tribute_rates[government_type].empty()) {
			this->vassal_commodity_tribute_rates.erase(government_type);
		}
	}

	for (const metternich::domain *vassal : this->domain->get_diplomacy()->get_vassals()) {
		if (vassal->get_game_data()->get_government_type() == government_type) {
			const int tribute_rate = vassal->get_economy()->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
			this->get_game_data()->change_economic_score(vassal->get_game_data()->get_economic_score() * tribute_rate / 100);
		}
	}
}

int domain_economy::get_overlord_commodity_tribute_rate(const commodity *commodity) const
{
	const metternich::domain *overlord = this->domain->get_diplomacy()->get_overlord();
	if (overlord == nullptr) {
		return 0;
	}

	const int tribute_rate = overlord->get_economy()->get_vassal_commodity_tribute_rate(this->get_game_data()->get_government_type(), commodity) * (100 + this->get_overlord_commodity_tribute_rate_modifier(commodity)) / 100;
	return tribute_rate;
}

int domain_economy::get_overlord_commodity_tribute_rate_modifier(const commodity *commodity) const
{
	return archimedes::map::get_or_default(this->overlord_commodity_tribute_rate_modifiers, commodity);
}

void domain_economy::change_overlord_commodity_tribute_rate_modifier(const commodity *commodity, const int change)
{
	if (change == 0) {
		return;
	}

	if (this->domain->get_diplomacy()->get_overlord() != nullptr) {
		const int tribute_rate = this->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
		this->domain->get_diplomacy()->get_overlord()->get_game_data()->change_economic_score(-this->get_game_data()->get_economic_score() * tribute_rate / 100);
	}

	const int new_value = (this->overlord_commodity_tribute_rate_modifiers[commodity] += change);

	if (new_value == 0) {
		this->overlord_commodity_tribute_rate_modifiers.erase(commodity);
	}

	if (this->domain->get_diplomacy()->get_overlord() != nullptr) {
		const int tribute_rate = this->get_overlord_commodity_tribute_rate(defines::get()->get_wealth_commodity());
		this->domain->get_diplomacy()->get_overlord()->get_game_data()->change_economic_score(this->get_game_data()->get_economic_score() * tribute_rate / 100);
	}
}

void domain_economy::change_toll_rate(const int change)
{
	if (change == 0) {
		return;
	}

	std::vector<const route *> affected_routes;
	for (const province *province : this->get_game_data()->get_provinces()) {
		for (const route *route : province->get_game_data()->get_active_routes()) {
			if (route->is_trade_route() && !vector::contains(affected_routes, route)) {
				affected_routes.push_back(route);
			}
		}
	}
	for (const route *route : affected_routes) {
		route->get_game_data()->apply_output(-1);
	}

	this->toll_rate += change;

	for (const route *route : affected_routes) {
		route->get_game_data()->apply_output(1);
	}
}

void domain_economy::on_employment_capacity_modifier_changed(const employment_capacity_type *capacity_type)
{
	//recalculate the affected employment capacity for holdings in this domain
	for (const site *site : this->get_game_data()->get_sites()) {
		if (!site->is_holding() || !site->get_game_data()->is_built()) {
			continue;
		}

		site->get_game_data()->calculate_employment_capacity(capacity_type);
	}
}

void domain_economy::on_commodity_output_modifier_changed(const commodity *commodity)
{
	this->calculate_site_commodity_output(commodity);
}

const centesimal_int &domain_economy::get_capital_commodity_output_modifier(const commodity *commodity) const
{
	static constexpr centesimal_int zero;
	return archimedes::map::get_or_default(this->capital_commodity_output_modifiers, commodity, zero);
}

void domain_economy::set_capital_commodity_output_modifier(const commodity *commodity, const centesimal_int &value)
{
	if (value == this->get_capital_commodity_output_modifier(commodity)) {
		return;
	}

	if (value == 0) {
		this->capital_commodity_output_modifiers.erase(commodity);
	} else {
		this->capital_commodity_output_modifiers[commodity] = value;
	}

	if (this->get_game_data()->get_capital() != nullptr) {
		this->get_game_data()->get_capital()->get_game_data()->calculate_commodity_outputs();
	}
}

void domain_economy::on_throughput_modifier_changed()
{
	this->calculate_site_commodity_outputs();
}

void domain_economy::on_commodity_throughput_modifier_changed(const commodity *commodity)
{
	this->calculate_site_commodity_output(commodity);
}

const commodity_map<int> &domain_economy::get_building_commodity_bonuses(const building_type *building) const
{
	static const commodity_map<int> empty_map;
	return archimedes::map::get_or_default(this->building_commodity_bonuses, building, empty_map);
}

int domain_economy::get_building_commodity_bonus(const commodity *commodity, const building_type *building) const
{
	return archimedes::map::get_or_default(this->get_building_commodity_bonuses(building), commodity);
}

void domain_economy::change_building_commodity_bonus(const building_type *building, const commodity *commodity, const int change)
{
	if (change == 0) {
		return;
	}

	const int count = (this->building_commodity_bonuses[building][commodity] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->building_commodity_bonuses[building].erase(commodity);

		if (this->building_commodity_bonuses[building].empty()) {
			this->building_commodity_bonuses.erase(building);
		}
	}

	for (const province *province : this->get_game_data()->get_provinces()) {
		for (const site *holding : province->get_game_data()->get_holding_sites()) {
			if (!holding->get_game_data()->is_built()) {
				continue;
			}

			if (holding->get_game_data()->has_building(building)) {
				holding->get_game_data()->change_base_commodity_output(commodity, decimillesimal_int(change));
			}
		}
	}
}

int domain_economy::get_commodity_bonus_for_tile_threshold(const commodity *commodity, const int threshold) const
{
	const auto find_iterator = this->commodity_bonuses_for_tile_thresholds.find(commodity);

	if (find_iterator != this->commodity_bonuses_for_tile_thresholds.end()) {
		return archimedes::map::get_or_default(find_iterator->second, threshold);
	}

	return 0;
}

void domain_economy::set_commodity_bonus_for_tile_threshold(const commodity *commodity, const int threshold, const int value)
{
	const int old_value = this->get_commodity_bonus_for_tile_threshold(commodity, threshold);

	if (value == old_value) {
		return;
	}

	if (value == 0) {
		this->commodity_bonuses_for_tile_thresholds[commodity].erase(threshold);

		if (this->commodity_bonuses_for_tile_thresholds[commodity].empty()) {
			this->commodity_bonuses_for_tile_thresholds.erase(commodity);
		}
	} else {
		this->commodity_bonuses_for_tile_thresholds[commodity][threshold] = value;
	}

	for (const province *province : this->get_game_data()->get_provinces()) {
		province->get_game_data()->change_commodity_bonus_for_tile_threshold(commodity, threshold, value - old_value);
	}
}

const centesimal_int &domain_economy::get_commodity_bonus_per_population(const commodity *commodity) const
{
	static const centesimal_int zero;
	return archimedes::map::get_or_default(this->commodity_bonuses_per_population, commodity, zero);
}

void domain_economy::change_commodity_bonus_per_population(const commodity *commodity, const centesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const centesimal_int count = (this->commodity_bonuses_per_population[commodity] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->commodity_bonuses_per_population.erase(commodity);
	}

	for (const province *province : this->get_game_data()->get_provinces()) {
		for (const site *site : province->get_game_data()->get_sites()) {
			if (!site->get_game_data()->can_have_population() || !site->get_game_data()->is_built()) {
				continue;
			}

			site->get_game_data()->calculate_commodity_outputs();
		}
	}
}

const centesimal_int &domain_economy::get_holding_commodity_bonus(const commodity *commodity) const
{
	static const centesimal_int zero;
	return archimedes::map::get_or_default(this->holding_commodity_bonuses, commodity, zero);
}

void domain_economy::change_holding_commodity_bonus(const commodity *commodity, const centesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const centesimal_int count = (this->holding_commodity_bonuses[commodity] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->holding_commodity_bonuses.erase(commodity);
	}

	for (const province *province : this->get_game_data()->get_provinces()) {
		for (const site *holding : province->get_game_data()->get_holding_sites()) {
			if (!holding->get_game_data()->is_built()) {
				continue;
			}

			holding->get_game_data()->change_base_commodity_output(commodity, decimillesimal_int(change));
		}
	}
}

const centesimal_int &domain_economy::get_capital_commodity_bonus(const commodity *commodity) const
{
	static const centesimal_int zero;
	return archimedes::map::get_or_default(this->capital_commodity_bonuses, commodity, zero);
}

void domain_economy::change_capital_commodity_bonus(const commodity *commodity, const centesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const centesimal_int count = (this->capital_commodity_bonuses[commodity] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->capital_commodity_bonuses.erase(commodity);
	}

	if (this->get_game_data()->get_capital() != nullptr) {
		this->get_game_data()->get_capital()->get_game_data()->calculate_commodity_outputs();
	}
}

const centesimal_int &domain_economy::get_capital_commodity_bonus_per_population(const commodity *commodity) const
{
	static const centesimal_int zero;
	return archimedes::map::get_or_default(this->capital_commodity_bonuses_per_population, commodity, zero);
}

void domain_economy::change_capital_commodity_bonus_per_population(const commodity *commodity, const centesimal_int &change)
{
	if (change == 0) {
		return;
	}

	const centesimal_int count = (this->capital_commodity_bonuses_per_population[commodity] += change);

	assert_throw(count >= 0);

	if (count == 0) {
		this->capital_commodity_bonuses_per_population.erase(commodity);
	}

	if (this->get_game_data()->get_capital() != nullptr) {
		this->get_game_data()->get_capital()->get_game_data()->calculate_commodity_outputs();
	}
}

void domain_economy::change_taxation_efficiency_modifier(const int change)
{
	if (change == 0) {
		return;
	}

	this->taxation_efficiency_modifier += change;

	this->update_attribute_taxation();

	for (const province *province : this->get_game_data()->get_provinces()) {
		province->get_game_data()->update_province_level_taxation();

		emit province->get_game_data()->taxation_efficiency_changed();
	}
}

void domain_economy::on_trade_efficiency_modifier_changed(const int old_value, const int new_value)
{
	const int change = new_value - old_value;

	for (const province *province : this->get_game_data()->get_provinces()) {
		province->get_game_data()->change_trade_efficiency_modifier(change);
	}

	for (const site *site : this->get_game_data()->get_sites()) {
		site->get_game_data()->change_trade_efficiency_modifier(change);
	}
}

void domain_economy::on_trade_power_modifier_changed(const int old_value, const int new_value)
{
	const int change = new_value - old_value;

	for (const site *site : this->get_game_data()->get_sites()) {
		site->get_game_data()->change_trade_power_modifier(change);
	}
}

}

#include "moc_domain_economy.cpp"
