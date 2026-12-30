#include "metternich.h"

#include "map/map.h"

#include "database/database.h"
#include "database/defines.h"
#include "database/preferences.h"
#include "domain/domain.h"
#include "domain/domain_diplomacy.h"
#include "domain/domain_game_data.h"
#include "economy/resource.h"
#include "game/game.h"
#include "map/pathfinder.h"
#include "map/province.h"
#include "map/province_defines.h"
#include "map/province_game_data.h"
#include "map/province_map_data.h"
#include "map/route.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "map/site_map_data.h"
#include "map/site_type.h"
#include "map/terrain_type.h"
#include "map/tile.h"
#include "util/assert_util.h"
#include "util/centesimal_int.h"
#include "util/container_util.h"
#include "util/exception_util.h"
#include "util/image_xbrz_util.h"
#include "util/log_util.h"
#include "util/map_util.h"
#include "util/path_util.h"
#include "util/point_util.h"
#include "util/vector_util.h"
#include "util/vector_random_util.h"

namespace metternich {

map::map()
{
}

map::~map()
{
}

void map::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "diplomatic_map_tile_scale") {
		this->diplomatic_map_tile_scale = decimillesimal_int(value);
	} else if (key == "minimap_tile_scale") {
		this->minimap_tile_scale = decimillesimal_int(value);
	} else {
		throw std::runtime_error(std::format("Invalid map data property: \"{}\".", key));
	}
}

void map::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "size") {
		const QSize map_size = scope.to_size();
		this->set_size(map_size);
		this->create_tiles();
	} else if (tag == "tile_provinces") {
		int y = 0;
		scope.for_each_child([this, &y](const gsml_data &child_scope) {
			for (size_t x = 0; x < child_scope.get_values().size(); ++x) {
				const std::string &value = child_scope.get_values()[x];
				province *province = nullptr;
				if (value != "n") {
					const int map_province_index = std::stoi(value);
					province = this->get_provinces().at(map_province_index);
				}

				if (province != nullptr) {
					const QPoint tile_pos(static_cast<int>(x), y);
					this->set_tile_province(tile_pos, province);
				}
			}
			++y;
		});

		QCoro::waitFor(this->process_border_tiles());

		std::vector<QFuture<void>> futures;
		futures.reserve(this->get_provinces().size());
		for (const province *province : this->get_provinces()) {
			QFuture<void> future = QtConcurrent::run([province]() {
				province->get_map_data()->on_map_created();
			});
			futures.push_back(std::move(future));
		}
		for (QFuture<void> &future : futures) {
			future.waitForFinished();
		}

		this->pathfinder = std::make_unique<metternich::pathfinder>(this->provinces);

		this->initialize_diplomatic_map();
		this->initialize_province_map();
	} else {
		throw std::runtime_error(std::format("Invalid map data scope: \"{}\".", tag));
	}
}

gsml_data map::to_gsml_data() const
{
	gsml_data data("map");

	data.add_child("size", gsml_data::from_size(this->get_size()));
	data.add_property("diplomatic_map_tile_scale", this->get_diplomatic_map_tile_scale().to_string());
	data.add_property("minimap_tile_scale", this->get_minimap_tile_scale().to_string());

	std::map<const province *, size_t> map_province_indices;
	for (size_t i = 0; i < this->get_provinces().size(); ++i) {
		map_province_indices[this->get_provinces().at(i)] = i;
	}

	gsml_data tile_provinces_data("tile_provinces");
	for (int y = 0; y < this->get_height(); ++y) {
		gsml_data tile_provinces_row_data;
		for (int x = 0; x < this->get_width(); ++x) {
			const QPoint tile_pos(x, y);
			const tile *tile = this->get_tile(tile_pos);
			assert_throw(tile != nullptr);
			tile_provinces_row_data.add_value(tile->get_province() != nullptr ? std::to_string(map_province_indices.find(tile->get_province())->second) : "n");
		}
		tile_provinces_data.add_child(std::move(tile_provinces_row_data));
	}
	data.add_child(std::move(tile_provinces_data));

	return data;
}

void map::create_tiles()
{
	this->tiles = std::make_unique<std::vector<tile>>();

	assert_throw(!this->get_size().isNull());

	const size_t tile_quantity = static_cast<size_t>(this->get_width()) * static_cast<size_t>(this->get_height());
	assert_throw(tile_quantity > 0);
	const size_t last_tile_index = tile_quantity - 1;
	if (last_tile_index > std::numeric_limits<uint32_t>::max()) {
		throw std::runtime_error(std::format("The map has tiles with position indices up to {}, but only up to {} is supported.", last_tile_index, std::numeric_limits<uint32_t>::max()));
	}

	this->tiles->resize(tile_quantity, tile());
}

