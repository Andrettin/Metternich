#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "infrastructure/building_class_container.h"
#include "util/centesimal_int.h"
#include "util/geocoordinate.h"
#include "util/qunique_ptr.h"

Q_MOC_INCLUDE("economy/resource.h")
Q_MOC_INCLUDE("map/celestial_body_type.h")
Q_MOC_INCLUDE("map/province.h")
Q_MOC_INCLUDE("map/site_game_data.h")
Q_MOC_INCLUDE("map/site_map_data.h")
Q_MOC_INCLUDE("map/site_type.h")
Q_MOC_INCLUDE("map/terrain_type.h")
Q_MOC_INCLUDE("map/world.h")

namespace archimedes {
	enum class gender;
}

namespace metternich {

class building_class;
class building_type;
class celestial_body_type;
class culture;
class culture_base;
class government_group;
class government_type;
class holding_type;
class province;
class region;
class resource;
class route;
class site_feature;
class site_game_data;
class site_history;
class site_map_data;
class terrain_type;
class world;
enum class site_type;

class site final : public named_data_entry, public data_type<site>
{
	Q_OBJECT

	Q_PROPERTY(metternich::world* world MEMBER world)
	Q_PROPERTY(archimedes::geocoordinate geocoordinate MEMBER geocoordinate READ get_geocoordinate)
	Q_PROPERTY(QPoint pos MEMBER pos READ get_pos)
	Q_PROPERTY(QPoint pos_offset MEMBER pos_offset READ get_pos_offset)
	Q_PROPERTY(archimedes::geocoordinate astrocoordinate MEMBER astrocoordinate READ get_astrocoordinate)
	Q_PROPERTY(std::optional<archimedes::centesimal_int> astrodistance MEMBER astrodistance READ get_astrodistance)
	Q_PROPERTY(QString flag READ get_flag_qstring NOTIFY changed)
	Q_PROPERTY(metternich::site_type type MEMBER type READ get_type)
	Q_PROPERTY(bool holding READ is_holding NOTIFY changed)
	Q_PROPERTY(bool celestial_body READ is_celestial_body NOTIFY changed)
	Q_PROPERTY(const metternich::celestial_body_type* celestial_body_type MEMBER celestial_body_type READ get_celestial_body_type)
	Q_PROPERTY(const metternich::holding_type* holding_type MEMBER holding_type READ get_holding_type NOTIFY changed)
	Q_PROPERTY(metternich::terrain_type* terrain_type MEMBER terrain_type)
	Q_PROPERTY(metternich::resource* resource MEMBER resource NOTIFY changed)
	Q_PROPERTY(metternich::province* province MEMBER province NOTIFY changed)
	Q_PROPERTY(QVariantList routes READ get_routes_qvariant_list NOTIFY changed)
	Q_PROPERTY(metternich::site_map_data* map_data READ get_map_data NOTIFY changed)
	Q_PROPERTY(metternich::site_game_data* game_data READ get_game_data NOTIFY changed)

public:
	using government_variant = std::variant<const government_type *, const government_group *>;
	using site_title_name_map = std::map<government_variant, std::map<int, std::string>>;

	static constexpr const char class_identifier[] = "site";
	static constexpr const char property_class_identifier[] = "metternich::site*";
	static constexpr const char database_folder[] = "sites";
	static constexpr bool history_enabled = true;

	static const std::set<std::string> database_dependencies;

public:
	explicit site(const std::string &identifier);
	~site();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;
	virtual data_entry_history *get_history_base() override;

	site_history *get_history() const
	{
		return this->history.get();
	}

	virtual void reset_history() override;

	void reset_map_data();

	site_map_data *get_map_data() const
	{
		return this->map_data.get();
	}

	void reset_game_data();

	site_game_data *get_game_data() const
	{
		return this->game_data.get();
	}

	const metternich::world *get_world() const
	{
		return this->world;
	}

	const archimedes::geocoordinate &get_geocoordinate() const
	{
		return this->geocoordinate;
	}

