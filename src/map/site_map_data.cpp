#include "metternich.h"

#include "map/site_map_data.h"

#include "database/gsml_data.h"
#include "economy/resource.h"
#include "map/map.h"
#include "map/province.h"
#include "map/province_map_data.h"
#include "map/site.h"
#include "map/terrain_type.h"
#include "map/tile.h"
#include "util/assert_util.h"

namespace metternich {

site_map_data::site_map_data(const metternich::site *site)
	: site(site)
{
	if (site->get_terrain_type() != nullptr) {
		this->terrain = site->get_terrain_type();
	}

	if (site->get_resource() != nullptr && site->get_resource()->is_enabled()) {
		this->set_resource(site->get_resource());
	}
}

void site_map_data::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "terrain") {
		this->terrain = terrain_type::get(value);
	} else if (key == "resource") {
		this->resource = resource::get(value);
	} else {
		throw std::runtime_error(std::format("Invalid site map data property: \"{}\".", key));
	}
}

void site_map_data::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "tile_pos") {
		const QPoint tile_pos = scope.to_point();
		this->site->get_map_data()->set_tile_pos(tile_pos);
	} else {
		throw std::runtime_error(std::format("Invalid site map data scope: \"{}\".", tag));
	}
}

gsml_data site_map_data::to_gsml_data() const
{
	gsml_data data;

	assert_throw(this->is_on_map());
	data.add_child("tile_pos", gsml_data::from_point(this->get_tile_pos()));

	if (this->terrain != nullptr) {
		data.add_property("terrain", this->terrain->get_identifier());
	}

	if (this->resource != nullptr) {
		data.add_property("resource", this->resource->get_identifier());
	}

	return data;
}

void site_map_data::set_tile_pos(const QPoint &tile_pos)
{
	//the tile position of the site should be set only once
	assert_throw(tile_pos != this->get_tile_pos());
	assert_throw(this->get_tile_pos() == QPoint(-1, -1));
	assert_throw(tile_pos.x() >= 0);
	assert_throw(tile_pos.y() >= 0);

	this->tile_pos = tile_pos;

	map::get()->set_site_position(this->site, tile_pos);

	emit tile_pos_changed();
}

tile *site_map_data::get_tile() const
{
	if (this->get_tile_pos() != QPoint(-1, -1)) {
		return map::get()->get_tile(this->get_tile_pos());
	}

	return nullptr;
}

void site_map_data::set_resource(const metternich::resource *resource)
{
	assert_throw(resource->is_enabled());

	this->resource = resource;
}

const province *site_map_data::get_province() const
{
	const tile *tile = this->get_tile();
	if (tile != nullptr) {
		return tile->get_province();
	}

	return nullptr;
}

bool site_map_data::is_coastal() const
{
	if (!this->is_on_map()) {
		return false;
	}

	return this->get_province()->get_map_data()->is_coastal();
}

bool site_map_data::has_river() const
{
	if (!this->is_on_map()) {
		return false;
	}

	return this->get_province()->get_map_data()->has_river();
}

bool site_map_data::is_near_water() const
{
	return this->has_river() || this->is_coastal();
}

}

#include "moc_site_map_data.cpp"
