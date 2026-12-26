#pragma once

#include "database/defines_base.h"
#include "economy/commodity_container.h"
#include "map/terrain_adjacency.h"
#include "util/decimillesimal_int.h"
#include "util/singleton.h"

Q_MOC_INCLUDE("character/skill.h")
Q_MOC_INCLUDE("domain/institution_type.h")
Q_MOC_INCLUDE("domain/office.h")
Q_MOC_INCLUDE("domain/subject_type.h")
Q_MOC_INCLUDE("economy/commodity.h")
Q_MOC_INCLUDE("economy/commodity_unit.h")
Q_MOC_INCLUDE("map/terrain_type.h")
Q_MOC_INCLUDE("religion/deity_slot.h")
Q_MOC_INCLUDE("sound/music.h")
Q_MOC_INCLUDE("sound/sound.h")
Q_MOC_INCLUDE("ui/icon.h")
Q_MOC_INCLUDE("ui/portrait.h")
Q_MOC_INCLUDE("util/log_level.h")

namespace archimedes {
	enum class log_level;
}

namespace metternich {

class building_class;
class commodity;
class commodity_unit;
class deity_slot;
class icon;
class institution_type;
class music;
class office;
class portrait;
class scenario;
class skill;
class sound;
class subject_type;
class terrain_type;
enum class diplomacy_state;
enum class event_trigger;

class defines final : public defines_base, public singleton<defines>
{
	Q_OBJECT

