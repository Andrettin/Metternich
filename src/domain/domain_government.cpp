#include "metternich.h"

#include "domain/domain_government.h"

#include "character/character.h"
#include "character/character_class.h"
#include "character/character_game_data.h"
#include "database/defines.h"
#include "domain/domain.h"
#include "domain/domain_attribute.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_technology.h"
#include "domain/government_type.h"
#include "domain/ideology.h"
#include "domain/institution.h"
#include "domain/institution_trait.h"
#include "domain/institution_type.h"
#include "domain/law.h"
#include "domain/law_group.h"
#include "domain/office.h"
#include "domain/succession_gender_type.h"
#include "domain/succession_type.h"
#include "economy/commodity.h"
#include "economy/province_taxation_type.h"
#include "engine_interface.h"
#include "game/domain_event.h"
#include "game/event_trigger.h"
#include "game/game.h"
#include "item/item.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "script/condition/and_condition.h"
#include "script/effect/effect_list.h"
#include "ui/portrait.h"
#include "util/assert_util.h"
#include "util/gender.h"
#include "util/map_util.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"
#include "util/vector_util.h"
#include "util/vector_random_util.h"

namespace metternich {

domain_government::domain_government(const metternich::domain *domain, const domain_game_data *game_data)
	: domain(domain)
{
	connect(game_data, &domain_game_data::tier_changed, this, &domain_government::office_title_names_changed);
	connect(game_data, &domain_game_data::government_type_changed, this, &domain_government::office_title_names_changed);
	connect(game_data, &domain_game_data::religion_changed, this, &domain_government::office_title_names_changed);
	connect(this, &domain_government::office_holders_changed, this, &domain_government::office_title_names_changed);
}

domain_government::~domain_government()
{
}

void domain_government::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "succession_type") {
		this->succession_type = string::to_enum<metternich::succession_type>(value);
	} else if (key == "succession_gender_type") {
		this->succession_gender_type = string::to_enum<metternich::succession_gender_type>(value);
	} else if (key == "law_cost_modifier") {
		this->law_cost_modifier = std::stoi(value);
	} else if (!administrative_location::process_gsml_property(property)) {
		throw std::runtime_error(std::format("Invalid domain government property: \"{}\".", key));
	}
}

void domain_government::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "laws") {
		scope.to_map(this->laws);
	} else if (tag == "institutions") {
		scope.to_map(this->institutions);
	} else if (tag == "appointed_ideas") {
		scope.for_each_property([this](const gsml_property &property) {
			const idea *idea = institution::try_get(property.get_value());
			if (idea == nullptr) {
				idea = law::get(property.get_value());
			}

			assert_throw(idea->get_idea_slot()->get_identifier() == property.get_key());

			this->appointed_ideas[idea->get_idea_slot()] = idea;
		});
	} else if (tag == "office_holders") {
		scope.for_each_property([this](const gsml_property &property) {
			this->office_holders[office::get(property.get_key())] = game::get()->get_character(property.get_value());
		});
	} else if (tag == "appointed_office_holders") {
		scope.for_each_property([this](const gsml_property &property) {
			this->appointed_office_holders[office::get(property.get_key())] = game::get()->get_character(property.get_value());
		});
	} else {
		throw std::runtime_error(std::format("Invalid domain government scope: \"{}\".", tag));
	}
}

gsml_data domain_government::to_gsml_data() const
{
	gsml_data data("government");

	data.add_property("law_cost_modifier", std::to_string(this->law_cost_modifier));

	if (this->get_succession_type() != succession_type::none) {
		data.add_property("succession_type", std::string(magic_enum::enum_name(this->get_succession_type())));
	}

	if (this->get_succession_gender_type() != succession_gender_type::none) {
		data.add_property("succession_gender_type", std::string(magic_enum::enum_name(this->get_succession_gender_type())));
	}

	if (!this->laws.empty()) {
		data.add_child(gsml_data::from_map(this->laws, "laws"));
	}

	if (!this->institutions.empty()) {
		data.add_child(gsml_data::from_map(this->institutions, "institutions"));
	}

	if (!this->appointed_ideas.empty()) {
		gsml_data appointed_ideas_data("appointed_ideas");
		for (const auto &[idea_slot, idea] : this->appointed_ideas) {
			appointed_ideas_data.add_property(idea_slot->get_identifier(), idea->get_identifier());
		}
		data.add_child(std::move(appointed_ideas_data));
	}

	if (!this->office_holders.empty()) {
		data.add_child(gsml_data::from_map(this->office_holders, "office_holders"));
	}

	if (!this->appointed_office_holders.empty()) {
		data.add_child(gsml_data::from_map(this->appointed_office_holders, "appointed_office_holders"));
	}

	administrative_location::to_gsml_data(data);

	return data;
}

domain_game_data *domain_government::get_game_data() const
{
	return this->domain->get_game_data();
}

QCoro::Task<void> domain_government::do_law_enforcement()
{
	int administrative_efficiency_modifier = this->get_administrative_efficiency_modifier();
	if (this->get_game_data()->get_holding_count() > 0) {
		int holding_average_administrative_efficiency_modifier = 0;
		for (const site *site : this->get_game_data()->get_sites()) {
			if (!site->is_holding() || !site->get_game_data()->is_built()) {
				continue;
			}

			holding_average_administrative_efficiency_modifier += site->get_game_data()->get_province()->get_game_data()->get_administrative_efficiency_modifier();
		}
		holding_average_administrative_efficiency_modifier /= this->get_game_data()->get_holding_count();
		administrative_efficiency_modifier += holding_average_administrative_efficiency_modifier;
	}

	//decrease unrest by enforcing the law
	for (const auto &[attribute, attribute_value] : this->get_game_data()->get_attribute_values()) {
		if (!attribute->enforces_laws()) {
			continue;
		}

		const int administrative_bonus = (this->get_game_data()->get_attribute_value(attribute) * administrative_efficiency_modifier / 100).to_int();
		const bool success = this->get_game_data()->do_attribute_check(attribute, administrative_bonus);
		if (success) {
			//decrease unrest by increasing province loyalty
			co_await this->get_game_data()->change_province_loyalty(1);
		}
	}
}

