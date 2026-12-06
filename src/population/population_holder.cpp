#include "metternich.h"

#include "population/population_holder.h"

#include "population/population.h"

namespace metternich {

population_holder::population_holder()
{
	this->reset_population();
}

population_holder::~population_holder()
{
}

void population_holder::reset_population()
{
	this->population = make_qunique<metternich::population>(this);
}

}
