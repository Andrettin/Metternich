#include "metternich.h"

#include "technology/technology_group_history.h"

#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/region.h"

namespace metternich {

QCoro::Task<void> technology_group_history::apply_to_domain(const domain *domain) const
{
	domain_game_data *domain_game_data = domain->get_game_data();

	for (const province *province : this->get_explored_provinces()) {
		if (!province->get_game_data()->is_on_map()) {
			continue;
		}

		co_await domain_game_data->on_province_explored(province);
	}

	for (const region *region : this->get_explored_regions()) {
		for (const province *province : region->get_provinces()) {
			if (!province->get_game_data()->is_on_map()) {
				continue;
			}

			co_await domain_game_data->on_province_explored(province);
		}
	}
}

QCoro::Task<void> technology_group_history::apply_to_province(const province *province) const
{
	province_game_data *province_game_data = province->get_game_data();

	for (const technology *technology : this->get_technologies()) {
		co_await province_game_data->add_technology_with_prerequisites(technology);
	}
}

}

#include "moc_technology_group_history.cpp"
