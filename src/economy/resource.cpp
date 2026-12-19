#include "metternich.h"

#include "economy/resource.h"

#include "database/gsml_data.h"
#include "economy/commodity.h"
#include "game/game.h"
#include "game/game_rules.h"
#include "map/site_type.h"
#include "map/terrain_type.h"
#include "script/modifier.h"
#include "technology/technology.h"
#include "util/assert_util.h"
#include "util/string_conversion_util.h"
#include "util/vector_util.h"

namespace metternich {
	
resource::resource(const std::string &identifier) : named_data_entry(identifier)
{
}

resource::~resource()
{
}

void resource::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "terrain_types") {
		for (const std::string &value : values) {
			this->terrain_types.push_back(terrain_type::get(value));
		}
	} else if (tag == "site_types") {
		for (const std::string &value : values) {
			this->site_types.insert(string::to_enum<site_type>(value));
		}
	} else if (tag == "modifier") {
		this->modifier = std::make_unique<metternich::modifier<const site>>();
		this->modifier->process_gsml_data(scope);
	} else if (tag == "domain_modifier") {
		this->domain_modifier = std::make_unique<metternich::modifier<const domain>>();
		this->domain_modifier->process_gsml_data(scope);
	} else {
		data_entry::process_gsml_scope(scope);
	}
}

void resource::initialize()
{
	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_resource(this);
	}

	named_data_entry::initialize();
}

void resource::check() const
{
	if (this->get_site_types().empty()) {
		throw std::runtime_error(std::format("Resource \"{}\" has no site types.", this->get_identifier()));
	}
}

bool resource::is_enabled() const
{
	if (this->required_game_rule != nullptr && game::get()->get_rules() != nullptr) {
		return game::get()->get_rules()->get_value(this->required_game_rule);
	}

	return true;
}

}

#include "moc_resource.cpp"
