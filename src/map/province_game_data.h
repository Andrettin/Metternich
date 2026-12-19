#pragma once

#include "database/data_entry_container.h"
#include "domain/administrative_location.h"
#include "economy/commodity_container.h"
#include "economy/production_location.h"
#include "economy/resource_container.h"
#include "map/site_container.h"
#include "population/population_holder.h"
#include "population/population_type_container.h"
#include "script/scripted_modifier_scope.h"
#include "technology/technology_container.h"
#include "unit/military_unit_type_container.h"
#include "util/centesimal_int.h"
#include "util/decimillesimal_int.h"

Q_MOC_INCLUDE("culture/culture.h")
Q_MOC_INCLUDE("domain/domain.h")
Q_MOC_INCLUDE("infrastructure/pathway.h")
Q_MOC_INCLUDE("population/population.h")
Q_MOC_INCLUDE("religion/religion.h")
Q_MOC_INCLUDE("ui/icon.h")
Q_MOC_INCLUDE("unit/military_unit_category.h")

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class army;
class civilian_unit;
class commodity;
class culture;
class culture_base;
class domain;
class domain_skill;
class employment_capacity_type;
class icon;
class military_unit;
class pathway;
class phenotype;
class population;
class population_unit;
class province;
class province_feature;
class religion;
class religion_base;
class route;
class scripted_province_modifier;
class site;
class site_feature;
class tile;
class wonder;
enum class domain_tier;
enum class military_unit_category;
enum class province_loyalty_level;
enum class province_task_type;

template <typename scope_type>
class modifier;

