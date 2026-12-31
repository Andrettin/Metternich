#include "metternich.h"

#include "domain/domain.h"

#include "culture/cultural_group.h"
#include "culture/culture.h"
#include "database/database.h"
#include "domain/domain_ai.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/domain_history.h"
#include "domain/domain_tier.h"
#include "domain/domain_tier_data.h"
#include "domain/domain_turn_data.h"
#include "domain/domain_type.h"
#include "domain/government_group.h"
#include "domain/government_type.h"
#include "domain/office.h"
#include "infrastructure/holding_type.h"
#include "map/province.h"
#include "map/site.h"
#include "religion/religion.h"
#include "script/condition/and_condition.h"
#include "technology/technology.h"
#include "technology/technology_container.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/gender.h"
#include "util/log_util.h"
#include "util/random.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"
#include "util/vector_util.h"

namespace metternich {

domain::domain(const std::string &identifier)
	: named_data_entry(identifier), type(domain_type::polity), default_tier(domain_tier::none), min_tier(domain_tier::none), max_tier(domain_tier::none)
{
}

domain::~domain()
{
}

void domain::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "conditional_flags") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const std::string &child_tag = child_scope.get_tag();
			auto conditions = std::make_unique<and_condition<domain>>();
			conditions->process_gsml_data(child_scope);
			this->conditional_flags[child_tag] = std::move(conditions);
		});
	} else if (tag == "cultural_names") {
		scope.for_each_property([this](const gsml_property &property) {
			const culture_base *culture = cultural_group::try_get(property.get_key());
			if (culture == nullptr) {
				culture = culture::get(property.get_key());
			}
			this->cultural_names[culture] = property.get_value();
		});
	} else if (tag == "short_names") {
		government_type::process_title_name_scope(this->short_names, scope);
	} else if (tag == "title_names") {
		government_type::process_title_name_scope(this->title_names, scope);
	} else if (tag == "office_title_names") {
		government_type::process_office_title_name_scope(this->office_title_names, scope);
	} else if (tag == "core_provinces") {
		for (const std::string &value : values) {
			province *province = province::get(value);
			province->add_core_domain(this);
			this->core_provinces.push_back(province);
		}
	} else if (tag == "core_holdings") {
		for (const std::string &value : values) {
			site *holding_site = site::get(value);
			holding_site->add_core_domain(this);
			this->core_holdings.push_back(holding_site);
		}
	} else if (tag == "tier_core_provinces") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const std::string &child_tag = child_scope.get_tag();
			const domain_tier tier = string::to_enum<domain_tier>(child_tag);

			std::vector<const province *> &tier_core_provinces = this->tier_core_provinces[tier];
			child_scope.to_vector(tier_core_provinces);
		});
	} else if (tag == "tier_core_holdings") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const std::string &child_tag = child_scope.get_tag();
			const domain_tier tier = string::to_enum<domain_tier>(child_tag);

			std::vector<const site *> &tier_core_holdings = this->tier_core_holdings[tier];
			child_scope.to_vector(tier_core_holdings);
		});
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void domain::initialize()
{
	if (this->get_min_tier() == domain_tier::none) {
		this->min_tier = this->get_default_tier();
	}

	if (this->get_max_tier() == domain_tier::none) {
		this->max_tier = this->get_default_tier();
	}

	if (this->is_tribe() || this->is_clade()) {
		this->short_name = true;
	}

	this->flag_module = this->get_module();

	if (this->color.isValid()) {
		const auto [it, inserted] = domain::domain_colors.insert(this->get_color());
		if (!inserted) {
			throw std::runtime_error(std::format("The color for domain \"{}\" is already used for a different domain.", this->get_identifier()));
		}
	} else {
		log::log_error(std::format("Domain \"{}\" has no color. A random one will be generated for it.", this->get_identifier()));
		this->color = random::get()->generate_color();
	}

	named_data_entry::initialize();
}

