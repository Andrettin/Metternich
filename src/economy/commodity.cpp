#include "metternich.h"

#include "economy/commodity.h"

#include "database/defines.h"
#include "database/gsml_data.h"
#include "economy/commodity_type.h"
#include "economy/commodity_unit.h"
#include "economy/food_type.h"
#include "economy/luxury_type.h"
#include "game/game.h"
#include "game/game_rules.h"
#include "technology/technology.h"
#include "util/assert_util.h"
#include "util/dice.h"
#include "util/map_util.h"
#include "util/number_util.h"
#include "util/string_conversion_util.h"

namespace metternich {

const std::vector<const commodity *> &commodity::get_food_type_commodities(const metternich::food_type food_type)
{
	static const std::vector<const commodity *> empty_vector;
	return archimedes::map::get_or_default(commodity::food_type_commodities, food_type, empty_vector);
}

const std::vector<const commodity *> &commodity::get_luxury_type_commodities(const metternich::luxury_type luxury_type)
{
	static const std::vector<const commodity *> empty_vector;
	return archimedes::map::get_or_default(commodity::luxury_type_commodities, luxury_type, empty_vector);
}

bool commodity::commodity_price_compare(const commodity *lhs, const commodity *rhs)
{
	return game::get()->get_price(lhs) < game::get()->get_price(rhs);
}

void commodity::parse_values(const gsml_data &scope, commodity_map<decimillesimal_int> &values)
{
	scope.for_each_property([&values](const gsml_property &property) {
		const commodity *commodity = commodity::get(property.get_key());
		values[commodity] = commodity->string_to_value(property.get_value());
	});
}

commodity_map<decimillesimal_int> commodity::weights_to_costs(const decimillesimal_int &wealth_cost, const commodity_map<int> &commodity_cost_weights)
{
	commodity_map<decimillesimal_int> commodity_costs;

	if (wealth_cost == 0) {
		return commodity_costs;
	}

	const int total_weight = archimedes::map::get_total_value(commodity_cost_weights);
	assert_throw(total_weight > 0);

	for (const auto &[commodity, cost_weight] : commodity_cost_weights) {
		assert_throw(commodity->get_base_price() > 0);
		commodity_costs[commodity] = wealth_cost * cost_weight / total_weight / commodity->get_base_price();
	}

	return commodity_costs;
}

std::string commodity::costs_to_string(const commodity_map<decimillesimal_int> &costs, const std::string_view separator)
{
	std::string str;

	for (const auto &[commodity, cost] : costs) {
		if (!str.empty()) {
			str += separator;
		}

		str += commodity->value_to_string(cost, true);
	}

	return str;
}

QVariantList commodity::costs_to_qvariant_list(const commodity_map<decimillesimal_int> &costs)
{
	commodity_map<std::string> cost_strings;
	for (const auto &[commodity, cost] : costs) {
		cost_strings[commodity] = commodity->value_to_string(cost, false);
	}

	return archimedes::map::to_qvariant_list(cost_strings);
}

commodity::commodity(const std::string &identifier)
	: named_data_entry(identifier), food_type(food_type::none)
{
}

void commodity::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "units") {
		scope.for_each_property([this](const gsml_property &property) {
			const std::string &key = property.get_key();
			const std::string &value = property.get_value();

			millionesimal_int unit_value = millionesimal_int(key);

			assert_throw(unit_value > 0);

			const commodity_unit *unit = commodity_unit::get(value);

			assert_throw(!this->units.contains(unit_value));
			assert_throw(!this->unit_values.contains(unit));

			this->units[unit_value] = unit;
			this->unit_values[unit] = unit_value;
		});
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void commodity::initialize()
{
	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_commodity(this);
	}

	if (this->is_army_manpower()) {
		this->manpower = true;
	}

	if (this->is_provincial()) {
		this->local = true;
	}

	if (this->get_food_type() != food_type::none) {
		commodity::food_type_commodities[this->get_food_type()].push_back(this);
	}

	if (this->get_luxury_type() != luxury_type::none) {
		commodity::luxury_type_commodities[this->get_luxury_type()].push_back(this);
	}

	named_data_entry::initialize();
}

