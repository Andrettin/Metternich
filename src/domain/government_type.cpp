#include "metternich.h"

#include "domain/government_type.h"

#include "character/character_class.h"
#include "character/monster_type.h"
#include "culture/cultural_group.h"
#include "culture/culture.h"
#include "domain/domain_tier.h"
#include "domain/government_group.h"
#include "domain/law.h"
#include "domain/law_group.h"
#include "domain/office.h"
#include "infrastructure/holding_type.h"
#include "script/condition/and_condition.h"
#include "script/modifier.h"
#include "technology/technology.h"
#include "util/gender.h"
#include "util/log_util.h"
#include "util/map_util.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"
#include "util/vector_util.h"

namespace metternich {

void government_type::process_title_name_scope(std::map<const culture_base *, std::map<government_variant, title_name_map>> &title_names, const gsml_data &scope)
{
	scope.for_each_property([&title_names](const gsml_property &property) {
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		const culture_base *culture = culture::try_get(key);
		if (culture == nullptr) {
			culture = cultural_group::try_get(key);
		}

		government_variant government_variant{};

		if (culture == nullptr) {
			const government_group *government_group = government_group::try_get(key);
			if (government_group != nullptr) {
				government_variant = government_group;
			} else {
				government_variant = government_type::get(key);
			}
		}

		title_names[culture][government_variant][domain_tier::none] = value;
	});

	scope.for_each_child([&title_names](const gsml_data &child_scope) {
		const std::string &child_tag = child_scope.get_tag();

		const culture_base *culture = culture::try_get(child_tag);
		if (culture == nullptr) {
			culture = cultural_group::try_get(child_tag);
		}

		government_variant government_variant{};

		if (culture == nullptr) {
			const government_group *government_group = government_group::try_get(child_tag);
			if (government_group != nullptr) {
				government_variant = government_group;
			} else {
				government_variant = government_type::get(child_tag);
			}
		}

		government_type::process_title_name_scope(title_names[culture][government_variant], child_scope);
	});
}

void government_type::process_title_name_scope(std::map<government_variant, title_name_map> &title_names, const gsml_data &scope)
{
	scope.for_each_property([&title_names](const gsml_property &property) {
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		government_variant government_variant{};
		const government_group *government_group = government_group::try_get(key);
		if (government_group != nullptr) {
			government_variant = government_group;
		} else {
			government_variant = government_type::get(key);
		}

		title_names[government_variant][domain_tier::none] = value;
	});

	scope.for_each_child([&title_names](const gsml_data &child_scope) {
		government_variant government_variant{};
		const government_group *government_group = government_group::try_get(child_scope.get_tag());
		if (government_group != nullptr) {
			government_variant = government_group;
		} else {
			government_variant = government_type::get(child_scope.get_tag());
		}

		government_type::process_title_name_scope(title_names[government_variant], child_scope);
	});
}

void government_type::process_title_name_scope(title_name_map &title_names, const gsml_data &scope)
{
	scope.for_each_property([&title_names](const gsml_property &property) {
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();
		const domain_tier tier = string::to_enum<domain_tier>(key);
		title_names[tier] = value;
	});
}

void government_type::process_site_title_name_scope(std::map<government_variant, site_title_name_map> &title_names, const gsml_data &scope)
{
	scope.for_each_property([&title_names](const gsml_property &property) {
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();

		government_variant government_variant{};
		const government_group *government_group = government_group::try_get(key);
		if (government_group != nullptr) {
			government_variant = government_group;
		} else {
			government_variant = government_type::get(key);
		}

		title_names[government_variant][0] = value;
	});

	scope.for_each_child([&title_names](const gsml_data &child_scope) {
		government_variant government_variant{};
		const government_group *government_group = government_group::try_get(child_scope.get_tag());
		if (government_group != nullptr) {
			government_variant = government_group;
		} else {
			government_variant = government_type::get(child_scope.get_tag());
		}

		government_type::process_site_title_name_scope(title_names[government_variant], child_scope);
	});
}

void government_type::process_site_title_name_scope(site_title_name_map &title_names, const gsml_data &scope)
{
	scope.for_each_property([&title_names](const gsml_property &property) {
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();
		const int tier = std::stoi(key);
		title_names[tier] = value;
	});
}

void government_type::process_office_title_name_scope(data_entry_map<office, std::map<government_variant, office_title_inner_name_map>> &office_title_names, const gsml_data &scope)
{
	scope.for_each_child([&office_title_names](const gsml_data &child_scope) {
		const office *office = office::get(child_scope.get_tag());

		government_type::process_office_title_name_scope(office_title_names[office], child_scope);
	});
}

void government_type::process_office_title_name_scope(office_title_name_map &office_title_names, const gsml_data &scope)
{
	scope.for_each_child([&office_title_names](const gsml_data &child_scope) {
		const office *office = office::get(child_scope.get_tag());

		government_type::process_office_title_name_scope(office_title_names[office], child_scope);
	});
}

void government_type::process_office_title_name_scope(std::map<government_variant, office_title_inner_name_map> &office_title_names, const gsml_data &scope)
{
	scope.for_each_child([&office_title_names](const gsml_data &child_scope) {
		government_variant government_variant{};
		const government_group *government_group = government_group::try_get(child_scope.get_tag());
		if (government_group != nullptr) {
			government_variant = government_group;
		} else {
			government_variant = government_type::get(child_scope.get_tag());
		}

		government_type::process_office_title_name_scope(office_title_names[government_variant], child_scope);
	});
}

void government_type::process_office_title_name_scope(office_title_inner_name_map &office_title_names, const gsml_data &scope)
{
	scope.for_each_property([&office_title_names](const gsml_property &property) {
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();
		if (magic_enum::enum_contains<domain_tier>(key)) {
			const domain_tier tier = string::to_enum<domain_tier>(key);
			office_title_names[tier][gender::none] = value;
		} else {
			const gender gender = string::to_enum<archimedes::gender>(key);
			office_title_names[domain_tier::none][gender] = value;
		}
	});

	scope.for_each_child([&office_title_names](const gsml_data &child_scope) {
		const domain_tier tier = string::to_enum<domain_tier>(child_scope.get_tag());
		government_type::process_office_title_name_scope(office_title_names[tier], child_scope);
	});
}

void government_type::process_office_title_name_scope(std::map<gender, std::string> &office_title_names, const gsml_data &scope)
{
	scope.for_each_property([&office_title_names](const gsml_property &property) {
		const std::string &key = property.get_key();
		const std::string &value = property.get_value();
		const gender gender = string::to_enum<archimedes::gender>(key);
		office_title_names[gender] = value;
	});
}

const std::string &government_type::get_title_name(const title_name_map &title_names, const domain_tier tier)
{
	auto tier_find_iterator = title_names.find(tier);
	if (tier_find_iterator == title_names.end()) {
		tier_find_iterator = title_names.find(domain_tier::none);
	}

	if (tier_find_iterator != title_names.end()) {
		return tier_find_iterator->second;
	}

	return string::empty_str;
}

const std::string &government_type::get_office_title_name(const office_title_inner_name_map &office_title_names, const domain_tier tier, const gender gender)
{
	auto tier_find_iterator = office_title_names.find(tier);
	if (tier_find_iterator == office_title_names.end()) {
		tier_find_iterator = office_title_names.find(domain_tier::none);
	}

	if (tier_find_iterator != office_title_names.end()) {
		auto gender_find_iterator = tier_find_iterator->second.find(gender);
		if (gender_find_iterator != tier_find_iterator->second.end()) {
			return gender_find_iterator->second;
		}

		gender_find_iterator = tier_find_iterator->second.find(gender::none);
		if (gender_find_iterator != tier_find_iterator->second.end()) {
			return gender_find_iterator->second;
		}
	}

	return string::empty_str;
}

const std::string &government_type::get_office_title_name(const office_title_name_map &office_title_names, const office *office, const domain_tier tier, const gender gender)
{
	const auto office_find_iterator = office_title_names.find(office);
	if (office_find_iterator != office_title_names.end()) {
		return government_type::get_office_title_name(office_find_iterator->second, tier, gender);
	}

	return string::empty_str;
}

government_type::government_type(const std::string &identifier) : named_data_entry(identifier)
{
}

government_type::~government_type()
{
}

void government_type::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "preferred_holding_types") {
		for (const std::string &value : values) {
			const holding_type *holding_type = holding_type::get(value);
			this->preferred_holding_types.push_back(holding_type);
			this->allowed_holding_types.push_back(holding_type);
		}
	} else if (tag == "allowed_holding_types") {
		scope.to_vector(this->allowed_holding_types);
	} else if (tag == "forbidden_laws") {
		scope.to_vector(this->forbidden_laws);
	} else if (tag == "default_laws") {
		scope.for_each_property([this](const gsml_property &property) {
			const law_group *law_group = law_group::get(property.get_key());
			const law *law = law::get(property.get_value());
			if (law != nullptr) {
				this->default_laws[law_group] = law;
			} else {
				this->default_laws.erase(law_group);
			}
		});
	} else if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<domain>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "modifier") {
		auto modifier = std::make_unique<metternich::modifier<const domain>>();
		modifier->process_gsml_data(scope);
		this->modifier = std::move(modifier);
	} else if (tag == "ruler_character_classes") {
		for (const std::string &value : values) {
			character_class *character_class = character_class::get(value);
			character_class->add_allowed_government_type(this);
		}
	} else if (tag == "ruler_monster_types") {
		scope.to_vector(this->ruler_monster_types);
	} else if (tag == "title_names") {
		government_type::process_title_name_scope(this->title_names, scope);
	} else if (tag == "site_title_names") {
		government_type::process_site_title_name_scope(this->site_title_names, scope);
	} else if (tag == "office_title_names") {
		government_type::process_office_title_name_scope(this->office_title_names, scope);
	} else if (tag == "forms_of_address") {
		government_type::process_office_title_name_scope(this->forms_of_address, scope);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void government_type::initialize()
{
	if (this->group != nullptr) {
		this->group->add_government_type(this);
	}

	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_government_type(this);
	}

	named_data_entry::initialize();
}

