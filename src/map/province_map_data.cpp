#include "metternich.h"

#include "map/province_map_data.h"

#include "database/gsml_data.h"
#include "economy/resource.h"
#include "game/game.h"
#include "game/scenario.h"
#include "infrastructure/holding_type.h"
#include "map/map.h"
#include "map/map_projection.h"
#include "map/map_template.h"
#include "map/province.h"
#include "map/province_defines.h"
#include "map/route.h"
#include "map/site.h"
#include "map/site_map_data.h"
#include "map/terrain_type.h"
#include "map/tile.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/log_util.h"
#include "util/number_util.h"
#include "util/point_util.h"
#include "util/rect_util.h"
#include "util/string_conversion_util.h"
#include "util/vector_util.h"

#include <opencv2/core/core.hpp>
#include <opencv2/core/mat.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/imgproc/types_c.h>

namespace metternich {

province_map_data::province_map_data(const metternich::province *province) : province(province)
{
}

void province_map_data::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "terrain") {
		this->terrain = terrain_type::get(value);
	} else if (key == "coastal") {
		this->coastal = string::to_bool(value);
	} else if (key == "coastal_water") {
		this->coastal_water = string::to_bool(value);
	} else if (key == "river") {
		this->river = string::to_bool(value);
	} else {
		throw std::runtime_error(std::format("Invalid province map data property: \"{}\".", key));
	}
}

void province_map_data::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "center_tile_pos") {
		this->center_tile_pos = scope.to_point();
	} else if (tag == "territory_rect") {
		this->territory_rect = scope.to_rect();
	} else if (tag == "territory_centroid") {
		this->territory_centroid = scope.to_point();
	} else if (tag == "neighbor_provinces") {
		scope.to_vector(this->neighbor_provinces);
	} else if (tag == "nearby_provinces") {
		scope.to_vector(this->nearby_provinces);
	} else if (tag == "resource_tiles") {
		scope.to_vector(this->resource_tiles);
	} else if (tag == "sites") {
		scope.to_vector(this->sites);
	} else if (tag == "holding_sites") {
		scope.to_vector(this->holding_sites);
	} else if (tag == "domicile_holding_sites") {
		scope.to_vector(this->domicile_holding_sites);
	} else if (tag == "resource_counts") {
		scope.to_map(this->resource_counts);
	} else {
		throw std::runtime_error(std::format("Invalid province map data scope: \"{}\".", tag));
	}
}

gsml_data province_map_data::to_gsml_data() const
{
	gsml_data data;

	assert_throw(this->is_on_map());

	if (this->terrain != nullptr) {
		data.add_property("terrain", this->terrain->get_identifier());
	}

	data.add_child("center_tile_pos", gsml_data::from_point(this->center_tile_pos));

	data.add_property("coastal", string::from_bool(coastal));
	data.add_property("coastal_water", string::from_bool(coastal_water));
	data.add_property("river", string::from_bool(river));

	data.add_child("territory_rect", gsml_data::from_rect(this->territory_rect));
	data.add_child("territory_centroid", gsml_data::from_point(this->territory_centroid));

	data.add_child(gsml_data::from_container(this->neighbor_provinces, "neighbor_provinces"));
	data.add_child(gsml_data::from_container(this->nearby_provinces, "nearby_provinces"));

	data.add_child(gsml_data::from_container(this->resource_tiles, "resource_tiles"));
	data.add_child(gsml_data::from_container(this->sites, "sites"));
	data.add_child(gsml_data::from_container(this->holding_sites, "holding_sites"));
	data.add_child(gsml_data::from_container(this->domicile_holding_sites, "domicile_holding_sites"));

	data.add_child(gsml_data::from_map(this->resource_counts, "resource_counts"));

	return data;
}