	const QPoint &get_pos() const
	{
		return this->pos;
	}

	const QPoint &get_pos_offset() const
	{
		return this->pos_offset;
	}

	const geocoordinate &get_astrocoordinate() const
	{
		return this->astrocoordinate;
	}

	const std::optional<centesimal_int> &get_astrodistance() const
	{
		return this->astrodistance;
	}

	const std::string &get_flag() const
	{
		return this->flag;
	}

	Q_INVOKABLE void set_flag(const std::string &flag)
	{
		this->flag = flag;
	}

	QString get_flag_qstring() const
	{
		return QString::fromStdString(this->get_flag());
	}

	site_type get_type() const
	{
		return this->type;
	}

	bool is_holding() const;
	bool is_settlement() const;
	bool is_celestial_body() const;

	const metternich::celestial_body_type *get_celestial_body_type() const
	{
		return this->celestial_body_type;
	}

	const metternich::holding_type *get_holding_type() const
	{
		return this->holding_type;
	}

	const metternich::terrain_type *get_terrain_type() const
	{
		return this->terrain_type;
	}

	const metternich::resource *get_resource() const
	{
		return this->resource;
	}

	metternich::province *get_province() const
	{
		return this->province;
	}

	void set_province(metternich::province *province)
	{
		this->province = province;
	}

	const std::vector<const metternich::terrain_type *> &get_terrain_types() const
	{
		return this->terrain_types;
	}

	virtual std::string get_scope_name() const override;
	const std::string &get_cultural_name(const culture_base *culture) const;

	const std::vector<const site_feature *> &get_features() const
	{
		return this->features;
	}

	bool can_have_feature(const site_feature *feature) const;

	const std::vector<const route *> &get_routes() const
	{
		return this->routes;
	}

	QVariantList get_routes_qvariant_list() const;

	void add_route(const route *route)
	{
		this->routes.push_back(route);
	}

	const std::vector<const domain *> &get_core_domains() const
	{
		return this->core_domains;
	}

	void add_core_domain(const domain *domain)
	{
		this->core_domains.push_back(domain);
	}

	const std::string &get_title_name(const government_type *government_type, const int tier, const culture *culture) const;

	const std::vector<const province *> &get_generation_provinces() const
	{
		return this->generation_provinces;
	}

	const std::vector<const region *> &get_generation_regions() const
	{
		return this->generation_regions;
	}

	bool can_be_generated_on_world(const metternich::world *world) const;

	const building_type *get_building_class_type(const building_class *building_class) const;
	void set_building_class_type(const building_class *building_class, const building_type *building_type);

signals:
	void changed();

private:
	metternich::world *world = nullptr;
	archimedes::geocoordinate geocoordinate;
	QPoint pos = QPoint(-1, -1);
	QPoint pos_offset = QPoint(0, 0);
	archimedes::geocoordinate astrocoordinate; //the site's position as an astrocoordinate
	std::optional<centesimal_int> astrodistance; //the site's distance from its map template's center (in light-years)
	std::string flag;
	site_type type;
	const metternich::celestial_body_type *celestial_body_type = nullptr;
	const metternich::holding_type *holding_type = nullptr;
	metternich::terrain_type *terrain_type = nullptr;
	metternich::resource *resource = nullptr;
	metternich::province *province = nullptr;
	std::vector<const metternich::terrain_type *> terrain_types;
	std::map<const culture_base *, std::string> cultural_names;
	std::vector<const site_feature *> features;
	std::vector<const route *> routes;
	std::vector<const domain *> core_domains;
	site_title_name_map title_names;
	std::vector<const metternich::province *> generation_provinces;
	std::vector<const region *> generation_regions; //regions other than its own province where this site can be generated; this is used if the map's world is not the site's own world
	building_class_map<const building_type *> building_class_types;
	qunique_ptr<site_history> history;
	qunique_ptr<site_map_data> map_data;
	qunique_ptr<site_game_data> game_data;
};

}
