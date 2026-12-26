#include "metternich.h"

#include "engine_interface.h"

#include "database/database.h"
#include "database/defines.h"
#include "database/preferences.h"
#include "domain/consulate.h"
#include "domain/domain.h"
#include "domain/domain_attribute.h"
#include "domain/domain_game_data.h"
#include "domain/domain_military.h"
#include "domain/domain_tier.h"
#include "domain/domain_tier_data.h"
#include "domain/institution_type.h"
#include "domain/law_group.h"
#include "economy/commodity.h"
#include "game/decision.h"
#include "game/decision_type.h"
#include "game/event_instance.h"
#include "game/game.h"
#include "game/game_rule_group.h"
#include "game/scenario.h"
#include "item/item_slot.h"
#include "map/map.h"
#include "map/map_template.h"
#include "map/province.h"
#include "map/province_defines.h"
#include "map/province_game_data.h"
#include "map/province_task_type.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "map/tile.h"
#include "map/world.h"
#include "religion/deity_slot.h"
#include "sound/media_player.h"
#include "technology/technology.h"
#include "technology/technology_category.h"
#include "time/era.h"
#include "ui/cursor.h"
#include "ui/ui_defines.h"
#include "unit/army.h"
#include "unit/military_unit.h"
#include "unit/military_unit_category.h"
#include "unit/military_unit_type.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/date_util.h"
#include "util/exception_util.h"
#include "util/qunique_ptr.h"
#include "util/string_util.h"
#include "util/vector_util.h"

