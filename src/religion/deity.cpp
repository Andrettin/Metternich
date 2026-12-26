#include "metternich.h"

#include "religion/deity.h"

#include "character/character.h"
#include "character/character_class.h"
#include "character/character_defines.h"
#include "character/character_game_data.h"
#include "character/mythic_path.h"
#include "character/trait.h"
#include "culture/cultural_group.h"
#include "culture/culture.h"
#include "database/data_entry_container.h"
#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "economy/employment_type.h"
#include "religion/deity_slot.h"
#include "religion/divine_domain.h"
#include "religion/divine_rank.h"
#include "religion/pantheon.h"
#include "religion/religion.h"
#include "script/condition/and_condition.h"
#include "script/modifier.h"
#include "species/species.h"
#include "spell/spell.h"
#include "util/assert_util.h"
#include "util/log_util.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"
#include "util/vector_util.h"

namespace metternich {

const std::set<std::string> deity::database_dependencies = {
	//characters need the character class rank levels to be defined first
	character_class::class_identifier,
	//needed so that the automatically-created employment capacity types are present
	employment_type::class_identifier,
	//characters need the mythic path rank tiers to be defined first
	mythic_path::class_identifier
};

void deity::process_database(const bool definition, const data_module_map<std::vector<gsml_data>> &gsml_data_to_process, const data_type_metadata *metadata)
{
	data_type::process_database(definition, gsml_data_to_process, metadata);

	if (definition) {
		for (deity *deity : deity::get_all()) {
			//add a character with the same identifier as the deity for it
			metternich::character *character = character::add(deity->get_identifier(), deity->get_module());
			character->set_deity(deity);
			deity->character = character;
		}
	}
}

deity::deity(const std::string &identifier) : named_data_entry(identifier)
{
}

deity::~deity() = default;

void deity::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "divine_rank") {
		assert_throw(property.get_operator() == gsml_operator::assignment);
		const divine_rank rank = string::to_enum<divine_rank>(value);
		this->divine_level = character_defines::get()->get_divine_rank_level(rank);
	} else if (!idea::process_gsml_property(property)) {
		named_data_entry::process_gsml_property(property);
	}
}

void deity::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "religions") {
		for (const std::string &value : values) {
			religion *religion = religion::get(value);
			religion->add_deity(this);
			this->religions.push_back(religion);
		}
	} else if (tag == "major_domains") {
		scope.to_vector(this->major_domains);
	} else if (tag == "minor_domains") {
		scope.to_vector(this->minor_domains);
	} else if (tag == "cultural_names") {
		scope.for_each_property([this](const gsml_property &property) {
			const culture_base *culture = cultural_group::try_get(property.get_key());
			if (culture == nullptr) {
				culture = culture::get(property.get_key());
			}
			this->cultural_names[culture] = property.get_value();
		});
	} else if (tag == "traits") {
		scope.to_vector(this->traits);
	} else if (tag == "worshiper_conditions") {
		auto conditions = std::make_unique<and_condition<metternich::character>>();
		conditions->process_gsml_data(scope);
		this->worshiper_conditions = std::move(conditions);
	} else if (tag == "character") {
		this->character->process_gsml_data(scope);
	} else if (!idea::process_gsml_scope(scope)) {
		named_data_entry::process_gsml_scope(scope);
	}
}

void deity::initialize()
{
	std::sort(this->major_domains.begin(), this->major_domains.end(), data_entry_compare<divine_domain>());
	std::sort(this->minor_domains.begin(), this->minor_domains.end(), data_entry_compare<divine_domain>());

	if (this->slot != nullptr) {
		this->slot->add_deity(this);
	}

	idea::initialize();

	named_data_entry::initialize();
}