	Q_PROPERTY(archimedes::log_level min_log_level MEMBER min_log_level READ get_min_log_level NOTIFY changed)
	Q_PROPERTY(QSize map_block_size MEMBER map_block_size READ get_map_block_size NOTIFY changed)
	Q_PROPERTY(QSize tile_size MEMBER tile_size READ get_tile_size NOTIFY changed)
	Q_PROPERTY(QSize scaled_tile_size READ get_scaled_tile_size NOTIFY scaled_tile_size_changed)
	Q_PROPERTY(archimedes::decimillesimal_int default_minimap_tile_scale MEMBER default_minimap_tile_scale READ get_default_minimap_tile_scale NOTIFY changed)
	Q_PROPERTY(const metternich::scenario* default_scenario MEMBER default_scenario READ get_default_scenario)
	Q_PROPERTY(int default_months_per_turn MEMBER default_months_per_turn READ get_default_months_per_turn NOTIFY changed)
	Q_PROPERTY(int evolutionary_months_per_turn MEMBER evolutionary_months_per_turn READ get_evolutionary_months_per_turn NOTIFY changed)
	Q_PROPERTY(const metternich::terrain_type* default_base_terrain MEMBER default_base_terrain READ get_default_base_terrain NOTIFY changed)
	Q_PROPERTY(const metternich::terrain_type* unexplored_terrain MEMBER unexplored_terrain READ get_unexplored_terrain NOTIFY changed)
	Q_PROPERTY(const metternich::terrain_type* default_space_terrain MEMBER default_space_terrain READ get_default_space_terrain NOTIFY changed)
	Q_PROPERTY(bool exploration_enabled MEMBER exploration_enabled READ is_exploration_enabled NOTIFY changed)
	Q_PROPERTY(const metternich::skill* exploration_skill MEMBER exploration_skill READ get_exploration_skill NOTIFY changed)
	Q_PROPERTY(const metternich::icon* exploration_icon MEMBER exploration_icon READ get_exploration_icon NOTIFY changed)
	Q_PROPERTY(const metternich::commodity* wealth_commodity MEMBER wealth_commodity READ get_wealth_commodity NOTIFY changed)
	Q_PROPERTY(const metternich::commodity* regency_commodity MEMBER regency_commodity READ get_regency_commodity NOTIFY changed)
	Q_PROPERTY(const metternich::commodity* piety_commodity MEMBER piety_commodity NOTIFY changed)
	Q_PROPERTY(const metternich::commodity* default_research_commodity MEMBER default_research_commodity READ get_default_research_commodity NOTIFY changed)
	Q_PROPERTY(qint64 research_cost_per_level MEMBER research_cost_per_level READ get_research_cost_per_level NOTIFY changed)
	Q_PROPERTY(const metternich::icon* tariff_icon MEMBER tariff_icon NOTIFY changed)
	Q_PROPERTY(const metternich::icon* treasure_fleet_icon MEMBER treasure_fleet_icon NOTIFY changed)
	Q_PROPERTY(const metternich::office* ruler_office MEMBER ruler_office READ get_ruler_office NOTIFY changed)
	Q_PROPERTY(const metternich::office* heir_office MEMBER heir_office READ get_heir_office NOTIFY changed)
	Q_PROPERTY(const metternich::office* foreign_minister_office MEMBER foreign_minister_office READ get_foreign_minister_office NOTIFY changed)
	Q_PROPERTY(const metternich::office* interior_minister_office MEMBER interior_minister_office READ get_interior_minister_office NOTIFY changed)
	Q_PROPERTY(const metternich::office* war_minister_office MEMBER war_minister_office READ get_war_minister_office NOTIFY changed)
	Q_PROPERTY(const metternich::portrait* foreign_minister_portrait MEMBER foreign_minister_portrait READ get_foreign_minister_portrait NOTIFY changed)
	Q_PROPERTY(const metternich::portrait* interior_minister_portrait MEMBER interior_minister_portrait READ get_interior_minister_portrait NOTIFY changed)
	Q_PROPERTY(const metternich::portrait* war_minister_portrait MEMBER war_minister_portrait READ get_war_minister_portrait NOTIFY changed)
	Q_PROPERTY(const metternich::subject_type* default_unlanded_subject_type MEMBER default_unlanded_subject_type READ get_default_unlanded_subject_type NOTIFY changed)
	Q_PROPERTY(const metternich::institution_type* ruling_party_institution_type MEMBER ruling_party_institution_type READ get_ruling_party_institution_type NOTIFY changed)
	Q_PROPERTY(const metternich::deity_slot* major_deity_slot MEMBER major_deity_slot READ get_major_deity_slot NOTIFY changed)
	Q_PROPERTY(QColor map_blank_color MEMBER map_blank_color READ get_map_blank_color NOTIFY changed)
	Q_PROPERTY(QColor country_border_color MEMBER country_border_color READ get_country_border_color NOTIFY changed)
	Q_PROPERTY(QColor selected_domain_color MEMBER selected_domain_color READ get_selected_domain_color NOTIFY changed)
	Q_PROPERTY(QColor ocean_color MEMBER ocean_color READ get_ocean_color NOTIFY changed)
	Q_PROPERTY(QColor minimap_ocean_color MEMBER minimap_ocean_color READ get_minimap_ocean_color NOTIFY changed)
	Q_PROPERTY(QColor route_color MEMBER route_color READ get_route_color NOTIFY changed)
	Q_PROPERTY(std::filesystem::path river_image_filepath MEMBER river_image_filepath WRITE set_river_image_filepath)
	Q_PROPERTY(std::filesystem::path rivermouth_image_filepath MEMBER rivermouth_image_filepath WRITE set_rivermouth_image_filepath)
	Q_PROPERTY(QString default_menu_background_filepath READ get_default_menu_background_filepath_qstring NOTIFY changed)
	Q_PROPERTY(archimedes::decimillesimal_int default_diplomatic_map_tile_scale MEMBER default_diplomatic_map_tile_scale READ get_default_diplomatic_map_tile_scale NOTIFY changed)
	Q_PROPERTY(const metternich::commodity_unit* domain_income_unit MEMBER domain_income_unit READ get_domain_income_unit NOTIFY changed)
	Q_PROPERTY(const metternich::sound* click_sound MEMBER click_sound READ get_click_sound NOTIFY changed)
	Q_PROPERTY(const metternich::sound* error_sound MEMBER error_sound READ get_error_sound NOTIFY changed)
	Q_PROPERTY(const metternich::music* main_menu_music MEMBER main_menu_music READ get_main_menu_music NOTIFY changed)

public:
	defines();
	~defines();

	virtual std::string_view get_file_name() const override
	{
		return "defines.txt";
	}

	virtual void process_gsml_property(const gsml_property &property) override;
	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	log_level get_min_log_level() const
	{
		return this->min_log_level;
	}

	const QSize &get_map_block_size() const
	{
		return this->map_block_size;
	}

	const QSize &get_tile_size() const
	{
		return this->tile_size;
	}

	int get_tile_width() const
	{
		return this->get_tile_size().width();
	}

	int get_tile_height() const
	{
		return this->get_tile_size().height();
	}

	QSize get_scaled_tile_size() const;
	int get_scaled_tile_width() const;
	int get_scaled_tile_height() const;

	const decimillesimal_int &get_default_minimap_tile_scale() const
	{
		return this->default_minimap_tile_scale;
	}

	const scenario *get_default_scenario() const
	{
		return this->default_scenario;
	}

	const QDate &get_default_start_date() const;

	int get_default_months_per_turn() const
	{
		return this->default_months_per_turn;
	}

	int get_evolutionary_months_per_turn() const
	{
		return this->evolutionary_months_per_turn;
	}

	int get_months_per_turn(const int current_year) const
	{
		if (!this->months_per_turn_from_year.empty()) {
			auto find_iterator = this->months_per_turn_from_year.upper_bound(current_year);
			if (find_iterator != this->months_per_turn_from_year.begin()) {
				--find_iterator; //get the one just before
				return find_iterator->second;
			}
		}

		return this->default_months_per_turn;
	}

