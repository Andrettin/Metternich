#pragma once

#include "database/defines_base.h"
#include "economy/commodity_container.h"
#include "util/decimillesimal_int.h"
#include "util/singleton.h"

Q_MOC_INCLUDE("infrastructure/construction_type.h")

namespace metternich {

class construction_type;

class holding_defines final : public defines_base, public singleton<holding_defines>
{
	Q_OBJECT

	Q_PROPERTY(const metternich::construction_type* fortification_construction_type MEMBER fortification_construction_type READ get_fortification_construction_type NOTIFY changed)
	Q_PROPERTY(const metternich::construction_type* seafaring_construction_type MEMBER seafaring_construction_type READ get_seafaring_construction_type NOTIFY changed)

public:
	holding_defines();
	~holding_defines();

	virtual std::string_view get_file_name() const override
	{
		return "holding_defines.txt";
	}

	virtual const std::set<std::string> &get_database_dependencies() const override;

	virtual void process_gsml_scope(const gsml_data &scope) override;

	const construction_type *get_fortification_construction_type() const
	{
		return this->fortification_construction_type;
	}

	const construction_type *get_seafaring_construction_type() const
	{
		return this->seafaring_construction_type;
	}

	const commodity_map<decimillesimal_int> &get_default_holding_level_commodity_costs() const
	{
		return this->default_holding_level_commodity_costs;
	}

	const commodity_map<decimillesimal_int> &get_default_holding_level_commodity_costs_per_level() const
	{
		return this->default_holding_level_commodity_costs_per_level;
	}

signals:
	void changed();

private:
	const construction_type *fortification_construction_type = nullptr;
	const construction_type *seafaring_construction_type = nullptr;
	commodity_map<decimillesimal_int> default_holding_level_commodity_costs;
	commodity_map<decimillesimal_int> default_holding_level_commodity_costs_per_level;
};

}
