#include "metternich.h"

#include "character/bloodline_strength_category.h"
#include "character/character.h"
#include "character/character_attribute.h"
#include "character/character_attribute_type.h"
#include "character/character_class_type.h"
#include "character/character_data_model.h"
#include "character/character_defines.h"
#include "character/character_game_data.h"
#include "character/dynasty.h"
#include "character/family_tree_model.h"
#include "character/profession_profitability.h"
#include "character/starting_age_category.h"
#include "character/trait.h"
#include "character/trait_type.h"
#include "culture/cultural_group_rank.h"
#include "database/database.h"
#include "database/database_enum_util.h"
#include "database/defines.h"
#include "database/preferences.h"
#include "domain/consulate.h"
#include "domain/diplomacy_state.h"
#include "domain/domain.h"
#include "domain/domain_attribute.h"
#include "domain/domain_game_data.h"
#include "domain/domain_tier.h"
#include "domain/domain_tier_data.h"
#include "domain/domain_turn_data.h"
#include "domain/domain_type.h"
#include "domain/government_type.h"
#include "domain/institution.h"
#include "domain/institution_type.h"
#include "domain/journal_entry.h"
#include "domain/law.h"
#include "domain/law_group.h"
#include "domain/succession_gender_type.h"
#include "domain/succession_type.h"
#include "domain/work_of_art_type.h"
#include "economy/commodity_type.h"
#include "economy/commodity_unit.h"
#include "economy/food_type.h"
#include "economy/luxury_type.h"
#include "economy/province_taxation_type.h"
#include "engine_interface.h"
#include "game/attack_result.h"
#include "game/battle_defines.h"
#include "game/battle_resolution_type.h"
#include "game/decision_type.h"
#include "game/event.h"
#include "game/event_instance.h"
#include "game/event_trigger.h"
#include "game/game.h"
#include "game/game_rule.h"
#include "game/game_rule_group.h"
#include "game/game_rules.h"
#include "game/scenario.h"
#include "game/scenario_model.h"
#include "infrastructure/building_type.h"
#include "infrastructure/holding_defines.h"
#include "infrastructure/pathway.h"
#include "infrastructure/wonder.h"
#include "item/affix_type.h"
#include "item/item.h"
#include "item/item_slot.h"
#include "language/grammatical_gender.h"
#include "language/word_type.h"
#include "map/combat_map_grid_model.h"
#include "map/diplomatic_map_image_provider.h"
#include "map/elevation_type.h"
#include "map/forestation_type.h"
#include "map/map.h"
#include "map/map_grid_model.h"
#include "map/map_template.h"
#include "map/moisture_type.h"
#include "map/province.h"
#include "map/province_defines.h"
#include "map/province_game_data.h"
#include "map/site.h"
#include "map/site_attribute.h"
#include "map/site_game_data.h"
#include "map/site_type.h"
#include "map/temperature_type.h"
#include "map/tile_image_provider.h"
#include "population/population.h"
#include "population/population_defines.h"
#include "population/population_strata.h"
#include "population/population_type.h"
#include "script/scripted_character_modifier.h"
#include "species/geological_era.h"
#include "species/taxonomic_rank.h"
#include "spell/spell_target.h"
#include "spell/spell_type.h"
#include "technology/technology.h"
#include "technology/technology_category.h"
#include "technology/technology_model.h"
#include "time/era.h"
#include "ui/cursor.h"
#include "ui/icon.h"
#include "ui/icon_image_provider.h"
#include "ui/interface_image_provider.h"
#include "ui/portrait.h"
#include "ui/portrait_image_provider.h"
#include "ui/ui_defines.h"
#include "unit/civilian_unit_type.h"
#include "unit/military_unit_category.h"
#include "unit/military_unit_domain.h"
#include "unit/military_unit_type.h"
#include "util/empty_image_provider.h"
#include "util/exception_util.h"
#include "util/gender.h"
#include "util/log_output_handler.h"
#include "util/log_util.h"
#include "util/path_util.h"

#include "maskedmousearea.h"

#pragma warning(push, 0)
#include <QCoroQml>

#include <QApplication>
#include <QDir>
#include <QImageReader>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#pragma warning(pop)

using namespace metternich;

static QCoro::Task<void> initialize()
{
	try {
		co_await database::get()->load(true);
		database::get()->load_defines({});
		co_await database::get()->load(false);

		//load the preferences before initializing the database, so that is any initialization depends on the scale factor, it can work properly
		preferences::get()->load();

		database::get()->initialize();

		co_await cursor::set_current_cursor(ui_defines::get()->get_default_cursor());

		engine_interface::get()->set_running(true);
	} catch (...) {
		exception::report(std::current_exception());
		QMetaObject::invokeMethod(QApplication::instance(), [] {
			QApplication::exit(EXIT_FAILURE);
		}, Qt::QueuedConnection);
	}
}

