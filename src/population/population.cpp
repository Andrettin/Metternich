#include "metternich.h"

#include "population/population.h"

#include "culture/culture.h"
#include "database/gsml_data.h"
#include "domain/ideology.h"
#include "domain/policy.h"
#include "game/game.h"
#include "population/population_holder.h"
#include "population/population_strata.h"
#include "population/population_type.h"
#include "population/population_unit.h"
#include "religion/religion.h"
#include "species/phenotype.h"
#include "util/assert_util.h"
#include "util/map_util.h"
#include "util/vector_util.h"

namespace metternich {

void population::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "population_unit_count") {
		this->population_unit_count = std::stoi(value);
	} else if (key == "size") {
		this->size = std::stoll(value);
	} else if (key == "main_culture") {
		this->main_culture = culture::get(value);
	} else if (key == "main_religion") {
		this->main_religion = religion::get(value);
	} else if (key == "literate_size") {
		this->literate_size = std::stoll(value);
	} else if (key == "total_consciousness") {
		this->total_consciousness = decimillesimal_int(value);
	} else if (key == "total_militancy") {
		this->total_militancy = decimillesimal_int(value);
	} else {
		throw std::runtime_error(std::format("Invalid population property: \"{}\".", key));
	}
}

void population::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "type_sizes") {
		scope.to_map(this->type_sizes);
	} else if (tag == "culture_sizes") {
		scope.to_map(this->culture_sizes);
	} else if (tag == "religion_sizes") {
		scope.to_map(this->religion_sizes);
	} else if (tag == "phenotype_sizes") {
		scope.to_map(this->phenotype_sizes);
	} else if (tag == "ideology_sizes") {
		scope.to_map(this->ideology_sizes);
	} else if (tag == "issue_sizes") {
		scope.to_map(this->issue_sizes);
	} else {
		throw std::runtime_error(std::format("Invalid population scope: \"{}\".", tag));
	}
}

gsml_data population::to_gsml_data(const std::string_view tag) const
{
	gsml_data data(!tag.empty() ? std::string(tag) : "population");

	data.add_property("population_unit_count", std::to_string(this->population_unit_count));
	data.add_property("size", std::to_string(this->size));
	data.add_property("literate_size", std::to_string(this->literate_size));
	data.add_property("total_consciousness", this->total_consciousness.to_string());
	data.add_property("total_militancy", this->total_militancy.to_string());

	if (this->main_culture != nullptr) {
		data.add_property("main_culture", this->main_culture->get_identifier());
	}

	if (this->main_religion != nullptr) {
		data.add_property("main_religion", this->main_religion->get_identifier());
	}

	if (!this->type_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->type_sizes, "type_sizes"));
	}

	if (!this->culture_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->culture_sizes, "culture_sizes"));
	}

	if (!this->religion_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->religion_sizes, "religion_sizes"));
	}

	if (!this->phenotype_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->phenotype_sizes, "phenotype_sizes"));
	}

	if (!this->ideology_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->ideology_sizes, "ideology_sizes"));
	}

	if (!this->issue_sizes.empty()) {
		data.add_child(gsml_data::from_map(this->issue_sizes, "issue_sizes"));
	}

	return data;
}

void population::change_population_unit_count(const int change)
{
	if (change == 0) {
		return;
	}

	this->population_unit_count += change;

	for (population *upper_population : this->upper_populations) {
		upper_population->change_population_unit_count(change);
	}

	if (game::get()->is_running()) {
		emit population_unit_count_changed();
	}
}

QCoro::Task<void> population::change_size(const int64_t change)
{
	if (change == 0) {
		co_return;
	}

	const decimillesimal_int old_average_militancy = this->get_average_militancy();

	this->size += change;

	assert_throw(this->size >= 0);

	for (population *upper_population : this->upper_populations) {
		co_await upper_population->change_size(change);
	}

	const decimillesimal_int new_average_militancy = this->get_average_militancy();
	if (new_average_militancy != old_average_militancy && this->population_holder != nullptr) {
		co_await this->population_holder->on_average_militancy_changed(old_average_militancy, new_average_militancy);
	}

	if (game::get()->is_running()) {
		emit size_changed();
	}
}

