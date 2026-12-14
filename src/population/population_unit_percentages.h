#pragma once

#include "database/data_entry_container.h"
#include "domain/ideology_container.h"
#include "util/decimillesimal_int.h"

namespace metternich {

class policy;

struct population_unit_percentages final
{
	ideology_map<decimillesimal_int> ideology_percents;
	data_entry_map<policy, decimillesimal_int> issue_percents;
	decimillesimal_int literacy_rate;
	decimillesimal_int sick_percent;
	decimillesimal_int starving_percent;
	int fulfilled_everyday_needs_percent = 100;
	int fulfilled_luxury_needs_percent = 100;
	decimillesimal_int consciousness;
	decimillesimal_int militancy;
};

}
