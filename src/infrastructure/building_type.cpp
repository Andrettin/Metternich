#include "metternich.h"

#include "infrastructure/building_type.h"

#include "culture/cultural_group.h"
#include "culture/culture.h"
#include "database/defines.h"
#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "economy/commodity.h"
#include "economy/employment_type.h"
#include "infrastructure/building_class.h"
#include "infrastructure/building_slot_type.h"
#include "infrastructure/construction_type.h"
#include "infrastructure/holding_defines.h"
#include "infrastructure/holding_type.h"
#include "item/item_creation_type.h"
#include "map/province_defines.h"
#include "map/site.h"
#include "population/population_defines.h"
#include "script/condition/and_condition.h"
#include "script/condition/capital_condition.h"
#include "script/condition/provincial_capital_condition.h"
#include "script/effect/capital_effect.h"
#include "script/effect/effect_list.h"
#include "script/factor.h"
#include "script/modifier.h"
#include "technology/technology.h"
#include "ui/ui_defines.h"
#include "unit/civilian_unit_type.h"
#include "unit/military_unit_category.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/log_util.h"
#include "util/map_util.h"
#include "util/number_util.h"
#include "util/string_conversion_util.h"
#include "util/vector_util.h"

namespace metternich {

const std::set<std::string> building_type::database_dependencies = {
	//so that commodity units are present
	commodity::class_identifier,
	//so that employment types are defined for employment type modifiers
	employment_type::class_identifier
};

building_type::building_type(const std::string &identifier) : named_data_entry(identifier)
{
}

building_type::~building_type()
{
}

void building_type::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	static const std::string level_suffix = "_level";

	if (key == "wealth_cost") {
		this->wealth_cost = defines::get()->get_wealth_commodity()->string_to_value(value);
	} else if (key.ends_with(level_suffix) && construction_type::try_get(key.substr(0, key.size() - level_suffix.size())) != nullptr) {
		const construction_type *construction_type = construction_type::get(key.substr(0, key.size() - level_suffix.size()));
		const centesimal_int construction_level(value);
		this->construction_levels[construction_type] = construction_level;
		this->total_construction_level += construction_level;
	} else {
		named_data_entry::process_gsml_property(property);
	}
}

void building_type::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "holding_types") {
		for (const std::string &value : values) {
			holding_type *holding_type = holding_type::get(value);
			holding_type->add_building_type(this);
			this->holding_types.push_back(holding_type);
		}
	} else if (tag == "required_buildings") {
		for (const std::string &value : values) {
			const building_type *required_building = building_type::get(value);
			this->required_buildings.push_back(required_building);
		}
	} else if (tag == "builder_civilian_unit_types") {
		for (const std::string &value : values) {
			civilian_unit_type *civilian_unit_type = civilian_unit_type::get(value);
			civilian_unit_type->add_buildable_building(this);
			this->builder_civilian_unit_types.push_back(civilian_unit_type);
		}
	} else if (tag == "recruited_civilian_unit_types") {
		for (const std::string &value : values) {
			this->recruited_civilian_unit_types.push_back(civilian_unit_type::get(value));
		}
	} else if (tag == "recruited_military_unit_categories") {
		for (const std::string &value : values) {
			this->recruited_military_unit_categories.push_back(string::to_enum<military_unit_category>(value));
		}
	} else if (tag == "commodity_costs") {
		commodity::parse_values(scope, this->commodity_costs);
	} else if (tag == "commodity_cost_weights") {
		scope.to_map(this->commodity_cost_weights);
	} else if (tag == "cost_factor") {
		auto factor = std::make_unique<metternich::factor<site>>(100);
		factor->process_gsml_data(scope);
		this->cost_factor = std::move(factor);
	} else if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<site>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "build_conditions") {
		auto conditions = std::make_unique<and_condition<site>>();
		conditions->process_gsml_data(scope);
		this->build_conditions = std::move(conditions);
	} else if (tag == "free_on_start_conditions") {
		auto conditions = std::make_unique<and_condition<site>>();
		conditions->process_gsml_data(scope);
		this->free_on_start_conditions = std::move(conditions);
	} else if (tag == "modifier") {
		this->modifier = std::make_unique<metternich::modifier<const site>>();
		this->modifier->process_gsml_data(scope);
	} else if (tag == "province_modifier") {
		this->province_modifier = std::make_unique<metternich::modifier<const province>>();
		this->province_modifier->process_gsml_data(scope);
	} else if (tag == "domain_modifier") {
		this->domain_modifier = std::make_unique<metternich::modifier<const domain>>();
		this->domain_modifier->process_gsml_data(scope);
	} else if (tag == "weighted_domain_modifier") {
		this->weighted_domain_modifier = std::make_unique<metternich::modifier<const domain>>();
		this->weighted_domain_modifier->process_gsml_data(scope);
	} else if (tag == "effects") {
		auto effect_list = std::make_unique<metternich::effect_list<const site>>();
		effect_list->process_gsml_data(scope);
		this->effects = std::move(effect_list);
	} else if (tag == "item_creation_types") {
		for (const std::string &value : values) {
			this->item_creation_types.push_back(item_creation_type::get(value));
		}
	} else {
		data_entry::process_gsml_scope(scope);
	}
}