const std::string &domain_government::get_office_title_name(const office *office) const
{
	const character *office_holder = this->get_office_holder(office);
	const gender gender = office_holder != nullptr ? office_holder->get_gender() : gender::male;
	return this->domain->get_office_title_name(office, this->get_game_data()->get_government_type(), this->get_game_data()->get_tier(), gender, this->get_game_data()->get_culture(), this->get_game_data()->get_religion());
}

QVariantList domain_government::get_laws_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_laws());
}

const law *domain_government::get_law(const law_group *law_group) const
{
	return archimedes::map::get_or_default(this->get_laws(), law_group);
}

QCoro::Task<void> domain_government::set_law(const law_group *law_group, const law *law)
{
	assert_throw(law_group != nullptr);

	if (law == this->get_law(law_group)) {
		co_return;
	}

	const metternich::law *old_law = this->get_law(law_group);
	if (old_law != nullptr) {
		co_await old_law->apply_modifier(this->domain, -1);
	}

	this->laws[law_group] = law;

	if (law != nullptr) {
		assert_throw(law->get_group() == law_group);

		co_await law->apply_modifier(this->domain, 1);

		if (law->get_succession_type() != succession_type::none) {
			co_await this->set_succession_type(law->get_succession_type());
		}

		if (law->get_succession_gender_type() != succession_gender_type::none) {
			co_await this->set_succession_gender_type(law->get_succession_gender_type());
		}

		if (law->get_province_taxation_type() != province_taxation_type::none) {
			this->get_game_data()->get_economy()->set_province_taxation_type(law->get_province_taxation_type());
		}

		if (this->domain == game::get()->get_player_domain()) {
			const portrait *interior_minister_portrait = this->get_interior_minister_portrait();
			const std::string modifier_string = law->get_modifier_string(this->domain, false);

			engine_interface::get()->add_notification(std::format("{} Enacted", law->get_name()), interior_minister_portrait, std::format("{}, the {} law has come into effect!{}{}", this->get_game_data()->get_form_of_address(), law->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
		}
	}

	co_await this->get_game_data()->check_government_type();

	if (game::get()->is_running()) {
		co_await this->check_institutions();

		emit laws_changed();
	}
}

bool domain_government::has_law(const law *law) const
{
	return this->get_law(law->get_group()) == law;
}

bool domain_government::can_have_law(const metternich::law *law) const
{
	if (law->get_required_technology() != nullptr && !this->domain->get_technology()->has_technology(law->get_required_technology())) {
		return false;
	}

	if (law->get_conditions() != nullptr && !law->get_conditions()->check(this->domain)) {
		return false;
	}

	return true;
}

bool domain_government::can_gain_law(const law *law, std::string *ungainable_reason) const
{
	if (!this->can_have_law(law)) {
		return false;
	}

	if (vector::contains(this->get_game_data()->get_government_type()->get_forbidden_laws(), law)) {
		if (ungainable_reason != nullptr) {
			*ungainable_reason = "Not allowed for the current government type";
		}
		return false;
	}

	if (law->get_gain_conditions() != nullptr && !law->get_gain_conditions()->check(this->domain)) {
		if (ungainable_reason != nullptr) {
			*ungainable_reason = std::format("Requirements: {}", law->get_gain_conditions()->get_conditions_string(0, true));
		}
		return false;
	}

	return true;
}

QString domain_government::can_gain_law_qstring(const metternich::law *law) const
{
	std::string ungainable_reason;
	const bool can_gain = this->can_gain_law(law, &ungainable_reason);
	if (!can_gain) {
		return QString::fromStdString(ungainable_reason);
	}

	return QString();
}

bool domain_government::can_enact_law(const metternich::law *law) const
{
	if (!this->can_gain_law(law)) {
		return false;
	}

	if (law == this->get_law(law->get_group())) {
		return false;
	}

	const idea *appointee = this->get_appointed_idea(law->get_group());
	commodity_map<decimillesimal_int> appointee_commodity_costs = appointee != nullptr ? appointee->get_commodity_costs_for_domain(this->domain) : commodity_map<decimillesimal_int>();

	for (const auto &[commodity, cost] : law->get_commodity_costs_for_domain(this->domain)) {
		const decimillesimal_int effective_cost = decimillesimal_int::max(cost - appointee_commodity_costs[commodity], decimillesimal_int(0));
		if (this->domain->get_economy()->get_stored_commodity(commodity) < effective_cost) {
			return false;
		}
	}

	return true;
}

void domain_government::enact_law(const law *law)
{
	if (law == this->get_law(law->get_group())) {
		this->set_appointed_idea(law->get_group(), nullptr);
	} else {
		this->set_appointed_idea(law->get_group(), law);
	}
}

int domain_government::get_total_law_cost_modifier() const
{
	return 100 + (this->get_game_data()->get_population_unit_count() - 1) + this->get_law_cost_modifier();
}

QCoro::Task<void> domain_government::check_laws()
{
	for (const law_group *law_group : law_group::get_all()) {
		if (this->get_law(law_group) != nullptr && !this->can_have_law(this->get_law(law_group))) {
			co_await this->set_law(law_group, nullptr);
		}

		if (this->get_law(law_group) == nullptr) {
			const law *government_type_default_law = this->get_game_data()->get_government_type()->get_default_law(law_group);
			if (government_type_default_law != nullptr && this->can_have_law(government_type_default_law)) {
				co_await this->set_law(law_group, government_type_default_law);
			}
		}

		if (this->get_law(law_group) == nullptr) {
			if (this->can_have_law(law_group->get_default_law())) {
				co_await this->set_law(law_group, law_group->get_default_law());
			}
		}

		if (this->get_law(law_group) == nullptr) {
			std::vector<const law *> potential_laws;
			for (const metternich::law *group_law : law_group->get_laws()) {
				if (this->can_have_law(group_law)) {
					potential_laws.push_back(group_law);
				}
			}
			if (!potential_laws.empty()) {
				co_await this->set_law(law_group, vector::get_random(potential_laws));
			}
		}
	}
}

QVariantList domain_government::get_institutions_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_institutions());
}