class province_game_data final :
	public QObject,
	public scripted_modifier_scope<province_game_data, const metternich::province>,
	public administrative_location,
	public population_holder,
	public production_location
{
	Q_OBJECT

	Q_PROPERTY(const metternich::domain* owner READ get_owner NOTIFY owner_changed)
	Q_PROPERTY(const metternich::culture* culture READ get_culture NOTIFY culture_changed)
	Q_PROPERTY(const metternich::religion* religion READ get_religion NOTIFY religion_changed)
	Q_PROPERTY(const metternich::domain* trade_zone_domain READ get_trade_zone_domain NOTIFY trade_zone_domain_changed)
	Q_PROPERTY(const metternich::domain* temple_domain READ get_temple_domain NOTIFY temple_domain_changed)
	Q_PROPERTY(const metternich::domain* cultural_society_domain READ get_cultural_society_domain NOTIFY cultural_society_domain_changed)
	Q_PROPERTY(int level READ get_level NOTIFY level_changed)
	Q_PROPERTY(int max_level READ get_max_level NOTIFY max_level_changed)
	Q_PROPERTY(QColor map_color READ get_map_color NOTIFY owner_changed)
	Q_PROPERTY(QColor technology_map_color READ get_technology_map_color NOTIFY technologies_changed)
	Q_PROPERTY(QRect text_rect READ get_text_rect NOTIFY text_rect_changed)
	Q_PROPERTY(QString current_cultural_name READ get_current_cultural_name_qstring NOTIFY culture_changed)
	Q_PROPERTY(bool coastal READ is_coastal CONSTANT)
	Q_PROPERTY(QRect territory_rect READ get_territory_rect CONSTANT)
	Q_PROPERTY(const metternich::site* provincial_capital READ get_provincial_capital NOTIFY provincial_capital_changed)
	Q_PROPERTY(QPoint center_tile_pos READ get_center_tile_pos CONSTANT)
	Q_PROPERTY(QString province_loyalty_name READ get_province_loyalty_name NOTIFY province_loyalty_changed)
	Q_PROPERTY(const metternich::pathway* pathway READ get_pathway NOTIFY pathway_changed)
	Q_PROPERTY(const metternich::pathway* under_construction_pathway READ get_under_construction_pathway WRITE set_under_construction_pathway NOTIFY under_construction_pathway_changed)
	Q_PROPERTY(QVariantList active_routes READ get_active_routes_qvariant_list NOTIFY active_routes_changed)
	Q_PROPERTY(int fortification_level READ get_fortification_level_int NOTIFY fortification_level_changed)
	Q_PROPERTY(QVariantList visible_sites READ get_visible_sites_qvariant_list NOTIFY visible_sites_changed)
	Q_PROPERTY(QVariantList ruin_sites READ get_ruin_sites_qvariant_list NOTIFY ruin_sites_changed)
	Q_PROPERTY(QVariantList features READ get_features_qvariant_list NOTIFY features_changed)
	Q_PROPERTY(QVariantList technologies READ get_technologies_qvariant_list NOTIFY technologies_changed)
	Q_PROPERTY(QVariantList scripted_modifiers READ get_scripted_modifiers_qvariant_list NOTIFY scripted_modifiers_changed)
	Q_PROPERTY(metternich::population* population READ get_population CONSTANT)
	Q_PROPERTY(QVariantList military_units READ get_military_units_qvariant_list NOTIFY military_units_changed)
	Q_PROPERTY(QVariantList military_unit_category_counts READ get_military_unit_category_counts_qvariant_list NOTIFY military_unit_category_counts_changed)
	Q_PROPERTY(QVariantList entering_armies READ get_entering_armies_qvariant_list NOTIFY entering_armies_changed)
	Q_PROPERTY(QVariantList recruitable_military_unit_categories READ get_recruitable_military_unit_categories_qvariant_list NOTIFY owner_changed)
	Q_PROPERTY(QVariantList military_unit_recruitment_counts READ get_military_unit_recruitment_counts_qvariant_list NOTIFY military_unit_recruitment_counts_changed)
	Q_PROPERTY(QVariantList civilian_units READ get_civilian_units_qvariant_list NOTIFY civilian_units_changed)
	Q_PROPERTY(int administrative_efficiency READ get_administrative_efficiency NOTIFY administrative_efficiency_changed)
	Q_PROPERTY(QString province_level_taxation READ get_province_level_taxation_qstring NOTIFY province_level_taxation_changed)
	Q_PROPERTY(QString tolls READ get_tolls_qstring NOTIFY tolls_changed)
	Q_PROPERTY(int taxation_efficiency READ get_taxation_efficiency NOTIFY taxation_efficiency_changed)
	Q_PROPERTY(int trade_efficiency READ get_trade_efficiency NOTIFY trade_efficiency_changed)
	Q_PROPERTY(int task_count READ get_task_count NOTIFY tasks_changed)

public:
	explicit province_game_data(const metternich::province *province);
	province_game_data(const province_game_data &other) = delete;
	~province_game_data();

	void process_gsml_property(const gsml_property &property);
	void process_gsml_scope(const gsml_data &scope);

	gsml_data to_gsml_data() const;

	[[nodiscard]] QCoro::Task<void> initialize();
	[[nodiscard]] QCoro::Task<void> do_turn();
	[[nodiscard]] QCoro::Task<void> do_events();
	void do_ai_turn();
	[[nodiscard]] QCoro::Task<void> do_military_unit_recruitment();
	void do_population_literacy_change();

	bool is_on_map() const;

	const domain *get_owner() const
	{
		return this->owner;
	}

	[[nodiscard]] QCoro::Task<void> set_owner(const domain *domain);

	bool is_capital() const;

	const metternich::culture *get_culture() const
	{
		return this->culture;
	}

	void set_culture(const metternich::culture *culture);
	virtual void on_population_main_culture_changed(const metternich::culture *culture) override;

	const metternich::religion *get_religion() const
	{
		return this->religion;
	}

	[[nodiscard]] QCoro::Task<void> set_religion(const metternich::religion *religion);
	[[nodiscard]] virtual QCoro::Task<void> on_population_main_religion_changed(const metternich::religion *religion) override;

	const std::string &get_current_cultural_name() const;

	QString get_current_cultural_name_qstring() const
	{
		return QString::fromStdString(this->get_current_cultural_name());
	}

	const domain *get_tier_domain(const domain_tier tier) const;
	Q_INVOKABLE const metternich::domain *get_kingdom_domain() const;
	Q_INVOKABLE const metternich::domain *get_duchy_domain() const;
	Q_INVOKABLE const metternich::domain *get_county_domain() const;

	const metternich::domain *get_trade_zone_domain() const
	{
		return this->trade_zone_domain;
	}

	void set_trade_zone_domain(const metternich::domain *trade_zone_domain);
	void check_trade_zone_domain();
	void check_trade_zone_domain_for_province_and_neighbors();

	const metternich::domain *get_temple_domain() const
	{
		return this->temple_domain;
	}

	void set_temple_domain(const metternich::domain *temple_domain);
	void check_temple_domain();
	void check_temple_domain_for_province_and_neighbors();

	const metternich::domain *get_cultural_society_domain() const
	{
		return this->cultural_society_domain;
	}

	void set_cultural_society_domain(const metternich::domain *cultural_society_domain);
	void check_cultural_society_domain();
	void check_cultural_society_domain_for_province_and_neighbors();

	int get_level() const
	{
		return this->level;
	}

	void set_level(const int level);
	void change_level(const int change);
	int get_max_level() const;
	void set_max_level(const int level);
	void change_max_level(const int change);

	bool is_coastal() const;
	bool is_near_water() const;

	const QRect &get_territory_rect() const;
	const QPoint &get_territory_centroid() const;
	const std::vector<const metternich::province *> &get_neighbor_provinces() const;

	bool is_country_border_province() const;

	const site *get_provincial_capital() const;
	void set_provincial_capital(const site *site);
	void choose_provincial_capital();
	const site *get_best_provincial_capital_slot(const bool allowed_only) const;
	const QPoint &get_center_tile_pos() const;

	int get_province_loyalty() const
	{
		return this->province_loyalty;
	}

	void set_province_loyalty(const int province_loyalty);

	void change_province_loyalty(const int change)
	{
		this->set_province_loyalty(this->get_province_loyalty() + change);
	}

	province_loyalty_level get_province_loyalty_level() const;
	QString get_province_loyalty_name() const;
	static int get_average_militancy_province_loyalty_modifier(const decimillesimal_int &average_militancy);
	int get_base_province_loyalty() const;

	const metternich::pathway *get_pathway() const
	{
		return this->pathway;
	}

	[[nodiscard]] QCoro::Task<void> set_pathway(const pathway *pathway);

	const pathway *get_under_construction_pathway() const
	{
		return this->under_construction_pathway;
	}

	void set_under_construction_pathway(const pathway *pathway);
	bool has_pathway_or_better(const pathway *pathway) const;
	bool can_build_pathway(const pathway *pathway, const bool check_commodity_storage, const bool check_available_builder, std::string *unbuildable_reason = nullptr) const;
	Q_INVOKABLE QString can_build_pathway_qstring(const metternich::pathway *pathway, const bool check_commodity_storage, const bool check_available_builder) const;
	[[nodiscard]] QCoro::Task<void> build_pathway_coro(const pathway *pathway);

	Q_INVOKABLE QCoro::QmlTask build_pathway(const metternich::pathway *pathway)
	{
		return this->build_pathway_coro(pathway);
	}

	[[nodiscard]] QCoro::Task<void> cancel_pathway_construction_coro();

	Q_INVOKABLE QCoro::QmlTask cancel_pathway_construction()
	{
		return this->cancel_pathway_construction_coro();
	}

	Q_INVOKABLE const metternich::pathway *get_buildable_pathway(const bool check_commodity_storage, const bool check_available_builder) const;

	const decimillesimal_int &get_pathway_construction_progress() const;
	Q_INVOKABLE qint64 get_pathway_construction_progress_commodity_quantity() const;
	Q_INVOKABLE QString get_pathway_construction_progress_qstring() const;
	void set_pathway_construction_progress(const decimillesimal_int &progress);

	const std::vector<const route *> &get_active_routes() const
	{
		return this->active_routes;
	}

	QVariantList get_active_routes_qvariant_list() const;
	void add_active_route(const route *route);
	void remove_active_route(const route *route);
	[[nodiscard]] QCoro::Task<void> check_routes();

	centesimal_int get_fortification_level() const;
	int get_fortification_level_int() const;
	int get_fortification_defense() const;

	int get_fortification_defense_modifier() const
	{
		return this->fortification_defense_modifier;
	}

	void change_fortification_defense_modifier(const int change);

	const std::vector<QPoint> &get_resource_tiles() const;
	const std::vector<const site *> &get_sites() const;
	const std::vector<const site *> &get_holding_sites() const;
	std::vector<const domain *> get_holding_domains() const;

	const data_entry_set<province_feature> &get_features() const
	{
		return this->features;
	}

	QVariantList get_features_qvariant_list() const;

	bool has_feature(const province_feature *feature) const
	{
		return this->get_features().contains(feature);
	}

	bool can_have_feature(const province_feature *feature) const;
	[[nodiscard]] QCoro::Task<void> add_feature(const province_feature *feature);
	[[nodiscard]] QCoro::Task<void> remove_feature(const province_feature *feature);
	[[nodiscard]] QCoro::Task<void> check_features();

	const QColor &get_map_color() const;
	QColor get_technology_map_color() const;
	const QColor &get_minimap_color() const;

	const QRect &get_text_rect() const
	{
		return this->text_rect;
	}

	void check_potential_text_rect(const QRect &rect, const QSize &label_size, QRect &best_rect, int64_t &best_score, int64_t &best_centroid_distance) const;
	void calculate_text_rect();

	int get_holding_count() const
	{
		return this->holding_count;
	}

	void change_holding_count(const int change);

	const centesimal_int &get_total_holding_level() const
	{
		return this->total_holding_level;
	}

	void change_total_holding_level(const centesimal_int &change);

	const centesimal_int &get_domain_skill_total_holding_level(const domain_skill *domain_skill) const;
	void change_domain_skill_total_holding_level(const domain_skill *domain_skill, const centesimal_int &change);

	decimillesimal_int get_population_capacity_level_for_holding_level(const int population_capacity_level, const centesimal_int &holding_level) const;
	decimillesimal_int get_population_capacity_level_for_holding_level(const centesimal_int &holding_level) const;
	decimillesimal_int get_free_food_consumption_for_holding_level(const centesimal_int &holding_level) const;

	const resource_map<int> &get_resource_counts() const;

	const data_entry_map<site_feature, int> &get_site_feature_counts() const
	{
		return this->site_feature_counts;
	}

	[[nodiscard]] QCoro::Task<void> change_site_feature_count(const site_feature *feature, const int change);

	data_entry_map<site_feature, int> get_available_resource_counts() const;

	const terrain_type *get_terrain() const;

	std::vector<const site *> get_visible_sites() const;
	QVariantList get_visible_sites_qvariant_list() const;
	QVariantList get_ruin_sites_qvariant_list() const;

	bool produces_commodity(const commodity *commodity) const;

	const technology_set &get_technologies() const
	{
		return this->technologies;
	}

	QVariantList get_technologies_qvariant_list() const;

	bool has_technology(const metternich::technology *technology) const
	{
		return this->get_technologies().contains(technology);
	}

	[[nodiscard]] QCoro::Task<void> add_technology(const technology *technology);
	[[nodiscard]] QCoro::Task<void> add_technology_with_prerequisites(const technology *technology);
	[[nodiscard]] QCoro::Task<void> remove_technology(const technology *technology);
	bool can_have_technology(const technology *technology) const;
	bool can_gain_technology(const technology *technology) const;
	[[nodiscard]] QCoro::Task<void> on_technology_gained(const technology *technology, const int multiplier);
	centesimal_int get_extra_technology(const technology *technology) const;
	[[nodiscard]] QCoro::Task<void> check_technologies();

	[[nodiscard]] QCoro::Task<void> apply_modifier(const modifier<const metternich::province> *modifier, const int multiplier = 1);

	[[nodiscard]] QCoro::Task<void> remove_modifier(const modifier<const metternich::province> *modifier)
	{
		co_await this->apply_modifier(modifier, -1);
	}

	const std::vector<population_unit *> &get_population_units() const
	{
		return this->population_units;
	}

	int get_population_unit_count() const
	{
		return static_cast<int>(this->get_population_units().size());
	}

	void add_population_unit(population_unit *population_unit);
	void remove_population_unit(population_unit *population_unit);
	void clear_population_units();

	[[nodiscard]] virtual QCoro::Task<void> on_population_type_size_changed(const population_type *population_type, const int64_t change) override;
	virtual void on_average_militancy_changed(const decimillesimal_int &old_average_militancy, const decimillesimal_int &new_average_militancy) override;

	const centesimal_int &get_population_type_modifier_multiplier(const population_type *population_type) const;
	[[nodiscard]] QCoro::Task<void> set_population_type_modifier_multiplier(const population_type *population_type, const centesimal_int &value);

	[[nodiscard]] QCoro::Task<void> change_population_type_modifier_multiplier(const population_type *population_type, const centesimal_int &change)
	{
		co_await this->set_population_type_modifier_multiplier(population_type, this->get_population_type_modifier_multiplier(population_type) + change);
	}

	virtual void on_employment_capacity_modifier_changed(const employment_capacity_type *capacity_type) override;

	const std::vector<military_unit *> &get_military_units() const
	{
		return this->military_units;
	}

	QVariantList get_military_units_qvariant_list() const;
	std::vector<military_unit *> get_domain_military_units(const domain *domain) const;
	Q_INVOKABLE QVariantList get_domain_military_units_qvariant_list(const metternich::domain *domain) const;

	void add_military_unit(military_unit *military_unit, const bool update_count);
	void remove_military_unit(military_unit *military_unit);
	void clear_military_units();

	QVariantList get_military_unit_category_counts_qvariant_list() const;
	Q_INVOKABLE int get_military_unit_category_count(const metternich::military_unit_category category) const;
	void change_military_unit_category_count(const military_unit_category category, const int change);

	bool has_domain_military_unit(const domain *domain) const;
	Q_INVOKABLE QVariantList get_domain_military_unit_category_counts(metternich::domain *domain) const;
	Q_INVOKABLE int get_domain_military_unit_category_count(const metternich::military_unit_category category, metternich::domain *domain) const;

	Q_INVOKABLE const icon *get_military_unit_icon() const;
	Q_INVOKABLE const icon *get_military_unit_category_icon(const metternich::military_unit_category category) const;
	Q_INVOKABLE QString get_military_unit_category_name(const metternich::military_unit_category category) const;
	Q_INVOKABLE const icon *get_domain_military_unit_icon(metternich::domain *domain) const;

	const std::vector<army *> &get_entering_armies() const
	{
		return this->entering_armies;
	}

	QVariantList get_entering_armies_qvariant_list() const;

	void add_entering_army(army *army)
	{
		this->entering_armies.push_back(army);
		emit entering_armies_changed();
	}

	void remove_entering_army(army *army)
	{
		std::erase(this->entering_armies, army);
		emit entering_armies_changed();
	}

	const std::vector<military_unit_category> &get_recruitable_military_unit_categories() const;
	QVariantList get_recruitable_military_unit_categories_qvariant_list() const;

	const military_unit_type_map<int> &get_military_unit_recruitment_counts() const;
	QVariantList get_military_unit_recruitment_counts_qvariant_list() const;

	Q_INVOKABLE int get_military_unit_recruitment_count(const metternich::military_unit_type *military_unit_type) const;
	void change_military_unit_recruitment_count(const military_unit_type *military_unit_type, const int change, const bool change_input_storage = true);
	Q_INVOKABLE bool can_increase_military_unit_recruitment(const metternich::military_unit_type *military_unit_type) const;
	Q_INVOKABLE void increase_military_unit_recruitment(const metternich::military_unit_type *military_unit_type);
	Q_INVOKABLE bool can_decrease_military_unit_recruitment(const metternich::military_unit_type *military_unit_type) const;
	Q_INVOKABLE void decrease_military_unit_recruitment(const metternich::military_unit_type *military_unit_type, const bool restore_inputs);
	void clear_military_unit_recruitment_counts();

	const std::vector<civilian_unit *> &get_civilian_units() const;
	QVariantList get_civilian_units_qvariant_list() const;
	void add_civilian_unit(civilian_unit *civilian_unit);
	void remove_civilian_unit(civilian_unit *civilian_unit);

	void calculate_site_commodity_outputs();
	void calculate_site_commodity_output(const commodity *commodity);

	const decimillesimal_int &get_local_commodity_output(const commodity *commodity) const;
	void change_local_commodity_output(const commodity *commodity, const decimillesimal_int &change);

	const commodity_map<centesimal_int> &get_commodity_output_modifiers() const
	{
		return this->commodity_output_modifiers;
	}

	const centesimal_int &get_commodity_output_modifier(const commodity *commodity) const;

	void set_commodity_output_modifier(const commodity *commodity, const centesimal_int &value)
	{
		if (value == this->get_commodity_output_modifier(commodity)) {
			return;
		}

		if (value == 0) {
			this->commodity_output_modifiers.erase(commodity);
		} else {
			this->commodity_output_modifiers[commodity] = value;
		}

		this->calculate_site_commodity_output(commodity);
	}

	void change_commodity_output_modifier(const commodity *commodity, const centesimal_int &change)
	{
		this->set_commodity_output_modifier(commodity, this->get_commodity_output_modifier(commodity) + change);
	}

	virtual void on_throughput_modifier_changed() override;
	virtual void on_commodity_throughput_modifier_changed(const commodity *commodity) override;

	const commodity_map<std::map<int, int>> &get_commodity_bonuses_for_tile_thresholds() const
	{
		return this->commodity_bonuses_for_tile_thresholds;
	}

	const std::map<int, int> &get_commodity_bonus_for_tile_threshold_map(const commodity *commodity) const;
	int get_commodity_bonus_for_tile_threshold(const commodity *commodity, const int threshold) const;
	void set_commodity_bonus_for_tile_threshold(const commodity *commodity, const int threshold, const int value);

	void change_commodity_bonus_for_tile_threshold(const commodity *commodity, const int threshold, const int value)
	{
		this->set_commodity_bonus_for_tile_threshold(commodity, threshold, this->get_commodity_bonus_for_tile_threshold(commodity, threshold) + value);
	}

	int get_administrative_efficiency() const;
	virtual void on_administrative_efficiency_modifier_changed(const int old_value, const int new_value) override;

	const decimillesimal_int &get_province_level_taxation() const
	{
		return this->province_level_taxation;
	}

	QString get_province_level_taxation_qstring() const;
	void update_province_level_taxation();
	decimillesimal_int process_taxable_target_income(const decimillesimal_int &income, const int target_level, site_map<decimillesimal_int> &taxes_by_holding) const;

	const decimillesimal_int &get_tolls() const
	{
		return this->tolls;
	}

	QString get_tolls_qstring() const;
	void change_tolls(const decimillesimal_int &change);

	int get_taxation_efficiency() const;

	int get_taxation_efficiency_modifier() const
	{
		return this->taxation_efficiency_modifier;
	}

	void change_taxation_efficiency_modifier(const int change);

	int get_trade_efficiency() const;

	int get_trade_efficiency_modifier() const
	{
		return this->trade_efficiency_modifier;
	}

	void set_trade_efficiency_modifier(const int value);

	void change_trade_efficiency_modifier(const int change)
	{
		this->set_trade_efficiency_modifier(this->get_trade_efficiency_modifier() + change);
	}

	int get_trade_power_modifier() const
	{
		return this->trade_power_modifier;
	}

	void set_trade_power_modifier(const int value);

	void change_trade_power_modifier(const int change)
	{
		this->set_trade_power_modifier(this->get_trade_power_modifier() + change);
	}

	int get_technology_category_spread_modifier(const technology_category *category) const;

	void change_technology_category_spread_modifier(const technology_category *category, const int change)
	{
		const int new_value = (this->technology_category_spread_modifiers[category] += change);

		if (new_value == 0) {
			this->technology_category_spread_modifiers.erase(category);
		}
	}

	decimillesimal_int get_movement_cost() const;

	int get_movement_speed_modifier() const
	{
		return this->movement_speed_modifier;
	}

	void change_movement_speed_modifier(const int change)
	{
		this->movement_speed_modifier += change;
	}

	bool can_produce_commodity(const commodity *commodity) const;

	bool can_potentially_do_task(const province_task_type task_type, const domain *domain) const;
	Q_INVOKABLE bool can_potentially_do_task(const int task_type, const metternich::domain *domain) const;

	bool can_do_task(const province_task_type task_type, const domain *domain, std::string &undoable_reason) const;
	Q_INVOKABLE QString can_do_task(const int task_type, const metternich::domain *domain) const;

	[[nodiscard]] QCoro::Task<void> do_task_coro(const province_task_type task_type, const domain *domain);
	Q_INVOKABLE QCoro::QmlTask do_task(const int task_type, const metternich::domain *domain);

	bool is_task_underway(const province_task_type task_type, const domain *domain) const;
	Q_INVOKABLE bool is_task_underway(const int task_type, const metternich::domain *domain) const;

	[[nodiscard]] QCoro::Task<void> cancel_task_coro(const province_task_type task_type, const domain *domain);
	Q_INVOKABLE QCoro::QmlTask cancel_task(const int task_type, const metternich::domain *domain);

	const icon *get_task_icon(const province_task_type task_type) const;
	Q_INVOKABLE const metternich::icon *get_task_icon(const int task_type) const;

	std::string get_task_string(const province_task_type task_type) const;
	Q_INVOKABLE QString get_task_string(const int task_type) const;

	std::string get_task_cancellation_string(const province_task_type task_type) const;
	Q_INVOKABLE QString get_task_cancellation_string(const int task_type) const;

	int get_task_count() const
	{
		return static_cast<int>(this->get_civilian_units().size());
	}

	province_game_data &operator =(const province_game_data &other) = delete;

signals:
	void owner_changed();
	void culture_changed();
	void religion_changed();
	void trade_zone_domain_changed();
	void temple_domain_changed();
	void cultural_society_domain_changed();
	void level_changed();
	void max_level_changed();
	void provincial_capital_changed();
	void province_loyalty_changed();
	void pathway_changed();
	void under_construction_pathway_changed();
	void fortification_level_changed();
	void active_routes_changed();
	void features_changed();
	void map_image_changed();
	void map_mode_image_changed(QString map_mode_identifier);
	void text_rect_changed();
	void visible_sites_changed();
	void ruin_sites_changed();
	void technologies_changed();
	void scripted_modifiers_changed();
	void population_units_changed();
	void military_units_changed();
	void military_unit_category_counts_changed();
	void entering_armies_changed();
	void military_unit_recruitment_counts_changed();
	void civilian_units_changed();
	void administrative_efficiency_changed();
	void province_level_taxation_changed();
	void taxation_efficiency_changed();
	void tolls_changed();
	void trade_efficiency_changed();
	void tasks_changed();

private:
	const metternich::province *province = nullptr;
	const domain *owner = nullptr;
	const metternich::culture *culture = nullptr;
	const metternich::religion *religion = nullptr;
	const domain *trade_zone_domain = nullptr;
	const domain *temple_domain = nullptr;
	const domain *cultural_society_domain = nullptr;
	int level = 0;
	int max_level = 0;
	const site *provincial_capital = nullptr;
	int province_loyalty = 0;
	const metternich::pathway *pathway = nullptr;
	const metternich::pathway *under_construction_pathway = nullptr;
	decimillesimal_int pathway_construction_progress;
	int fortification_defense_modifier = 0;
	std::vector<const route *> active_routes;
	data_entry_set<province_feature> features;
	QRect text_rect;
	int holding_count = 0; //only includes built holdings
	centesimal_int total_holding_level;
	data_entry_map<domain_skill, centesimal_int> domain_skill_total_holding_levels;
	data_entry_map<site_feature, int> site_feature_counts;
	technology_set technologies;
	std::vector<population_unit *> population_units;
	population_type_map<centesimal_int> population_type_modifier_multipliers;
	std::vector<military_unit *> military_units;
	std::map<military_unit_category, int> military_unit_category_counts;
	std::vector<army *> entering_armies; //armies entering this province
	military_unit_type_map<int> military_unit_recruitment_counts;
	std::vector<civilian_unit *> civilian_units;
	commodity_map<decimillesimal_int> local_commodity_outputs;
	commodity_map<centesimal_int> commodity_output_modifiers;
	commodity_map<std::map<int, int>> commodity_bonuses_for_tile_thresholds;
	decimillesimal_int province_level_taxation; //taxation from the province level
	site_map<decimillesimal_int> taxes_by_holding; //taxes paid to different holdings in the province
	decimillesimal_int tolls; //tolls paid to the province's owner
	int taxation_efficiency_modifier = 0;
	int trade_efficiency_modifier = 0;
	int trade_power_modifier = 0;
	data_entry_map<technology_category, int> technology_category_spread_modifiers;
	int movement_speed_modifier = 0;
};

}
