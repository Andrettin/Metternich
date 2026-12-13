#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

Q_MOC_INCLUDE("domain/policy_type.h")

namespace metternich {

class institution_trait;
class policy_type;
class population_unit;
class technology;

template <typename scope_type>
class factor;

class policy final : public named_data_entry, public data_type<policy>
{
	Q_OBJECT

	Q_PROPERTY(metternich::policy_type* type MEMBER type NOTIFY changed)
	Q_PROPERTY(QColor color MEMBER color READ get_color NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "policy";
	static constexpr const char property_class_identifier[] = "metternich::policy*";
	static constexpr const char database_folder[] = "policies";

	static void process_database(const bool definition, const data_module_map<std::vector<gsml_data>> &gsml_data_to_process, const data_type_metadata *metadata);

	explicit policy(const std::string &identifier);
	~policy();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const policy_type *get_type() const
	{
		return this->type;
	}

	const institution_trait *get_trait() const
	{
		return this->trait;
	}

	const QColor &get_color() const
	{
		return this->color;
	}

	const technology *get_required_technology() const;

	const factor<population_unit> *get_weight_factor() const
	{
		return this->weight_factor.get();
	}

signals:
	void changed();

private:
	policy_type *type = nullptr;
	institution_trait *trait = nullptr;
	QColor color;
	std::unique_ptr<const factor<population_unit>> weight_factor;
};

}
