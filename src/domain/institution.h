#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

Q_MOC_INCLUDE("domain/ideology.h")
Q_MOC_INCLUDE("domain/institution_type.h")
Q_MOC_INCLUDE("technology/technology.h")
Q_MOC_INCLUDE("ui/portrait.h")

namespace metternich {

class domain;
class ideology;
class institution_trait;
class institution_type;
class portrait;
class technology;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class factor;

template <typename scope_type>
class modifier;

class institution final : public named_data_entry, public data_type<institution>
{
	Q_OBJECT

	Q_PROPERTY(metternich::institution_type* type MEMBER type NOTIFY changed)
	Q_PROPERTY(const metternich::portrait* portrait MEMBER portrait READ get_portrait NOTIFY changed)
	Q_PROPERTY(const metternich::ideology* ideology MEMBER ideology READ get_ideology NOTIFY changed)
	Q_PROPERTY(metternich::technology* required_technology MEMBER required_technology NOTIFY changed)
	Q_PROPERTY(metternich::technology* obsolescence_technology MEMBER obsolescence_technology NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "institution";
	static constexpr const char property_class_identifier[] = "metternich::institution*";
	static constexpr const char database_folder[] = "institutions";

	explicit institution(const std::string &identifier);
	~institution();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const institution_type *get_type() const
	{
		return this->type;
	}

	const portrait *get_portrait() const
	{
		return this->portrait;
	}

	const ideology *get_ideology() const
	{
		return this->ideology;
	}

	const technology *get_required_technology() const
	{
		return this->required_technology;
	}

	const technology *get_obsolescence_technology() const
	{
		return this->obsolescence_technology;
	}

	const and_condition<domain> *get_conditions() const
	{
		return this->conditions.get();
	}

	bool has_trait(const institution_trait *trait) const;

	const std::vector<const institution_trait *> &get_traits() const
	{
		return this->traits;
	}

private:
	const modifier<const domain> *get_modifier() const
	{
		return this->modifier.get();
	}

public:
	Q_INVOKABLE QString get_modifier_string(const metternich::domain *domain, const bool single_line) const;
	[[nodiscard]] QCoro::Task<void> apply_modifier(const domain *domain, const int multiplier) const;

	decimillesimal_int calculate_ai_chance(const domain *domain) const;

signals:
	void changed();

private:
	institution_type *type = nullptr;
	const metternich::portrait *portrait = nullptr;
	const metternich::ideology *ideology = nullptr;
	technology *required_technology = nullptr;
	technology *obsolescence_technology = nullptr;
	std::unique_ptr<const and_condition<domain>> conditions;
	std::vector<const institution_trait *> traits;
	std::unique_ptr<const modifier<const domain>> modifier;
	std::unique_ptr<const factor<domain>> ai_chance;
};

}