void domain::check() const
{
	for (const auto &[conditional_flag, conditions] : this->get_conditional_flags()) {
		std::filesystem::path flag_filepath = database::get()->get_graphics_path(this->flag_module) / "flags" / (conditional_flag + ".svg");
		if (!std::filesystem::exists(flag_filepath)) {
			flag_filepath = flag_filepath.replace_extension("png");
		}
		if (!std::filesystem::exists(flag_filepath)) {
			throw std::runtime_error(std::format("Flag \"{}\" does not exist.", conditional_flag));
		}
	}

	if (this->get_default_tier() == domain_tier::none) {
		throw std::runtime_error(std::format("Domain \"{}\" has no default tier.", this->get_identifier()));
	}

	if (this->get_min_tier() == domain_tier::none) {
		throw std::runtime_error(std::format("Domain \"{}\" has no min tier.", this->get_identifier()));
	}

	if (this->get_max_tier() == domain_tier::none) {
		throw std::runtime_error(std::format("Domain \"{}\" has no max tier.", this->get_identifier()));
	}

	if (this->get_default_culture() == nullptr) {
		throw std::runtime_error(std::format("Domain \"{}\" has no default culture.", this->get_identifier()));
	}

	if (this->get_default_religion() == nullptr) {
		throw std::runtime_error(std::format("Domain \"{}\" has no default religion.", this->get_identifier()));
	}

	if (this->get_default_government_type() == nullptr) {
		throw std::runtime_error(std::format("Domain \"{}\" has no default government type.", this->get_identifier()));
	}

	if (this->get_default_capital() == nullptr) {
		throw std::runtime_error(std::format("Domain \"{}\" has no default capital.", this->get_identifier()));
	}

	if (!this->get_default_capital()->is_settlement()) {
		throw std::runtime_error(std::format("The default capital for domain \"{}\" (\"{}\") is not a settlement.", this->get_identifier(), this->get_default_capital()->get_identifier()));
	}

	for (const site *site : this->get_core_holdings()) {
		if (!site->is_holding()) {
			throw std::runtime_error(std::format("Domain \"{}\" has site \"{}\" set as a core holding for it, but that site is not a holding site.", this->get_identifier(), site->get_identifier()));
		}

		if (site->get_holding_type() != nullptr && !this->get_default_government_type()->is_holding_type_allowed(site->get_holding_type())) {
			throw std::runtime_error(std::format("Domain \"{}\" has site \"{}\" set as a core holding for it, but the domain's default government type (\"{}\") cannot hold the holding's type (\"{}\").", this->get_identifier(), site->get_identifier(), this->get_default_government_type()->get_identifier(), site->get_holding_type()->get_identifier()));
		}
	}

	for (const auto &[tier, holdings] : this->tier_core_holdings) {
		for (const site *site : holdings) {
			if (!site->is_holding()) {
				throw std::runtime_error(std::format("Domain \"{}\" has site \"{}\" set as a tier core holding for it, but that site is not a holding site.", this->get_identifier(), site->get_identifier()));
			}
		}
	}

	assert_throw(this->get_color().isValid());

	if (!this->get_flag().empty()) {
		std::filesystem::path flag_filepath = database::get()->get_graphics_path(this->flag_module) / "flags" / (this->get_flag() + ".svg");
		if (!std::filesystem::exists(flag_filepath)) {
			flag_filepath = flag_filepath.replace_extension("png");
		}
		if (!std::filesystem::exists(flag_filepath)) {
			throw std::runtime_error(std::format("Flag \"{}\" does not exist.", this->get_flag()));
		}
	} else if ((this->get_default_capital()->get_province() == nullptr || this->get_default_capital()->get_province()->get_flag().empty()) && this->get_default_capital()->get_flag().empty()) {
		log::log_error(std::format("Domain \"{}\" has no flag.", this->get_identifier()));
	}
}

data_entry_history *domain::get_history_base()
{
	return this->history.get();
}

void domain::reset_history()
{
	this->history = make_qunique<domain_history>(this);
}

QCoro::Task<void> domain::reset_game_data(const bool preserve_ruler_history)
{
	std::map<QDate, const character *> historical_rulers;
	std::map<QDate, const character *> historical_monarchs;
	if (preserve_ruler_history) {
		historical_rulers = this->get_game_data()->get_historical_rulers();
		historical_monarchs = this->get_game_data()->get_historical_monarchs();
	}

	this->game_data = make_qunique<domain_game_data>(this);

	this->reset_turn_data();
	this->reset_ai();

	co_await this->get_game_data()->set_tier(this->get_default_tier());
	co_await this->get_game_data()->set_government_type(this->get_default_government_type());

	if (preserve_ruler_history) {
		this->get_game_data()->set_historical_rulers(historical_rulers);
		this->get_game_data()->set_historical_monarchs(historical_monarchs);
	}
}