QCoro::Task<void> map::initialize(const bool province_post_processing_enabled, std::vector<QPoint> &&provinceless_tiles)
{
	if (province_post_processing_enabled) {
		//assign tiles without provinces to the most-adjacent province
		std::vector<QPoint> tiles_to_check = std::move(provinceless_tiles);
		vector::shuffle(tiles_to_check);

		this->do_province_post_processing(tiles_to_check, true);
		this->do_province_post_processing(std::move(tiles_to_check), false);
	}

	co_await this->process_border_tiles();

	std::vector<province *> provinces;
	for (province *province : province::get_all()) {
		if (province->get_map_data()->is_on_map()) {
			provinces.push_back(province);
		}
	}

	std::vector<const site *> sites;
	for (const site *site : site::get_all()) {
		if (site->get_map_data()->is_on_map()) {
			sites.push_back(site);
		}
	}

	this->provinces = std::move(provinces);
	this->sites = std::move(sites);

	std::vector<QFuture<void>> futures;
	futures.reserve(this->get_provinces().size());
	for (const province *province : this->get_provinces()) {
		QFuture<void> future = QtConcurrent::run([province]() {
			province->get_map_data()->on_map_created();
		});
		futures.push_back(std::move(future));
	}
	for (QFuture<void> &future : futures) {
		co_await future;
	}

	this->pathfinder = std::make_unique<metternich::pathfinder>(this->provinces);

	this->initialize_diplomatic_map();
	this->initialize_province_map();

	emit provinces_changed();
	emit sites_changed();
}

void map::do_province_post_processing(std::vector<QPoint> tiles_to_check, const bool only_water_zones)
{
	std::vector<bool> queued_tile_indices(static_cast<size_t>(this->get_width()) * static_cast<size_t>(this->get_height()), false);
	for (const QPoint &tile_pos : tiles_to_check) {
		queued_tile_indices[this->get_pos_index(tile_pos)] = true;
	}

	//assign tiles without provinces to the most-adjacent province
	while (!tiles_to_check.empty()) {
		std::vector<QPoint> new_tiles_to_check;

		for (const QPoint &tile_pos : tiles_to_check) {
			try {
				const tile *tile = this->get_tile(tile_pos);
				if (tile->get_province() != nullptr) {
					continue;
				}

				//already processing, remove from queued status
				queued_tile_indices[this->get_pos_index(tile_pos)] = false;

				//use an array for the adjacent province counts, for the sake of performance
				//limited to 4 entries since that is the maximum cardinally adjacent tiles that a tile can have
				std::array<std::pair<province *, int>, 4> adjacent_province_counts{};
				size_t total_count = 0;

				std::vector<QPoint> adjacent_without_province;

				point::for_each_cardinally_adjacent(tile_pos, [this, tile, &adjacent_province_counts, &adjacent_without_province, only_water_zones, &queued_tile_indices, &total_count](const QPoint &adjacent_pos) {
					if (!this->contains(adjacent_pos)) {
						return;
					}

					const size_t adjacent_index = this->get_pos_index(adjacent_pos);
					const metternich::tile *adjacent_tile = this->get_tile(adjacent_index);

					if (adjacent_tile->get_province() == nullptr) {
						if (!queued_tile_indices[adjacent_index]) {
							adjacent_without_province.push_back(adjacent_pos);
						}
						return;
					}

					if (only_water_zones && !adjacent_tile->get_province()->is_water_zone()) {
						return;
					}

					for (auto &[count_province, count] : adjacent_province_counts) {
						if (count_province == adjacent_tile->get_province()) {
							++count;
							++total_count;
							break;
						} else if (count_province == nullptr) {
							//if we reached a null count province, then that means this province doesn't have a count yet
							count_province = adjacent_tile->get_province();
							++count;
							++total_count;
							break;
						}
					}
				});

				std::vector<province *> weighted_provinces;
				weighted_provinces.reserve(total_count);

				for (const auto &[province, province_count] : adjacent_province_counts) {
					if (province == nullptr) {
						break;
					}

					for (int i = 0; i < province_count; ++i) {
						weighted_provinces.push_back(province);
					}
				}

				if (!weighted_provinces.empty()) {
					this->set_tile_province(tile_pos, vector::get_random(weighted_provinces));
					for (const QPoint &adjacent_pos : adjacent_without_province) {
						const size_t adjacent_index = this->get_pos_index(adjacent_pos);
						queued_tile_indices[adjacent_index] = true;
					}
					vector::merge(new_tiles_to_check, std::move(adjacent_without_province));
				}
			} catch (...) {
				exception::report(std::current_exception());
			}
		}

		tiles_to_check = std::move(new_tiles_to_check);
		vector::shuffle(tiles_to_check);
	}
}