int64_t population::get_weighted_size() const
{
	int64_t weighted_population_size = 0;

	for (const auto &[population_type, population_type_size] : this->get_type_sizes()) {
		int64_t weighted_population_type_size = population_type_size;
		weighted_population_type_size *= get_population_strata_income_weight(population_type->get_strata());
		weighted_population_size += weighted_population_type_size;
	}

	return weighted_population_size;
}

QVariantList population::get_type_sizes_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_type_sizes());
}

qint64 population::get_type_size(const metternich::population_type *type) const
{
	return archimedes::map::get_or_default(this->get_type_sizes(), type);
}

QCoro::Task<void> population::change_type_size(const population_type *type, const int64_t change)
{
	if (change == 0) {
		co_return;
	}

	const int64_t size = (this->type_sizes[type] += change);

	assert_throw(size >= 0);

	if (size == 0) {
		this->type_sizes.erase(type);
	}

	for (population *upper_population : this->upper_populations) {
		co_await upper_population->change_type_size(type, change);
	}

	if (game::get()->is_running()) {
		emit type_sizes_changed();
	}

	if (this->population_holder != nullptr) {
		co_await this->population_holder->on_population_type_size_changed(type, change);
	}
}

QVariantList population::get_culture_sizes_qvariant_list() const
{
	QVariantList sizes = archimedes::map::to_qvariant_list(this->get_culture_sizes());
	std::sort(sizes.begin(), sizes.end(), [](const QVariant &lhs, const QVariant &rhs) {
		return lhs.toMap().value("value").toLongLong() > rhs.toMap().value("value").toLongLong();
	});
	return sizes;
}

int64_t population::get_culture_size(const culture *culture) const
{
	return archimedes::map::get_or_default(this->get_culture_sizes(), culture);
}

void population::change_culture_size(const culture *culture, const int64_t change)
{
	if (change == 0) {
		return;
	}

	const int64_t size = (this->culture_sizes[culture] += change);

	assert_throw(size >= 0);

	if (size == 0) {
		this->culture_sizes.erase(culture);
	}

	for (population *upper_population : this->upper_populations) {
		upper_population->change_culture_size(culture, change);
	}

	this->calculate_main_culture();

	if (game::get()->is_running()) {
		emit culture_sizes_changed();
	}
}

void population::set_main_culture(const culture *culture)
{
	if (culture == this->main_culture) {
		return;
	}

	this->main_culture = culture;

	if (this->population_holder != nullptr) {
		this->population_holder->on_population_main_culture_changed(culture);
	}
}

void population::calculate_main_culture()
{
	const std::optional<const culture *> main_culture = archimedes::map::get_highest_value_key(this->get_culture_sizes());

	this->set_main_culture(main_culture.value_or(nullptr));
}

QVariantList population::get_religion_sizes_qvariant_list() const
{
	QVariantList sizes = archimedes::map::to_qvariant_list(this->get_religion_sizes());
	std::sort(sizes.begin(), sizes.end(), [](const QVariant &lhs, const QVariant &rhs) {
		return lhs.toMap().value("value").toLongLong() > rhs.toMap().value("value").toLongLong();
	});
	return sizes;
}

QCoro::Task<void> population::change_religion_size(const metternich::religion *religion, const int64_t change)
{
	if (change == 0) {
		co_return;
	}

	const int64_t size = (this->religion_sizes[religion] += change);

	assert_throw(size >= 0);

	if (size == 0) {
		this->religion_sizes.erase(religion);
	}

	for (population *upper_population : this->upper_populations) {
		co_await upper_population->change_religion_size(religion, change);
	}

	co_await this->calculate_main_religion();

	if (game::get()->is_running()) {
		emit religion_sizes_changed();
	}
}

