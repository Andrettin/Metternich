#pragma once

#include "economy/resource_container.h"

Q_MOC_INCLUDE("map/terrain_type.h")

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class province;
class site;
class terrain_type;

class province_map_data final : public QObject
{
	Q_OBJECT

	Q_PROPERTY(const metternich::terrain_type* terrain READ get_terrain CONSTANT)
	Q_PROPERTY(bool coastal READ is_coastal CONSTANT)
	Q_PROPERTY(bool coastal_water READ is_coastal_water CONSTANT)
	Q_PROPERTY(QRect territory_rect READ get_territory_rect NOTIFY territory_changed)
	Q_PROPERTY(QVariantList sites READ get_sites_qvariant_list CONSTANT)
	Q_PROPERTY(QString polygon_path READ get_polygon_path CONSTANT)
	Q_PROPERTY(QVariantList polygon_paths READ get_polygon_paths_qvariant_list CONSTANT)
	Q_PROPERTY(QVariantList polygon_rects READ get_polygon_rects_qvariant_list CONSTANT)

public:
	explicit province_map_data(const metternich::province *province);

	void process_gsml_property(const gsml_property &property);
	void process_gsml_scope(const gsml_data &scope);

	gsml_data to_gsml_data() const;

	void on_map_created();

	bool is_on_map() const
	{
		return !this->get_tile_indices().empty();
	}

	const terrain_type *get_terrain() const
	{
		return this->terrain;
	}

	void initialize_terrain(const bool apply_to_sites);

	const QPoint &get_center_tile_pos() const
	{
		return this->center_tile_pos;
	}

	bool is_coastal() const
	{
		return this->coastal;
	}

	bool is_coastal_water() const
	{
		return this->coastal_water;
	}

	bool has_river() const
	{
		return this->river;
	}

	bool is_near_water() const
	{
		return this->is_coastal() || this->has_river();
	}

	const QRect &get_territory_rect() const
	{
		return this->territory_rect;
	}

	const QPoint &get_territory_centroid() const
	{
		return this->territory_centroid;
	}

	void calculate_territory_centroid();
	void calculate_center_tile_pos();

	const std::vector<const metternich::province *> &get_neighbor_provinces() const
	{
		return this->neighbor_provinces;
	}

	void add_neighbor_province(const metternich::province *province);

	const std::vector<const metternich::province *> &get_nearby_provinces() const
	{
		return this->nearby_provinces;
	}

	const std::vector<uint32_t> &get_tile_indices() const
	{
		return this->tile_indices;
	}

	void add_tile(const QPoint &tile_pos);
	void add_tiles(const int start_x, const int end_x, const int y);
	void process_site_tile(const QPoint &tile_pos);
	void process_border_tile(const QPoint &tile_pos);

	const std::vector<QPoint> &get_resource_tiles() const
	{
		return this->resource_tiles;
	}

	const std::vector<const site *> &get_sites() const
	{
		return this->sites;
	}

	QVariantList get_sites_qvariant_list() const;

	const std::vector<const site *> &get_holding_sites() const
	{
		return this->holding_sites;
	}

	const std::vector<const site *> &get_domicile_holding_sites() const
	{
		return this->domicile_holding_sites;
	}

	const resource_map<int> &get_resource_counts() const
	{
		return this->resource_counts;
	}

	const std::vector<QPolygon> &get_polygons() const
	{
		return this->polygons;
	}

	const QString &get_polygon_path() const;
	void create_polygon_path();
	QVariantList get_polygon_paths_qvariant_list() const;
	QVariantList get_polygon_rects_qvariant_list() const;

signals:
	void territory_changed();

private:
	const metternich::province *province = nullptr;
	const terrain_type *terrain = nullptr;
	QPoint center_tile_pos = QPoint(-1, -1);
	bool coastal = false;
	bool coastal_water = false;
	bool river = false;
	QRect territory_rect;
	QPoint territory_centroid = QPoint(-1, -1); //a centroid is the geometric center
	std::vector<const metternich::province *> neighbor_provinces;
	std::vector<const metternich::province *> nearby_provinces; //neighbor provinces plus land provinces connected by a water zone
	std::vector<uint32_t> tile_indices;
	std::vector<QPoint> resource_tiles;
	std::vector<const site *> sites;
	std::vector<const site *> holding_sites; //includes all holdings, even if unbuilt
	std::vector<const site *> domicile_holding_sites;
	resource_map<int> resource_counts;
	std::vector<QPolygon> polygons;
	QString polygon_path; //cache this as a QString, since that's what's returned to QML
};

}