QCoro::Task<void> map::process_border_tiles()
{
	std::vector<QFuture<void>> futures;

	for (const province *province : province::get_all()) {
		province_map_data *province_map_data = province->get_map_data();
		if (!province_map_data->is_on_map()) {
			continue;
		}

		const tile::province_index_type province_index = static_cast<tile::province_index_type>(province->get_index());

		QFuture<void> future = QtConcurrent::run([this, province_index, province_map_data]() {
			const int map_width = this->get_width();
			const int map_height = this->get_height();
			const std::span<const tile> tiles = *this->tiles;
			tile::province_index_type previous_adjacent_province_index = tile::no_province_index;

			for (const uint32_t tile_index : province_map_data->get_tile_indices()) {
				const int x = static_cast<int>(tile_index % map_width);
				const int y = static_cast<int>(tile_index / map_width);
				bool is_border_tile = false;

				for (int x_offset = -1; x_offset <= 1; ++x_offset) {
					const int adjacent_x = x + x_offset;

					if (adjacent_x < 0 || adjacent_x >= map_width) {
						is_border_tile = true;
						continue;
					}

					for (int y_offset = -1; y_offset <= 1; ++y_offset) {
						if (x_offset == 0 && y_offset == 0) {
							continue;
						}

						const int adjacent_y = y + y_offset;

						if (adjacent_y < 0 || adjacent_y >= map_height) {
							is_border_tile = true;
							continue;
						}

						const int64_t adjacent_index = static_cast<int64_t>(tile_index) + static_cast<int64_t>(y_offset) * map_width + x_offset;
						const metternich::tile &adjacent_tile = tiles[adjacent_index];
						const tile::province_index_type adjacent_province_index = adjacent_tile.get_province_index();

						if (adjacent_province_index == province_index) {
							continue;
						}

						is_border_tile = true;

						if (adjacent_province_index == tile::no_province_index || adjacent_province_index == previous_adjacent_province_index) {
							continue;
						}

						previous_adjacent_province_index = adjacent_province_index;

						const metternich::province *adjacent_province = province::get_all()[adjacent_province_index];

						if (!vector::contains(province_map_data->get_neighbor_provinces(), adjacent_province)) {
							province_map_data->add_neighbor_province(adjacent_province);
						}
					}
				}

				if (is_border_tile) {
					province_map_data->process_border_tile(QPoint(x, y));
				}
			}
		});

		futures.push_back(std::move(future));
	}

	for (QFuture<void> &future : futures) {
		co_await future;
	}
}

void map::clear()
{
	for (province *province : province::get_all()) {
		province->reset_map_data();
	}

	for (site *site : site::get_all()) {
		site->reset_map_data();
	}

	for (route *route : route::get_all()) {
		route->reset_game_data();
	}

	this->provinces.clear();
	this->sites.clear();
	this->tile_sites.clear();
	this->tiles.reset();
	this->pathfinder.reset();
	this->ocean_diplomatic_map_image = QImage();
	this->empty_diplomatic_map_image = QImage();
	this->empty_terrain_diplomatic_map_image = QImage();
}

int map::get_map_block_grid_width() const
{
	return this->get_width() / defines::get()->get_map_block_size().width();
}

int map::get_map_block_grid_height() const
{
	return this->get_height() / defines::get()->get_map_block_size().height();
}

tile *map::get_tile(const size_t index) const
{
	return &(*this->tiles)[index];
}

tile *map::get_tile(const int x, const int y) const
{
	const size_t index = this->get_pos_index(x, y);
	return this->get_tile(index);
}

tile *map::get_tile(const QPoint &pos) const
{
	const size_t index = this->get_pos_index(pos);
	return this->get_tile(index);
}

const metternich::province *map::get_tile_province(const QPoint &tile_pos) const
{
	if (!this->contains(tile_pos)) {
		log::log_error(std::format("Tried to get province for invalid tile pos: {}", point::to_string(tile_pos)));
		return nullptr;
	}

	const tile *tile = this->get_tile(tile_pos);
	if (tile == nullptr) {
		return nullptr;
	}

	return tile->get_province();
}

void map::set_tile_province(const QPoint &tile_pos, province *province)
{
	assert_throw(province != nullptr);

	tile *tile = this->get_tile(tile_pos);
	tile->set_province(province);
	province->get_map_data()->add_tile(tile_pos);
}

const site *map::get_tile_site(const size_t index) const
{
	return archimedes::map::get_or_default(this->tile_sites, index);
}

const site *map::get_tile_site(const QPoint &tile_pos) const
{
	assert_throw(this->contains(tile_pos));

	const size_t index = this->get_pos_index(tile_pos);
	return this->get_tile_site(index);
}

void map::set_site_position(const site *site, const QPoint &pos)
{
	const size_t index = this->get_pos_index(pos);
	this->tile_sites[index] = site;
}