void province_map_data::on_map_created()
{
	//this function is safe to run on multiple threads in parallel for different provinces

	this->initialize_terrain(true);

	this->nearby_provinces = this->get_neighbor_provinces();

	//add provinces connected by a water zone to the nearby provinces list
	if (!this->province->is_water_zone()) {
		for (const metternich::province *neighbor_province : this->get_neighbor_provinces()) {
			if (!neighbor_province->is_water_zone()) {
				continue;
			}

			for (const metternich::province *nearby_province : neighbor_province->get_map_data()->get_neighbor_provinces()) {
				if (nearby_province->is_water_zone()) {
					continue;
				}

				if (nearby_province == this->province || vector::contains(this->nearby_provinces, nearby_province)) {
					continue;
				}

				this->nearby_provinces.push_back(nearby_province);
			}
		}

		//also add the closest land provinces connected by routes
		for (const route *route : this->province->get_routes()) {
			const auto path_province_iterator = std::find(route->get_path_provinces().begin(), route->get_path_provinces().end(), this->province);
			assert_throw(path_province_iterator != route->get_path_provinces().end());

			auto previous_path_province_iterator = path_province_iterator;
			--previous_path_province_iterator;
			while (previous_path_province_iterator >= route->get_path_provinces().begin()) {
				const metternich::province *previous_path_province = *previous_path_province_iterator;
				if (!previous_path_province->is_water_zone()) {
					if (!vector::contains(this->nearby_provinces, previous_path_province)) {
						this->nearby_provinces.push_back(previous_path_province);
					}
					break;
				}

				--previous_path_province_iterator;
			}

			auto next_path_province_iterator = path_province_iterator;
			++next_path_province_iterator;
			while (next_path_province_iterator != route->get_path_provinces().end()) {
				const metternich::province *next_path_province = *next_path_province_iterator;
				if (!next_path_province->is_water_zone()) {
					if (!vector::contains(this->nearby_provinces, next_path_province)) {
						this->nearby_provinces.push_back(next_path_province);
					}
					break;
				}

				++next_path_province_iterator;
			}
		}
	}

	if (this->province->uses_geopolygons()) {
		const map_template *map_template = game::get()->get_scenario()->get_map_template();
		const QSize &map_size = map_template->get_size();
		const int geocoordinate_x_offset = map_template->get_geocoordinate_x_offset();

		for (const std::unique_ptr<QGeoShape> &geoshape : this->province->get_geopolygons()) {
			const QGeoPolygon *geopolygon = static_cast<const QGeoPolygon *>(geoshape.get());
			QPolygon polygon = map_template->get_map_projection()->geopolygon_to_polygon(*geopolygon, map_template->get_georectangle(), map_size, geocoordinate_x_offset);
			this->polygons.push_back(std::move(polygon));
		}
	} else {
		const map *map = map::get();
		const tile::province_index_type province_index = static_cast<tile::province_index_type>(this->province->get_index());

		cv::Mat image(this->get_territory_rect().height(), this->get_territory_rect().width(), CV_8UC1);

		for (int y = 0; y < this->get_territory_rect().height(); ++y) {
			for (int x = 0; x < this->get_territory_rect().width(); ++x) {
				const QPoint relative_tile_pos = QPoint(x, y);
				const tile *tile = map->get_tile(this->get_territory_rect().topLeft() + relative_tile_pos);

				if (tile->get_province_index() != province_index) {
					image.at<uchar>(y, x) = 0;
					continue;
				}

				image.at<uchar>(y, x) = 1;
			}
		}

		std::vector<std::vector<cv::Point>> contours;
		cv::findContours(image, contours, CV_RETR_LIST, CV_CHAIN_APPROX_SIMPLE);

		for (const std::vector<cv::Point> &contour : contours) {
			QPolygon polygon;

			for (const cv::Point &point : contour) {
				polygon.append(QPoint(this->get_territory_rect().x() + point.x, this->get_territory_rect().y() + point.y));
			}

			this->polygons.push_back(std::move(polygon));
		}
	}

	this->create_polygon_path();

	this->calculate_territory_centroid();
	this->calculate_center_tile_pos();

	const size_t holding_count = this->get_holding_sites().size() - this->get_domicile_holding_sites().size();
	if (holding_count > province::max_holdings) {
		log::log_error(std::format("Province \"{}\" has {} non-domicile holding sites, more than the maximum of {}.", this->province->get_identifier(), holding_count, province::max_holdings));
	}

	if (this->get_domicile_holding_sites().size() > province::max_domicile_holdings) {
		throw std::runtime_error(std::format("Province \"{}\" has {} domicile holding sites, more than the maximum of {}.", this->province->get_identifier(), this->get_domicile_holding_sites().size(), province::max_domicile_holdings));
	}

	static constexpr size_t max_expected_land_tile_count = 100000ull;
	static constexpr size_t max_expected_water_tile_count = 1000000ull;
	const size_t max_expected_tile_count = this->province->is_water_zone() ? max_expected_water_tile_count : max_expected_land_tile_count;
	if (this->get_tile_indices().size() > max_expected_tile_count) {
		log::log_error(std::format("Province \"{}\" has a tile count of {}, greater than the expected maximum tile count of {}.", this->province->get_identifier(), number::to_formatted_string(this->get_tile_indices().size()), number::to_formatted_string(max_expected_tile_count)));
	}

	//shrink the tile index vector to the actual usage, to prevent needlessly increased memory usage
	this->tile_indices.shrink_to_fit();

	emit territory_changed();
}

