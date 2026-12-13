#pragma once

#include "culture/culture_container.h"
#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "economy/commodity_container.h"
#include "infrastructure/pathway_container.h"
#include "religion/religion_container.h"
#include "util/decimillesimal_int.h"

Q_MOC_INCLUDE("game/game_rule.h")
Q_MOC_INCLUDE("technology/technology_category.h")
Q_MOC_INCLUDE("technology/technology_subcategory.h")
Q_MOC_INCLUDE("ui/icon.h")
Q_MOC_INCLUDE("ui/portrait.h")

namespace archimedes {
	class game_rule;
}

namespace metternich {

class building_type;
class civilian_unit_type;
class commodity;
class cultural_group;
class culture;
class deity;
class domain;
class employment_type;
class government_type;
class icon;
class ideology;
class institution;
class institution_trait;
class item_type;
class law;
class military_unit_type;
class pathway;
class portrait;
class province;
class province_event;
class religion;
class religious_group;
class resource;
class site;
class spell;
class technological_period;
class technology_category;
class technology_subcategory;
class terrain_type;
class wonder;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class effect_list;

template <typename scope_type>
class factor;

template <typename scope_type>
class mean_time_to_happen;

template <typename scope_type>
class modifier;

class technology final : public named_data_entry, public data_type<technology>
{
	Q_OBJECT