void building_type::initialize()
{
	assert_throw(this->building_class != nullptr);
	this->building_class->add_building_type(this);
	this->building_class->get_slot_type()->add_building_type(this);

	if (this->commodity_cost_weights.empty()) {
		this->commodity_cost_weights[defines::get()->get_wealth_commodity()] = 1;
	}

	if (this->wealth_cost != 0) {
		assert_throw(this->commodity_costs.empty());

		this->commodity_costs = commodity::weights_to_costs(this->wealth_cost, this->commodity_cost_weights);

		this->wealth_cost = decimillesimal_int(0);
	}

	if (this->culture != nullptr) {
		assert_throw(this->culture->get_building_class_type(this->get_building_class()) == nullptr);

		this->culture->set_building_class_type(this->get_building_class(), this);
	} else if (this->cultural_group != nullptr) {
		assert_throw(this->cultural_group->get_building_class_type(this->get_building_class()) == nullptr);

		this->cultural_group->set_building_class_type(this->get_building_class(), this);
	} else if (this->holding_site != nullptr) {
		assert_throw(this->holding_site->get_building_class_type(this->get_building_class()) == nullptr);

		this->holding_site->set_building_class_type(this->get_building_class(), this);
	} else {
		this->building_class->set_default_building_type(this);
	}

	if (this->base_building != nullptr) {
		this->base_building->derived_buildings.push_back(this);
	}

	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_building(this);
	}

	if (this->is_capital_only()) {
		if (this->get_conditions() == nullptr) {
			this->conditions = std::make_unique<and_condition<site>>();
		}

		this->conditions->add_condition(std::make_unique<capital_condition<site>>(true));
	}

	if (this->is_provincial_capital_only()) {
		if (this->get_conditions() == nullptr) {
			this->conditions = std::make_unique<and_condition<site>>();
		}

		this->conditions->add_condition(std::make_unique<provincial_capital_condition<site>>(true));
	}

	if (this->is_capitol()) {
		this->capital_only = true;

		if (this->get_effects() == nullptr) {
			this->effects = std::make_unique<metternich::effect_list<const site>>();
		}

		this->effects->add_effect(std::make_unique<capital_effect<const site>>(true));
	}

	if (this->is_provincial_capitol()) {
		this->provincial_capital_only = true;
	}

	this->calculate_level();

	named_data_entry::initialize();
}