QCoro::Task<void> population::set_main_religion(const religion *religion)
{
	if (religion == this->main_religion) {
		co_return;
	}

	this->main_religion = religion;

	if (this->population_holder != nullptr) {
		co_await this->population_holder->on_population_main_religion_changed(religion);
	}
}

QCoro::Task<void> population::calculate_main_religion()
{
	const std::optional<const religion *> main_religion = archimedes::map::get_highest_value_key(this->get_religion_sizes());

	co_await this->set_main_religion(main_religion.value_or(nullptr));
}

QVariantList population::get_phenotype_sizes_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_phenotype_sizes());
}

void population::change_phenotype_size(const phenotype *phenotype, const int64_t change)
{
	if (change == 0) {
		return;
	}

	const int64_t size = (this->phenotype_sizes[phenotype] += change);

	assert_throw(size >= 0);

	if (size == 0) {
		this->phenotype_sizes.erase(phenotype);
	}

	for (population *upper_population : this->upper_populations) {
		upper_population->change_phenotype_size(phenotype, change);
	}

	if (game::get()->is_running()) {
		emit phenotype_sizes_changed();
	}
}

phenotype_map<int64_t> population::get_phenotype_sizes_for_culture(const culture *culture) const
{
	assert_throw(culture != nullptr);

	phenotype_map<int64_t> phenotype_sizes = this->get_phenotype_sizes();

	std::erase_if(phenotype_sizes, [culture](const auto &element) {
		const auto &[key, value] = element;
		return !vector::contains(culture->get_species(), key->get_species());
	});

	return phenotype_sizes;
}

QVariantList population::get_ideology_sizes_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_ideology_sizes());
}

void population::change_ideology_size(const ideology *ideology, const int64_t change)
{
	if (change == 0) {
		return;
	}

	const int64_t size = (this->ideology_sizes[ideology] += change);

	assert_throw(size >= 0);

	if (size == 0) {
		this->ideology_sizes.erase(ideology);
	}

	for (population *upper_population : this->upper_populations) {
		upper_population->change_ideology_size(ideology, change);
	}

	if (game::get()->is_running()) {
		emit ideology_sizes_changed();
	}
}

QVariantList population::get_issue_sizes_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_issue_sizes());
}

void population::change_issue_size(const policy *issue, const int64_t change)
{
	if (change == 0) {
		return;
	}

	const int64_t size = (this->issue_sizes[issue] += change);

	assert_throw(size >= 0);

	if (size == 0) {
		this->issue_sizes.erase(issue);
	}

	for (population *upper_population : this->upper_populations) {
		upper_population->change_issue_size(issue, change);
	}

	if (game::get()->is_running()) {
		emit issue_sizes_changed();
	}
}

void population::change_literate_size(const int64_t change)
{
	if (change == 0) {
		return;
	}

	this->literate_size += change;

	assert_throw(this->literate_size >= 0);

	for (population *upper_population : this->upper_populations) {
		upper_population->change_literate_size(change);
	}

	if (game::get()->is_running()) {
		emit literate_size_changed();
	}
}

decimillesimal_int population::get_average_consciousness() const
{
	if (this->get_size() == 0) {
		return decimillesimal_int(0);
	}

	return this->get_total_consciousness() / this->get_size();
}

void population::change_total_consciousness(const decimillesimal_int &change)
{
	if (change == 0) {
		return;
	}

	this->total_consciousness += change;

	for (population *upper_population : this->upper_populations) {
		upper_population->change_total_consciousness(change);
	}

	if (game::get()->is_running()) {
		emit consciousness_changed();
	}
}

decimillesimal_int population::get_average_militancy() const
{
	if (this->get_size() == 0) {
		return decimillesimal_int(0);
	}

	return this->get_total_militancy() / this->get_size();
}