void map::set_tile_site(const QPoint &tile_pos, const site *site)
{
	tile *tile = this->get_tile(tile_pos);

	if (site->get_province() != nullptr && site->get_province() != tile->get_province() && site->get_province()->get_map_data()->is_on_map()) {
		throw std::runtime_error(std::format("Site \"{}\" was not placed within its province.", site->get_identifier()));
	}

	switch (site->get_type()) {
		case site_type::holding:
		case site_type::habitable_world:
			if (tile->get_province() == nullptr || (site->get_province() != nullptr && tile->get_province() != site->get_province())) {
				throw std::runtime_error(std::format("Holding \"{}\" {} was not placed within its province.", site->get_identifier(), point::to_string(tile_pos)));
			}
			break;
		case site_type::resource:
			if (site->get_map_data()->get_resource() == nullptr) {
				throw std::runtime_error(std::format("Resource site \"{}\" {} has no resource.", site->get_identifier(), point::to_string(tile_pos)));
				break;
			}
			break;
		default:
			break;
	}

	if (site->get_map_data()->get_resource() != nullptr) {
		if (site->get_map_data()->get_resource()->is_near_water() && site->get_map_data()->get_province() != nullptr && !site->get_map_data()->get_province()->get_map_data()->is_near_water()) {
			log::log_error(std::format("Site \"{}\" {} has near water resource \"{}\", but is not near water.", site->get_identifier(), point::to_string(tile_pos), site->get_map_data()->get_resource()->get_identifier()));
		}

		if (site->get_map_data()->get_resource()->is_coastal() && site->get_map_data()->get_province() != nullptr && !site->get_map_data()->get_province()->get_map_data()->is_coastal()) {
			log::log_error(std::format("Site \"{}\" {} has coastal resource \"{}\", but is not coastal.", site->get_identifier(), point::to_string(tile_pos), site->get_map_data()->get_resource()->get_identifier()));
		}

		if (!vector::contains(site->get_map_data()->get_resource()->get_terrain_types(), site->get_map_data()->get_province()->get_map_data()->get_terrain())) {
			log::log_error(std::format("Site \"{}\" {} has resource \"{}\", which doesn't match its \"{}\" terrain type.", site->get_identifier(), point::to_string(tile_pos), site->get_map_data()->get_resource()->get_identifier(), site->get_map_data()->get_province()->get_map_data()->get_terrain()->get_identifier()));
		}
	}

	site->get_map_data()->set_tile_pos(tile_pos);

	assert_throw(site->get_map_data()->get_province() != nullptr);
	site->get_map_data()->get_province()->get_map_data()->process_site_tile(tile_pos);
}

QCoro::Task<void> map::set_tile_resource_discovered(const QPoint &tile_pos, const bool discovered)
{
	const site *site = this->get_tile_site(tile_pos);
	assert_throw(site != nullptr);

	if (discovered == site->get_game_data()->is_resource_discovered()) {
		co_return;
	}

	const resource *resource = site->get_game_data()->get_resource();
	assert_throw(resource != nullptr);
	site->get_game_data()->set_resource_discovered(discovered);

	emit tile_resource_changed(tile_pos);
}

bool map::is_tile_near_celestial_body(const QPoint &tile_pos) const
{
	bool result = false;

	point::for_each_adjacent_until(tile_pos, [this, &result](const QPoint &adjacent_pos) {
		if (!this->contains(adjacent_pos)) {
			return false;
		}

		const metternich::site *adjacent_site = this->get_tile_site(adjacent_pos);

		if (adjacent_site != nullptr && adjacent_site->is_celestial_body()) {
			result = true;
			return true;
		}

		return false;
	});

	return result;
}

bool map::is_tile_on_province_border(const QPoint &tile_pos) const
{
	const tile *tile = this->get_tile(tile_pos);
	const province *tile_province = tile->get_province();

	bool result = false;

	point::for_each_adjacent_until(tile_pos, [this, tile_province, &result](const QPoint &adjacent_pos) {
		if (!this->contains(adjacent_pos)) {
			return false;
		}

		const metternich::tile *adjacent_tile = this->get_tile(adjacent_pos);
		const province *adjacent_province = adjacent_tile->get_province();

		if (adjacent_province != tile_province) {
			result = true;
			return true;
		}

		return false;
	});

	return result;
}

bool map::is_tile_on_province_border_with(const QPoint &tile_pos, const province *other_province) const
{
	bool result = false;

	point::for_each_adjacent_until(tile_pos, [this, other_province, &result](const QPoint &adjacent_pos) {
		if (!this->contains(adjacent_pos)) {
			return false;
		}

		const metternich::tile *adjacent_tile = this->get_tile(adjacent_pos);
		const province *adjacent_province = adjacent_tile->get_province();

		if (adjacent_province == other_province) {
			result = true;
			return true;
		}

		return false;
	});

	return result;
}

QVariantList map::get_provinces_qvariant_list() const
{
	return container::to_qvariant_list(this->get_provinces());
}

QVariantList map::get_sites_qvariant_list() const
{
	return container::to_qvariant_list(this->get_sites());
}