void commodity::check() const
{
	assert_throw(this->get_type() != commodity_type::none);

	if (this->get_icon() == nullptr) {
		throw std::runtime_error(std::format("Commodity \"{}\" has no icon.", this->get_identifier()));
	}

	if (this->get_tiny_icon() == nullptr) {
		throw std::runtime_error(std::format("Commodity \"{}\" has no tiny icon.", this->get_identifier()));
	}

	assert_throw(this->get_wealth_value() >= 0);

	if (this->is_local()) {
		if (!this->is_abstract()) {
			throw std::runtime_error(std::format("Commodity \"{}\" is local but is not abstract, which is not supported.", this->get_identifier()));
		}

		if (this->is_storable()) {
			throw std::runtime_error(std::format("Commodity \"{}\" is both local and storable, which is not supported.", this->get_identifier()));
		}
	}

	if (this->is_provincial() && !this->is_local()) {
		throw std::runtime_error(std::format("Commodity \"{}\" is provincial but not local.", this->get_identifier()));
	}

	if (!this->is_abstract() && this->is_storable() && this->get_base_price() == 0 && this->get_wealth_value() == 0) {
		throw std::runtime_error(std::format("Non-abstract storable commodity \"{}\" has neither a base price nor a wealth value.", this->get_identifier()));
	}

	if (this->get_base_price() != 0 && this->get_wealth_value() != 0) {
		throw std::runtime_error(std::format("Commodity \"{}\" has both a base price and a wealth value.", this->get_identifier()));
	}

	if (this->has_special_storage_capacity() && !this->is_storable()) {
		throw std::runtime_error(std::format("Non-storable commodity \"{}\" has a special storage capacity.", this->get_identifier()));
	}

	if (this->is_food()) {
		if (!this->is_tradeable()) {
			throw std::runtime_error(std::format("Food commodity \"{}\" is not tradeable.", this->get_identifier()));
		}

		if (this->get_base_price() != commodity::get_food_type_commodities(this->get_food_type()).at(0)->get_base_price()) {
			throw std::runtime_error(std::format("Food commodity \"{}\" has a different base price than other commodities of its food type (\"{}\").", this->get_identifier(), magic_enum::enum_name(this->get_food_type())));
		}
	}

	if (this->is_luxury()) {
		if (!this->is_tradeable()) {
			throw std::runtime_error(std::format("Luxury commodity \"{}\" is not tradeable.", this->get_identifier()));
		}

		if (this->get_base_price() != commodity::get_luxury_type_commodities(this->get_luxury_type()).at(0)->get_base_price()) {
			throw std::runtime_error(std::format("Luxury commodity \"{}\" has a different base price than other commodities of its luxury type (\"{}\").", this->get_identifier(), magic_enum::enum_name(this->get_luxury_type())));
		}
	}
}

bool commodity::is_food() const
{
	return this->get_food_type() != food_type::none;
}

bool commodity::is_luxury() const
{
	return this->get_luxury_type() != luxury_type::none;
}

bool commodity::is_wealth() const
{
	return defines::get()->get_wealth_commodity() == this;
}

bool commodity::is_enabled() const
{
	if (this->required_game_rule != nullptr && game::get()->get_rules() != nullptr) {
		return game::get()->get_rules()->get_value(this->required_game_rule);
	}

	return true;
}

const commodity_unit *commodity::get_unit(const decimillesimal_int &value) const
{
	if (this->units.empty()) {
		return nullptr;
	}

	for (auto it = this->units.rbegin(); it != this->units.rend(); ++it) {
		const auto &[unit_value, unit] = *it;

		if (!unit->is_displayed()) {
			continue;
		}

		if (unit_value < millionesimal_int(decimillesimal_int::from_value(1))) {
			//do not use unit values smaller than the smallest possible non-zero decimillesimal int for display purposes
			continue;
		}

		if (value.abs() >= decimillesimal_int(unit_value)) {
			return unit;
		}
	}

	//if we couldn't get a unit with a value equal to or lower than the given value, use the lowest displayable unit that is not fractional
	for (const auto &[unit_value, unit] : this->units) {
		if (unit_value < 1) {
			continue;
		}

		if (unit->is_displayed()) {
			return unit;
		}
	}

	return nullptr;
}

const metternich::commodity_unit *commodity::get_unit(const int64_t value) const
{
	return this->get_unit(decimillesimal_int(value));
}

const millionesimal_int &commodity::get_unit_value(const commodity_unit *unit) const
{
	const auto find_iterator = this->unit_values.find(unit);

	if (find_iterator != this->unit_values.end()) {
		return find_iterator->second;
	}

	throw std::runtime_error(std::format("Commodity \"{}\" has no value for unit \"{}\".", this->get_identifier(), unit->get_identifier()));
}

