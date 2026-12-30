#include "metternich.h"

#include "character/dynasty.h"

#include "culture/cultural_group.h"
#include "culture/culture.h"
#include "database/gsml_data.h"
#include "infrastructure/holding_type.h"
#include "language/word.h"
#include "map/site.h"
#include "util/assert_util.h"
#include "util/gender.h"
#include "util/string_conversion_util.h"

namespace metternich {

void dynasty::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "cultural_names") {
		scope.for_each_property([this](const gsml_property &property) {
			const std::string &key = property.get_key();
			const std::string &value = property.get_value();

			const culture_base *culture = cultural_group::try_get(key);
			if (culture == nullptr) {
				culture = culture::get(key);
			}

			this->cultural_names[culture][gender::none] = value;
		});

		scope.for_each_child([this](const gsml_data &child_scope) {
			const std::string &child_tag = child_scope.get_tag();
			const culture_base *culture = cultural_group::try_get(child_tag);
			if (culture == nullptr) {
				culture = culture::get(child_tag);
			}

			child_scope.for_each_property([this, culture](const gsml_property &property) {
				const std::string &key = property.get_key();
				const std::string &value = property.get_value();

				this->cultural_names[culture][string::to_enum<gender>(key)] = value;
			});
		});
	} else if (tag == "gendered_names") {
		scope.for_each_property([this](const gsml_property &property) {
			const std::string &key = property.get_key();
			const std::string &value = property.get_value();

			this->cultural_names[nullptr][string::to_enum<gender>(key)] = value;
		});
	} else if (tag == "cultural_prefixes") {
		scope.for_each_property([this](const gsml_property &property) {
			const std::string &key = property.get_key();
			const std::string &value = property.get_value();

			this->cultural_prefixes[culture::get(key)] = value;
		});
	} else if (tag == "cultural_group_prefixes") {
		scope.for_each_property([this](const gsml_property &property) {
			const std::string &key = property.get_key();
			const std::string &value = property.get_value();

			this->cultural_prefixes[cultural_group::get(key)] = value;
		});
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void dynasty::check() const
{
	if (this->get_culture() == nullptr) {
		throw std::runtime_error(std::format("Dynasty \"{}\" has no culture.", this->get_identifier()));
	}

	if (this->name_front_compound_element != nullptr) {
		assert_throw(this->name_front_compound_element->get_language() == this->get_culture()->get_language());
	}

	if (this->name_rear_compound_element != nullptr) {
		assert_throw(this->name_rear_compound_element->get_language() == this->get_culture()->get_language());
	}

	if (this->get_domicile_site() != nullptr) {
		if (this->get_domicile_site()->get_holding_type() == nullptr) {
			throw std::runtime_error(std::format("Dynasty \"{}\" has a domicile site which has no holding type.", this->get_identifier()));
		}

		if (!this->get_domicile_site()->get_holding_type()->is_domicile()) {
			throw std::runtime_error(std::format("Dynasty \"{}\" has a domicile site which does not have a domicile holding type.", this->get_identifier()));
		}
	}
}

const std::string &dynasty::get_name(const metternich::culture *culture, const gender gender) const
{
	auto culture_find_it = this->cultural_names.find(culture);
	const cultural_group *cultural_group = culture->get_group();
	while (culture_find_it == this->cultural_names.end() && cultural_group != nullptr) {
		culture_find_it = this->cultural_names.find(cultural_group);
		cultural_group = cultural_group->get_group();
	}
	if (culture_find_it == this->cultural_names.end()) {
		culture_find_it = this->cultural_names.find(nullptr);
	}
	if (culture_find_it != this->cultural_names.end()) {
		auto gender_find_it = culture_find_it->second.find(gender);
		if (gender_find_it == culture_find_it->second.end()) {
			gender_find_it = culture_find_it->second.find(gender::none);
		}
		if (gender_find_it != culture_find_it->second.end()) {
			return gender_find_it->second;
		}
	}

	return this->get_name();
}

void dynasty::set_name_front_compound_element(word *word)
{
	this->name_front_compound_element = word;
	word->set_name_front_compound_element(true);
	word->set_surname_compound(true);
}

void dynasty::set_name_rear_compound_element(word *word)
{
	this->name_rear_compound_element = word;
	word->set_name_rear_compound_element(true);
	word->set_surname_compound(true);
}

const std::string &dynasty::get_prefix(const metternich::culture *culture) const
{
	auto culture_find_it = this->cultural_prefixes.find(culture);
	const cultural_group *cultural_group = culture->get_group();
	while (culture_find_it == this->cultural_prefixes.end() && cultural_group != nullptr) {
		culture_find_it = this->cultural_prefixes.find(cultural_group);
		cultural_group = cultural_group->get_group();
	}
	if (culture_find_it == this->cultural_prefixes.end()) {
		culture_find_it = this->cultural_prefixes.find(nullptr);
	}
	if (culture_find_it != this->cultural_prefixes.end()) {
		return culture_find_it->second;
	}

	return this->get_prefix();
}

std::string dynasty::get_surname(const metternich::culture *culture, const gender gender) const
{
	std::string surname;

	const std::string &prefix = this->get_prefix(culture);
	if (!prefix.empty()) {
		surname = prefix;

		if (!this->contracted_prefix) {
			surname += " ";
		}
	}

	surname += this->get_name(culture, gender);
	return surname;
}

}

#include "moc_dynasty.cpp"