std::vector<const institution *> domain_government::get_appointable_institutions(const institution_type *institution_type) const
{
	std::vector<const institution *> potential_institutions;

	for (const institution *institution : institution_type->get_institutions()) {
		if (!this->can_appoint_institution(institution)) {
			continue;
		}

		potential_institutions.push_back(institution);
	}

	return potential_institutions;
}

QVariantList domain_government::get_appointable_institutions_qvariant_list(const metternich::institution_type *institution_type) const
{
	return container::to_qvariant_list(this->get_appointable_institutions(institution_type));
}

const institution *domain_government::get_institution(const institution_type *institution_type) const
{
	return archimedes::map::get_or_default(this->get_institutions(), institution_type);
}

QCoro::Task<void> domain_government::set_institution(const institution_type *institution_type, const institution *institution)
{
	assert_throw(institution_type != nullptr);

	const metternich::institution *old_institution = this->get_institution(institution_type);
	if (institution == old_institution) {
		co_return;
	}

	if (old_institution != nullptr) {
		co_await old_institution->apply_modifier(this->domain, -1);
	}

	this->institutions[institution_type] = institution;

	if (institution != nullptr) {
		assert_throw(institution->get_type() == institution_type);

		co_await institution->apply_modifier(this->domain, 1);
	}

	if (this->domain == game::get()->get_player_domain()) {
		const portrait *interior_minister_portrait = this->get_interior_minister_portrait();

		if (institution != nullptr) {
			const std::string modifier_string = institution->get_modifier_string(this->domain, false);

			if (institution->get_type() == defines::get()->get_ruling_party_institution_type()) {
				engine_interface::get()->add_notification(std::format("The {} Rises to Power", institution->get_name()), interior_minister_portrait, std::format("{}, the {} has become our ruling party!{}{}", this->get_game_data()->get_form_of_address(), institution->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
			} else {
				engine_interface::get()->add_notification(std::format("The {} Becomes Influential", institution->get_name()), interior_minister_portrait, std::format("{}, the {} has become influential with our government!{}{}", this->get_game_data()->get_form_of_address(), institution->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
			}
		} else if (old_institution != nullptr) {
			engine_interface::get()->add_notification(std::format("{} Abolished", old_institution->get_name()), interior_minister_portrait, std::format("{}, despite a long and proud history in our nation, the {} has lost its ability to function, and has been abolished.", this->get_game_data()->get_form_of_address(), old_institution->get_name()));
		}
	}

	if (game::get()->is_running()) {
		emit institutions_changed();
	}
}

bool domain_government::has_institution(const institution *institution) const
{
	return this->get_institution(institution->get_type()) == institution;
}

bool domain_government::can_have_institution(const institution *institution) const
{
	if (institution->get_required_technology() != nullptr && !this->domain->get_technology()->has_technology(institution->get_required_technology())) {
		return false;
	}

	if (institution->get_obsolescence_technology() != nullptr && this->domain->get_technology()->has_technology(institution->get_obsolescence_technology())) {
		return false;
	}

	if (institution->get_ideology() != nullptr && institution->get_ideology()->get_required_technology() != nullptr && !this->domain->get_technology()->has_technology(institution->get_ideology()->get_required_technology())) {
		return false;
	}

	if (institution->get_conditions() != nullptr && !institution->get_conditions()->check(this->domain)) {
		return false;
	}

	for (const institution_trait *trait : institution->get_traits()) {
		if (trait->get_required_technology() != nullptr && !this->domain->get_technology()->has_technology(trait->get_required_technology())) {
			return false;
		}

		if (trait->get_conditions() != nullptr && !trait->get_conditions()->check(this->domain)) {
			return false;
		}
	}

	return true;
}

bool domain_government::can_appoint_institution(const institution *institution) const
{
	if (!this->can_have_institution(institution)) {
		return false;
	}

	return true;
}

void domain_government::appoint_institution(const institution *institution)
{
	if (institution == this->get_institution(institution->get_type())) {
		this->set_appointed_idea(institution->get_type(), nullptr);
	} else {
		this->set_appointed_idea(institution->get_type(), institution);
	}
}

QCoro::Task<void> domain_government::check_institutions()
{
	for (const institution_type *institution_type : institution_type::get_all()) {
		if (this->get_institution(institution_type) != nullptr && !this->can_have_institution(this->get_institution(institution_type))) {
			co_await this->set_institution(institution_type, nullptr);
		}

		if (this->get_institution(institution_type) == nullptr) {
			std::vector<const institution *> potential_institutions;
			for (const metternich::institution *type_institution : institution_type->get_institutions()) {
				if (this->can_have_institution(type_institution)) {
					potential_institutions.push_back(type_institution);
				}
			}
			if (!potential_institutions.empty()) {
				co_await this->set_institution(institution_type, vector::get_random(potential_institutions));
			}
		}
	}
}

const institution *domain_government::get_ruling_party() const
{
	return this->get_institution(defines::get()->get_ruling_party_institution_type());
}

const ideology *domain_government::get_ruling_party_ideology() const
{
	const institution *ruling_party = this->get_ruling_party();
	if (ruling_party == nullptr) {
		return nullptr;
	}

	return ruling_party->get_ideology();
}

const idea *domain_government::get_idea(const idea_slot *idea_slot) const
{
	if (const institution_type *institution_type = dynamic_cast<const metternich::institution_type *>(idea_slot)) {
		return this->get_institution(institution_type);
	} else if (const law_group *law_group = dynamic_cast<const metternich::law_group *>(idea_slot)) {
		return this->get_law(law_group);
	} else {
		assert_throw(false);
		return nullptr;
	}
}

QCoro::Task<void> domain_government::set_idea(const idea_slot *idea_slot, const idea *idea)
{
	if (const institution_type *institution_type = dynamic_cast<const metternich::institution_type *>(idea_slot)) {
		co_await this->set_institution(institution_type, dynamic_cast<const institution *>(idea));
	} else if (const law_group *law_group = dynamic_cast<const metternich::law_group *>(idea_slot)) {
		co_await this->set_law(law_group, dynamic_cast<const law *>(idea));
	} else {
		assert_throw(false);
	}
}

bool domain_government::can_gain_idea(const idea *idea) const
{
	if (const institution *institution = dynamic_cast<const metternich::institution *>(idea)) {
		return this->can_have_institution(institution);
	} else if (const law *law = dynamic_cast<const metternich::law *>(idea)) {
		return this->can_gain_law(law);
	} else {
		assert_throw(false);
		return false;
	}
}

QCoro::Task<void> domain_government::gain_idea(const idea *idea)
{
	co_await this->set_idea(idea->get_idea_slot(), idea);

	if (idea->get_effects() != nullptr) {
		context ctx(this->domain);
		co_await idea->get_effects()->do_effects(this->domain, ctx);
	}
}

QVariantList domain_government::get_appointed_ideas_qvariant_list() const
{
	std::map<const QObject *, const QObject *> appointed_ideas;

	for (const auto &[idea_slot, idea] : this->get_appointed_ideas()) {
		appointed_ideas[dynamic_cast<const QObject *>(idea_slot)] = dynamic_cast<const QObject *>(idea);
	}

	return archimedes::map::to_qvariant_list(appointed_ideas);
}

const idea *domain_government::get_appointed_idea(const idea_slot *idea_slot) const
{
	return archimedes::map::get_or_default(this->appointed_ideas, idea_slot);
}

const QObject *domain_government::get_appointed_idea_qobject(const QObject *idea_slot) const
{
	return dynamic_cast<const QObject *>(this->get_appointed_idea(dynamic_cast<const metternich::idea_slot *>(idea_slot)));
}

void domain_government::set_appointed_idea(const idea_slot *idea_slot, const idea *idea)
{
	const metternich::idea *old_appointee = this->get_appointed_idea(idea_slot);
	if (idea == old_appointee) {
		return;
	}

	//restore the appointment costs of the previous appointee, unless the appointment is being cleared because they've become the idea for the idea slot
	if (old_appointee != nullptr && old_appointee != this->get_idea(idea_slot)) {
		const commodity_map<decimillesimal_int> commodity_costs = old_appointee->get_commodity_costs_for_domain(this->domain);
		for (const auto &[commodity, cost] : commodity_costs) {
			this->domain->get_economy()->change_stored_commodity(commodity, cost);
		}
	}

	if (idea != nullptr) {
		assert_throw(idea->get_idea_slot() == idea_slot);

		const commodity_map<decimillesimal_int> commodity_costs = idea->get_commodity_costs_for_domain(this->domain);
		for (const auto &[commodity, cost] : commodity_costs) {
			this->domain->get_economy()->change_stored_commodity(commodity, -cost);
		}

		this->appointed_ideas[idea_slot] = idea;
	} else {
		this->appointed_ideas.erase(idea_slot);
	}

	if (game::get()->is_running()) {
		emit appointed_ideas_changed();
	}
}

QCoro::Task<void> domain_government::check_ideas()
{
	const idea_slot_map<const idea *> appointed_ideas = this->get_appointed_ideas();
	for (const auto &[idea_slot, idea] : appointed_ideas) {
		if (this->can_gain_idea(idea)) {
			co_await this->gain_idea(idea);
		} else {
			if (this->domain == game::get()->get_player_domain()) {
				const portrait *interior_minister_portrait = this->get_interior_minister_portrait();

				engine_interface::get()->add_notification(std::format("{} Unavailable", idea->get_name()), interior_minister_portrait, std::format("{}, {}{} has unfortunately become unavailable for us.", this->get_game_data()->get_form_of_address(), idea->has_definite_article() ? "the " : "", idea->get_name()));
			}
		}

		this->set_appointed_idea(idea_slot, nullptr);
	}

	co_await this->check_laws();
	co_await this->check_institutions();
}

QCoro::Task<void> domain_government::set_succession_type(const metternich::succession_type succession_type)
{
	if (succession_type == this->get_succession_type()) {
		co_return;
	}

	this->succession_type = succession_type;

	if (game::get()->is_running()) {
		co_await this->set_office_holder(defines::get()->get_heir_office(), this->calculate_heir());
	}
}

QCoro::Task<void> domain_government::set_succession_gender_type(const metternich::succession_gender_type succession_gender_type)
{
	if (succession_gender_type == this->get_succession_gender_type()) {
		co_return;
	}

	this->succession_gender_type = succession_gender_type;

	if (game::get()->is_running()) {
		co_await this->set_office_holder(defines::get()->get_heir_office(), this->calculate_heir());
	}
}

const character *domain_government::get_ruler() const
{
	return this->get_office_holder(defines::get()->get_ruler_office());
}

const character *domain_government::get_heir() const
{
	return this->get_office_holder(defines::get()->get_heir_office());
}

const character *domain_government::calculate_heir() const
{
	const character *ruler = this->get_ruler();
	if (ruler == nullptr) {
		return nullptr;
	}

	switch (this->get_succession_type()) {
		case succession_type::primogeniture:
		case succession_type::ultimogeniture:
			return this->calculate_heir_by_descent(this->get_succession_type(), this->get_succession_gender_type());
		case succession_type::elective:
			return this->calculate_elective_heir();
		default:
			return nullptr;
	}
}

const character *domain_government::calculate_heir_by_descent(const metternich::succession_type succession_type, const metternich::succession_gender_type succession_gender_type) const
{
	assert_throw(succession_type == succession_type::primogeniture || succession_type == succession_type::ultimogeniture);

	character_set disqualified_characters;
	const character *heir = this->calculate_heir_by_descent_for_character(this->get_ruler(), disqualified_characters, succession_type, succession_gender_type);

	if (heir == nullptr) {
		//use elective as a fallback
		heir = this->calculate_elective_heir();
	}

	return heir;
}

const character *domain_government::calculate_heir_by_descent_for_character(const character *character, character_set &disqualified_characters, const metternich::succession_type succession_type, const metternich::succession_gender_type succession_gender_type) const
{
	assert_throw(character != nullptr);
	assert_throw(succession_type == succession_type::primogeniture || succession_type == succession_type::ultimogeniture);

	//if we are calculating a heir for the character, the character itself can't be a part of succession
	disqualified_characters.insert(character);

	//children are expected to be sorted by birth order
	const std::vector<const metternich::character *> children = character->get_game_data()->get_children();
	std::vector<const metternich::character *> primary_children = children;

	switch (succession_gender_type) {
		case succession_gender_type::agnatic:
		case succession_gender_type::agnatic_cognatic:
			std::erase_if(primary_children, [](const metternich::character *child) {
				return child->get_gender() != gender::male;
			});
			break;
		case succession_gender_type::enatic:
		case succession_gender_type::enatic_cognatic:
			std::erase_if(primary_children, [](const metternich::character *child) {
				return child->get_gender() != gender::female;
			});
			break;
		case succession_gender_type::cognatic:
			break;
		default:
			assert_throw(false);
			break;
	}

	for (size_t i = 0; i < primary_children.size(); ++i) {
		const metternich::character *child = succession_type == succession_type::ultimogeniture ? primary_children.at(primary_children.size() - 1 - i) : primary_children.at(i);

		if (disqualified_characters.contains(child)) {
			continue;
		}

		if (this->can_appoint_office_holder(defines::get()->get_heir_office(), child)) {
			return child;
		}

		const metternich::character *child_heir = this->calculate_heir_by_descent_for_character(child, disqualified_characters, succession_type, succession_gender_type);
		if (child_heir != nullptr) {
			return child_heir;
		}
	}

	std::vector<const metternich::character *> secondary_children;

	switch (succession_gender_type) {
		case succession_gender_type::agnatic_cognatic:
			secondary_children = children;
			std::erase_if(secondary_children, [](const metternich::character *child) {
				return child->get_gender() == gender::male;
			});
			break;
		case succession_gender_type::enatic_cognatic:
			secondary_children = children;
			std::erase_if(secondary_children, [](const metternich::character *child) {
				return child->get_gender() == gender::female;
			});
			break;
		case succession_gender_type::agnatic:
		case succession_gender_type::enatic:
		case succession_gender_type::cognatic:
			break;
		default:
			assert_throw(false);
			break;
	}

	for (size_t i = 0; i < secondary_children.size(); ++i) {
		const metternich::character *child = succession_type == succession_type::ultimogeniture ? secondary_children.at(secondary_children.size() - 1 - i) : secondary_children.at(i);

		if (disqualified_characters.contains(child)) {
			continue;
		}

		if (this->can_appoint_office_holder(defines::get()->get_heir_office(), child)) {
			return child;
		}

		const metternich::character *child_heir = this->calculate_heir_by_descent_for_character(child, disqualified_characters, succession_type, succession_gender_type);
		if (child_heir != nullptr) {
			return child_heir;
		}
	}

	const metternich::character *parent = nullptr;

	switch (succession_gender_type) {
		case succession_gender_type::agnatic:
		case succession_gender_type::agnatic_cognatic:
			parent = character->get_father();
			break;
		case succession_gender_type::cognatic:
			parent = character->get_dynastic_parent();
			break;
		case succession_gender_type::enatic:
		case succession_gender_type::enatic_cognatic:
			parent = character->get_mother();
			break;
		default:
			assert_throw(false);
			break;
	}

	if (parent != nullptr && !disqualified_characters.contains(parent)) {
		if (this->can_appoint_office_holder(defines::get()->get_heir_office(), parent)) {
			return parent;
		}

		const metternich::character *parent_heir = this->calculate_heir_by_descent_for_character(parent, disqualified_characters, succession_type, succession_gender_type);
		if (parent_heir != nullptr) {
			return parent_heir;
		}
	}

	return nullptr;
}

const character *domain_government::calculate_elective_heir() const
{
	const office *heir_office = defines::get()->get_heir_office();
	const office *ruler_office = defines::get()->get_ruler_office();

	std::vector<const character *> potential_heirs;
	int best_succession_score = 0;

	for (const character *character : this->get_appointable_office_holders(heir_office)) {
		if (!this->can_appoint_office_holder(heir_office, character)) {
			continue;
		}

		const character_game_data *character_game_data = character->get_game_data();

		const int succession_score = character_game_data->get_office_score(ruler_office);

		if (succession_score > best_succession_score) {
			potential_heirs.clear();
			best_succession_score = succession_score;
		} else if (succession_score < best_succession_score) {
			continue;
		}

		potential_heirs.push_back(character);
	}

	if (!potential_heirs.empty()) {
		return potential_heirs.front();
	}

	return nullptr;
}

QVariantList domain_government::get_office_holders_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_office_holders());
}

const character *domain_government::get_office_holder(const office *office) const
{
	return archimedes::map::get_or_default(this->office_holders, office);
}

QCoro::Task<void> domain_government::set_office_holder(const office *office, const character *character)
{
	assert_throw(office != nullptr);

	const metternich::character *old_office_holder = this->get_office_holder(office);

	if (character == old_office_holder) {
		co_return;
	}

	if (old_office_holder != nullptr) {
		co_await old_office_holder->get_game_data()->apply_office_modifier(this->domain, office, -1);
		co_await old_office_holder->get_game_data()->set_office(nullptr);
	}

	const metternich::domain *old_domain = character ? character->get_game_data()->get_domain() : nullptr;
	const metternich::office *old_office = character ? character->get_game_data()->get_office() : nullptr;
	if (old_office != nullptr) {
		co_await old_domain->get_government()->set_office_holder(old_office, nullptr);
	}

	if (character != nullptr) {
		if (character->get_game_data()->get_domain() != this->domain) {
			co_await character->get_game_data()->set_domain(this->domain);
			co_await this->get_game_data()->on_character_recruited(character);
		}

		this->office_holders[office] = character;
	} else {
		this->office_holders.erase(office);
	}

	if (character != nullptr) {
		co_await character->get_game_data()->apply_office_modifier(this->domain, office, 1);
		co_await character->get_game_data()->set_office(office);
	}

	if (office->is_ruler()) {
		if (this->domain == game::get()->get_player_domain()) {
			game::get()->set_player_character(character);
		}

		if (character != nullptr && (this->get_game_data()->get_historical_rulers().empty() || this->get_game_data()->get_historical_rulers().rbegin()->second != character)) {
			co_await this->get_game_data()->add_historical_ruler(character);
		}

		co_await this->domain->get_economy()->update_regency_storage_capacity();

		if (game::get()->is_running()) {
			co_await this->set_office_holder(defines::get()->get_heir_office(), this->calculate_heir());
		}
	}

	if (old_office != nullptr) {
		assert_throw(old_domain != nullptr);
		co_await old_domain->get_government()->check_office_holder(old_office);
	}

	if (game::get()->is_running()) {
		emit office_holders_changed();

		if (office->is_ruler()) {
			emit ruler_changed();

			if (old_office_holder != nullptr) {
				emit old_office_holder->get_game_data()->ruler_changed();
			}

			if (character != nullptr) {
				emit character->get_game_data()->ruler_changed();
			}
		}

		if (office->is_heir()) {
			emit heir_changed();
		}

		if (this->domain == game::get()->get_player_domain() && character != nullptr) {
			const portrait *interior_minister_portrait = this->get_interior_minister_portrait();

			if (game::get()->get_current_combat() != nullptr) {
				engine_interface::get()->add_combat_notification(std::format("New {}", office->get_name()), interior_minister_portrait, std::format("{} has become our new {}!\n\n{}", character->get_game_data()->get_full_name(), string::lowered(office->get_name()), character->get_game_data()->get_office_modifier_string(this->domain, office)));
			} else {
				engine_interface::get()->add_notification(std::format("New {}", office->get_name()), interior_minister_portrait, std::format("{} has become our new {}!\n\n{}", character->get_game_data()->get_full_name(), string::lowered(office->get_name()), character->get_game_data()->get_office_modifier_string(this->domain, office)));
			}
		}
	}
}

QVariantList domain_government::get_appointed_office_holders_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_appointed_office_holders());
}

