#include "metternich.h"

#include "infrastructure/holding_defines.h"

#include "database/gsml_data.h"
#include "economy/commodity.h"

namespace metternich {

holding_defines::holding_defines()
{
}

holding_defines::~holding_defines()
{
}

const std::set<std::string> &holding_defines::get_database_dependencies() const
{
	static const std::set<std::string> database_dependencies = {
		commodity::class_identifier //needed for the suffixes for holding commodity costs
	};
	return database_dependencies;
}

void holding_defines::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "default_holding_level_commodity_costs") {
		commodity::parse_values(scope, this->default_holding_level_commodity_costs);
	} else if (tag == "default_holding_level_commodity_costs_per_level") {
		commodity::parse_values(scope, this->default_holding_level_commodity_costs_per_level);
	} else {
		defines_base::process_gsml_scope(scope);
	}
}

}

#include "moc_holding_defines.cpp"