domain_diplomacy *domain::get_diplomacy() const
{
	return this->get_game_data()->get_diplomacy();
}

domain_economy *domain::get_economy() const
{
	return this->get_game_data()->get_economy();
}

domain_government *domain::get_government() const
{
	return this->get_game_data()->get_government();
}

domain_military *domain::get_military() const
{
	return this->get_game_data()->get_military();
}

domain_technology *domain::get_technology() const
{
	return this->get_game_data()->get_technology();
}

void domain::reset_turn_data()
{
	this->turn_data = make_qunique<domain_turn_data>(this);
	emit turn_data_changed();
}

void domain::reset_ai()
{
	this->ai = make_qunique<domain_ai>(this);
	emit ai_changed();
}

bool domain::is_tribe() const
{
	return this->get_type() == domain_type::tribe;
}

bool domain::is_clade() const
{
	return this->get_type() == domain_type::clade;
}

const QColor &domain::get_color() const
{
	return this->color;
}

const std::string &domain::get_name(const culture *culture, const government_type *government_type, const domain_tier tier) const
{
	if (government_type == nullptr) {
		return this->get_name();
	}

	const std::string &short_name = this->get_short_name(culture, government_type, tier);
	if (!short_name.empty()) {
		return short_name;
	}

	return this->get_cultural_name(culture);
}

const std::string &domain::get_cultural_name(const culture_base *culture) const
{
	if (culture != nullptr) {
		const auto find_iterator = this->cultural_names.find(culture);
		if (find_iterator != this->cultural_names.end()) {
			return find_iterator->second;
		}

		if (culture->get_group() != nullptr) {
			return this->get_cultural_name(culture->get_group());
		}
	}

	return this->get_name();
}

const std::string &domain::get_short_name(const culture *culture, const government_type *government_type, const domain_tier tier) const
{
	const culture_base *lookup_culture = culture;
	auto culture_find_iterator = this->short_names.end();
	while (culture_find_iterator == this->short_names.end() && lookup_culture != nullptr) {
		culture_find_iterator = this->short_names.find(lookup_culture);
		lookup_culture = lookup_culture->get_group();
	}
	if (culture_find_iterator == this->short_names.end()) {
		culture_find_iterator = this->short_names.find(nullptr);
	}

	if (culture_find_iterator != this->short_names.end()) {
		auto find_iterator = culture_find_iterator->second.find(government_type);
		if (find_iterator == culture_find_iterator->second.end()) {
			find_iterator = culture_find_iterator->second.find(government_type->get_group());
		}

		if (find_iterator != culture_find_iterator->second.end()) {
			const std::string &short_name = government_type::get_title_name(find_iterator->second, tier);
			if (!short_name.empty()) {
				return short_name;
			}
		}
	}

	return string::empty_str;
}

std::string domain::get_titled_name(const government_type *government_type, const domain_tier tier, const culture *culture, const religion *religion) const
{
	const std::string &short_name = this->get_short_name(culture, government_type, tier);
	if (!short_name.empty()) {
		return short_name;
	}

	if (this->has_short_name()) {
		return this->get_cultural_name(culture);
	}

	const std::string &title_name = this->get_title_name(government_type, tier, culture, religion);
	const std::string &domain_name = this->get_cultural_name(culture);
	if (this->definite_article) {
		return std::format("{} of the {}", title_name, domain_name);
	} else {
		return std::format("{} of {}", title_name, domain_name);
	}
}

const std::string &domain::get_title_name(const government_type *government_type, const domain_tier tier, const culture *culture, const religion *religion) const
{
	if (government_type == nullptr) {
		return domain_tier_data::get(tier)->get_name();
	}

	auto find_iterator = this->title_names.find(government_type);
	if (find_iterator == this->title_names.end()) {
		find_iterator = this->title_names.find(government_type->get_group());
	}

	if (find_iterator != this->title_names.end()) {
		const std::string &title_name = government_type::get_title_name(find_iterator->second, tier);
		if (!title_name.empty()) {
			return title_name;
		}
	}

	if (government_type->get_group()->is_religious()) {
		assert_throw(religion != nullptr);

		const std::string &religion_title_name = religion->get_title_name(government_type, tier);
		if (!religion_title_name.empty()) {
			return religion_title_name;
		}
	}

	assert_throw(culture != nullptr);
	const std::string &culture_title_name = culture->get_title_name(government_type, tier);
	if (!culture_title_name.empty()) {
		return culture_title_name;
	}

	assert_throw(government_type != nullptr);

	return government_type->get_title_name(tier);
}