void building_type::check() const
{
	assert_throw(this->get_portrait() != nullptr);
	assert_throw(this->get_icon() != nullptr);

	if (this->get_holding_site() != nullptr && !vector::contains(this->get_holding_types(), this->get_holding_site()->get_holding_type())) {
		throw std::runtime_error(std::format("Building type \"{}\" can only be built in holding site \"{}\", but the latter does not have a holding type allowed for the building.", this->get_identifier(), this->get_holding_site()->get_identifier()));
	}

	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}

	if (this->get_build_conditions() != nullptr) {
		this->get_build_conditions()->check_validity();
	}

	if (this->get_free_on_start_conditions() != nullptr) {
		this->get_free_on_start_conditions()->check_validity();
	}

	if (this->get_base_building() == this) {
		throw std::runtime_error(std::format("Building type \"{}\" is based on itself.", this->get_identifier()));
	}

	if (vector::contains(this->get_required_buildings(), this)) {
		throw std::runtime_error(std::format("Building type \"{}\" requires itself.", this->get_identifier()));
	}

	if (this->get_holding_types().empty()) {
		throw std::runtime_error(std::format("Building type \"{}\" does not have any holding types listed for it.", this->get_identifier()));
	}

	if (!this->is_ruin()) {
		if (this->get_builder_civilian_unit_types().empty()) {
			throw std::runtime_error(std::format("Non-ruin building type \"{}\" has no builder civilian unit types.", this->get_identifier()));
		}

		if (this->get_construction_skill() == nullptr) {
			throw std::runtime_error(std::format("Non-ruin building type \"{}\" has no construction skill.", this->get_identifier()));
		}
	}

	if (this->get_free_on_start_extra_technology().has_value() && this->get_required_technology() == nullptr) {
		throw std::runtime_error(std::format("Building type \"{}\" has a free on start extra technology value, but no required technology.", this->get_identifier()));
	}
}

const building_slot_type *building_type::get_slot_type() const
{
	return this->get_building_class()->get_slot_type();
}

void building_type::calculate_level()
{
	if (this->base_building != nullptr) {
		if (this->base_building->get_level() == 0) {
			this->base_building->initialize();
		}

		this->level = this->base_building->get_level() + 1;
	} else {
		this->level = 1;
	}
}

QVariantList building_type::get_recruited_civilian_unit_types_qvariant_list() const
{
	return container::to_qvariant_list(this->get_recruited_civilian_unit_types());
}

QVariantList building_type::get_recruited_military_unit_categories_qvariant_list() const
{
	return container::to_qvariant_list(this->get_recruited_military_unit_categories());
}

const centesimal_int &building_type::get_construction_level(const construction_type *construction_type) const
{
	static constexpr centesimal_int zero;
	return archimedes::map::get_or_default(this->construction_levels, construction_type, zero);
}

int64_t building_type::get_population_capacity_for_province_level(const int province_level, const centesimal_int &province_total_holding_level) const
{
	assert_throw(this->get_holding_level() > 0);

	return (decimillesimal_int(province_defines::get()->get_province_population_capacity_level_per_level()) * province_level * this->get_holding_level() / centesimal_int::max(province_total_holding_level, 1) * population_defines::get()->get_base_population_size()).to_int64();
}

