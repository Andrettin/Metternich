#pragma once

#include "character/character_container.h"
#include "database/data_entry_container.h"
#include "domain/administrative_location.h"
#include "domain/idea_slot_container.h"
#include "domain/law_group_container.h"
#include "economy/commodity_container.h"

Q_MOC_INCLUDE("character/character.h")
Q_MOC_INCLUDE("domain/law.h")
Q_MOC_INCLUDE("domain/law_group.h")
Q_MOC_INCLUDE("ui/portrait.h")

namespace metternich {

class character;
class domain;
class domain_game_data;
class idea;
class ideology;
class institution;
class law;
class office;
enum class succession_gender_type;
enum class succession_type;

class domain_government final :
	public QObject,
	public administrative_location
{
	Q_OBJECT

	Q_PROPERTY(QVariantList laws READ get_laws_qvariant_list NOTIFY laws_changed)
	Q_PROPERTY(QVariantList institutions READ get_institutions_qvariant_list NOTIFY institutions_changed)
	Q_PROPERTY(QVariantList appointed_ideas READ get_appointed_ideas_qvariant_list NOTIFY appointed_ideas_changed)
	Q_PROPERTY(const metternich::character* ruler READ get_ruler NOTIFY ruler_changed)
	Q_PROPERTY(const metternich::character* heir READ get_heir NOTIFY heir_changed)
	Q_PROPERTY(QVariantList office_holders READ get_office_holders_qvariant_list NOTIFY office_holders_changed)
	Q_PROPERTY(QVariantList appointed_office_holders READ get_appointed_office_holders_qvariant_list NOTIFY appointed_office_holders_changed)
	Q_PROPERTY(QVariantList available_offices READ get_available_offices_qvariant_list NOTIFY available_offices_changed)
	Q_PROPERTY(int advisor_cost READ get_advisor_cost NOTIFY office_holders_changed)
	Q_PROPERTY(const metternich::portrait* foreign_minister_portrait READ get_foreign_minister_portrait NOTIFY office_holders_changed)
	Q_PROPERTY(const metternich::portrait* interior_minister_portrait READ get_interior_minister_portrait NOTIFY office_holders_changed)
	Q_PROPERTY(const metternich::portrait* war_minister_portrait READ get_war_minister_portrait NOTIFY office_holders_changed)

public:
	static constexpr int base_advisor_cost = 80;

	explicit domain_government(const metternich::domain *domain, const domain_game_data *game_data);
	~domain_government();

	void process_gsml_property(const gsml_property &property);
	void process_gsml_scope(const gsml_data &scope);

	gsml_data to_gsml_data() const;

	domain_game_data *get_game_data() const;

	void do_law_enforcement();

	const std::string &get_office_title_name(const office *office) const;

	Q_INVOKABLE QString get_office_title_name_qstring(const metternich::office *office) const
	{
		return QString::fromStdString(this->get_office_title_name(office));
	}

	const law_group_map<const law *> &get_laws() const
	{
		return this->laws;
	}

	QVariantList get_laws_qvariant_list() const;
	Q_INVOKABLE const metternich::law *get_law(const metternich::law_group *law_group) const;
	[[nodiscard]] QCoro::Task<void> set_law(const law_group *law_group, const law *law);
	bool has_law(const law *law) const;
	Q_INVOKABLE bool can_have_law(const metternich::law *law) const;
	bool can_gain_law(const law *law, std::string *ungainable_reason = nullptr) const;
	Q_INVOKABLE QString can_gain_law_qstring(const metternich::law *law) const;
	Q_INVOKABLE bool can_enact_law(const metternich::law *law) const;
	[[nodiscard]] QCoro::Task<void> enact_law_coro(const law *law);

	Q_INVOKABLE QCoro::QmlTask enact_law(const metternich::law *law)
	{
		return this->enact_law_coro(law);
	}

	Q_INVOKABLE int get_total_law_cost_modifier() const;
	[[nodiscard]] QCoro::Task<void> check_laws();

	const data_entry_map<institution_type, const institution *> &get_institutions() const
	{
		return this->institutions;
	}

	QVariantList get_institutions_qvariant_list() const;
	std::vector<const institution *> get_appointable_institutions(const institution_type *institution_type) const;
	Q_INVOKABLE QVariantList get_appointable_institutions_qvariant_list(const metternich::institution_type *institution_type) const;
	Q_INVOKABLE const metternich::institution *get_institution(const metternich::institution_type *institution_type) const;
	[[nodiscard]] QCoro::Task<void> set_institution(const institution_type *institution_type, const institution *institution);
	bool has_institution(const institution *institution) const;
	Q_INVOKABLE bool can_have_institution(const metternich::institution *institution) const;
	Q_INVOKABLE bool can_appoint_institution(const metternich::institution *institution) const;
	[[nodiscard]] QCoro::Task<void> appoint_institution_coro(const institution *institution);

	Q_INVOKABLE QCoro::QmlTask appoint_institution(const metternich::institution *institution)
	{
		return this->appoint_institution_coro(institution);
	}

	[[nodiscard]] QCoro::Task<void> check_institutions();

	const institution *get_ruling_party() const;
	const ideology *get_ruling_party_ideology() const;

	const idea *get_idea(const idea_slot *idea_slot) const;
	[[nodiscard]] QCoro::Task<void> set_idea(const idea_slot *idea_slot, const idea *idea);
	bool can_gain_idea(const idea *idea) const;
	[[nodiscard]] QCoro::Task<void> gain_idea(const idea *idea);

	const idea_slot_map<const idea *> &get_appointed_ideas() const
	{
		return this->appointed_ideas;
	}

	QVariantList get_appointed_ideas_qvariant_list() const;
	const idea *get_appointed_idea(const idea_slot *idea_slot) const;
	Q_INVOKABLE const QObject *get_appointed_idea_qobject(const QObject *idea_slot) const;
	void set_appointed_idea(const idea_slot *idea_slot, const idea *idea);
	[[nodiscard]] QCoro::Task<void> check_ideas();

	succession_type get_succession_type() const
	{
		return this->succession_type;
	}

	[[nodiscard]] QCoro::Task<void> set_succession_type(const succession_type succession_type);

	succession_gender_type get_succession_gender_type() const
	{
		return this->succession_gender_type;
	}

	[[nodiscard]] QCoro::Task<void> set_succession_gender_type(const succession_gender_type succession_gender_type);

	const character *get_ruler() const;
	const character *get_heir() const;
	const character *calculate_heir() const;
	const character *calculate_heir_by_descent(const succession_type succession_type, const succession_gender_type succession_gender_type) const;
	const character *calculate_heir_by_descent_for_character(const character *character, character_set &disqualified_characters, const succession_type succession_type, const succession_gender_type succession_gender_type) const;
	const character *calculate_elective_heir() const;

	const data_entry_map<office, const character *> &get_office_holders() const
	{
		return this->office_holders;
	}

	QVariantList get_office_holders_qvariant_list() const;

	Q_INVOKABLE const metternich::character *get_office_holder(const metternich::office *office) const;
	[[nodiscard]] QCoro::Task<void> set_office_holder(const office *office, const character *character);

	const data_entry_map<office, const character *> &get_appointed_office_holders() const
	{
		return this->appointed_office_holders;
	}

	QVariantList get_appointed_office_holders_qvariant_list() const;

	Q_INVOKABLE const metternich::character *get_appointed_office_holder(const metternich::office *office) const;
	Q_INVOKABLE void set_appointed_office_holder(const metternich::office *office, const metternich::character *character);

	[[nodiscard]] QCoro::Task<void> check_office_holder(const office *office);
	[[nodiscard]] QCoro::Task<void> check_office_holders();
	std::vector<const character *> get_appointable_office_holders(const office *office) const;
	Q_INVOKABLE QVariantList get_appointable_office_holders_qvariant_list(const metternich::office *office) const;
	const character *get_best_office_holder(const office *office) const;
	bool can_have_office_holder(const office *office, const character *character) const;
	bool can_gain_office_holder(const office *office, const character *character) const;
	Q_INVOKABLE bool can_appoint_office_holder(const metternich::office *office, const metternich::character *character) const;
	[[nodiscard]] QCoro::Task<void> on_office_holder_died(const office *office, const character *office_holder);

	std::vector<const office *> get_available_offices() const;
	std::vector<const office *> get_appointable_available_offices() const;
	QVariantList get_available_offices_qvariant_list() const;

	int get_advisor_cost() const
	{
		int cost = 0;

		const int advisor_count = static_cast<int>(this->get_office_holders().size() + this->get_appointed_office_holders().size()) - 1;

		if (advisor_count <= 0) {
			cost = domain_government::base_advisor_cost / 2;
		} else {
			cost = domain_government::base_advisor_cost * (advisor_count + 1);
		}

		return std::max(0, cost);
	}

	commodity_map<int> get_advisor_commodity_costs(const office *office) const;
	Q_INVOKABLE QVariantList get_advisor_commodity_costs_qvariant_list(const metternich::office *office) const;

	bool can_have_appointable_offices() const;

	const metternich::portrait *get_foreign_minister_portrait() const;
	const metternich::portrait *get_interior_minister_portrait() const;
	const metternich::portrait *get_war_minister_portrait() const;

	int get_law_cost_modifier() const
	{
		return this->law_cost_modifier;
	}

	void change_law_cost_modifier(const int change)
	{
		this->law_cost_modifier += change;
	}

	virtual void on_administrative_efficiency_modifier_changed(const int old_value, const int new_value) override;

signals:
	void office_title_names_changed();
	void laws_changed();
	void institutions_changed();
	void appointed_ideas_changed();
	void ruler_changed();
	void heir_changed();
	void office_holders_changed();
	void appointed_office_holders_changed();
	void available_offices_changed();

private:
	const metternich::domain *domain = nullptr;
	law_group_map<const law *> laws;
	data_entry_map<institution_type, const institution *> institutions;
	idea_slot_map<const idea *> appointed_ideas;
	metternich::succession_type succession_type {};
	metternich::succession_gender_type succession_gender_type {};
	data_entry_map<office, const character *> office_holders;
	data_entry_map<office, const character *> appointed_office_holders;
	int law_cost_modifier = 0;
};

}