void map::initialize_diplomatic_map()
{
	const decimillesimal_int &tile_scale = this->get_diplomatic_map_tile_scale();
	const QSize image_size = this->get_size() * tile_scale;

	if (image_size != this->diplomatic_map_image_size) {
		this->diplomatic_map_image_size = image_size;
		emit diplomatic_map_image_size_changed();
	}
}

void map::initialize_province_map()
{
	const int tile_scale = province_defines::get()->get_province_map_tile_scale();
	const QSize image_size = this->get_size() * tile_scale;
	if (image_size != this->province_map_image_size) {
		this->province_map_image_size = image_size;
		emit province_map_image_size_changed();
	}
}

QCoro::Task<void> map::create_ocean_diplomatic_map_image()
{
	const decimillesimal_int &tile_scale = this->get_diplomatic_map_tile_scale();
	QSize image_size;
	if (tile_scale < 1) {
		image_size = this->get_size() * tile_scale;
	} else {
		image_size = this->get_size();
	}

	this->ocean_diplomatic_map_image = QImage(image_size, QImage::Format_ARGB32);
	this->ocean_diplomatic_map_image.fill(Qt::transparent);

	const QColor &color = defines::get()->get_ocean_color();
	const QRgb color_rgba = color.rgba();

	for (int y = 0; y < image_size.height(); ++y) {
		QRgb *image_data_line = reinterpret_cast<QRgb *>(this->ocean_diplomatic_map_image.scanLine(y));

		for (int x = 0; x < image_size.width(); ++x) {
			const QPoint pixel_pos = QPoint(x, y);
			const QPoint tile_pos = tile_scale < 1 ? pixel_pos / tile_scale : pixel_pos;
			const tile *tile = this->get_tile(tile_pos);
			const province *tile_province = tile->get_province();

			if (tile_province == nullptr) {
				continue;
			}

			if (!tile_province->is_water_zone()) {
				continue;
			}

			image_data_line[x] = color_rgba;
		}
	}

	if (tile_scale > 1) {
		QImage scaled_ocean_diplomatic_map_image;

		co_await QtConcurrent::run([this, tile_scale, &scaled_ocean_diplomatic_map_image]() {
			scaled_ocean_diplomatic_map_image = image::scale_xbrz(this->ocean_diplomatic_map_image, centesimal_int(tile_scale));
		});

		this->ocean_diplomatic_map_image = std::move(scaled_ocean_diplomatic_map_image);
	}

	assert_throw(this->ocean_diplomatic_map_image.format() == QImage::Format_ARGB32);

	std::vector<QPoint> border_pixels;

	const int image_width = this->ocean_diplomatic_map_image.width();
	const int image_height = this->ocean_diplomatic_map_image.height();

	for (int y = 0; y < image_height; ++y) {
		const QRgb *image_data_line = reinterpret_cast<const QRgb *>(this->ocean_diplomatic_map_image.constScanLine(y));
		const QRgb *previous_image_data_line = y > 0 ? reinterpret_cast<const QRgb *>(this->ocean_diplomatic_map_image.constScanLine(y - 1)) : nullptr;

		for (int x = 0; x < image_width; ++x) {
			const int alpha = qAlpha(image_data_line[x]);
			if (alpha == 0) {
				continue;
			}

			if (
				//whether the pixel is on the edge of the map
				x == 0 || y == 0 || x == image_width - 1 || y == image_height - 1
				//whether the pixel has a blended color
				|| alpha != 255
				//whether the pixel is a north border pixel
				|| qAlpha(previous_image_data_line[x]) == 0
				//whether the pixel is an east border pixel
				|| qAlpha(image_data_line[x + 1]) == 0
			) {
				border_pixels.emplace_back(x, y);
			}
		}
	}

	const QColor &border_pixel_color = defines::get()->get_country_border_color();

	for (const QPoint &border_pixel_pos : border_pixels) {
		this->ocean_diplomatic_map_image.setPixelColor(border_pixel_pos, border_pixel_color);
	}
}