qint64 commodity::get_unit_value_int64(const commodity_unit *unit) const
{
	return this->get_unit_value(unit).to_int64();
}

std::pair<std::string, const commodity_unit *> commodity::string_to_number_string_and_unit(const std::string &str) const
{
	const auto [number_str, suffix] = string::to_number_string_and_unit_string(str);

	if (suffix.empty()) {
		return { number_str, nullptr };
	}

	const commodity_unit *unit = commodity_unit::get(suffix);

	return { number_str, unit };
}

decimillesimal_int commodity::string_to_value(const std::string &str) const
{
	try {
		const auto [number_str, unit] = this->string_to_number_string_and_unit(str);
		decimillesimal_int value = decimillesimal_int(number_str);
		if (unit != nullptr) {
			value *= this->get_unit_value(unit);
		}
		return value;
	} catch (...) {
		std::throw_with_nested(std::runtime_error(std::format("Failed to convert string \"{}\" to a value for commodity \"{}\".", str, this->get_identifier())));
	}
}

std::pair<std::variant<decimillesimal_int, dice>, const commodity_unit *> commodity::string_to_value_variant_with_unit(const std::string &str) const
{
	const auto [number_str, unit] = this->string_to_number_string_and_unit(str);

	if (number_str.find("d") != std::string::npos) {
		return { dice(number_str), unit };
	} else {
		return { decimillesimal_int(number_str), unit };
	}
}

std::string commodity::value_to_string(const int64_t value, const bool named) const
{
	std::string str;

	const commodity_unit *unit = this->get_unit(value);
	if (unit != nullptr) {
		const std::string value_for_unit_str = (decimillesimal_int(value) / this->get_unit_value(unit)).to_formatted_string();
		const bool joined = named && !this->is_wealth();
		if (joined) {
			str = std::format("{}{}", value_for_unit_str, unit->get_suffix());
		} else {
			str = std::format("{} {}", value_for_unit_str, unit->get_suffix());
		}
	} else {
		str = number::to_formatted_string(value);
	}

	if (named && !this->is_wealth()) {
		str += std::format(" {}", this->get_name());
	}

	return str;
}

std::string commodity::value_to_string(const decimillesimal_int &value, const bool named) const
{
	decimillesimal_int display_value = value;

	const commodity_unit *unit = this->get_unit(value);
	if (unit != nullptr) {
		display_value = value / this->get_unit_value(unit);
	}

	const std::string value_str = display_value.to_formatted_string(true);

	std::string str;

	if (unit != nullptr) {
		const bool joined = named && !this->is_wealth();
		if (joined) {
			str = std::format("{}{}", value_str, unit->get_suffix());
		} else {
			str = std::format("{} {}", value_str, unit->get_suffix());
		}
	} else {
		str = value_str;
	}

	if (named && !this->is_wealth()) {
		str += std::format(" {}", this->get_name());
	}

	return str;
}

QString commodity::value_to_qstring(const decimillesimal_int &value) const
{
	return QString::fromStdString(this->value_to_string(value, false));
}

QString commodity::value_to_qstring(const int64_t value) const
{
	return QString::fromStdString(this->value_to_string(value, false));
}

QString commodity::get_units_tooltip() const
{
	std::string str;

	const commodity_unit *previous_unit = nullptr;
	millionesimal_int previous_unit_value;
	for (const auto &[unit_value, unit] : this->units) {
		if (!unit->is_displayed()) {
			continue;
		}

		if (previous_unit != nullptr) {
			if (!str.empty()) {
				str += ", ";
			}

			str += std::format("{} {} = 1 {}", (unit_value / previous_unit_value).to_formatted_string(), previous_unit->get_suffix(), unit->get_suffix());
		}

		previous_unit = unit;
		previous_unit_value = unit_value;
	}

	return QString::fromStdString(str);
}

decimillesimal_int commodity::wealth_value_to_value(const decimillesimal_int &wealth_value) const
{
	assert_throw(wealth_value != 0);

	const decimillesimal_int commodity_base_price = decimillesimal_int::max(this->get_base_price(), this->get_wealth_value());
	assert_throw(commodity_base_price > 0);

	const decimillesimal_int result = wealth_value / commodity_base_price;
	return result;
}

int64_t commodity::wealth_value_to_value(const int64_t wealth_value) const
{
	return this->wealth_value_to_value(decimillesimal_int(wealth_value)).to_int64();
}

}

#include "moc_commodity.cpp"