const character *domain_government::get_appointed_office_holder(const office *office) const
{
	return archimedes::map::get_or_default(this->appointed_office_holders, office);
}

void domain_government::set_appointed_office_holder(const office *office, const character *character)
{
	assert_throw(office->is_appointable());

	const metternich::character *old_appointee = this->get_appointed_office_holder(office);

	if (character == old_appointee) {
		return;
	}

	//restore the appointment costs of the previous appointee, unless the appointment is being cleared because they've become the office holder
	if (old_appointee != nullptr && old_appointee != this->get_office_holder(office)) {
		const commodity_map<decimillesimal_int> commodity_costs = this->get_advisor_commodity_costs(office, old_appointee);
		for (const auto &[commodity, cost] : commodity_costs) {
			this->domain->get_economy()->change_stored_commodity(commodity, cost);
		}
	}

	if (character != nullptr) {
		const commodity_map<decimillesimal_int> commodity_costs = this->get_advisor_commodity_costs(office, character);
		for (const auto &[commodity, cost] : commodity_costs) {
			this->domain->get_economy()->change_stored_commodity(commodity, -cost);
		}

		this->appointed_office_holders[office] = character;
	} else {
		this->appointed_office_holders.erase(office);
	}

	if (game::get()->is_running()) {
		emit appointed_office_holders_changed();
	}
}