QCoro::Task<void> map::create_empty_diplomatic_map_image()
{
	const decimillesimal_int &tile_scale = this->get_diplomatic_map_tile_scale();
	QSize image_size;
	if (tile_scale < 1) {
		image_size = this->get_size() * tile_scale;
	} else {
		image_size = this->get_size();
	}

	this->empty_diplomatic_map_image = QImage(image_size, QImage::Format_ARGB32);
	this->empty_diplomatic_map_image.fill(Qt::transparent);

	const QColor &color = defines::get()->get_map_blank_color();
	const QRgb color_rgba = color.rgba();

	for (int y = 0; y < image_size.height(); ++y) {
		QRgb *image_data_line = reinterpret_cast<QRgb *>(this->empty_diplomatic_map_image.scanLine(y));

		for (int x = 0; x < image_size.width(); ++x) {
			const QPoint pixel_pos = QPoint(x, y);
			const QPoint tile_pos = tile_scale < 1 ? pixel_pos / tile_scale : pixel_pos;
			const tile *tile = this->get_tile(tile_pos);
			const province *tile_province = tile->get_province();

			if (tile_province == nullptr) {
				continue;
			}

			if (tile_province->is_water_zone() || tile->get_owner() != nullptr) {
				continue;
			}

			image_data_line[x] = color_rgba;
		}
	}

	if (tile_scale > 1) {
		QImage scaled_empty_diplomatic_map_image;

		co_await QtConcurrent::run([this, tile_scale, &scaled_empty_diplomatic_map_image]() {
			scaled_empty_diplomatic_map_image = image::scale_xbrz(this->empty_diplomatic_map_image, centesimal_int(tile_scale));
		});

		this->empty_diplomatic_map_image = std::move(scaled_empty_diplomatic_map_image);
	}

	assert_throw(this->empty_diplomatic_map_image.format() == QImage::Format_ARGB32);

	std::vector<QPoint> border_pixels;

	const QRect image_rect = this->empty_diplomatic_map_image.rect();

	for (int y = 0; y < image_rect.height(); ++y) {
		const QRgb *image_data_line = reinterpret_cast<const QRgb *>(this->empty_diplomatic_map_image.constScanLine(y));
		const QRgb *previous_image_data_line = y > 0 ? reinterpret_cast<const QRgb *>(this->empty_diplomatic_map_image.constScanLine(y - 1)) : nullptr;

		for (int x = 0; x < image_rect.width(); ++x) {
			const int alpha = qAlpha(image_data_line[x]);
			if (alpha == 0) {
				continue;
			}

			if (
				//whether the pixel is on the edge of the map
				x == 0 || y == 0 || x == image_rect.width() - 1 || y == image_rect.height() - 1
				//whether the pixel has a blended color
				|| alpha != 255
				//whether the pixel is a north border pixel
				|| qAlpha(previous_image_data_line[x]) == 0
				//whether the pixel is an east border pixel
				|| qAlpha(image_data_line[x + 1]) == 0
			) {
				border_pixels.emplace_back(x, y);
			}
		}
	}

	const QColor &border_pixel_color = defines::get()->get_country_border_color();

	for (const QPoint &border_pixel_pos : border_pixels) {
		this->empty_diplomatic_map_image.setPixelColor(border_pixel_pos, border_pixel_color);
	}
}

QCoro::Task<void> map::create_empty_terrain_diplomatic_map_image()
{
	const decimillesimal_int &tile_scale = this->get_diplomatic_map_tile_scale();
	QSize image_size;
	if (tile_scale < 1) {
		image_size = this->get_size() * tile_scale;
	} else {
		image_size = this->get_size();
	}

	this->empty_terrain_diplomatic_map_image = QImage(image_size, QImage::Format_ARGB32);
	this->empty_terrain_diplomatic_map_image.fill(Qt::transparent);

	for (int y = 0; y < image_size.height(); ++y) {
		QRgb *image_data_line = reinterpret_cast<QRgb *>(this->empty_terrain_diplomatic_map_image.scanLine(y));

		for (int x = 0; x < image_size.width(); ++x) {
			const QPoint pixel_pos = QPoint(x, y);
			const QPoint tile_pos = tile_scale < 1 ? pixel_pos / tile_scale : pixel_pos;
			const tile *tile = this->get_tile(tile_pos);
			const province *tile_province = tile->get_province();

			if (tile_province == nullptr) {
				continue;
			}

			if (tile->get_owner() != nullptr) {
				continue;
			}

			const QColor &color = tile_province->get_map_data()->get_terrain()->get_color();
			const QRgb color_rgba = color.rgba();
			image_data_line[x] = color_rgba;
		}
	}

	if (tile_scale > 1) {
		QImage scaled_empty_terrain_diplomatic_map_image;

		co_await QtConcurrent::run([this, tile_scale, &scaled_empty_terrain_diplomatic_map_image]() {
			scaled_empty_terrain_diplomatic_map_image = image::scale_xbrz(this->empty_terrain_diplomatic_map_image, centesimal_int(tile_scale));
		});

		this->empty_terrain_diplomatic_map_image = std::move(scaled_empty_terrain_diplomatic_map_image);
	}

	assert_throw(this->empty_terrain_diplomatic_map_image.format() == QImage::Format_ARGB32);

	std::vector<QPoint> border_pixels;

	const QRect image_rect = this->empty_terrain_diplomatic_map_image.rect();

	for (int y = 0; y < image_rect.height(); ++y) {
		const QRgb *image_data_line = reinterpret_cast<const QRgb *>(this->empty_terrain_diplomatic_map_image.constScanLine(y));
		const QRgb *previous_image_data_line = y > 0 ? reinterpret_cast<const QRgb *>(this->empty_terrain_diplomatic_map_image.constScanLine(y - 1)) : nullptr;

		for (int x = 0; x < image_rect.width(); ++x) {
			const int alpha = qAlpha(image_data_line[x]);
			if (alpha == 0) {
				continue;
			}

			if (
				//whether the pixel is on the edge of the map
				x == 0 || y == 0 || x == image_rect.width() - 1 || y == image_rect.height() - 1
				//whether the pixel has a blended color
				|| alpha != 255
				//whether the pixel is a north border pixel
				|| qAlpha(previous_image_data_line[x]) == 0
				//whether the pixel is an east border pixel
				|| qAlpha(image_data_line[x + 1]) == 0
			) {
				border_pixels.emplace_back(x, y);
			}
		}
	}

	const QColor &border_pixel_color = defines::get()->get_country_border_color();

	for (const QPoint &border_pixel_pos : border_pixels) {
		this->empty_terrain_diplomatic_map_image.setPixelColor(border_pixel_pos, border_pixel_color);
	}
}

