#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

namespace metternich {

class population_type;

class estate final : public named_data_entry, public data_type<estate>
{
	Q_OBJECT

public:
	static constexpr const char class_identifier[] = "estate";
	static constexpr const char property_class_identifier[] = "metternich::estate*";
	static constexpr const char database_folder[] = "estates";

	explicit estate(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void check() const override;

	const std::vector<const population_type *> &get_population_types() const
	{
		return this->population_types;
	}

	void add_population_type(const population_type *population_type)
	{
		this->population_types.push_back(population_type);
	}

signals:
	void changed();

private:
	std::vector<const population_type *> population_types;
};

}