QCoro::Task<void> domain_government::check_office_holder(const office *office)
{
	if (!this->get_game_data()->is_alive()) {
		co_await this->set_office_holder(office, nullptr);
		co_return;
	}

	assert_throw(!this->get_game_data()->is_under_anarchy());

	//process appointment, if any
	const character *appointed_holder = this->get_appointed_office_holder(office);
	if (appointed_holder != nullptr && this->can_have_office_holder(office, appointed_holder)) {
		assert_throw(office->is_appointable());
		co_await this->set_office_holder(office, appointed_holder);
		this->set_appointed_office_holder(office, nullptr);
	}

	//if the domain has no holder for a non-appointable office, see if there is any character who can become the holder
	if (this->get_office_holder(office) == nullptr && !office->is_appointable()) {
		const character *character = this->get_best_office_holder(office);
		if (character != nullptr) {
			co_await this->set_office_holder(office, character);
		} else {
			if (office == defines::get()->get_ruler_office()) {
				co_await this->get_game_data()->generate_ruler();
				assert_throw(this->get_ruler() != nullptr);
			}
		}
	}
}

QCoro::Task<void> domain_government::check_office_holders()
{
	const std::vector<const office *> available_offices = this->get_available_offices();
	for (const office *office : available_offices) {
		co_await this->check_office_holder(office);
	}

	const data_entry_map<office, const character *> office_holders = this->get_office_holders();
	for (const auto &[office, office_holder] : office_holders) {
		if (!vector::contains(available_offices, office)) {
			co_await this->set_office_holder(office, nullptr);
		}
	}

	//clear unsuccessful appointments
	const data_entry_map<office, const character *> appointed_office_holders = this->appointed_office_holders;
	for (const auto &[office, appointee] : appointed_office_holders) {
		this->set_appointed_office_holder(office, nullptr);
	}
}