void deity::check() const
{
	if (this->get_pantheon() == nullptr) {
		throw std::runtime_error(std::format("Deity \"{}\" has no pantheon.", this->get_identifier()));
	}

	if (this->get_slot() == nullptr) {
		log::log_error(std::format("Deity \"{}\" has no deity slot.", this->get_identifier()));
	}

	if (this->get_religions().empty()) {
		throw std::runtime_error(std::format("Deity \"{}\" is not worshiped by any religion.", this->get_identifier()));
	}

	if (this->get_divine_level() == 0) {
		log::log_error(std::format("Deity \"{}\" has no divine rank.", this->get_identifier()));
	}

	if (this->get_major_domains().empty()) {
		log::log_error(std::format("Deity \"{}\" has no major domains.", this->get_identifier()));
	}

	if (static_cast<int>(this->get_major_domains().size()) < deity::base_deity_major_domains) {
		log::log_error(std::format("Deity \"{}\" has less major domains than the base number of deity major domains ({}).", this->get_identifier(), deity::base_deity_major_domains));
	}

	bool has_patron_deity_modifier_trait = false;
	for (const trait *trait : this->get_traits()) {
		if (trait->get_patron_deity_modifier() != nullptr) {
			has_patron_deity_modifier_trait = true;
			break;
		}
	}

	if (this->get_modifier() == nullptr && !has_patron_deity_modifier_trait) {
		log::log_error(std::format("Deity \"{}\" has neither a modifier nor traits with a patron deity modifier.", this->get_identifier()));
	}

	idea::check();

	named_data_entry::check();
}

std::string_view deity::get_idea_type_name(const domain *domain) const
{
	if (domain != nullptr && domain->get_game_data()->get_religion() != nullptr) {
		return domain->get_game_data()->get_religion()->get_deity_name();
	}

	return "Deity";
}

const std::string &deity::get_cultural_name(const culture_base *culture) const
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

QString deity::get_cultural_name_qstring(const culture *culture) const
{
	return QString::fromStdString(this->get_cultural_name(culture));
}

const std::string &deity::get_name_for_domain(const domain *domain) const
{
	if (domain != nullptr && domain->get_game_data()->get_culture() != nullptr) {
		return this->get_cultural_name(domain->get_game_data()->get_culture());
	}

	return this->get_name();
}

divine_rank deity::get_divine_rank() const
{
	return character_defines::get()->get_divine_level_rank(this->get_divine_level());
}

std::string_view deity::get_divine_rank_name() const
{
	return this->get_pantheon()->get_divine_rank_name(this->get_divine_rank());
}

const idea_slot *deity::get_idea_slot() const
{
	return this->get_slot();
}

const portrait *deity::get_portrait() const
{
	return this->get_character()->get_game_data()->get_portrait();
}

bool deity::can_grant_spell(const spell *spell) const
{
	assert_throw(spell->get_level() != -1);

	if (vector::intersects(this->get_major_domains(), spell->get_divine_domains())) {
		return true;
	}

	if (spell->get_level() <= spell::max_spell_level_for_minor_divine_domain && vector::intersects(this->get_minor_domains(), spell->get_divine_domains())) {
		return true;
	}

	return false;
}

QCoro::Task<void> deity::apply_modifier(const domain *domain, const int multiplier) const
{
	co_await idea::apply_modifier(domain, multiplier);

	for (const auto &[trait, count] : this->get_character()->get_game_data()->get_trait_counts()) {
		if (trait->get_patron_deity_modifier() != nullptr) {
			co_await trait->get_patron_deity_modifier()->apply(domain, multiplier * (trait->is_unlimited() ? count : 1));
		}
	}
}

std::string deity::get_modifier_string(const domain *domain, const bool single_line) const
{
	std::string str = idea::get_modifier_string(domain, single_line);

	for (const auto &[trait, count] : this->get_character()->get_game_data()->get_trait_counts()) {
		if (trait->get_patron_deity_modifier() == nullptr) {
			continue;
		}

		if (!single_line) {
			if (!str.empty()) {
				str += "\n\n";
			}

			str += string::highlight(trait->get_name(this->get_character()->get_species(), this->get_character()->get_gender()));
		}

		if (single_line) {
			if (!str.empty()) {
				str += ", ";
			}
		} else {
			str += "\n";
		}

		const int multiplier = trait->is_unlimited() ? count : 1;
		str += single_line ? trait->get_patron_deity_modifier()->get_single_line_string(domain, multiplier) : trait->get_patron_deity_modifier()->get_string(domain, multiplier, 1);
	}

	return str;
}

QString deity::get_modifier_qstring(const metternich::domain *domain, const bool single_line) const
{
	return QString::fromStdString(this->get_modifier_string(domain, single_line));
}

decimillesimal_int deity::calculate_ai_chance(const domain *domain) const
{
	decimillesimal_int ai_chance = idea::calculate_ai_chance(domain);

	return ai_chance;
}

}

#include "moc_deity.cpp"