void government_type::check() const
{
	if (this->get_group() == nullptr) {
		throw std::runtime_error(std::format("Government type \"{}\" has no government group.", this->get_identifier()));
	}

	if (!this->color.isValid()) {
		log::log_error(std::format("Government type \"{}\" has no color.", this->get_identifier()));
	}

	if (this->get_icon() == nullptr) {
		throw std::runtime_error(std::format("Government type \"{}\" has no icon.", this->get_identifier()));
	}

	if (this->get_primary_domain_attribute() == nullptr) {
		throw std::runtime_error(std::format("Government type \"{}\" has no primary domain attribute.", this->get_identifier()));
	}

	if (this->get_modifier() == nullptr) {
		//log::log_error(std::format("Government type \"{}\" has no modifier.", this->get_identifier()));
	}

	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}

	bool has_ruler_character_class = false;
	for (const character_class *character_class : character_class::get_all()) {
		if (character_class->is_government_type_allowed(this)) {
			has_ruler_character_class = true;
			break;
		}
	}
	if (!has_ruler_character_class && this->get_ruler_monster_types().empty()) {
		throw std::runtime_error(std::format("Government type \"{}\" has no ruler character classes and no ruler monster types.", this->get_identifier()));
	}
}

const std::string &government_type::get_title_name(const domain_tier tier) const
{
	const std::string &title_name = government_type::get_title_name(this->title_names, tier);
	if (!title_name.empty()) {
		return title_name;
	}

	return this->get_group()->get_title_name(tier);
}