std::vector<const character *> domain_government::get_appointable_office_holders(const office *office) const
{
	assert_throw(this->get_game_data()->get_government_type() != nullptr);

	std::vector<const character *> potential_holders;

	for (const character *character : this->get_game_data()->get_characters()) {
		if (!this->can_gain_office_holder(office, character)) {
			continue;
		}

		potential_holders.push_back(character);
	}

	return potential_holders;
}

QVariantList domain_government::get_appointable_office_holders_qvariant_list(const office *office) const
{
	return container::to_qvariant_list(this->get_appointable_office_holders(office));
}

const character *domain_government::get_best_office_holder(const office *office) const
{
	assert_throw(this->get_game_data()->get_government_type() != nullptr);
	assert_throw(office != nullptr);

	if (office == defines::get()->get_heir_office()) {
		return this->calculate_heir();
	}

	std::vector<const character *> potential_holders;
	int best_score = 0;

	for (const character *character : this->get_appointable_office_holders(office)) {
		if (!this->can_appoint_office_holder(office, character)) {
			continue;
		}

		const character_game_data *character_game_data = character->get_game_data();

		const int score = character_game_data->get_office_score(office);

		if (score < best_score) {
			continue;
		}

		if (score > best_score) {
			best_score = score;
			potential_holders.clear();
		}

		potential_holders.push_back(character);
	}

	if (!potential_holders.empty()) {
		const character *office_holder = vector::get_random(potential_holders);
		return office_holder;
	}

	return nullptr;
}

