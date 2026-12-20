#pragma once

#include "culture/culture_container.h"
#include "database/data_entry_container.h"
#include "domain/ideology_container.h"
#include "population/population_type_container.h"
#include "religion/religion_container.h"
#include "species/phenotype_container.h"
#include "util/centesimal_int.h"

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class policy;
class population_holder;
class population_unit;

//a class which keeps track of population counts
class population final : public QObject
{
	Q_OBJECT

	Q_PROPERTY(int population_unit_count READ get_population_unit_count NOTIFY population_unit_count_changed)
	Q_PROPERTY(qint64 size READ get_size NOTIFY size_changed)
	Q_PROPERTY(QVariantList type_sizes READ get_type_sizes_qvariant_list NOTIFY type_sizes_changed)
	Q_PROPERTY(QVariantList culture_sizes READ get_culture_sizes_qvariant_list NOTIFY culture_sizes_changed)
	Q_PROPERTY(QVariantList religion_sizes READ get_religion_sizes_qvariant_list NOTIFY religion_sizes_changed)
	Q_PROPERTY(QVariantList phenotype_sizes READ get_phenotype_sizes_qvariant_list NOTIFY phenotype_sizes_changed)
	Q_PROPERTY(QVariantList ideology_sizes READ get_ideology_sizes_qvariant_list NOTIFY ideology_sizes_changed)
	Q_PROPERTY(QVariantList issue_sizes READ get_issue_sizes_qvariant_list NOTIFY issue_sizes_changed)
	Q_PROPERTY(QString literacy_rate READ get_literacy_rate_qstring NOTIFY literate_size_changed)
	Q_PROPERTY(qint64 literate_size READ get_literate_size NOTIFY literate_size_changed)
	Q_PROPERTY(int average_consciousness READ get_average_consciousness_int NOTIFY consciousness_changed)
	Q_PROPERTY(int average_militancy READ get_average_militancy_int NOTIFY militancy_changed)

public:
	explicit population(population_holder *population_holder) : population_holder(population_holder)
	{
	}

	void process_gsml_property(const gsml_property &property);
	void process_gsml_scope(const gsml_data &scope);

	gsml_data to_gsml_data(const std::string_view tag = "") const;

	int get_population_unit_count() const
	{
		return this->population_unit_count;
	}

	void change_population_unit_count(const int change);

	int64_t get_size() const
	{
		return this->size;
	}

	[[nodiscard]] QCoro::Task<void> change_size(const int64_t change);

	int64_t get_weighted_size() const;

	const population_type_map<int64_t> &get_type_sizes() const
	{
		return this->type_sizes;
	}

	QVariantList get_type_sizes_qvariant_list() const;

	Q_INVOKABLE qint64 get_type_size(const metternich::population_type *type) const;
	[[nodiscard]] QCoro::Task<void> change_type_size(const population_type *type, const int64_t change);

	const culture_map<int64_t> &get_culture_sizes() const
	{
		return this->culture_sizes;
	}

	QVariantList get_culture_sizes_qvariant_list() const;
	int64_t get_culture_size(const culture *culture) const;
	void change_culture_size(const culture *culture, const int64_t change);

	const culture *get_main_culture() const
	{
		return this->main_culture;
	}

	void set_main_culture(const culture *culture);
	void calculate_main_culture();

	const religion_map<int64_t> &get_religion_sizes() const
	{
		return this->religion_sizes;
	}

	QVariantList get_religion_sizes_qvariant_list() const;
	[[nodiscard]] QCoro::Task<void> change_religion_size(const religion *religion, const int64_t change);

	const religion *get_main_religion() const
	{
		return this->main_religion;
	}

	[[nodiscard]] QCoro::Task<void> set_main_religion(const religion *religion);
	[[nodiscard]] QCoro::Task<void> calculate_main_religion();

	const phenotype_map<int64_t> &get_phenotype_sizes() const
	{
		return this->phenotype_sizes;
	}

	QVariantList get_phenotype_sizes_qvariant_list() const;
	void change_phenotype_size(const phenotype *phenotype, const int64_t change);
	phenotype_map<int64_t> get_phenotype_sizes_for_culture(const culture *culture) const;

	const ideology_map<int64_t> &get_ideology_sizes() const
	{
		return this->ideology_sizes;
	}

	QVariantList get_ideology_sizes_qvariant_list() const;
	void change_ideology_size(const ideology *ideology, const int64_t change);

	const data_entry_map<policy, int64_t> &get_issue_sizes() const
	{
		return this->issue_sizes;
	}

	QVariantList get_issue_sizes_qvariant_list() const;
	void change_issue_size(const policy *issue, const int64_t change);

	int64_t get_literate_size() const
	{
		return this->literate_size;
	}

	void change_literate_size(const int64_t change);

	centesimal_int get_literacy_rate() const
	{
		if (this->get_population_unit_count() == 0) {
			return centesimal_int(0);
		}

		return centesimal_int(this->get_literate_size()) * 100 / this->get_size();
	}

	QString get_literacy_rate_qstring() const
	{
		return QString::fromStdString(this->get_literacy_rate().to_string());
	}

	decimillesimal_int get_average_consciousness() const;

	int get_average_consciousness_int() const
	{
		return this->get_average_consciousness().to_int();
	}

	const decimillesimal_int &get_total_consciousness() const
	{
		return this->total_consciousness;
	}

	void change_total_consciousness(const decimillesimal_int &change);

	decimillesimal_int get_average_militancy() const;

	int get_average_militancy_int() const
	{
		return this->get_average_militancy().to_int();
	}

	const decimillesimal_int &get_total_militancy() const
	{
		return this->total_militancy;
	}

	[[nodiscard]] QCoro::Task<void> change_total_militancy(const decimillesimal_int &change);

	[[nodiscard]] QCoro::Task<void> add_upper_population(population *upper_population);
	[[nodiscard]] QCoro::Task<void> remove_upper_population(population *upper_population);

	[[nodiscard]] QCoro::Task<void> change_from(population *other_population, const int change);

	[[nodiscard]] QCoro::Task<void> on_population_unit_gained(const population_unit *population_unit, const int multiplier = 1);
	[[nodiscard]] QCoro::Task<void> on_population_unit_lost(const population_unit *population_unit);

signals:
	void population_unit_count_changed();
	void size_changed();
	void type_sizes_changed();
	void culture_sizes_changed();
	void religion_sizes_changed();
	void phenotype_sizes_changed();
	void ideology_sizes_changed();
	void issue_sizes_changed();
	void literate_size_changed();
	void consciousness_changed();
	void militancy_changed();
	void population_unit_gained(const population_unit *population_unit, const int multiplier);

private:
	metternich::population_holder *population_holder = nullptr;
	int population_unit_count = 0;
	int64_t size = 0;
	population_type_map<int64_t> type_sizes;
	culture_map<int64_t> culture_sizes;
	const culture *main_culture = nullptr;
	religion_map<int64_t> religion_sizes;
	const religion *main_religion = nullptr;
	phenotype_map<int64_t> phenotype_sizes;
	ideology_map<int64_t> ideology_sizes;
	data_entry_map<policy, int64_t> issue_sizes;
	int64_t literate_size = 0;
	decimillesimal_int total_consciousness;
	decimillesimal_int total_militancy;
	std::vector<population *> upper_populations;
};

}
