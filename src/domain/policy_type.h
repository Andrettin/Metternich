#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

namespace metternich {

class policy;

class policy_type final : public named_data_entry, public data_type<policy_type>
{
	Q_OBJECT

public:
	static constexpr const char class_identifier[] = "policy_type";
	static constexpr const char property_class_identifier[] = "metternich::policy_type*";
	static constexpr const char database_folder[] = "policy_types";

	explicit policy_type(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void check() const override;

	const std::vector<const policy *> &get_policies() const
	{
		return this->policies;
	}

	void add_policy(const policy *policy)
	{
		this->policies.push_back(policy);
	}

signals:
	void changed();

private:
	std::vector<const policy *> policies;
};

}