const std::string &domain::get_office_title_name(const office *office, const government_type *government_type, const domain_tier tier, const gender gender, const culture *culture, const religion *religion) const
{
	const auto office_find_iterator = this->office_title_names.find(office);
	if (office_find_iterator != this->office_title_names.end()) {
		auto government_find_iterator = office_find_iterator->second.find(government_type);
		if (government_find_iterator == office_find_iterator->second.end()) {
			government_find_iterator = office_find_iterator->second.find(government_type->get_group());
		}

		if (government_find_iterator != office_find_iterator->second.end()) {
			const std::string &office_title_name = government_type::get_office_title_name(government_find_iterator->second, tier, gender);
			if (!office_title_name.empty()) {
				return office_title_name;
			}
		}
	}

	if (government_type->get_group()->is_religious() && office->is_ruler()) {
		assert_throw(religion != nullptr);
		const std::string &religion_office_title_name = religion->get_office_title_name(office, government_type, tier, gender);
		if (!religion_office_title_name.empty()) {
			return religion_office_title_name;
		}
	}

	assert_throw(culture != nullptr);
	const std::string &culture_office_title_name = culture->get_office_title_name(office, government_type, tier, gender);
	if (!culture_office_title_name.empty()) {
		return culture_office_title_name;
	}

	assert_throw(government_type != nullptr);

	return government_type->get_office_title_name(office, tier, gender);
}

bool domain::is_cultural_union_of(const culture *culture) const
{
	if (!vector::contains(this->get_cultures(), culture)) {
		return false;
	}

	const cultural_group *cultural_group = culture->get_group();
	while (cultural_group != nullptr) {
		if (cultural_group->get_cultural_union() == this) {
			return true;
		}

		cultural_group = cultural_group->get_upper_group();
	}

	return false;
}

bool domain::is_derived_cultural_domain_of(const culture *culture) const
{
	for (const auto &cultural_derivation : culture->get_cultural_derivations()) {
		if (vector::contains(this->get_cultures(), cultural_derivation->culture)) {
			return true;
		}
	}

	return false;
}

bool domain::has_definite_article(const culture *culture, const government_type *government_type, const domain_tier tier) const
{
	if (this->definite_article) {
		return true;
	}

	const std::string &short_name = this->get_short_name(culture, government_type, tier);
	if (!short_name.empty()) {
		return true;
	}

	return false;
}

std::vector<const province *> domain::get_core_provinces_for_tier(const domain_tier tier) const
{
	std::vector<const province *> core_provinces;
	vector::merge(core_provinces, this->get_core_provinces());

	for (int i = 0; i <= static_cast<int>(tier); ++i) {
		const auto find_iterator = this->tier_core_provinces.find(static_cast<domain_tier>(i));
		if (find_iterator != this->tier_core_provinces.end()) {
			vector::merge(core_provinces, find_iterator->second);
		}
	}

	return core_provinces;
}

std::vector<const site *> domain::get_core_holdings_for_tier(const domain_tier tier) const
{
	std::vector<const site *> core_holdings;
	vector::merge(core_holdings, this->get_core_holdings());

	for (int i = 0; i <= static_cast<int>(tier); ++i) {
		const auto find_iterator = this->tier_core_holdings.find(static_cast<domain_tier>(i));
		if (find_iterator != this->tier_core_holdings.end()) {
			vector::merge(core_holdings, find_iterator->second);
		}
	}

	return core_holdings;
}

bool domain::can_declare_war() const
{
	return this->get_type() == domain_type::polity;
}

std::vector<const technology *> domain::get_available_technologies() const
{
	std::vector<const technology *> technologies;

	for (const technology *technology : technology::get_all()) {
		if (!technology->is_available_for_domain(this)) {
			continue;
		}

		technologies.push_back(technology);
	}

	std::sort(technologies.begin(), technologies.end(), technology_compare());

	return technologies;
}

QVariantList domain::get_available_technologies_qvariant_list() const
{
	return container::to_qvariant_list(this->get_available_technologies());
}

}

#include "moc_domain.cpp"
