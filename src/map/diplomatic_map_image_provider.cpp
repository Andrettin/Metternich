#include "metternich.h"

#include "map/diplomatic_map_image_provider.h"

#include "domain/diplomacy_state.h"
#include "domain/domain.h"
#include "domain/domain_diplomacy.h"
#include "game/game.h"
#include "map/diplomatic_map_mode.h"
#include "map/map.h"
#include "util/assert_util.h"
#include "util/string_conversion_util.h"
#include "util/string_util.h"

namespace metternich {

QImage diplomatic_map_image_provider::requestImage(const QString &id, QSize *size, const QSize &requested_size)
{
	Q_UNUSED(id);
	Q_UNUSED(requested_size);

	const std::vector<std::string> id_list = string::split(id.toStdString(), '/');

	const std::string &identifier = id_list.at(0);

	QImage image;

	if (identifier == "ocean") {
		image = map::get()->get_ocean_diplomatic_map_image();
	} else if (identifier == "empty") {
		image = map::get()->get_empty_diplomatic_map_image();
	} else if (identifier == "empty_terrain") {
		image = map::get()->get_empty_terrain_diplomatic_map_image();
	} else if (identifier == "minimap") {
		image = map::get()->get_minimap_image();
	} else if (identifier == "exploration") {
		image = game::get()->get_exploration_diplomatic_map_image();
	} else {
		const domain *domain = domain::get(identifier);
		const domain_diplomacy *domain_diplomacy = domain->get_diplomacy();

		const std::string &mode_identifier = id_list.at(1);
		if (mode_identifier == "realm") {
			if (id_list.size() >= 3 && id_list.at(2) == "selected") {
				image = domain_diplomacy->get_selected_realm_diplomatic_map_image_promise()->future().result();
			} else {
				image = domain_diplomacy->get_realm_diplomatic_map_image_promise()->future().result();
			}
		} else if (mode_identifier == "selected") {
			image = domain_diplomacy->get_selected_diplomatic_map_image_promise()->future().result();
		} else if (mode_identifier == "diplomatic") {
			std::optional<diplomacy_state> diplomacy_state;
			const std::string &diplomacy_state_identifier = id_list.at(2);
			if (diplomacy_state_identifier != "empire") {
				diplomacy_state = string::to_enum<metternich::diplomacy_state>(diplomacy_state_identifier);
			}
			
			if (diplomacy_state.has_value()) {
				image = domain_diplomacy->get_diplomacy_state_diplomatic_map_image_promise(diplomacy_state.value())->future().result();
			} else {
				image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::diplomatic)->future().result();
			}
		} else if (mode_identifier == "terrain") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::terrain)->future().result();
		} else if (mode_identifier == "cultural") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::cultural)->future().result();
		} else if (mode_identifier == "religious") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::religious)->future().result();
		} else if (mode_identifier == "technology_group") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::technology_group)->future().result();
		} else if (mode_identifier == "trade_zone") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::trade_zone)->future().result();
		} else if (mode_identifier == "temple") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::temple)->future().result();
		} else if (mode_identifier == "cultural_society") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::cultural_society)->future().result();
		} else if (mode_identifier == "government_type") {
			image = domain_diplomacy->get_diplomatic_map_mode_image_promise(diplomatic_map_mode::government_type)->future().result();
		} else {
			image = domain_diplomacy->get_diplomatic_map_image_promise()->future().result();
		}
	}

	assert_log(!image.isNull());

	if (size != nullptr) {
		*size = image.size();
	}

	return image;
}

}