bool domain_government::can_have_office_holder(const office *office, const character *character) const
{
	const character_game_data *character_game_data = character->get_game_data();
	
	if (character_game_data->is_dead()) {
		return false;
	}

	if (!office->is_heir() && character_game_data->get_domain() != this->domain) {
		return false;
	}

	//FIXME: instead of checking the character dates, have a list of characters in the game object, and add characters to it as appropriate
	if (game::get()->get_date() < character_game_data->get_start_date()) {
		return false;
	}

	if (character_game_data->get_death_date().isValid() && game::get()->get_date() >= character_game_data->get_death_date()) {
		return false;
	}

	if (character->get_conditions() != nullptr && !character->get_conditions()->check(this->domain)) {
		return false;
	}

	if (office->is_ruler() || office->is_heir()) {
		if (
			(character->get_character_class() == nullptr || !character->get_character_class()->is_government_type_allowed(this->get_game_data()->get_government_type()))
			&& (character->get_monster_type() == nullptr || !vector::contains(this->get_game_data()->get_government_type()->get_ruler_monster_types(), character->get_monster_type()))
		) {
			return false;
		}

		if (office->is_heir() && character_game_data->get_office() != nullptr && (character_game_data->get_office()->is_ruler() || (character_game_data->get_office()->is_heir() && this->domain != character_game_data->get_domain()))) {
			return false;
		}
	} else {
		if (character_game_data->get_office() != nullptr) {
			return false;
		}
	}

	if (office->get_holder_conditions() != nullptr && !office->get_holder_conditions()->check(character)) {
		return false;
	}

	return true;
}

bool domain_government::can_gain_office_holder(const office *office, const character *character) const
{
	if (!this->can_have_office_holder(office, character)) {
		return false;
	}

	for (const auto &[loop_office, office_appointee] : this->get_appointed_office_holders()) {
		if (office_appointee == character) {
			return false;
		}
	}

	return true;
}

bool domain_government::can_appoint_office_holder(const office *office, const character *character) const
{
	if (!this->can_gain_office_holder(office, character)) {
		return false;
	}

	const metternich::character *appointee = this->get_appointed_office_holder(office);
	commodity_map<decimillesimal_int> appointee_commodity_costs = appointee != nullptr ? this->get_advisor_commodity_costs(office, appointee) : commodity_map<decimillesimal_int>();
	const commodity_map<decimillesimal_int> commodity_costs = this->get_advisor_commodity_costs(office, character);
	for (const auto &[commodity, cost] : commodity_costs) {
		const decimillesimal_int effective_cost = decimillesimal_int::max(cost - appointee_commodity_costs[commodity], decimillesimal_int(0));
		if (this->domain->get_economy()->get_stored_commodity(commodity) < effective_cost) {
			return false;
		}
	}

	return true;
}