	decimillesimal_int days_to_turns(const int days, const int current_year) const
	{
		return decimillesimal_int(days) / 30 / this->get_months_per_turn(current_year);
	}

	decimillesimal_int months_to_turns(const decimillesimal_int &months, const int current_year) const
	{
		return months / this->get_months_per_turn(current_year);
	}

	decimillesimal_int months_to_turns(const int months, const int current_year) const
	{
		return this->months_to_turns(decimillesimal_int(months), current_year);
	}

	decimillesimal_int years_to_turns(const int years, const int current_year) const
	{
		return this->months_to_turns(years * 12, current_year);
	}

	const terrain_type *get_default_base_terrain() const
	{
		return this->default_base_terrain;
	}

	const terrain_type *get_unexplored_terrain() const
	{
		return this->unexplored_terrain;
	}

	const terrain_type *get_default_space_terrain() const
	{
		return this->default_space_terrain;
	}

	bool is_exploration_enabled() const
	{
		return this->exploration_enabled;
	}

	const skill *get_exploration_skill() const
	{
		return this->exploration_skill;
	}

	const icon *get_exploration_icon() const
	{
		return this->exploration_icon;
	}

	const std::chrono::months &get_exploration_spread_religion_mtth() const
	{
		return this->exploration_spread_religion_mtth;
	}

	const std::chrono::months &get_exploration_spread_technology_group_mtth() const
	{
		return this->exploration_spread_technology_group_mtth;
	}

	const commodity_map<int> &get_holding_commodity_bonuses() const
	{
		return this->holding_commodity_bonuses;
	}

	const commodity_map<int> &get_river_holding_commodity_bonuses() const
	{
		return this->river_holding_commodity_bonuses;
	}

	const commodity *get_wealth_commodity() const
	{
		return this->wealth_commodity;
	}

	const commodity *get_regency_commodity() const
	{
		return this->regency_commodity;
	}

	const commodity *get_piety_commodity() const
	{
		return this->piety_commodity;
	}

	const commodity *get_default_research_commodity() const
	{
		return this->default_research_commodity;
	}

	int64_t get_research_cost_per_level() const
	{
		return this->research_cost_per_level;
	}

	const icon *get_tariff_icon() const
	{
		return this->tariff_icon;
	}

	const icon *get_treasure_fleet_icon() const
	{
		return this->treasure_fleet_icon;
	}
	
	const office *get_ruler_office() const
	{
		return this->ruler_office;
	}

	const office *get_heir_office() const
	{
		return this->heir_office;
	}

	const office *get_foreign_minister_office() const
	{
		return this->foreign_minister_office;
	}

	const office *get_interior_minister_office() const
	{
		return this->interior_minister_office;
	}

	const office *get_war_minister_office() const
	{
		return this->war_minister_office;
	}

	const portrait *get_foreign_minister_portrait() const
	{
		return this->foreign_minister_portrait;
	}

	const portrait *get_interior_minister_portrait() const
	{
		return this->interior_minister_portrait;
	}

	const portrait *get_war_minister_portrait() const
	{
		return this->war_minister_portrait;
	}

	const subject_type *get_default_unlanded_subject_type() const
	{
		return this->default_unlanded_subject_type;
	}

	const institution_type *get_ruling_party_institution_type() const
	{
		return this->ruling_party_institution_type;
	}

	const deity_slot *get_major_deity_slot() const
	{
		return this->major_deity_slot;
	}

	const QColor &get_map_blank_color() const
	{
		return this->map_blank_color;
	}

	const QColor &get_country_border_color() const
	{
		return this->country_border_color;
	}

	const QColor &get_selected_domain_color() const
	{
		return this->selected_domain_color;
	}

	const QColor &get_ocean_color() const
	{
		return this->ocean_color;
	}

	const QColor &get_minimap_ocean_color() const
	{
		return this->minimap_ocean_color;
	}

	const QColor &get_route_color() const
	{
		return this->route_color;
	}

	const QColor &get_diplomacy_state_color(const diplomacy_state state) const
	{
		const auto find_iterator = this->diplomacy_state_colors.find(state);
		if (find_iterator != this->diplomacy_state_colors.end()) {
			return find_iterator->second;
		}

		throw std::runtime_error(std::format("Failed to get color for diplomacy state: {}", std::to_underlying(state)));
	}

	const std::filesystem::path &get_river_image_filepath() const
	{
		return this->river_image_filepath;
	}

	void set_river_image_filepath(const std::filesystem::path &filepath);

	const std::filesystem::path &get_rivermouth_image_filepath() const
	{
		return this->rivermouth_image_filepath;
	}

	void set_rivermouth_image_filepath(const std::filesystem::path &filepath);

