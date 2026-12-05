#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "economy/commodity_container.h"
#include "map/terrain_type_container.h"
#include "unit/military_unit_type_container.h"
#include "util/centesimal_int.h"
#include "util/decimillesimal_int.h"

Q_MOC_INCLUDE("character/monster_type.h")
Q_MOC_INCLUDE("culture/cultural_group.h")
Q_MOC_INCLUDE("culture/culture.h")
Q_MOC_INCLUDE("economy/commodity.h")
Q_MOC_INCLUDE("sound/sound.h")
Q_MOC_INCLUDE("technology/technology.h")
Q_MOC_INCLUDE("ui/icon.h")
Q_MOC_INCLUDE("unit/military_unit_class.h")

namespace metternich {

class cultural_group;
class culture;
class domain;
class icon;
class military_unit_class;
class monster_type;
class promotion;
class sound;
class technology;
enum class battle_resolution_type;
enum class military_unit_category;
enum class military_unit_domain;
enum class military_unit_stat;

class military_unit_type final : public named_data_entry, public data_type<military_unit_type>
{
	Q_OBJECT

	Q_PROPERTY(metternich::military_unit_class* unit_class MEMBER unit_class NOTIFY changed)
	Q_PROPERTY(metternich::culture* culture MEMBER culture NOTIFY changed)
	Q_PROPERTY(metternich::cultural_group* cultural_group MEMBER cultural_group NOTIFY changed)
	Q_PROPERTY(const metternich::icon* icon MEMBER icon READ get_icon NOTIFY changed)
	Q_PROPERTY(const metternich::monster_type* monster_type MEMBER monster_type NOTIFY changed)
	Q_PROPERTY(const metternich::commodity* manpower_commodity MEMBER manpower_commodity NOTIFY changed)
	Q_PROPERTY(qint64 experience_award MEMBER experience_award READ get_experience_award NOTIFY changed)
	Q_PROPERTY(archimedes::centesimal_int consumption MEMBER consumption READ get_consumption NOTIFY changed)
	Q_PROPERTY(metternich::technology* required_technology MEMBER required_technology NOTIFY changed)
	Q_PROPERTY(const metternich::sound* melee_attack_sound MEMBER melee_attack_sound READ get_melee_attack_sound NOTIFY changed)
	Q_PROPERTY(const metternich::sound* ranged_attack_sound MEMBER ranged_attack_sound READ get_ranged_attack_sound NOTIFY changed)
	Q_PROPERTY(const metternich::sound* death_sound MEMBER death_sound READ get_death_sound NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "military_unit_type";
	static constexpr const char property_class_identifier[] = "metternich::military_unit_type*";
	static constexpr const char database_folder[] = "military_unit_types";

public:
	explicit military_unit_type(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const military_unit_class *get_unit_class() const
	{
		return this->unit_class;
	}

	military_unit_category get_category() const;
	military_unit_domain get_domain() const;

	bool is_infantry() const;
	bool is_cavalry() const;
	bool is_artillery() const;
	bool is_ship() const;
	bool is_transporter() const;
	bool is_character() const;
	bool is_monster() const;

	const metternich::culture *get_culture() const
	{
		return this->culture;
	}

	const metternich::cultural_group *get_cultural_group() const
	{
		return this->cultural_group;
	}

	const metternich::icon *get_icon() const
	{
		return this->icon;
	}

	bool is_selectable() const;

	void initialize_stats_from_monster_type(int &hit_dice_count);

	const std::vector<battle_resolution_type> &get_battle_resolution_types() const
	{
		return this->battle_resolution_types;
	}

	const std::map<military_unit_stat, centesimal_int> &get_stats() const
	{
		return this->stats;
	}

	const centesimal_int &get_stat(const military_unit_stat stat) const;
	centesimal_int get_stat_for_domain(const military_unit_stat stat, const domain *domain) const;
	centesimal_int get_display_stat_for_domain(const military_unit_stat stat, const domain *domain) const;
	Q_INVOKABLE QVariantList get_stats_for_domain_qvariant_list(const domain *domain) const;

	int64_t get_experience_award() const
	{
		return this->experience_award;
	}

	const centesimal_int &get_consumption() const
	{
		return this->consumption;
	}

	const technology *get_required_technology() const
	{
		return this->required_technology;
	}

	const commodity_map<decimillesimal_int> &get_commodity_costs() const
	{
		return this->commodity_costs;
	}

	const commodity_map<decimillesimal_int> &get_maintenance_commodity_costs() const
	{
		return this->maintenance_commodity_costs;
	}

	const std::vector<const promotion *> &get_free_promotions() const
	{
		return this->free_promotions;
	}

	const military_unit_type_set &get_upgrades() const
	{
		return this->upgrades;
	}

	const terrain_type_set &get_allowed_terrains() const
	{
		return this->allowed_terrains;
	}

	int get_score() const;

	const sound *get_melee_attack_sound() const
	{
		return this->melee_attack_sound;
	}

	const sound *get_ranged_attack_sound() const
	{
		return this->ranged_attack_sound;
	}

	const sound *get_death_sound() const
	{
		return this->death_sound;
	}

signals:
	void changed();

private:
	military_unit_class *unit_class = nullptr;
	metternich::culture *culture = nullptr;
	metternich::cultural_group *cultural_group = nullptr;
	const metternich::icon *icon = nullptr;
	const metternich::monster_type *monster_type = nullptr; //the monster type for the individuals composing this unit type
	const commodity *manpower_commodity = nullptr;
	std::vector<battle_resolution_type> battle_resolution_types;
	std::map<military_unit_stat, centesimal_int> stats;
	int64_t experience_award = 0;
	centesimal_int consumption;
	technology *required_technology = nullptr;
	commodity_map<decimillesimal_int> commodity_costs;
	commodity_map<decimillesimal_int> maintenance_commodity_costs; //commodities paid per turn as maintenance for the military unit
	std::vector<const promotion *> free_promotions;
	military_unit_type_set upgrades;
	terrain_type_set allowed_terrains;
	const sound *melee_attack_sound = nullptr;
	const sound *ranged_attack_sound = nullptr;
	const sound *death_sound = nullptr;
};

}