commodity_map<decimillesimal_int> building_type::get_commodity_costs_for_site(const site *site) const
{
	assert_throw(site != nullptr);

	commodity_map<decimillesimal_int> costs = this->get_commodity_costs();

	const holding_type *holding_type = site->get_game_data()->get_holding_type();

	const province *province = site->get_game_data()->get_province();

	if (this->get_holding_level() > 0) {
		assert_throw(holding_type != nullptr);
		const centesimal_int holding_level_change = site->get_game_data()->get_building_holding_level_change(this, this->get_slot_type());

		for (const auto &[commodity, level_cost] : holding_type->get_level_commodity_costs()) {
			costs[commodity] += level_cost * holding_level_change;
		}

		for (const auto &[commodity, level_cost_per_level] : holding_type->get_level_commodity_costs_per_level()) {
			for (int i = 0; i < holding_level_change.to_int(); ++i) {
				const decimillesimal_int level_cost = level_cost_per_level * (site->get_game_data()->get_holding_level() + 1 + i);
				costs[commodity] += level_cost;
			}

			if (holding_level_change.get_fractional_value() != 0) {
				const centesimal_int holding_level_change_fraction = centesimal_int::from_value(holding_level_change.get_fractional_value());

				const decimillesimal_int level_cost = level_cost_per_level * (site->get_game_data()->get_holding_level() + 1 + holding_level_change.to_int());
				costs[commodity] += level_cost * holding_level_change_fraction;
			}
		}

		//if increasing the holding level will also increase the province level, then the building costs more
		if (holding_type->get_domain_skill() != nullptr) {
			const centesimal_int new_domain_skill_total_holding_level = site->get_game_data()->get_province()->get_game_data()->get_domain_skill_total_holding_level(holding_type->get_domain_skill()) + holding_level_change;
			if (new_domain_skill_total_holding_level.to_int() > province->get_game_data()->get_level()) {
				const int province_level_change = std::min(new_domain_skill_total_holding_level.to_int(), province->get_game_data()->get_max_level()) - province->get_game_data()->get_level();
				for (int i = 0; i < province_level_change; ++i) {
					for (const auto &[commodity, base_level_cost_per_level] : province_defines::get()->get_province_level_commodity_costs_per_level()) {
						decimillesimal_int level_cost_per_level = decimillesimal_int(base_level_cost_per_level);
						if (commodity == defines::get()->get_wealth_commodity()) {
							level_cost_per_level *= defines::get()->get_domain_income_unit_value();
						}
						costs[commodity] += level_cost_per_level * (province->get_game_data()->get_level() + 1 + i);
					}
				}
			}
		}
	}

	for (const auto &[construction_type, construction_level] : this->get_construction_levels()) {
		assert_throw(holding_type != nullptr);
		const centesimal_int construction_level_change = site->get_game_data()->get_building_construction_level_change(construction_type, this);
		const centesimal_int total_construction_level = site->get_game_data()->get_construction_level(construction_type) + construction_level_change;

		for (const auto &[commodity, level_cost] : construction_type->get_level_commodity_costs()) {
			decimillesimal_int construction_cost = (level_cost * construction_level_change);

			if (construction_type == holding_defines::get()->get_fortification_construction_type()) {
				if (site->get_game_data()->get_owner() == province->get_game_data()->get_owner() && total_construction_level > province->get_game_data()->get_fortification_level() && commodity == defines::get()->get_wealth_commodity()) {
					//double the wealth cost if fortifying the holding would increase the province's fortification level
					construction_cost *= 2;
				}

				if (total_construction_level > site->get_game_data()->get_holding_level()) {
					//double the cost if fortifying beyond the holding level
					construction_cost *= 2;
				}
			}

			costs[commodity] += construction_cost;
		}

		for (const auto &[commodity, level_cost_per_level] : construction_type->get_level_commodity_costs_per_level()) {
			for (int i = 0; i < construction_level_change.to_int(); ++i) {
				const decimillesimal_int construction_cost = (level_cost_per_level * (site->get_game_data()->get_construction_level(construction_type) + 1 + i));
				costs[commodity] += construction_cost;
			}

			if (construction_level_change.get_fractional_value() != 0) {
				const centesimal_int construction_level_change_fraction = centesimal_int::from_value(construction_level_change.get_fractional_value());

				const decimillesimal_int construction_cost = level_cost_per_level * (site->get_game_data()->get_construction_level(construction_type) + 1 + construction_level_change.to_int());
				costs[commodity] += construction_cost * construction_level_change_fraction;
			}
		}
	}

	if (costs.contains(defines::get()->get_wealth_commodity()) && !this->commodity_cost_weights.empty() && (!this->commodity_cost_weights.contains(defines::get()->get_wealth_commodity()) || this->commodity_cost_weights.size() > 1)) {
		const commodity_map<decimillesimal_int> weighted_commodity_costs = commodity::weights_to_costs(costs.find(defines::get()->get_wealth_commodity())->second, this->commodity_cost_weights);

		for (const auto &[weighted_commodity, weighted_cost] : weighted_commodity_costs) {
			costs[weighted_commodity] += weighted_cost;
		}

		costs.erase(defines::get()->get_wealth_commodity());
	}

	const domain *domain = site->get_game_data()->get_owner();
	if (domain != nullptr) {
		for (auto &[commodity, cost] : costs) {
			if (domain->get_game_data()->get_building_cost_efficiency_modifier() != 0) {
				const int cost_efficiency_modifier = domain->get_game_data()->get_building_cost_efficiency_modifier() + domain->get_game_data()->get_building_class_cost_efficiency_modifier(this->get_building_class());
				if (cost_efficiency_modifier >= 0) {
					cost *= 100;
					cost /= 100 + cost_efficiency_modifier;
				} else {
					cost *= 100 + std::abs(cost_efficiency_modifier);
					cost /= 100;
				}
			}
		}
	}

	if (this->get_cost_factor() != nullptr) {
		for (auto &[commodity, cost] : costs) {
			cost = decimillesimal_int(this->get_cost_factor()->calculate(site, cost));
		}
	}

	for (auto &[commodity, cost] : costs) {
		cost = decimillesimal_int::max(cost, decimillesimal_int::from_value(1));
	}

	return costs;
}