static void on_exit_cleanup()
{
	const QObjectList application_children = QApplication::instance()->children();
	for (QObject *child : application_children) {
		child->setParent(nullptr);
	}

	database::get()->clear();
}

int main(int argc, char **argv)
{
	try {
		const std::filesystem::path output_log_path = std::filesystem::current_path() / "output.log";
		const std::filesystem::path error_log_path = std::filesystem::current_path() / "error.log";
		const log_output_handler log_output_handler(output_log_path, error_log_path);

		qInstallMessageHandler(log::log_qt_message);

#ifdef Q_OS_WINDOWS
		qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
#endif

		QApplication app(argc, argv);
		app.setApplicationName("Metternich");
		app.setApplicationVersion("1.0.0");
		app.setOrganizationName("Metternich");
		app.setOrganizationDomain("andrettin.github.io");

		QImageReader::setAllocationLimit(1024);

		database::get()->add_defines(defines::get());
		database::get()->add_defines(battle_defines::get());
		database::get()->add_defines(character_defines::get());
		database::get()->add_defines(holding_defines::get());
		database::get()->add_defines(province_defines::get());
		database::get()->add_defines(population_defines::get());
		database::get()->add_defines(ui_defines::get());

		int result = 0;

		{
			QQmlApplicationEngine engine;

			database_util::register_enum<affix_type>();
			database_util::register_enum<attack_result>();
			database_util::register_enum<battle_resolution_type>();
			database_util::register_enum<bloodline_strength_category>();
			database_util::register_enum<character_attribute_type>();
			database_util::register_enum<character_class_type>();
			database_util::register_enum<commodity_type>();
			database_util::register_enum<cultural_group_rank>();
			database_util::register_enum<decision_type>();
			database_util::register_enum<diplomacy_state>();
			database_util::register_enum<domain_tier>();
			database_util::register_enum<domain_type>();
			database_util::register_enum<elevation_type>();
			database_util::register_enum<event_trigger>();
			database_util::register_enum<food_type>();
			database_util::register_enum<forestation_type>();
			database_util::register_enum<gender>();
			database_util::register_enum<geological_era>();
			database_util::register_enum<grammatical_gender>();
			database_util::register_enum<log_level>();
			database_util::register_enum<luxury_type>();
			database_util::register_enum<military_unit_category>();
			database_util::register_enum<military_unit_domain>();
			database_util::register_enum<moisture_type>();
			database_util::register_enum<population_strata>();
			database_util::register_enum<profession_profitability>();
			database_util::register_enum<province_taxation_type>();
			database_util::register_enum<site_type>();
			database_util::register_enum<spell_target>();
			database_util::register_enum<spell_type>();
			database_util::register_enum<starting_age_category>();
			database_util::register_enum<succession_gender_type>();
			database_util::register_enum<succession_type>();
			database_util::register_enum<taxonomic_rank>();
			database_util::register_enum<temperature_type>();
			database_util::register_enum<word_type>();
			database_util::register_enum<work_of_art_type>();

			QCoro::Qml::registerTypes();

			qmlRegisterAnonymousType<building_type>("", 1);
			qmlRegisterAnonymousType<const building_type>("", 1);
			qmlRegisterAnonymousType<character>("", 1);
			qmlRegisterAnonymousType<character_attribute>("", 1);
			qmlRegisterAnonymousType<character_game_data>("", 1);
			qmlRegisterAnonymousType<civilian_unit_type>("", 1);
			qmlRegisterAnonymousType<const civilian_unit_type>("", 1);
			qmlRegisterAnonymousType<commodity_unit>("", 1);
			qmlRegisterAnonymousType<const commodity_unit>("", 1);
			qmlRegisterAnonymousType<consulate>("", 1);
			qmlRegisterAnonymousType<defines>("", 1);
			qmlRegisterAnonymousType<domain>("", 1);
			qmlRegisterAnonymousType<domain_attribute>("", 1);
			qmlRegisterAnonymousType<domain_game_data>("", 1);
			qmlRegisterAnonymousType<domain_tier_data>("", 1);
			qmlRegisterAnonymousType<domain_turn_data>("", 1);
			qmlRegisterAnonymousType<dynasty>("", 1);
			qmlRegisterAnonymousType<era>("", 1);
			qmlRegisterAnonymousType<event>("", 1);
			qmlRegisterAnonymousType<event_instance>("", 1);
			qmlRegisterAnonymousType<game>("", 1);
			qmlRegisterAnonymousType<game_rule>("", 1);
			qmlRegisterAnonymousType<game_rule_group>("", 1);
			qmlRegisterAnonymousType<game_rules>("", 1);
			qmlRegisterAnonymousType<government_type>("", 1);
			qmlRegisterAnonymousType<icon>("", 1);
			qmlRegisterAnonymousType<institution>("", 1);
			qmlRegisterAnonymousType<institution_type>("", 1);
			qmlRegisterAnonymousType<item>("", 1);
			qmlRegisterAnonymousType<const item>("", 1);
			qmlRegisterAnonymousType<item_slot>("", 1);
			qmlRegisterAnonymousType<const item_slot>("", 1);
			qmlRegisterAnonymousType<journal_entry>("", 1);
			qmlRegisterAnonymousType<law>("", 1);
			qmlRegisterAnonymousType<law_group>("", 1);
			qmlRegisterAnonymousType<map>("", 1);
			qmlRegisterAnonymousType<map_template>("", 1);
			qmlRegisterAnonymousType<military_unit_type>("", 1);
			qmlRegisterAnonymousType<const military_unit_type>("", 1);
			qmlRegisterAnonymousType<pathway>("", 1);
			qmlRegisterAnonymousType<const pathway>("", 1);
			qmlRegisterAnonymousType<population>("", 1);
			qmlRegisterAnonymousType<population_type>("", 1);
			qmlRegisterAnonymousType<portrait>("", 1);
			qmlRegisterAnonymousType<preferences>("", 1);
			qmlRegisterAnonymousType<province>("", 1);
			qmlRegisterAnonymousType<province_game_data>("", 1);
			qmlRegisterAnonymousType<scenario>("", 1);
			qmlRegisterAnonymousType<scripted_character_modifier>("", 1);
			qmlRegisterAnonymousType<site>("", 1);
			qmlRegisterAnonymousType<site_attribute>("", 1);
			qmlRegisterAnonymousType<site_game_data>("", 1);
			qmlRegisterAnonymousType<technology>("", 1);
			qmlRegisterAnonymousType<technology_category>("", 1);
			qmlRegisterAnonymousType<trait>("", 1);
			qmlRegisterAnonymousType<const trait>("", 1);
			qmlRegisterAnonymousType<trait_type>("", 1);
			qmlRegisterAnonymousType<const trait_type>("", 1);
			qmlRegisterAnonymousType<wonder>("", 1);

			qmlRegisterType<character_data_model>("character_data_model", 1, 0, "CharacterDataModel");
			qmlRegisterType<combat_map_grid_model>("combat_map_grid_model", 1, 0, "CombatMapGridModel");
			qmlRegisterType<family_tree_model>("family_tree_model", 1, 0, "FamilyTreeModel");
			qmlRegisterType<map_grid_model>("map_grid_model", 1, 0, "MapGridModel");
			qmlRegisterType<scenario_model>("scenario_model", 1, 0, "ScenarioModel");
			qmlRegisterType<technology_model>("technology_model", 1, 0, "TechnologyModel");
			qmlRegisterType<MaskedMouseArea>("MaskedMouseArea", 1, 0, "MaskedMouseArea");

			engine.rootContext()->setContextProperty("metternich", engine_interface::get());

			engine.addImageProvider("diplomatic_map", new diplomatic_map_image_provider);
			engine.addImageProvider("empty", new empty_image_provider);
			engine.addImageProvider("icon", new icon_image_provider);
			engine.addImageProvider("interface", new interface_image_provider);
			engine.addImageProvider("portrait", new portrait_image_provider);
			engine.addImageProvider("tile", new tile_image_provider);

			const QString root_path = path::to_qstring(database::get()->get_root_path());
			engine.addImportPath(root_path + "/qml");

			QUrl url = QDir(root_path + "/interface/").absoluteFilePath("Main.qml");
			url.setScheme("file");

			QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &app,
				[url, argc, argv](QObject *obj, const QUrl &objUrl) -> QCoro::Task<void> {
				if (!obj && url == objUrl) {
					QCoreApplication::exit(-1);
				}

				co_await initialize();
			}, Qt::QueuedConnection);

			engine.load(url);

			result = app.exec();
		}

		on_exit_cleanup();

		return result;
	} catch (...) {
		exception::report(std::current_exception());
		return -1;
	}
}
