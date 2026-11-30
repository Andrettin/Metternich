#include "metternich.h"

#include "infrastructure/construction_type.h"

#include "database/gsml_data.h"
#include "economy/commodity.h"
#include "economy/employment_capacity_type.h"
#include "economy/employment_type.h"
#include "script/modifier.h"
#include "util/map_util.h"

namespace metternich {

const std::set<std::string> construction_type::database_dependencies = {
	commodity::class_identifier, //needed for the suffixes for holding commodity costs
	employment_capacity_type::class_identifier, //needed so that employment capacity multipliers can work as expected
	employment_type::class_identifier //needed so that the automatically-created employment capacity types are present
};


construction_type::construction_type(const std::string &identifier) : named_data_entry(identifier)
{
}

construction_type::~construction_type()
{
}

void construction_type::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "level_commodity_costs") {
		commodity::parse_values(scope, this->level_commodity_costs);
	} else if (tag == "level_commodity_costs_per_level") {
		commodity::parse_values(scope, this->level_commodity_costs_per_level);
	} else if (tag == "level_modifiers") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const int construction_level = std::stoi(child_scope.get_tag());
			auto modifier = std::make_unique<metternich::modifier<const site>>();
			modifier->process_gsml_data(child_scope);
			this->level_modifiers[construction_level] = std::move(modifier);
		});
	} else if (tag == "level_domain_modifiers") {
		scope.for_each_child([this](const gsml_data &child_scope) {
			const int construction_level = std::stoi(child_scope.get_tag());
			auto modifier = std::make_unique<metternich::modifier<const domain>>();
			modifier->process_gsml_data(child_scope);
			this->level_domain_modifiers[construction_level] = std::move(modifier);
		});
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

const commodity_map<decimillesimal_int> &construction_type::get_level_commodity_costs() const
{
	return this->level_commodity_costs;
}

const commodity_map<decimillesimal_int> &construction_type::get_level_commodity_costs_per_level() const
{
	return this->level_commodity_costs_per_level;
}

}

#include "moc_construction_type.cpp"
