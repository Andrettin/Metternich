#pragma once

#include "util/qunique_ptr.h"

namespace metternich {

class culture;
class population;
class population_type;
class religion;

class population_holder
{
public:
	population_holder();
	virtual ~population_holder();

	metternich::population *get_population()
	{
		return this->population.get();
	}

	const metternich::population *get_population() const
	{
		return this->population.get();
	}

	void reset_population();

	[[nodiscard]] virtual QCoro::Task<void> on_population_type_size_changed(const population_type *population_type, const int64_t change)
	{
		Q_UNUSED(population_type);
		Q_UNUSED(change);
		co_return;
	}

	virtual void on_population_main_culture_changed(const culture *culture)
	{
		Q_UNUSED(culture);
	}

	[[nodiscard]] virtual QCoro::Task<void> on_population_main_religion_changed(const religion *religion)
	{
		Q_UNUSED(religion);
		co_return;
	}

private:
	qunique_ptr<metternich::population> population;
};

}
