#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

namespace metternich {

class domain;
class policy;
class technology;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class factor;

template <typename scope_type>
class modifier;

class institution_trait final : public named_data_entry, public data_type<institution_trait>
{
	Q_OBJECT

	Q_PROPERTY(metternich::technology* required_technology MEMBER required_technology NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "institution_trait";
	static constexpr const char property_class_identifier[] = "metternich::institution_trait*";
	static constexpr const char database_folder[] = "institution_traits";

	explicit institution_trait(const std::string &identifier);
	~institution_trait();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const policy *get_policy() const
	{
		return this->policy;
	}

	void set_policy(const policy *policy)
	{
		this->policy = policy;
	}

	const technology *get_required_technology() const
	{
		return this->required_technology;
	}

	const and_condition<domain> *get_conditions() const
	{
		return this->conditions.get();
	}

	const modifier<const domain> *get_modifier() const
	{
		return this->modifier.get();
	}

	const factor<domain> *get_ai_chance() const
	{
		return this->ai_chance.get();
	}

signals:
	void changed();

private:
	const metternich::policy *policy = nullptr;
	technology *required_technology = nullptr;
	std::unique_ptr<const and_condition<domain>> conditions;
	std::unique_ptr<const modifier<const domain>> modifier;
	std::unique_ptr<const factor<domain>> ai_chance;
};

}
