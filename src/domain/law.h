#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "economy/commodity_container.h"

Q_MOC_INCLUDE("domain/domain.h")
Q_MOC_INCLUDE("domain/law_group.h")
Q_MOC_INCLUDE("technology/technology.h")
Q_MOC_INCLUDE("ui/icon.h")

namespace metternich {

class domain;
class law_group;
class technology;
enum class province_taxation_type;
enum class succession_gender_type;
enum class succession_type;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class effect_list;

template <typename scope_type>
class factor;

template <typename scope_type>
class modifier;

class law final : public named_data_entry, public data_type<law>
{
	Q_OBJECT

	Q_PROPERTY(metternich::law_group* group MEMBER group NOTIFY changed)
	Q_PROPERTY(const metternich::icon* icon MEMBER icon READ get_icon NOTIFY changed)
	Q_PROPERTY(metternich::province_taxation_type province_taxation_type MEMBER province_taxation_type READ get_province_taxation_type NOTIFY changed)
	Q_PROPERTY(metternich::succession_type succession_type MEMBER succession_type READ get_succession_type NOTIFY changed)
	Q_PROPERTY(metternich::succession_gender_type succession_gender_type MEMBER succession_gender_type READ get_succession_gender_type NOTIFY changed)
	Q_PROPERTY(metternich::technology* required_technology MEMBER required_technology NOTIFY changed)
	Q_PROPERTY(QVariantList commodity_costs READ get_commodity_costs_qvariant_list NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "law";
	static constexpr const char property_class_identifier[] = "metternich::law*";
	static constexpr const char database_folder[] = "laws";

	explicit law(const std::string &identifier);
	~law();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const law_group *get_group() const
	{
		return this->group;
	}

	const icon *get_icon() const
	{
		return this->icon;
	}

	province_taxation_type get_province_taxation_type() const
	{
		return this->province_taxation_type;
	}

	succession_type get_succession_type() const
	{
		return this->succession_type;
	}

	succession_gender_type get_succession_gender_type() const
	{
		return this->succession_gender_type;
	}

	const technology *get_required_technology() const
	{
		return this->required_technology;
	}

	const commodity_map<decimillesimal_int> &get_commodity_costs() const
	{
		return this->commodity_costs;
	}

	QVariantList get_commodity_costs_qvariant_list() const;
	commodity_map<decimillesimal_int> get_commodity_costs_for_domain(const domain *domain) const;
	Q_INVOKABLE QString get_commodity_costs_for_domain_qstring(const metternich::domain *domain) const;

	const and_condition<domain> *get_conditions() const
	{
		return this->conditions.get();
	}

	const and_condition<domain> *get_gain_conditions() const
	{
		return this->gain_conditions.get();
	}

	const effect_list<const domain> *get_effects() const
	{
		return this->effects.get();
	}

	const modifier<const domain> *get_modifier() const
	{
		return this->modifier.get();
	}

	Q_INVOKABLE QString get_modifier_string(const metternich::domain *domain) const;

	const factor<domain> *get_ai_chance() const
	{
		return this->ai_chance.get();
	}

signals:
	void changed();

private:
	law_group *group = nullptr;
	const icon *icon = nullptr;
	metternich::province_taxation_type province_taxation_type {};
	metternich::succession_type succession_type {};
	metternich::succession_gender_type succession_gender_type {};
	technology *required_technology = nullptr;
	commodity_map<decimillesimal_int> commodity_costs;
	std::unique_ptr<const and_condition<domain>> conditions;
	std::unique_ptr<const and_condition<domain>> gain_conditions;
	std::unique_ptr<const effect_list<const domain>> effects;
	std::unique_ptr<const modifier<const domain>> modifier;
	std::unique_ptr<const factor<domain>> ai_chance;
};

}