	const std::map<event_trigger, int> get_event_trigger_none_random_weights() const
	{
		return this->event_trigger_none_random_weights;
	}

	QString get_default_menu_background_filepath_qstring() const;
	void set_default_menu_background_filepath(const std::filesystem::path &filepath);

	Q_INVOKABLE void set_default_menu_background_filepath(const std::string &filepath)
	{
		this->set_default_menu_background_filepath(std::filesystem::path(filepath));
	}

	const decimillesimal_int &get_default_diplomatic_map_tile_scale() const
	{
		return this->default_diplomatic_map_tile_scale;
	}

	const commodity_unit *get_domain_income_unit() const
	{
		return this->domain_income_unit;
	}

	decimillesimal_int get_domain_income_unit_value() const;
	decimillesimal_int get_domain_maintenance_cost_for_domain_size(const int domain_size) const;

	const std::vector<int> &get_river_adjacency_subtiles(const terrain_adjacency &adjacency) const;
	void set_river_adjacency_subtiles(const terrain_adjacency &adjacency, const std::vector<int> &subtiles);
	int get_rivermouth_adjacency_tile(const terrain_adjacency &adjacency) const;
	void set_rivermouth_adjacency_tile(const terrain_adjacency &adjacency, const int tile);
	int get_route_adjacency_tile(const terrain_adjacency &adjacency) const;
	void set_route_adjacency_tile(const terrain_adjacency &adjacency, const int tile);

	const sound *get_click_sound() const
	{
		return this->click_sound;
	}

	const sound *get_error_sound() const
	{
		return this->error_sound;
	}

	const music *get_main_menu_music() const
	{
		return this->main_menu_music;
	}

signals:
	void changed();
	void scaled_tile_size_changed();

private:
	log_level min_log_level;
	QSize map_block_size = QSize(256, 256);
	QSize tile_size = QSize(64, 64);
	decimillesimal_int default_minimap_tile_scale = decimillesimal_int(1);
	const scenario *default_scenario = nullptr;
	int default_months_per_turn = 3;
	int evolutionary_months_per_turn = 3;
	std::map<int, int> months_per_turn_from_year;
	const terrain_type *default_base_terrain = nullptr;
	const terrain_type *unexplored_terrain = nullptr;
	const terrain_type *default_space_terrain = nullptr;
	bool exploration_enabled = true;
	const skill *exploration_skill = nullptr;
	const icon *exploration_icon = nullptr;
	std::chrono::months exploration_spread_religion_mtth{};
	std::chrono::months exploration_spread_technology_group_mtth{};
	commodity_map<int> holding_commodity_bonuses;
	commodity_map<int> river_holding_commodity_bonuses;
	const commodity *wealth_commodity = nullptr;
	const commodity *regency_commodity = nullptr;
	const commodity *piety_commodity = nullptr;
	const commodity *default_research_commodity = nullptr;
	int64_t research_cost_per_level = 0;
	const icon *tariff_icon = nullptr;
	const icon *treasure_fleet_icon = nullptr;
	const office *ruler_office = nullptr;
	const office *heir_office = nullptr;
	const office *foreign_minister_office = nullptr;
	const office *interior_minister_office = nullptr;
	const office *war_minister_office = nullptr;
	const portrait *foreign_minister_portrait = nullptr;
	const portrait *interior_minister_portrait = nullptr;
	const portrait *war_minister_portrait = nullptr;
	const subject_type *default_unlanded_subject_type = nullptr;
	const institution_type *ruling_party_institution_type = nullptr;
	const deity_slot *major_deity_slot = nullptr;
	QColor map_blank_color;
	QColor country_border_color;
	QColor selected_domain_color;
	QColor ocean_color;
	QColor minimap_ocean_color;
	QColor route_color;
	std::map<diplomacy_state, QColor> diplomacy_state_colors;
	std::filesystem::path river_image_filepath;
	std::filesystem::path rivermouth_image_filepath;
	std::filesystem::path route_image_filepath;
	std::map<event_trigger, int> event_trigger_none_random_weights; //the weight for no event happening for a given event trigger's random event selection
	std::filesystem::path default_menu_background_filepath;
	decimillesimal_int default_diplomatic_map_tile_scale = decimillesimal_int(1);
	const commodity_unit *domain_income_unit = nullptr;
	std::map<int, decimillesimal_int> domain_maintenance_cost_per_domain_size;
	std::map<terrain_adjacency, std::vector<int>> river_adjacency_subtiles;
	std::map<terrain_adjacency, int> rivermouth_adjacency_tiles;
	std::map<terrain_adjacency, int> route_adjacency_tiles;
	const sound *click_sound = nullptr;
	const sound *error_sound = nullptr;
	const music *main_menu_music = nullptr;
};

}