void map::create_minimap_image()
{
	this->minimap_image = QImage(this->get_size() * this->get_minimap_tile_scale(), QImage::Format_ARGB32);
	this->minimap_image.fill(Qt::transparent);

	this->update_minimap_rect(QRect(QPoint(0, 0), this->get_size()));
}

void map::update_minimap_rect(const QRect &tile_rect)
{
	static const decimillesimal_int &minimap_tile_scale = this->get_minimap_tile_scale();

	const int start_x = (tile_rect.x() * minimap_tile_scale).to_int();
	const int start_y = (tile_rect.y() * minimap_tile_scale).to_int();

	const QSize minimap_size = this->minimap_image.size();
	const int end_x = std::min(minimap_size.width() - 1, (tile_rect.right() * minimap_tile_scale).to_int());
	const int end_y = std::min(minimap_size.height() - 1, (tile_rect.bottom() * minimap_tile_scale).to_int());

	const int tiles_per_pixel = (decimillesimal_int(1) / minimap_tile_scale).to_int();

	std::vector<std::optional<QRgb>> province_colors;
	province_colors.resize(province::get_all().size());

	std::vector<std::pair<QRgb, int>> pixel_color_counts;

	for (int y = start_y; y <= end_y; ++y) {
		QRgb *image_data_line = reinterpret_cast<QRgb *>(this->minimap_image.scanLine(y));

		for (int x = start_x; x <= end_x; ++x) {
			const QPoint pixel_pos(x, y);
			const QPoint base_tile_pos = pixel_pos * tiles_per_pixel;

			pixel_color_counts.clear();

			for (int y_offset = 0; y_offset < tiles_per_pixel; ++y_offset) {
				for (int x_offset = 0; x_offset < tiles_per_pixel; ++x_offset) {
					const QPoint tile_pos = base_tile_pos + QPoint(x_offset, y_offset);
					const tile *tile = this->get_tile(tile_pos);
					const size_t tile_province_index = tile->get_province_index();

					std::optional<QRgb> &province_color_rgba = province_colors[tile_province_index];
					if (!province_color_rgba.has_value()) {
						province_color_rgba = province::get_all()[tile_province_index]->get_game_data()->get_minimap_color().rgba();
					}

					const QRgb color_rgba = province_color_rgba.value();

					bool found_color = false;
					for (auto &[other_color_rgba, count] : pixel_color_counts) {
						if (color_rgba == other_color_rgba) {
							++count;
							found_color = true;
							break;
						}
					}
					if (!found_color) {
						pixel_color_counts.emplace_back(color_rgba, 1);
					}
				}
			}

			QRgb best_color_rgba{};
			int best_count = 0;
			for (const auto &[color_rgba, count] : pixel_color_counts) {
				if (count > best_count) {
					best_color_rgba = color_rgba;
					best_count = count;
				}
			}

			image_data_line[x] = best_color_rgba;
		}
	}
}

void map::check_potential_text_rect(const QRect &rect, const QPoint &territory_centroid, const QSize &label_size, QRect &best_rect, int64_t &best_score, int64_t &best_centroid_distance) const
{
	const int64_t label_width = label_size.width();
	const int64_t label_height = label_size.height();

	const int64_t fit_score = std::min(static_cast<int64_t>(rect.width()) * label_height, static_cast<int64_t>(rect.height()) * label_width);

	const int64_t comfortable_score = label_width * label_height * 150 / 100;
	const int64_t score = std::min(fit_score, comfortable_score);

	if (score < best_score) {
		return;
	}

	const int placed_width = std::min(rect.width(), label_size.width());
	const int placed_height = std::min(rect.height(), label_size.height());

	static constexpr int extra_clearance = 4;
	const int clearance_x = std::min((rect.width() - placed_width) / 2, extra_clearance);
	const int clearance_y = std::min((rect.height() - placed_height) / 2, extra_clearance);
	const QRect placement_area = rect.adjusted(clearance_x, clearance_y, -clearance_x, -clearance_y);

	const int placed_left = std::clamp(territory_centroid.x() - placed_width / 2, placement_area.left(), placement_area.right() - placed_width + 1);
	const int placed_top = std::clamp(territory_centroid.y() - placed_height / 2, placement_area.top(), placement_area.bottom() - placed_height + 1);
	const QRect placed_rect(placed_left, placed_top, placed_width, placed_height);

	const int64_t centroid_distance = point::square_distance_to(placed_rect.center(), territory_centroid);

	if (score > best_score || (score == best_score && centroid_distance < best_centroid_distance)) {
		best_score = score;
		best_centroid_distance = centroid_distance;
		best_rect = placed_rect;
	}
}