	Q_PROPERTY(QString description READ get_description_qstring NOTIFY changed)
	Q_PROPERTY(const metternich::technology_category* category READ get_category NOTIFY changed)
	Q_PROPERTY(metternich::technology_subcategory* subcategory MEMBER subcategory NOTIFY changed)
	Q_PROPERTY(metternich::portrait* portrait MEMBER portrait NOTIFY changed)
	Q_PROPERTY(metternich::icon* icon MEMBER icon NOTIFY changed)
	Q_PROPERTY(bool discovery MEMBER discovery READ is_discovery NOTIFY changed)
	Q_PROPERTY(int year MEMBER year READ get_year NOTIFY changed)
	Q_PROPERTY(const metternich::technological_period* period MEMBER period READ get_period NOTIFY changed)
	Q_PROPERTY(int level MEMBER level READ get_level NOTIFY changed)
	Q_PROPERTY(int free_technologies MEMBER free_technologies READ get_free_technologies NOTIFY changed)
	Q_PROPERTY(QVariantList prerequisites READ get_prerequisites_qvariant_list NOTIFY changed)
	Q_PROPERTY(QVariantList enabled_buildings READ get_enabled_buildings_qvariant_list NOTIFY changed)
	Q_PROPERTY(QVariantList enabled_pathways READ get_enabled_pathways_qvariant_list NOTIFY changed)
	Q_PROPERTY(QVariantList enabled_civilian_units READ get_enabled_civilian_units_qvariant_list NOTIFY changed)
	Q_PROPERTY(QVariantList enabled_military_units READ get_enabled_military_units_qvariant_list NOTIFY changed)
	Q_PROPERTY(bool discover_only_once MEMBER discover_only_once READ is_discovered_only_once NOTIFY changed)
	Q_PROPERTY(bool spread_from_neighbor MEMBER spread_from_neighbor NOTIFY changed)
	Q_PROPERTY(const QObject* tree_parent READ get_tree_parent CONSTANT)
	Q_PROPERTY(QVariantList secondary_tree_parents READ get_secondary_tree_parents CONSTANT)
	Q_PROPERTY(const archimedes::game_rule* required_game_rule MEMBER required_game_rule NOTIFY changed)
	Q_PROPERTY(bool enabled READ is_enabled NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "technology";
	static constexpr const char property_class_identifier[] = "metternich::technology*";
	static constexpr const char database_folder[] = "technologies";

public:
	static void initialize_all(const data_type_metadata *metadata);

	static const std::vector<const technology *> &get_top_level_technologies()
	{
		return technology::top_level_technologies;
	}

	static const std::vector<const commodity *> &get_research_commodities()
	{
		return technology::research_commodities;
	}

	static int get_max_level()
	{
		return technology::max_level;
	}

private:
	static inline std::vector<const technology *> top_level_technologies;
	static inline std::vector<const commodity *> research_commodities;
	static inline int max_level = 0;

public:
	explicit technology(const std::string &identifier);
	~technology();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const std::string &get_description() const
	{
		return this->description;
	}

	Q_INVOKABLE void set_description(const std::string &description)
	{
		this->description = description;
	}

	QString get_description_qstring() const
	{
		return QString::fromStdString(this->get_description());
	}

	const technology_category *get_category() const;

	const technology_subcategory *get_subcategory() const
	{
		return this->subcategory;
	}

	const metternich::portrait *get_portrait() const
	{
		return this->portrait;
	}

	const metternich::icon *get_icon() const
	{
		return this->icon;
	}

	const culture_set &get_cultures() const
	{
		return this->cultures;
	}

	const std::vector<const cultural_group *> &get_cultural_groups() const
	{
		return this->cultural_groups;
	}

	const religion_set &get_religions() const
	{
		return this->religions;
	}

	const std::vector<const religious_group *> &get_religious_groups() const
	{
		return this->religious_groups;
	}

	Q_INVOKABLE bool is_available_for_domain(const metternich::domain *domain) const;

	bool is_discovery() const
	{
		return this->discovery;
	}

	int get_year() const
	{
		return this->year;
	}

	const technological_period *get_period() const
	{
		return this->period;
	}

	int get_level() const
	{
		return this->level;
	}

	int get_free_technologies() const
	{
		return this->free_technologies;
	}

	const std::vector<technology *> get_prerequisites() const
	{
		return this->prerequisites;
	}

	QVariantList get_prerequisites_qvariant_list() const;

	bool requires_technology(const technology *technology) const;

	int get_total_prerequisite_depth() const
	{
		return this->total_prerequisite_depth;
	}

	void calculate_total_prerequisite_depth();

	const std::vector<const technology *> &get_leads_to() const
	{
		return this->leads_to;
	}

	const technology *get_parent_technology() const
	{
		return this->parent_technology;
	}
	
	const std::vector<const technology *> &get_child_technologies() const
	{
		return this->child_technologies;
	}

	const commodity_map<decimillesimal_int> &get_commodity_costs() const
	{
		return this->commodity_costs;
	}

	commodity_map<decimillesimal_int> get_commodity_costs_for_domain(const domain *domain) const;
	Q_INVOKABLE QVariantList get_commodity_costs_for_domain_qvariant_list(const metternich::domain *domain) const;

	const factor<province> *get_cost_factor() const
	{
		return this->cost_factor.get();
	}

	const factor<province> *get_spread_mean_time_to_happen_factor() const
	{
		return this->spread_mean_time_to_happen_factor.get();
	}

	const factor<domain> *get_weight_factor() const
	{
		return this->weight_factor.get();
	}

	const std::vector<const commodity *> &get_enabled_commodities() const
	{
		return this->enabled_commodities;
	}

	void add_enabled_commodity(const commodity *commodity)
	{
		this->enabled_commodities.push_back(commodity);
	}

	const std::vector<const resource *> &get_enabled_resources() const
	{
		return this->enabled_resources;
	}

	void add_enabled_resource(const resource *resource)
	{
		this->enabled_resources.push_back(resource);
	}

	const std::vector<const building_type *> &get_enabled_buildings() const
	{
		return this->enabled_buildings;
	}

	QVariantList get_enabled_buildings_qvariant_list() const;
	std::vector<const building_type *> get_enabled_buildings_for_domain(const domain *domain) const;

	void add_enabled_building(const building_type *building)
	{
		this->enabled_buildings.push_back(building);
	}

	const std::vector<const wonder *> &get_enabled_wonders() const
	{
		return this->enabled_wonders;
	}

	std::vector<const wonder *> get_enabled_wonders_for_domain(const domain *domain) const;

	void add_enabled_wonder(const wonder *wonder)
	{
		this->enabled_wonders.push_back(wonder);
	}

	const std::vector<const wonder *> &get_disabled_wonders() const
	{
		return this->disabled_wonders;
	}

	std::vector<const wonder *> get_disabled_wonders_for_domain(const domain *domain) const;

	void add_disabled_wonder(const wonder *wonder)
	{
		this->disabled_wonders.push_back(wonder);
	}

	const std::vector<const pathway *> &get_enabled_pathways() const
	{
		return this->enabled_pathways;
	}

	QVariantList get_enabled_pathways_qvariant_list() const;

	void add_enabled_pathway(const pathway *pathway)
	{
		this->enabled_pathways.push_back(pathway);
	}

	const std::vector<const pathway *> &get_enabled_river_crossing_pathways() const
	{
		return this->enabled_river_crossing_pathways;
	}

	void add_enabled_river_crossing_pathway(const pathway *pathway)
	{
		this->enabled_river_crossing_pathways.push_back(pathway);
	}

	const pathway_map<std::vector<const terrain_type *>> &get_enabled_pathway_terrains() const
	{
		return this->enabled_pathway_terrains;
	}

	void add_enabled_pathway_terrain(const pathway *pathway, const terrain_type *terrain)
	{
		this->enabled_pathway_terrains[pathway].push_back(terrain);
	}

	const std::vector<const civilian_unit_type *> &get_enabled_civilian_units() const
	{
		return this->enabled_civilian_units;
	}

	QVariantList get_enabled_civilian_units_qvariant_list() const;
	std::vector<const civilian_unit_type *> get_enabled_civilian_units_for_culture(const culture *culture) const;
	void add_enabled_civilian_unit(const civilian_unit_type *civilian_unit);

	const std::vector<const military_unit_type *> &get_enabled_military_units() const
	{
		return this->enabled_military_units;
	}

	QVariantList get_enabled_military_units_qvariant_list() const;
	std::vector<const military_unit_type *> get_enabled_military_units_for_culture(const culture *culture) const;
	void add_enabled_military_unit(const military_unit_type *military_unit);

	const std::vector<const government_type *> &get_enabled_government_types() const
	{
		return this->enabled_government_types;
	}

	void add_enabled_government_type(const government_type *government_type);

	const std::vector<const ideology *> &get_enabled_ideologies() const
	{
		return this->enabled_ideologies;
	}

	void add_enabled_ideology(const ideology *ideology);

	const std::vector<const law *> &get_enabled_laws() const
	{
		return this->enabled_laws;
	}

	void add_enabled_law(const law *law);

	const std::vector<const institution *> &get_enabled_institutions() const
	{
		return this->enabled_institutions;
	}

	std::vector<const institution *> get_enabled_institutions_for_domain(const domain *domain) const;
	void add_enabled_institution(const institution *institution);

	const std::vector<const institution *> &get_disabled_institutions() const
	{
		return this->disabled_institutions;
	}

	std::vector<const institution *> get_disabled_institutions_for_domain(const domain *domain) const;
	void add_disabled_institution(const institution *institution);

	const std::vector<const institution_trait *> &get_enabled_institution_traits() const
	{
		return this->enabled_institution_traits;
	}

	void add_enabled_institution_trait(const institution_trait *trait);

	const std::vector<const deity *> &get_enabled_deities() const
	{
		return this->enabled_deities;
	}

	std::vector<const deity *> get_enabled_deities_for_domain(const domain *domain) const;

	void add_enabled_deity(const deity *deity)
	{
		this->enabled_deities.push_back(deity);
	}

	const std::vector<const deity *> &get_disabled_deities() const
	{
		return this->disabled_deities;
	}

	std::vector<const deity *> get_disabled_deities_for_domain(const domain *domain) const;

	void add_disabled_deity(const deity *deity)
	{
		this->disabled_deities.push_back(deity);
	}

	const std::vector<const employment_type *> &get_enabled_employment_types() const
	{
		return this->enabled_employment_types;
	}

	void add_enabled_employment_type(const employment_type *employment_type)
	{
		this->enabled_employment_types.push_back(employment_type);
	}

	const std::vector<const item_type *> &get_enabled_item_types() const
	{
		return this->enabled_item_types;
	}

	void add_enabled_item_type(const item_type *item_type)
	{
		this->enabled_item_types.push_back(item_type);
	}

	const std::vector<const spell *> &get_enabled_spells() const
	{
		return this->enabled_spells;
	}

	void add_enabled_spell(const spell *spell)
	{
		this->enabled_spells.push_back(spell);
	}

	const commodity_map<decimillesimal_int> &get_shared_commodities() const
	{
		return this->shared_commodities;
	}

	commodity_map<decimillesimal_int> get_shared_commodities_for_domain(const domain *domain) const;

	const metternich::modifier<const province> *get_modifier() const
	{
		return this->modifier.get();
	}

	const metternich::modifier<const domain> *get_domain_modifier() const
	{
		return this->domain_modifier.get();
	}

	bool is_discovered_only_once() const
	{
		return this->discover_only_once;
	}

	const and_condition<province> *get_discovery_conditions() const
	{
		return this->discovery_conditions.get();
	}

	const effect_list<const province> *get_discovery_effects() const
	{
		return this->discovery_effects.get();
	}

	const province_event *get_discovery_event() const
	{
		return this->discovery_event;
	}

	const province_event *get_spread_event() const
	{
		return this->spread_event;
	}

	std::string get_modifier_string(const province *province) const;
	std::string get_effects_string(const domain *domain) const;
	Q_INVOKABLE QString get_effects_qstring(const metternich::domain *domain) const;

	virtual named_data_entry *get_tree_parent() const override
	{
		if (!this->get_prerequisites().empty()) {
			return this->get_prerequisites().front();
		}

		return nullptr;
	}

	QVariantList get_secondary_tree_parents() const
	{
		QVariantList secondary_tree_parents;

		for (size_t i = 1; i < this->get_prerequisites().size(); ++i) {
			secondary_tree_parents.push_back(QVariant::fromValue(this->get_prerequisites()[i]));
		}

		return secondary_tree_parents;
	}

	virtual int get_tree_y() const override
	{
		return this->get_total_prerequisite_depth();
	}

	virtual std::vector<const named_data_entry *> get_top_tree_elements() const override
	{
		std::vector<const named_data_entry *> top_tree_elements;

		for (const technology *technology : technology::get_all()) {
			if (!technology->get_prerequisites().empty()) {
				continue;
			}

			top_tree_elements.push_back(technology);
		}

		return top_tree_elements;
	}

	virtual bool is_hidden_in_tree() const override;

	bool is_enabled() const;

signals:
	void changed();

private:
	std::string description;
	technology_subcategory *subcategory = nullptr;
	metternich::portrait *portrait = nullptr;
	metternich::icon *icon = nullptr;
	culture_set cultures;
	std::vector<const cultural_group *> cultural_groups;
	religion_set religions;
	std::vector<const religious_group *> religious_groups;
	bool discovery = false;
	int year = 0; //the historical year that this technology was discovered
	const technological_period *period = nullptr;
	int level = 0;
	int free_technologies = 0; //grants free technologies for the first country to research
	std::vector<technology *> prerequisites;
	int total_prerequisite_depth = 0;
	std::vector<const technology *> leads_to;
	const technology *parent_technology = nullptr;
	std::vector<const technology *> child_technologies;
	commodity_map<decimillesimal_int> commodity_costs;
	std::unique_ptr<const factor<province>> cost_factor;
	std::unique_ptr<const factor<province>> spread_mean_time_to_happen_factor;
	std::unique_ptr<const factor<domain>> weight_factor;
	std::vector<const commodity *> enabled_commodities;
	std::vector<const resource *> enabled_resources;
	std::vector<const building_type *> enabled_buildings;
	std::vector<const wonder *> enabled_wonders;
	std::vector<const wonder *> disabled_wonders;
	std::vector<const pathway *> enabled_pathways;
	std::vector<const pathway *> enabled_river_crossing_pathways;
	pathway_map<std::vector<const terrain_type *>> enabled_pathway_terrains;
	std::vector<const civilian_unit_type *> enabled_civilian_units;
	std::vector<const military_unit_type *> enabled_military_units;
	std::vector<const government_type *> enabled_government_types;
	std::vector<const ideology *> enabled_ideologies;
	std::vector<const law *> enabled_laws;
	std::vector<const institution *> enabled_institutions;
	std::vector<const institution *> disabled_institutions;
	std::vector<const institution_trait *> enabled_institution_traits;
	std::vector<const deity *> enabled_deities; //FIXME: either remove this, or add a required technology field for deities
	std::vector<const deity *> disabled_deities; //FIXME: either remove this, or add an obsolescence technology field for deities
	std::vector<const employment_type *> enabled_employment_types;
	std::vector<const item_type *> enabled_item_types;
	std::vector<const spell *> enabled_spells;
	commodity_map<decimillesimal_int> shared_commodities; //grants commodities when discovered, but halving that value for every country that has discovered it before
	std::unique_ptr<const metternich::modifier<const province>> modifier;
	std::unique_ptr<const metternich::modifier<const domain>> domain_modifier;
	bool discover_only_once = false;
	std::unique_ptr<and_condition<province>> discovery_conditions;
	std::unique_ptr<effect_list<const province>> discovery_effects;
	std::unique_ptr<mean_time_to_happen<province>> discovery_mean_time_to_happen;
	std::unique_ptr<factor<province>> discovery_monthly_chance;
	std::unique_ptr<factor<province>> discovery_yearly_chance;
	const province_event *discovery_event = nullptr;
	bool spread_from_neighbor = true;
	std::unique_ptr<and_condition<province>> spread_conditions;
	std::unique_ptr<mean_time_to_happen<province>> spread_mean_time_to_happen;
	std::unique_ptr<factor<province>> spread_monthly_chance;
	std::unique_ptr<factor<province>> spread_yearly_chance;
	const province_event *spread_event = nullptr;
	const game_rule *required_game_rule = nullptr;
};

}