void province_map_data::initialize_terrain(const bool apply_to_sites)
{
	if (this->province->get_terrain() != nullptr) {
		this->terrain = this->province->get_terrain();
	} else {
		if (this->province->is_water_zone()) {
			if (this->is_coastal_water()) {
				this->terrain = province_defines::get()->get_default_coastal_water_zone_terrain();
			} else {
				this->terrain = province_defines::get()->get_default_water_zone_terrain();
			}
		} else {
			this->terrain = province_defines::get()->get_default_province_terrain();
		}
	}

	assert_throw(this->get_terrain() != nullptr);

	if (apply_to_sites) {
		//set the terrain type for the province's sites too
		for (const site *site : this->get_sites()) {
			if (site->get_map_data()->get_terrain() == nullptr) {
				site->get_map_data()->set_terrain(this->get_terrain());
			}
		}
	}
}

void province_map_data::calculate_territory_centroid()
{
	const int tile_count = static_cast<int>(this->get_tile_indices().size());

	assert_throw(tile_count > 0);

	int64_t sum_x = 0;
	int64_t sum_y = 0;

	for (const uint32_t tile_index : this->get_tile_indices()) {
		const QPoint tile_pos = map::get()->get_index_pos(tile_index);
		sum_x += tile_pos.x();
		sum_y += tile_pos.y();
	}

	this->territory_centroid = QPoint(static_cast<int>(sum_x / tile_count), static_cast<int>(sum_y / tile_count));
}

void province_map_data::calculate_center_tile_pos()
{
	this->center_tile_pos = this->get_territory_centroid();

	assert_throw(this->get_center_tile_pos() != QPoint(-1, -1));

	if (map::get()->get_tile(this->get_center_tile_pos())->get_province() != this->province) {
		//if the center pos is not in the province, set it to the nearest tile that is actually in the province instead

		const QRect map_rect(QPoint(0, 0), map::get()->get_size());
		bool found_pos = false;
		int64_t best_distance = std::numeric_limits<int64_t>::max();
		QPoint best_tile_pos = this->get_center_tile_pos();

		const int max_range = std::max(16, std::max(this->get_territory_rect().width(), this->get_territory_rect().height()));
		for (int i = 1; i <= max_range; ++i) {
			const QRect rect(this->get_center_tile_pos() - QPoint(i, i), this->get_center_tile_pos() + QPoint(i, i));

			bool checked_on_map = false;

			rect::for_each_edge_point(rect, [this, &map_rect, &found_pos, &best_distance, &best_tile_pos, &checked_on_map](const QPoint &checked_pos) {
				if (!map_rect.contains(checked_pos)) {
					return;
				}

				checked_on_map = true;

				const metternich::province *tile_province = map::get()->get_tile_province(checked_pos);
				if (tile_province != this->province) {
					return;
				}

				const int64_t distance = point::square_distance_to(this->get_center_tile_pos(), checked_pos);
				if (distance < best_distance) {
					best_distance = distance;
					best_tile_pos = checked_pos;
					found_pos = true;
				}
			});

			if (found_pos) {
				break;
			}

			if (!checked_on_map) {
				break;
			}
		}

		if (!found_pos) {
			throw std::runtime_error(std::format("No position found for the center tile pos of province \"{}\".", this->province->get_identifier()));
		}

		this->center_tile_pos = best_tile_pos;
	}

	assert_throw(map::get()->get_tile(this->get_center_tile_pos())->get_province() == this->province);
}

void province_map_data::add_neighbor_province(const metternich::province *province)
{
	this->neighbor_provinces.push_back(province);

	if (this->province->is_water_zone()) {
		if (!province->is_water_zone()) {
			this->coastal_water = true;
		}
	} else {
		if (province->is_sea() || province->is_bay()) {
			this->coastal = true;
		}
	}
}