QRect map::calculate_text_rect(const QRect &territory_rect, const QPoint &territory_centroid, const QString &label, const province *province, const std::function<bool(const QPoint &)> &is_tile_usable_function) const
{
	QRect best_rect;
	int64_t best_score = -1;
	int64_t best_centroid_distance = std::numeric_limits<int64_t>::max();

	const int territory_tile_width = territory_rect.width();

	std::vector<int> heights(territory_tile_width, 0);
	std::vector<int> column_index_stack;
	column_index_stack.reserve(territory_tile_width + 1);

	const int font_pixel_size = province != nullptr ? 8 : 12;
	const int text_line_pixel_height = province != nullptr ? 10 : 15;
	const int letter_width_percent = province != nullptr ? 60 : 70; //domain labels need a bigger margin
	QSize label_tile_size = QSize(static_cast<int>(label.size()) * font_pixel_size * letter_width_percent / 100, text_line_pixel_height);
	if (province != nullptr) {
		static constexpr int label_icon_row_pixel_height = 8 + 2;
		label_tile_size.setHeight(label_tile_size.height() + label_icon_row_pixel_height);

		label_tile_size /= province_defines::get()->get_province_map_tile_scale();
	} else {
		label_tile_size /= this->get_diplomatic_map_tile_scale();
	}

	std::vector<bool> site_tiles;

	if (province != nullptr) {
		static constexpr int site_icon_area_pixel_size = 8 + 2;
		const int tile_scale = province_defines::get()->get_province_map_tile_scale();
		const int site_icon_tile_radius = (site_icon_area_pixel_size / 2 + tile_scale - 1) / tile_scale;
		label_tile_size += QSize(2 * site_icon_tile_radius, 2 * site_icon_tile_radius);

		site_tiles.resize(static_cast<size_t>(territory_rect.width()) * static_cast<size_t>(territory_rect.height()), false);
		for (const site *site : province->get_map_data()->get_sites()) {
			const QPoint &site_pos = site->get_map_data()->get_tile_pos();
			if (territory_rect.contains(site_pos)) {
				const QPoint relative_site_pos = site_pos - territory_rect.topLeft();
				site_tiles[point::to_index(relative_site_pos, territory_rect.width())] = true;
			}
		}
	}

	for (int y = territory_rect.top(); y <= territory_rect.bottom(); ++y) {
		for (int i = 0; i < territory_tile_width; ++i) {
			const int x = territory_rect.left() + i;
			const QPoint tile_pos(x, y);
			const QPoint relative_tile_pos = tile_pos - territory_rect.topLeft();

			const bool tile_usable = is_tile_usable_function(tile_pos) && (province == nullptr || !site_tiles[point::to_index(relative_tile_pos, territory_rect.width())]);

			heights[i] = tile_usable ? heights[i] + 1 : 0;
		}

		column_index_stack.clear();

		for (int i = 0; i <= territory_tile_width; ++i) {
			const int current_height = i < territory_tile_width ? heights[i] : 0;

			while (!column_index_stack.empty() && heights[column_index_stack.back()] >= current_height) {
				const int rect_height = heights[column_index_stack.back()];
				column_index_stack.pop_back();

				if (rect_height == 0) {
					continue;
				}

				const int left = column_index_stack.empty() ? 0 : column_index_stack.back() + 1;
				const int rect_width = i - left;

				const QRect rect(territory_rect.left() + left, y - rect_height + 1, rect_width, rect_height);
				this->check_potential_text_rect(rect, territory_centroid, label_tile_size, best_rect, best_score, best_centroid_distance);
			}

			column_index_stack.push_back(i);
		}
	}

	return best_rect;
}

void map::save_screenshot() const
{
	database::ensure_path_exists(database::get_documents_screenshots_path());

	std::string filename = "screenshot_0.png";
	std::filesystem::path filepath = database::get_documents_screenshots_path() / filename;

	int index = 0;
	while (std::filesystem::exists(filepath)) {
		++index;
		filename = std::format("screenshot_{}.png", index);
		filepath = database::get_documents_screenshots_path() / filename;
	}

	QImage image = this->get_minimap_image();

	image = image::scale_xbrz(image, preferences::get()->get_scale_factor());

	image.save(path::to_qstring(filepath));
}

}

#include "moc_map.cpp"
