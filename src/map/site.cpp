#include "metternich.h"

#include "map/site.h"

#include "culture/cultural_group.h"
#include "culture/culture.h"
#include "database/database.h"
#include "database/gsml_data.h"
#include "database/gsml_property.h"
#include "domain/domain.h"
#include "domain/government_type.h"
#include "economy/resource.h"
#include "infrastructure/building_class.h"
#include "infrastructure/building_type.h"
#include "infrastructure/holding_type.h"
#include "map/province.h"
#include "map/province_history.h"
#include "map/region.h"
#include "map/site_feature.h"
#include "map/site_game_data.h"
#include "map/site_history.h"
#include "map/site_map_data.h"
#include "map/site_type.h"
#include "map/terrain_type.h"
#include "map/world.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/log_util.h"
#include "util/vector_util.h"

namespace metternich {

const std::set<std::string> site::database_dependencies = {
	//so that holding type tiers are present
	holding_type::class_identifier
};

site::site(const std::string &identifier)
	: named_data_entry(identifier), type(site_type::none)
{
	this->reset_map_data();
}

site::~site()
{
}

void site::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "terrain_types") {
		scope.to_vector(this->terrain_types);
	} else if (tag == "cultural_names") {
		scope.for_each_property([this](const gsml_property &property) {
			const culture_base *culture = cultural_group::try_get(property.get_key());
			if (culture == nullptr) {
				culture = culture::get(property.get_key());
			}
			this->cultural_names[culture] = property.get_value();
		});
	} else if (tag == "features") {
		scope.to_vector(this->features);
	} else if (tag == "title_names") {
		government_type::process_site_title_name_scope(this->title_names, scope);
	} else if (tag == "generation_provinces") {
		scope.to_vector(this->generation_provinces);
	} else if (tag == "generation_regions") {
		scope.to_vector(this->generation_regions);
	} else if (tag == "building_class_types") {
		scope.for_each_property([this](const gsml_property &property) {
			const std::string &key = property.get_key();
			const std::string &value = property.get_value();

			const building_class *building_class = building_class::get(key);
			const building_type *building_type = building_type::get(value);
			this->set_building_class_type(building_class, building_type);
		});
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void site::initialize()
{
	assert_throw(this->world != nullptr || this->is_celestial_body() || !this->get_generation_provinces().empty() || !this->get_generation_regions().empty());
	if (this->world != nullptr) {
		this->world->add_site(this);
	}

	if (this->get_province() != nullptr) {
		this->province->add_site(this);
	}

	if (this->terrain_types.empty() && this->get_resource() != nullptr) {
		this->terrain_types = this->get_resource()->get_terrain_types();
	}

	named_data_entry::initialize();
}

void site::check() const
{
	if (this->get_type() != site_type::resource && this->get_type() != site_type::holding) {
		//resource and holding sites can also have a terrain type
		assert_throw(this->get_terrain_type() == nullptr);
	}

	if (this->get_type() == site_type::holding && this->get_holding_type() == nullptr) {
		log::log_error(std::format("Holding site \"{}\" has no holding type.", this->get_identifier()));
	} else if (this->get_type() != site_type::holding && this->get_holding_type() != nullptr) {
		log::log_error(std::format("Site \"{}\" has a holding type, but is not a holding.", this->get_identifier()));
	}

	switch (this->get_type()) {
		case site_type::holding:
			break;
		case site_type::habitable_world:
			if (this->get_province() != nullptr) {
				if (this->get_province()->get_default_provincial_capital() != this) {
					log::log_error(std::format("Habitable world \"{}\" is not the default provincial capital of its province.", this->get_identifier()));
				}
			} else {
				log::log_error(std::format("Habitable world \"{}\" has no province.", this->get_identifier()));
			}
			break;
		case site_type::resource:
			if (this->get_resource() == nullptr) {
				throw std::runtime_error(std::format("Resource site \"{}\" has no resource.", this->get_identifier()));
			}
			break;
		case site_type::celestial_body:
			break;
		default:
			assert_throw(this->get_resource() == nullptr);
			break;
	}

	if (this->get_holding_type() != nullptr) {
		if (this->get_type() != site_type::holding) {
			throw std::runtime_error(std::format("Site \"{}\" has a holding type, but it is not a holding.", this->get_identifier()));
		}

		if (this->get_holding_type()->is_domicile()) {
			if (this->get_core_domains().empty()) {
				throw std::runtime_error(std::format("Holding site \"{}\" is a domicile, but has no core domains.", this->get_identifier()));
			}

			if (this->get_core_domains().size() > 1) {
				throw std::runtime_error(std::format("Holding site \"{}\" is a domicile, but has more than one core domain.", this->get_identifier()));
			}

			if (this->get_core_domains().front()->get_default_capital() != this) {
				throw std::runtime_error(std::format("Holding site \"{}\" is a domicile, but its core domain does not have it as the domain's default capital.", this->get_identifier()));
			}
		}
	}

	if (this->get_resource() != nullptr && !this->get_resource()->get_site_types().contains(this->get_type())) {
		throw std::runtime_error(std::format("Site \"{}\" has resource \"{}\", but the latter cannot be set for the site's type (\"{}\").", this->get_identifier(), this->get_resource()->get_identifier(), magic_enum::enum_name(this->get_type())));
	}

	if (this->is_celestial_body() && this->get_celestial_body_type() == nullptr) {
		throw std::runtime_error(std::format("Site \"{}\" is a celestial body, but has no celestial body type.", this->get_identifier()));
	}

	for (const site_feature *feature : this->get_features()) {
		if (!this->can_have_feature(feature)) {
			throw std::runtime_error(std::format("Site \"{}\" has the \"{}\" feature predefined for it, but the site does not fulfill the feature's requirements.", this->get_identifier(), feature->get_identifier()));
		}
	}

	int resource_feature_count = 0;
	for (const site_feature *feature : this->get_features()) {
		if (feature->is_resource()) {
			++resource_feature_count;
		}
	}
	if (resource_feature_count > 1) {
		throw std::runtime_error(std::format("Site \"{}\" has {} resource features, but should have only one.", this->get_identifier(), resource_feature_count));
	}

	for (const auto &[building_class, building_type] : this->building_class_types) {
		assert_throw(building_type->get_building_class() == building_class);
	}

	if (!this->get_flag().empty()) {
		std::filesystem::path flag_filepath = database::get()->get_graphics_path(this->get_module()) / "flags" / (this->get_flag() + ".svg");
		if (!std::filesystem::exists(flag_filepath)) {
			flag_filepath = flag_filepath.replace_extension("png");
		}
		if (!std::filesystem::exists(flag_filepath)) {
			throw std::runtime_error(std::format("Flag \"{}\" does not exist.", this->get_flag()));
		}
	}
}

data_entry_history *site::get_history_base()
{
	return this->history.get();
}

void site::reset_history()
{
	this->history = make_qunique<site_history>(this);
}

void site::reset_map_data()
{
	this->map_data = make_qunique<site_map_data>(this);
}

void site::reset_game_data()
{
	this->game_data = make_qunique<site_game_data>(this);
}

bool site::is_holding() const
{
	return this->get_type() == site_type::holding;
}

bool site::is_settlement() const
{
	return this->get_type() == site_type::holding || this->get_type() == site_type::habitable_world;
}

bool site::is_celestial_body() const
{
	return this->get_type() == site_type::celestial_body || this->get_type() == site_type::habitable_world;
}

std::string site::get_scope_name() const
{
	return this->get_game_data()->get_current_cultural_name();
}

const std::string &site::get_cultural_name(const culture_base *culture) const
{
	if (culture != nullptr) {
		const auto find_iterator = this->cultural_names.find(culture);
		if (find_iterator != this->cultural_names.end()) {
			return find_iterator->second;
		}

		if (culture->get_group() != nullptr) {
			return this->get_cultural_name(culture->get_group());
		}
	}

	return this->get_name();
}

bool site::can_have_feature(const site_feature *feature) const
{
	if (feature->is_resource()) {
		if (this->get_holding_type() != nullptr && !this->get_holding_type()->has_resource()) {
			return false;
		}
	}

	if (!feature->get_holding_types().empty()) {
		//the feature must be present only for the site's inherent holding type, even if it hasn't actually been constructed yet
		if (this->get_holding_type() == nullptr) {
			return false;
		}

		if (!vector::contains(feature->get_holding_types(), this->get_holding_type())) {
			return false;
		}
	}

	return true;
}

QVariantList site::get_routes_qvariant_list() const
{
	return container::to_qvariant_list(this->get_routes());
}

const std::string &site::get_title_name(const government_type *government_type, const int tier, const culture *culture) const
{
	auto find_iterator = this->title_names.find(government_type);
	if (find_iterator == this->title_names.end()) {
		find_iterator = this->title_names.find(government_type->get_group());
	}

	if (find_iterator != this->title_names.end()) {
		auto sub_find_iterator = find_iterator->second.find(tier);
		if (sub_find_iterator == find_iterator->second.end()) {
			sub_find_iterator = find_iterator->second.find(0);
		}

		if (sub_find_iterator != find_iterator->second.end()) {
			return sub_find_iterator->second;
		}
	}

	if (culture != nullptr) {
		const std::string &culture_title_name = culture->get_site_title_name(government_type, tier);
		if (!culture_title_name.empty()) {
			return culture_title_name;
		}
	}

	assert_throw(government_type != nullptr);

	return government_type->get_site_title_name(tier);
}

bool site::can_be_generated_on_world(const metternich::world *world) const
{
	//whether the site can be generated on a given world other than its own
	for (const metternich::province *province : this->get_generation_provinces()) {
		if (province->get_world() == world) {
			return true;
		}
	}

	for (const region *region : this->get_generation_regions()) {
		if (region->get_world() == world) {
			return true;
		}
	}

	return false;
}

const building_type *site::get_building_class_type(const building_class *building_class) const
{
	const auto find_iterator = this->building_class_types.find(building_class);
	if (find_iterator != this->building_class_types.end()) {
		return find_iterator->second;
	}

	return nullptr;
}

void site::set_building_class_type(const building_class *building_class, const building_type *building_type)
{
	if (building_type == nullptr) {
		this->building_class_types.erase(building_class);
		return;
	}

	this->building_class_types[building_class] = building_type;
}

}

#include "moc_site.cpp"
