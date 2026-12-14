#include "metternich.h"

#include "population/estate.h"

#include "population/population_type.h"

namespace metternich {

void estate::check() const
{
	if (this->get_population_types().empty()) {
		throw std::runtime_error(std::format("Estate \"{}\" has no population types.", this->get_identifier()));
	}

	named_data_entry::check();
}

}

#include "moc_estate.cpp"
