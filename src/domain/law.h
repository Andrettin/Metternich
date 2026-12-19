#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "domain/idea.h"
#include "economy/commodity_container.h"

Q_MOC_INCLUDE("domain/domain.h")
Q_MOC_INCLUDE("domain/law_group.h")
Q_MOC_INCLUDE("ui/icon.h")

namespace metternich {

class law_group;
enum class province_taxation_type;
enum class succession_gender_type;
enum class succession_type;

template <typename scope_type>
class effect_list;

class law final : public named_data_entry, public idea, public data_type<law>
{
	Q_OBJECT

	Q_PROPERTY(metternich::law_group* group MEMBER group NOTIFY changed)
	Q_PROPERTY(const metternich::icon* icon MEMBER icon READ get_icon NOTIFY changed)
	Q_PROPERTY(metternich::province_taxation_type province_taxation_type MEMBER province_taxation_type READ get_province_taxation_type NOTIFY changed)
	Q_PROPERTY(metternich::succession_type succession_type MEMBER succession_type READ get_succession_type NOTIFY changed)
	Q_PROPERTY(metternich::succession_gender_type succession_gender_type MEMBER succession_gender_type READ get_succession_gender_type NOTIFY changed)
	Q_PROPERTY(QVariantList commodity_costs READ get_commodity_costs_qvariant_list NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "law";
	static constexpr const char property_class_identifier[] = "metternich::law*";
	static constexpr const char database_folder[] = "laws";

	explicit law(const std::string &identifier);
	~law();

	virtual void process_gsml_property(const gsml_property &property) override;
	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	virtual std::string_view get_idea_type_name() const override
	{
		return "Law";
	}

	virtual const std::string &get_identifier() const override
	{
		return named_data_entry::get_identifier();
	}

	virtual const std::string &get_name() const override
	{
		return named_data_entry::get_name();
	}

	const law_group *get_group() const
	{
		return this->group;
	}

	virtual const idea_slot *get_idea_slot() const override;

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

	const commodity_map<decimillesimal_int> &get_commodity_costs() const
	{
		return this->commodity_costs;
	}

	QVariantList get_commodity_costs_qvariant_list() const;
	virtual commodity_map<decimillesimal_int> get_commodity_costs_for_domain(const domain *domain) const override;
	Q_INVOKABLE QString get_commodity_costs_for_domain_qstring(const metternich::domain *domain) const;

	const and_condition<domain> *get_gain_conditions() const
	{
		return this->gain_conditions.get();
	}

	const effect_list<const domain> *get_effects() const
	{
		return this->effects.get();
	}

	virtual std::string get_modifier_string(const domain *domain, const bool single_line) const override;
	Q_INVOKABLE QString get_modifier_qstring(const metternich::domain *domain) const;

signals:
	void changed();

private:
	law_group *group = nullptr;
	const icon *icon = nullptr;
	metternich::province_taxation_type province_taxation_type {};
	metternich::succession_type succession_type {};
	metternich::succession_gender_type succession_gender_type {};
	commodity_map<decimillesimal_int> commodity_costs;
	std::unique_ptr<const and_condition<domain>> gain_conditions;
	std::unique_ptr<const effect_list<const domain>> effects;
};

}