void province_map_data::add_tile(const QPoint &tile_pos)
{
	this->tile_indices.push_back(static_cast<uint32_t>(map::get()->get_pos_index(tile_pos)));
}

void province_map_data::add_tiles(const int start_x, const int end_x, const int y)
{
	const size_t tile_count = static_cast<size_t>(end_x - start_x + 1);
	const uint32_t start_index = static_cast<uint32_t>(map::get()->get_pos_index(start_x, y));

	const size_t old_size = this->tile_indices.size();
	this->tile_indices.resize(old_size + tile_count);

	//this will add the tile index range to the tile indices
	std::iota(this->tile_indices.begin() + old_size, this->tile_indices.end(), start_index);
}

void province_map_data::process_site_tile(const QPoint &tile_pos)
{
	const site *site = map::get()->get_tile_site(tile_pos);

	if (site != nullptr) {
		assert_throw(site->get_map_data()->is_on_map());

		if (site->get_map_data()->get_resource() != nullptr) {
			this->resource_tiles.push_back(tile_pos);
			++this->resource_counts[site->get_map_data()->get_resource()];
		}

		this->sites.push_back(site);

		if (site->is_holding()) {
			this->holding_sites.push_back(site);

			if (site->get_holding_type() != nullptr && site->get_holding_type()->is_domicile()) {
				this->domicile_holding_sites.push_back(site);
			}
		}
	}
}

void province_map_data::process_border_tile(const QPoint &tile_pos)
{
	if (this->get_territory_rect().isNull()) {
		this->territory_rect = QRect(tile_pos, QSize(1, 1));
	} else {
		if (tile_pos.x() < this->territory_rect.x()) {
			this->territory_rect.setX(tile_pos.x());
		} else if (tile_pos.x() > this->territory_rect.right()) {
			this->territory_rect.setRight(tile_pos.x());
		}
		if (tile_pos.y() < this->territory_rect.y()) {
			this->territory_rect.setY(tile_pos.y());
		} else if (tile_pos.y() > this->territory_rect.bottom()) {
			this->territory_rect.setBottom(tile_pos.y());
		}
	}
}

QVariantList province_map_data::get_sites_qvariant_list() const
{
	return container::to_qvariant_list(this->get_sites());
}

const QString &province_map_data::get_polygon_path() const
{
	return this->polygon_path;
}

void province_map_data::create_polygon_path()
{
	std::string polygon_path;

	for (const QPolygon &polygon : this->get_polygons()) {
		bool first = true;

		for (const QPoint &point : polygon) {
			if (first) {
				polygon_path += std::format("M {} {}", point.x() * province_defines::get()->get_province_map_tile_scale(), point.y() * province_defines::get()->get_province_map_tile_scale());
				first = false;
			} else {
				polygon_path += std::format(" L {} {}", point.x() * province_defines::get()->get_province_map_tile_scale(), point.y() * province_defines::get()->get_province_map_tile_scale());
			}
		}

		polygon_path += "z";
	}

	this->polygon_path = QString::fromStdString(polygon_path);
}

QVariantList province_map_data::get_polygon_paths_qvariant_list() const
{
	QVariantList polygon_paths;

	for (const QPolygon &polygon : this->get_polygons()) {
		std::string polygon_path;

		bool first = true;

		for (const QPoint &point : polygon) {
			if (first) {
				polygon_path += std::format("M {} {}", point.x() * province_defines::get()->get_province_map_tile_scale(), point.y() * province_defines::get()->get_province_map_tile_scale());
				first = false;
			} else {
				polygon_path += std::format(" L {} {}", point.x() * province_defines::get()->get_province_map_tile_scale(), point.y() * province_defines::get()->get_province_map_tile_scale());
			}
		}

		polygon_path += "z";

		polygon_paths.append(QString::fromStdString(polygon_path));
	}

	return polygon_paths;
}

QVariantList province_map_data::get_polygon_rects_qvariant_list() const
{
	std::vector<QRect> polygon_rects;

	for (const QPolygon &polygon : this->get_polygons()) {
		polygon_rects.push_back(polygon.boundingRect());
	}

	return container::to_qvariant_list(polygon_rects);
}

}

#include "moc_province_map_data.cpp"