namespace metternich {

engine_interface::engine_interface()
{
	connect(preferences::get(), &preferences::scale_factor_changed, this, &engine_interface::scale_factor_changed);
	connect(game::get(), &game::running_changed, this, [this]() {
		this->event_instances.clear();
		this->clear_selected_military_units();
	});
}

engine_interface::~engine_interface()
{
}

double engine_interface::get_scale_factor() const
{
	return preferences::get()->get_scale_factor().to_double();
}

const defines *engine_interface::get_defines() const
{
	return defines::get();
}

const province_defines *engine_interface::get_province_defines() const
{
	return province_defines::get();
}

const ui_defines *engine_interface::get_ui_defines() const
{
	return ui_defines::get();
}

game *engine_interface::get_game() const
{
	return game::get();
}

map *engine_interface::get_map() const
{
	return map::get();
}

preferences *engine_interface::get_preferences() const
{
	return preferences::get();
}

media_player *engine_interface::get_media_player() const
{
	return media_player::get();
}

QString engine_interface::get_save_path() const
{
	std::filesystem::path save_path = database::get_save_path();
	save_path.make_preferred();
	return path::to_qstring(save_path);
}

QCoro::QmlTask engine_interface::set_current_cursor(metternich::cursor *cursor)
{
	return cursor::set_current_cursor(cursor);
}

QVariantList engine_interface::get_game_rule_groups() const
{
	return container::to_qvariant_list(game_rule_group::get_all());
}

const map_template *engine_interface::get_map_template(const QString &identifier) const
{
	return map_template::try_get(identifier.toStdString());
}

const world *engine_interface::get_world(const QString &identifier) const
{
	return world::try_get(identifier.toStdString());
}

QVariantList engine_interface::get_scenarios() const
{
	std::vector<const scenario *> available_scenarios;

	for (const scenario *scenario : scenario::get_all()) {
		if (scenario->is_hidden()) {
			continue;
		}

		available_scenarios.push_back(scenario);
	}

	return container::to_qvariant_list(available_scenarios);
}

QVariantList engine_interface::get_top_level_scenarios() const
{
	return container::to_qvariant_list(scenario::get_top_level_scenarios());
}

QVariantList engine_interface::get_deity_slots() const
{
	return container::to_qvariant_list(deity_slot::get_all());
}

QVariantList engine_interface::get_eras() const
{
	return container::to_qvariant_list(era::get_all());
}

const institution_type *engine_interface::get_institution_type(const QString &identifier) const
{
	return institution_type::get(identifier.toStdString());
}

QVariantList engine_interface::get_institution_types() const
{
	return container::to_qvariant_list(institution_type::get_all());
}

QVariantList engine_interface::get_law_groups() const
{
	return container::to_qvariant_list(law_group::get_all());
}

QVariantList engine_interface::get_technologies() const
{
	return container::to_qvariant_list(technology::get_all());
}

QVariantList engine_interface::get_technology_categories() const
{
	return container::to_qvariant_list(technology_category::get_all());
}

QVariantList engine_interface::get_research_commodities() const
{
	return container::to_qvariant_list(technology::get_research_commodities());
}

QVariantList engine_interface::get_decisions(const QString &decision_type_str) const
{
	const std::optional<decision_type> decision_type = magic_enum::enum_cast<metternich::decision_type>(decision_type_str.toStdString());
	if (!decision_type.has_value()) {
		return {};
	}

	std::vector<const decision *> decisions;
	for (const decision *decision : decision::get_all()) {
		if (decision->get_type() != decision_type.value()) {
			continue;
		}

		decisions.push_back(decision);
	}

	return container::to_qvariant_list(decisions);
}

QVariantList engine_interface::get_domain_attributes() const
{
	return container::to_qvariant_list(domain_attribute::get_all());
}

const domain_tier_data *engine_interface::get_domain_tier_data(const metternich::domain_tier tier) const
{
	try {
		return domain_tier_data::get(tier);
	} catch (...) {
		exception::report(std::current_exception());
		QCoreApplication::exit(EXIT_FAILURE);
		return nullptr;
	}
}

const consulate *engine_interface::get_consulate(const QString &identifier) const
{
	return consulate::try_get(identifier.toStdString());
}

const commodity *engine_interface::get_commodity(const QString &identifier) const
{
	return commodity::try_get(identifier.toStdString());
}

const item_slot *engine_interface::get_item_slot(const QString &identifier) const
{
	return item_slot::try_get(identifier.toStdString());
}

void engine_interface::add_event_instance(qunique_ptr<event_instance> &&event_instance)
{
	metternich::event_instance *event_instance_ptr = event_instance.get();
	this->event_instances.push_back(std::move(event_instance));
	emit event_fired(event_instance_ptr);
}

void engine_interface::remove_event_instance(event_instance *event_instance)
{
	std::erase_if(this->event_instances, [event_instance](const qunique_ptr<metternich::event_instance> &element) {
		return element.get() == event_instance;
	});
}

QVariantList engine_interface::get_selected_military_units_qvariant_list() const
{
	return container::to_qvariant_list(this->get_selected_military_units());
}

void engine_interface::add_selected_military_unit(military_unit *military_unit)
{
	assert_throw(military_unit->get_type()->is_selectable());
	assert_throw(!vector::contains(this->selected_military_units, military_unit));

	this->selected_military_units.push_back(military_unit);
	emit selected_military_units_changed();
}

void engine_interface::remove_selected_military_unit(const military_unit *military_unit)
{
	assert_throw(vector::contains(this->selected_military_units, military_unit));

	std::erase(this->selected_military_units, military_unit);
	emit selected_military_units_changed();
}

int engine_interface::get_selected_military_unit_category_count(const metternich::military_unit_category category)
{
	int count = 0;

	for (const military_unit *military_unit : this->get_selected_military_units()) {
		if (military_unit->get_category() == category) {
			++count;
		}
	}

	return count;
}

void engine_interface::change_selected_military_unit_category_count(const metternich::military_unit_category category, const int change, metternich::province *province)
{
	if (change == 0) {
		return;
	}

	if (change > 0) {
		const province_game_data *province_game_data = province->get_game_data();
		int added_count = 0;

		for (military_unit *military_unit : province_game_data->get_military_units()) {
			if (military_unit->get_owner() != game::get()->get_player_domain()) {
				continue;
			}

			if (military_unit->get_category() != category) {
				continue;
			}

			if (vector::contains(this->get_selected_military_units(), military_unit)) {
				continue;
			}

			if (military_unit->is_moving()) {
				continue;
			}

			this->add_selected_military_unit(military_unit);

			++added_count;
			if (added_count == change) {
				break;
			}
		}

	} else {
		int removed_count = 0;

		const std::vector<military_unit *> military_units = this->get_selected_military_units();

		for (auto it = military_units.rbegin(); it != military_units.rend(); ++it) {
			const military_unit *military_unit = *it;
			if (military_unit->get_category() == category) {
				this->remove_selected_military_unit(military_unit);
				++removed_count;

				if (removed_count == std::abs(change)) {
					break;
				}
			}
		}
	}
}

void engine_interface::move_selected_military_units_to(const QPoint &tile_pos)
{
	assert_throw(!this->get_selected_military_units().empty());

	const tile *tile = map::get()->get_tile(tile_pos);

	army::target_variant target = std::monostate();

	if (tile->get_province() != nullptr) {
		if (tile->get_province() == this->get_selected_military_units().front()->get_province()) {
			const site *site = map::get()->get_tile_site(tile_pos);
			if (site != nullptr && site->get_game_data()->can_be_visited_by(game::get()->get_player_domain())) {
				target = site;
			}
		} else {
			bool can_move = true;
			for (military_unit *military_unit : this->get_selected_military_units()) {
				if (!military_unit->can_move_to(tile->get_province())) {
					can_move = false;
					break;
				}
			}

			if (can_move) {
				target = tile->get_province();
			}
		}
	}

	if (!std::holds_alternative<std::monostate>(target)) {
		auto army = make_qunique<metternich::army>(this->get_selected_military_units(), std::move(target));
		this->get_selected_military_units().front()->get_owner()->get_military()->add_army(std::move(army));
	}

	this->clear_selected_military_units();
}

bool engine_interface::is_military_unit_category_selectable(const metternich::military_unit_category category)
{
	return metternich::is_military_unit_category_selectable(category);
}

int engine_interface::get_province_task_type_count() const
{
	return static_cast<int>(magic_enum::enum_count<province_task_type>());
}

QString engine_interface::date_to_string(const QDate &date) const
{
	return QString::fromStdString(date::to_string(date));
}

QString engine_interface::get_indefinite_article(const QString &str) const
{
	return QString::fromStdString(string::get_indefinite_article(str.toStdString()));
}

}

#include "moc_engine_interface.cpp"
