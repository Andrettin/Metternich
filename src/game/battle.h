#pragma once

#include "game/combat_base.h"
#include "script/context.h"
#include "util/dice.h"
#include "util/qunique_ptr.h"

Q_MOC_INCLUDE("unit/military_unit.h")

namespace archimedes {
	template <int N>
	class fractional_int;

	using centesimal_int = fractional_int<2>;
}

namespace metternich {

class army;
class battle;
class domain;
class military_unit;

template <typename scope_type>
class effect_list;

struct battle_tile final : public combat_tile_base
{
	explicit battle_tile(const terrain_type *base_terrain, const terrain_type *terrain);

	virtual bool is_occupied() const override
	{
		return this->unit != nullptr;
	}

	military_unit *unit = nullptr;
};

class battle_unit_info final : public combat_unit_info_base
{
	Q_OBJECT

	Q_PROPERTY(const metternich::military_unit* unit READ get_unit CONSTANT)

public:
	explicit battle_unit_info(const military_unit *unit, const bool defender);

	const military_unit *get_unit() const
	{
		return this->unit;
	}

	virtual const icon *get_icon() const override;
	virtual int get_hit_points() const override;
	virtual int get_max_hit_points() const override;
	virtual int get_range() const override;
	virtual const character *get_character() const override;
	virtual bool is_player_unit() const override;
	virtual bool is_player_enemy() const override;

	const std::string &get_type_name() const;

	const effect_list<const domain> *get_kill_effects() const
	{
		return this->kill_effects;
	}

	void set_kill_effects(const effect_list<const domain> *kill_effects)
	{
		this->kill_effects = kill_effects;
	}

signals:
	void pos_changed();
	void remaining_movement_changed();

private:
	const military_unit *unit = nullptr;
	const effect_list<const domain> *kill_effects = nullptr;
};

class battle final : public combat_base
{
	Q_OBJECT

public:
	static constexpr dice initiative_dice = dice(1, 20);

	struct result final
	{
		bool attacker_victory = false;
		int64_t experience_award = 0;
	};

	static centesimal_int length_to_battle_tile_length(const int length);
	static centesimal_int length_to_battle_range(const int length);

	explicit battle(army *attacking_army, army *defending_army, const QSize &map_size);
	~battle();

	Q_INVOKABLE virtual bool is_battle() const override
	{
		return true;
	}

	virtual int get_max_range_of_units() const override;
	virtual int get_spell_range(const spell *spell) const override;

	void set_fortification_defense(const int fortification_defense)
	{
		this->fortification_defense = fortification_defense;
	}

	void set_defender_neutral(const bool defender_neutral)
	{
		this->defender_neutral = defender_neutral;
	}

	void set_surprise(const bool surprise)
	{
		this->surprise = surprise;
	}

	void set_attacker_to_hit_modifier(const int modifier)
	{
		this->attacker_to_hit_modifier = modifier;
	}

	void set_defender_to_hit_modifier(const int modifier)
	{
		this->defender_to_hit_modifier = modifier;
	}

	void set_scope(const domain *scope)
	{
		this->scope = scope;
	}

	void set_context(const context &ctx)
	{
		this->ctx = ctx;
	}
	void set_victory_effects(const effect_list<const domain> *victory_effects)
	{
		this->victory_effects = victory_effects;
	}

	void set_defeat_effects(const effect_list<const domain> *defeat_effects)
	{
		this->defeat_effects = defeat_effects;
	}

	virtual QVariantList get_unit_infos_qvariant_list() const override;
	battle_unit_info *get_unit_info(const military_unit *unit) const;
	void remove_unit_info(const military_unit *unit);

	[[nodiscard]] QCoro::Task<void> initialize();
	[[nodiscard]] QCoro::Task<void> deploy_units(std::vector<military_unit *> units, const bool defenders);

	Q_INVOKABLE QCoro::QmlTask start()
	{
		return this->start_coro();
	}

	[[nodiscard]] QCoro::Task<void> start_coro();

	[[nodiscard]] QCoro::Task<void> do_round(std::unordered_map<const military_unit *, int> &next_round_initiative_modifiers);

	[[nodiscard]] QCoro::Task<int64_t> do_unit_round(military_unit *unit, std::vector<military_unit *> &killed_units, const int to_hit_modifier, int &next_round_initiative_modifier);

	const military_unit *choose_enemy(const military_unit *unit, const std::vector<military_unit *> &enemies) const;

	[[nodiscard]] QCoro::Task<int64_t> do_unit_attack(const military_unit *unit, military_unit *enemy, army *enemy_army, std::vector<military_unit *> &killed_units, const int to_hit_modifier);

	[[nodiscard]] QCoro::Task<int64_t> do_unit_spellcast(const military_unit *unit, const spell *spell, military_unit *target, std::vector<military_unit *> &killed_units, const int to_hit_modifier);

	[[nodiscard]] QCoro::Task<void> on_unit_killed(const battle_unit_info *dead_unit_info, const army *dead_unit_army, const std::string &dead_unit_type_name, const character *dead_unit_character, const military_unit *killer);

	void notify_result();
	[[nodiscard]] QCoro::Task<void> process_result();

	[[nodiscard]] QCoro::Task<void> on_ended_coro();

	Q_INVOKABLE QCoro::QmlTask on_ended()
	{
		return this->on_ended_coro();
	}

	virtual battle_tile &get_tile(const QPoint &tile_pos) override;
	virtual const battle_tile &get_tile(const QPoint &tile_pos) const override;
	virtual std::string get_tile_text(const QPoint &tile_pos) const override;
	virtual std::string get_tile_middle_text(const QPoint &tile_pos) const override;
	virtual combat_unit_info_base *get_tile_unit(const QPoint &tile_pos) const override;

	virtual bool is_attacker_defeated() const override;
	virtual bool is_defender_defeated() const override;

	[[nodiscard]] QCoro::Task<void> move_unit_to(military_unit *unit, const QPoint tile_pos);

	virtual bool is_current_unit_in_enemy_range_at(const QPoint &tile_pos) const override;

	const site *get_location() const;

	void set_location(const site *location)
	{
		this->location = location;
	}

private:
	army *attacking_army = nullptr;
	army *defending_army = nullptr;
	int fortification_defense = 0;
	bool defender_neutral = false; //the defender will not attack until attacked first
	bool surprise = false;
	int attacker_to_hit_modifier = 0;
	int defender_to_hit_modifier = 0;
	battle::result result;
	int64_t attacker_experience_award = 0;
	int64_t defender_experience_award = 0;
	const site *location = nullptr;
	const domain *scope = nullptr;
	context ctx;
	const effect_list<const domain> *victory_effects = nullptr;
	const effect_list<const domain> *defeat_effects = nullptr;
	std::vector<battle_tile> tiles;
	std::map<const military_unit *, qunique_ptr<battle_unit_info>> unit_infos;
};

}