QCoro::Task<void> domain_government::on_office_holder_died(const office *office, const character *office_holder)
{
	assert_throw(office_holder != nullptr);

	if (game::get()->is_running()) {
		if (this->domain == game::get()->get_player_domain()) {
			const portrait *interior_minister_portrait = this->get_interior_minister_portrait();

			if (game::get()->get_current_combat() != nullptr) {
				engine_interface::get()->add_combat_notification(std::format("{} Died", office_holder->get_game_data()->get_full_name()), interior_minister_portrait, std::format("Our {}, {}, has bravely died in battle!", string::lowered(office->get_name()), office_holder->get_full_name()));
			} else {
				engine_interface::get()->add_notification(std::format("{} Died", office_holder->get_game_data()->get_full_name()), interior_minister_portrait, std::format("Our {}, {}, has died!", string::lowered(office->get_name()), office_holder->get_full_name()));
			}
		}

		if (office->is_ruler()) {
			context ctx(this->domain);
			ctx.source_scope = office_holder;
			co_await domain_event::check_events_for_scope(this->domain, event_trigger::ruler_death, ctx);
		}
	}

	if (office->is_ruler() && this->get_heir() != nullptr) {
		co_await this->get_heir()->get_game_data()->inherit_bloodline_from(office_holder);

		//during succession, the heir also inherits the items of the previous ruler
		std::vector<item *> items_to_take;
		for (const qunique_ptr<item> &item : office_holder->get_game_data()->get_items()) {
			items_to_take.push_back(item.get());
		}

		const character *heir = this->get_heir();

		co_await this->set_office_holder(office, heir);

		//inherit the items after succession, so that the heir is not AI when receiving the items
		for (item *item : items_to_take) {
			co_await heir->get_game_data()->add_item(co_await office_holder->get_game_data()->take_item(item));
		}
	} else {
		co_await this->set_office_holder(office, nullptr);
		assert_throw(office_holder->get_game_data()->get_office() == nullptr);

		co_await this->check_office_holder(office);
	}

	assert_throw(this->get_office_holder(office) != office_holder);
	assert_throw(office_holder->get_game_data()->get_office() == nullptr);
}

std::vector<const office *> domain_government::get_available_offices() const
{
	std::vector<const office *> available_offices;

	for (const office *office : office::get_all()) {
		if (office->get_conditions() != nullptr && !office->get_conditions()->check(this->domain)) {
			continue;
		}

		available_offices.push_back(office);
	}

	return available_offices;
}

std::vector<const office *> domain_government::get_appointable_available_offices() const
{
	std::vector<const office *> available_offices = this->get_available_offices();
	std::erase_if(available_offices, [](const office *office) {
		return !office->is_appointable();
	});
	return available_offices;
}

QVariantList domain_government::get_available_offices_qvariant_list() const
{
	return container::to_qvariant_list(this->get_available_offices());
}

commodity_map<decimillesimal_int> domain_government::get_advisor_commodity_costs(const office *office, const character *character) const
{
	commodity_map<decimillesimal_int> commodity_costs;

	if (office != nullptr && office->is_appointable()) {
		decimillesimal_int cost = decimillesimal_int(character->get_game_data()->get_level()) / 4;
		if (character->get_game_data()->get_caster_level() > 0) {
			cost += 1; //additional cost if the character is a spellcaster
		}

		commodity_costs[defines::get()->get_wealth_commodity()] = cost;
		commodity_costs[defines::get()->get_regency_commodity()] = cost;
	}

	return commodity_costs;
}

QString domain_government::get_advisor_commodity_costs_qstring(const office *office, const character *character) const
{
	const commodity_map<decimillesimal_int> costs = this->get_advisor_commodity_costs(office, character);
	const std::string str = commodity::costs_to_string(costs, "\n\t");
	return QString::fromStdString(str);
}

bool domain_government::can_have_appointable_offices() const
{
	return !this->get_appointable_available_offices().empty();
}

const metternich::portrait *domain_government::get_foreign_minister_portrait() const
{
	const character *office_holder = this->get_office_holder(defines::get()->get_foreign_minister_office());
	if (office_holder != nullptr) {
		return office_holder->get_game_data()->get_portrait();
	}

	return defines::get()->get_foreign_minister_portrait();
}

const metternich::portrait *domain_government::get_interior_minister_portrait() const
{
	const character *office_holder = this->get_office_holder(defines::get()->get_interior_minister_office());
	if (office_holder != nullptr) {
		return office_holder->get_game_data()->get_portrait();
	}

	return defines::get()->get_interior_minister_portrait();
}

const metternich::portrait *domain_government::get_war_minister_portrait() const
{
	const character *office_holder = this->get_office_holder(defines::get()->get_war_minister_office());
	if (office_holder != nullptr) {
		return office_holder->get_game_data()->get_portrait();
	}

	return defines::get()->get_war_minister_portrait();
}

void domain_government::on_administrative_efficiency_modifier_changed(const int old_value, const int new_value)
{
	this->domain->get_economy()->change_taxation_efficiency_modifier(new_value - old_value);

	for (const province *province : this->get_game_data()->get_provinces()) {
		emit province->get_game_data()->administrative_efficiency_changed();
	}
}

}

#include "moc_domain_government.cpp"