const std::string &government_type::get_site_title_name(const int tier) const
{
	const auto find_iterator = this->site_title_names.find(tier);
	if (find_iterator != this->site_title_names.end()) {
		return find_iterator->second;
	}

	return this->get_group()->get_site_title_name(tier);
}

const std::string &government_type::get_office_title_name(const office *office, const domain_tier tier, const gender gender) const
{
	const std::string &office_title_name = government_type::get_office_title_name(this->office_title_names, office, tier, gender);
	if (!office_title_name.empty()) {
		return office_title_name;
	}

	return this->get_group()->get_office_title_name(office, tier, gender);
}

const std::string &government_type::get_form_of_address(const domain_tier tier, const gender gender) const
{
	const std::string &form_of_address = government_type::get_office_title_name(this->forms_of_address, tier, gender);
	if (!form_of_address.empty()) {
		return form_of_address;
	}

	return this->get_group()->get_form_of_address(tier, gender);
}

const QColor &government_type::get_color() const
{
	if (this->color.isValid()) {
		return this->color;
	}

	return this->get_group()->get_color();
}

bool government_type::is_holding_type_preferred(const holding_type *holding_type) const
{
	return vector::contains(this->preferred_holding_types, holding_type);
}

bool government_type::is_holding_type_allowed(const holding_type *holding_type) const
{
	return vector::contains(this->allowed_holding_types, holding_type);
}

const law *government_type::get_default_law(const law_group *group) const
{
	return archimedes::map::get_or_default(this->default_laws, group);
}

std::string government_type::get_modifier_string(const domain *domain, const bool single_line) const
{
	std::string str;

	if (this->get_modifier() != nullptr) {
		str += single_line ? this->get_modifier()->get_single_line_string(domain) : this->get_modifier()->get_string(domain);
	}

	return str;
}

QString government_type::get_modifier_string(const metternich::domain *domain) const
{
	return QString::fromStdString(this->get_modifier_string(domain, true));
}

}

#include "moc_government_type.cpp"