QCoro::Task<void> population::change_total_militancy(const decimillesimal_int &change)
{
	if (change == 0) {
		co_return;
	}

	const decimillesimal_int old_average_militancy = this->get_average_militancy();

	this->total_militancy += change;

	for (population *upper_population : this->upper_populations) {
		co_await upper_population->change_total_militancy(change);
	}

	const decimillesimal_int new_average_militancy = this->get_average_militancy();
	if (new_average_militancy != old_average_militancy && this->population_holder != nullptr) {
		co_await this->population_holder->on_average_militancy_changed(old_average_militancy, new_average_militancy);
	}

	if (game::get()->is_running()) {
		emit militancy_changed();
	}
}

QCoro::Task<void> population::add_upper_population(population *upper_population)
{
	assert_throw(upper_population != nullptr);
	assert_throw(!vector::contains(this->upper_populations, upper_population));
	
	co_await upper_population->change_from(this, 1);

	this->upper_populations.push_back(upper_population);
}

QCoro::Task<void> population::remove_upper_population(population *upper_population)
{
	assert_throw(upper_population != nullptr);
	assert_throw(vector::contains(this->upper_populations, upper_population));

	co_await upper_population->change_from(this, -1);

	std::erase(this->upper_populations, upper_population);
}

QCoro::Task<void> population::change_from(population *other_population, const int change)
{
	this->change_population_unit_count(other_population->get_population_unit_count() * change);
	co_await this->change_size(other_population->get_size() * change);
	this->change_literate_size(other_population->get_literate_size() * change);
	this->change_total_consciousness(other_population->get_total_consciousness() * change);
	co_await this->change_total_militancy(other_population->get_total_militancy() * change);

	for (const auto &[type, size] : other_population->get_type_sizes()) {
		co_await this->change_type_size(type, size * change);
	}

	for (const auto &[culture, size] : other_population->get_culture_sizes()) {
		this->change_culture_size(culture, size * change);
	}

	for (const auto &[religion, size] : other_population->get_religion_sizes()) {
		co_await this->change_religion_size(religion, size * change);
	}

	for (const auto &[phenotype, size] : other_population->get_phenotype_sizes()) {
		this->change_phenotype_size(phenotype, size * change);
	}

	for (const auto &[ideology, size] : other_population->get_ideology_sizes()) {
		this->change_ideology_size(ideology, size * change);
	}

	for (const auto &[issue, size] : other_population->get_issue_sizes()) {
		this->change_issue_size(issue, size * change);
	}
}

QCoro::Task<void> population::on_population_unit_gained(const population_unit *population_unit, const int multiplier)
{
	this->change_population_unit_count(multiplier);

	const int64_t size = population_unit->get_size();
	co_await this->change_size(size * multiplier);

	co_await this->change_type_size(population_unit->get_type(), size * multiplier);
	this->change_culture_size(population_unit->get_culture(), size * multiplier);
	co_await this->change_religion_size(population_unit->get_religion(), size * multiplier);
	this->change_phenotype_size(population_unit->get_phenotype(), size * multiplier);
	this->change_literate_size(population_unit->get_literate_size() * multiplier);
	this->change_total_consciousness(population_unit->get_consciousness() * population_unit->get_size() * multiplier);
	co_await this->change_total_militancy(population_unit->get_militancy() * population_unit->get_size() * multiplier);

	for (const auto &[ideology, ideology_size] : population_unit->get_ideology_sizes()) {
		this->change_ideology_size(ideology, ideology_size * multiplier);
	}

	for (const auto &[issue, issue_size] : population_unit->get_issue_sizes()) {
		this->change_issue_size(issue, issue_size * multiplier);
	}

	emit population_unit_gained(population_unit, multiplier);
}

QCoro::Task<void> population::on_population_unit_lost(const population_unit *population_unit)
{
	co_await this->on_population_unit_gained(population_unit, -1);
}

}

#include "moc_population.cpp"