QString building_type::get_commodity_costs_string_for_site(const metternich::site *site, const bool single_line) const
{
	std::string str;

	const commodity_map<decimillesimal_int> commodity_costs = this->get_commodity_costs_for_site(site);

	for (const auto &[commodity, cost] : commodity_costs) {
		if (cost == 0) {
			continue;
		}

		if (str.empty()) {
			str = "Costs:";
			if (single_line) {
				str += " ";
			} else {
				str += "\n";
			}
		} else {
			if (single_line) {
				str += ", ";
			} else {
				str += "\n";
			}
		}

		str += commodity->value_to_string(cost, commodity != defines::get()->get_wealth_commodity());
		if (commodity != defines::get()->get_wealth_commodity()) {
			str += " " + commodity->get_name();
		}
	}

	return QString::fromStdString(str);
}

std::string building_type::get_modifier_string(const site *site, const bool single_line) const
{
	std::string str;

	const std::string separator = single_line ? ", " : "\n";

	if (this->get_holding_level() != 0) {
		if (!str.empty()) {
			str += separator;
		}

		const QColor &number_color = this->get_holding_level() < 0 ? ui_defines::get()->get_red_text_color() : ui_defines::get()->get_green_text_color();
		str += std::format("Holding Level: {}", string::colored(this->get_holding_level().to_signed_string(), number_color));
	}

	const domain *domain = site->get_game_data()->get_owner();

	for (const auto &[construction_type, construction_level] : this->get_construction_levels()) {
		if (construction_type->shows_level()) {
			if (!str.empty()) {
				str += separator;
			}

			const QColor &number_color = construction_level < 0 ? ui_defines::get()->get_red_text_color() : ui_defines::get()->get_green_text_color();
			str += std::format("{} Level: {}", construction_type->get_name(), string::colored(construction_level.to_signed_string(), number_color));
		}

		const int construction_level_int = construction_level.to_int();

		const metternich::modifier<const metternich::site> *construction_level_modifier = construction_type->get_level_modifier(construction_level_int);
		if (construction_level_modifier != nullptr) {
			if (!str.empty()) {
				str += separator;
			}

			str += single_line ? construction_level_modifier->get_single_line_string(site) : construction_level_modifier->get_string(site);
		}

		const metternich::modifier<const metternich::domain> *construction_level_domain_modifier = construction_type->get_level_domain_modifier(construction_level_int);
		if (construction_level_domain_modifier != nullptr) {
			if (!str.empty()) {
				str += separator;
			}

			str += single_line ? construction_level_domain_modifier->get_single_line_string(domain) : construction_level_domain_modifier->get_string(domain);
		}
	}

	std::string site_modifier_str;
	if (this->get_modifier() != nullptr) {
		site_modifier_str += single_line ? this->get_modifier()->get_single_line_string(site) : this->get_modifier()->get_string(site);
	}

	const commodity_map<int> building_commodity_bonuses = domain->get_economy()->get_building_commodity_bonuses(this);
	for (const auto &[commodity, bonus] : building_commodity_bonuses) {
		const std::string base_string = commodity->is_storable() ? std::format("{} Output: ", commodity->get_name()) : std::format("{}: ", commodity->get_name());

		const size_t find_pos = site_modifier_str.find(base_string);
		if (find_pos != std::string::npos) {
			const size_t number_start_pos = site_modifier_str.find('>', find_pos) + 2;
			const size_t number_end_pos = site_modifier_str.find('<', number_start_pos);

			if (site_modifier_str.at(number_end_pos - 1) != '%') {
				const std::string number_str = site_modifier_str.substr(number_start_pos, number_end_pos - number_start_pos);
				const int new_number = std::stoi(number_str) + bonus;
				site_modifier_str.replace(number_start_pos, number_end_pos - number_start_pos, std::to_string(new_number));

				continue;
			}
		}

		if (!site_modifier_str.empty()) {
			site_modifier_str += separator;
		}

		const std::string number_str = number::to_signed_string(bonus);
		const QColor &number_color = bonus < 0 ? ui_defines::get()->get_red_text_color() : ui_defines::get()->get_green_text_color();
		const std::string colored_number_str = string::colored(number_str, number_color);

		site_modifier_str += base_string + colored_number_str;
	}

	if (!site_modifier_str.empty()) {
		if (!str.empty()) {
			str += separator;
		}

		str += site_modifier_str;
	}

	if (this->get_province_modifier() != nullptr) {
		if (!str.empty()) {
			str += separator;
		}

		const province *province = site->get_game_data()->get_province();
		str += single_line ? this->get_province_modifier()->get_single_line_string(province) : this->get_province_modifier()->get_string(province);
	}

	if (this->get_domain_modifier() != nullptr) {
		if (!str.empty()) {
			str += separator;
		}

		str += single_line ? this->get_domain_modifier()->get_single_line_string(domain) : this->get_domain_modifier()->get_string(domain);
	}

	if (this->get_weighted_domain_modifier() != nullptr) {
		if (!str.empty()) {
			str += separator;
		}

		const domain_game_data *domain_game_data = domain->get_game_data();
		const decimillesimal_int multiplier = decimillesimal_int(1) / domain_game_data->get_holding_count();
		str += single_line ? this->get_weighted_domain_modifier()->get_single_line_string(domain, multiplier.to_int())  : this->get_weighted_domain_modifier()->get_string(domain, multiplier, 0, false);
	}

	int64_t population_capacity = 0;
	if (this->get_holding_level() > 0) {
		population_capacity += this->get_population_capacity_for_province_level(site->get_game_data()->get_province()->get_game_data()->get_level(), site->get_game_data()->get_province()->get_game_data()->get_total_holding_level());
	}
	if (population_capacity > 0) {
		if (!str.empty()) {
			str += separator;
		}

		const QColor &number_color = ui_defines::get()->get_green_text_color();
		str += std::format("Population Capacity: {}", string::colored(number::to_signed_string(population_capacity), number_color));
	}

	return str;
}

QString building_type::get_effects_string(const metternich::site *site, const bool single_line) const
{
	assert_throw(site->is_holding());

	std::string str = this->get_modifier_string(site, single_line);

	if (this->get_effects() != nullptr) {
		if (!str.empty()) {
			str += single_line ? ", " : "\n";
		}

		const read_only_context ctx(site);
		str += single_line ? this->get_effects()->get_effects_single_line_string(site, ctx) : this->get_effects()->get_effects_string(site, ctx);
	}

	return QString::fromStdString(str);
}

}

#include "moc_building_type.cpp"
