#include "metternich.h"

#include "database/preferences.h"

#include "database/database.h"
#include "database/gsml_data.h"
#include "database/gsml_parser.h"
#include "game/game_rules.h"
#include "game/scenario.h"
#include "sound/media_player.h"
#include "util/exception_util.h"
#include "util/log_util.h"
#include "util/string_conversion_util.h"

namespace metternich {

std::filesystem::path preferences::get_path()
{
	return database::get_user_data_path() / "preferences.txt";
}

preferences::preferences()
{
}

preferences::~preferences()
{
}

void preferences::load()
{
	this->game_rules = make_qunique<metternich::game_rules>();

	this->load_file();
}

void preferences::load_file()
{
	std::filesystem::path preferences_path = preferences::get_path();

	if (!std::filesystem::exists(preferences_path)) {
		return;
	}

	gsml_parser parser;
	gsml_data data;

	try {
		data = parser.parse(preferences_path);
	} catch (...) {
		exception::report(std::current_exception());
		log::log_error("Failed to parse preferences file.");
	}

	data.process(this);
}

void preferences::save() const
{
	const std::filesystem::path preferences_path = preferences::get_path();

	gsml_data data(preferences_path.filename().stem().string());

	data.add_property("scale_factor", this->get_scale_factor().to_string());
	data.add_property("sound_effects_enabled", string::from_bool(this->are_sound_effects_enabled()));
	data.add_property("music_enabled", string::from_bool(this->is_music_enabled()));
	data.add_property("scaling_algorithm_enabled", string::from_bool(this->is_scaling_algorithm_enabled()));
	data.add_property("metric_measurements_enabled", string::from_bool(this->are_metric_measurements_enabled()));

	if (this->get_last_selected_scenario() != nullptr) {
		data.add_property("last_selected_scenario", this->get_last_selected_scenario()->get_identifier());
	}

	data.add_child("game_rules", this->get_game_rules()->to_gsml_data());

	try {
		data.print_to_file(preferences_path);
	} catch (...) {
		exception::report(std::current_exception());
		log::log_error("Failed to save preferences file.");
	}
}

void preferences::process_gsml_property(const gsml_property &property)
{
	//use a try-catch for the properties, as the property or its value could no longer exist
	try {
		database::get()->process_gsml_property_for_object(this, property);
	} catch (...) {
		exception::report(std::current_exception());
	}
}

void preferences::process_gsml_scope(const gsml_data &scope)
{
	try {
		const std::string &tag = scope.get_tag();

		if (tag == "game_rules") {
			scope.process(this->game_rules.get());
		} else {
			database::get()->process_gsml_scope_for_object(this, scope);
		}
	} catch (...) {
		exception::report(std::current_exception());
	}
}

void preferences::set_scale_factor(const centesimal_int &factor)
{
	if (factor == this->get_scale_factor()) {
		return;
	}

	this->scale_factor = factor;

	emit scale_factor_changed();
}

void preferences::set_music_enabled(const bool enabled)
{
	if (enabled == this->is_music_enabled()) {
		return;
	}

	this->music_enabled = enabled;

	if (!enabled) {
		media_player::get()->stop_music();
	}

	emit music_enabled_changed();
}

void preferences::set_scaling_algorithm_enabled(const bool enabled)
{
	if (enabled == this->is_scaling_algorithm_enabled()) {
		return;
	}

	this->scaling_algorithm_enabled = enabled;

	emit scaling_algorithm_enabled_changed();
}

void preferences::set_metric_measurements_enabled(const bool enabled)
{
	if (enabled == this->are_metric_measurements_enabled()) {
		return;
	}

	this->metric_measurements_enabled = enabled;

	emit metric_measurements_enabled_changed();
}

void preferences::set_last_selected_scenario(const scenario *scenario)
{
	if (scenario == this->get_last_selected_scenario()) {
		return;
	}

	if (scenario != nullptr) {
		//it is the top-level scenario that should be re-selected when next going to the scenario menu
		if (scenario->get_parent_scenario() != nullptr) {
			this->set_last_selected_scenario(scenario->get_parent_scenario());
			return;
		}

		if (scenario->is_hidden()) {
			return;
		}
	}

	this->last_selected_scenario = scenario;

	emit last_selected_scenario_changed();
}

}

#include "moc_preferences.cpp"
