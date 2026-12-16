#pragma once

#include "population/population_type_container.h"
#include "util/decimillesimal_int.h"
#include "util/qunique_ptr.h"

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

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

	bool process_gsml_property(const gsml_property &property);
	bool process_gsml_scope(const gsml_data &scope);
	void to_gsml_data(gsml_data &data) const;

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

	virtual void on_average_militancy_changed(const decimillesimal_int &old_average_militancy, const decimillesimal_int &new_average_militancy)
	{
		Q_UNUSED(old_average_militancy);
		Q_UNUSED(new_average_militancy);
	}

	const decimillesimal_int &get_militancy_modifier() const;
	void change_militancy_modifier(const decimillesimal_int &change);

	const decimillesimal_int &get_population_type_militancy_modifier(const population_type *type) const;
	void set_population_type_militancy_modifier(const population_type *type, const decimillesimal_int &value);

	void change_population_type_militancy_modifier(const population_type *type, const decimillesimal_int &change)
	{
		this->set_population_type_militancy_modifier(type, this->get_population_type_militancy_modifier(type) + change);
	}

private:
	qunique_ptr<metternich::population> population;
	decimillesimal_int militancy_modifier;
	population_type_map<decimillesimal_int> population_type_militancy_modifiers;
};

}
