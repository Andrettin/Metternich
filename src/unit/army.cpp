#include "metternich.h"

#include "unit/army.h"

#include "character/character.h"
#include "character/character_game_data.h"
#include "character/party.h"
#include "database/gsml_data.h"
#include "domain/domain.h"
#include "domain/domain_diplomacy.h"
#include "domain/domain_government.h"
#include "engine_interface.h"
#include "game/battle.h"
#include "game/game.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "script/context.h"
#include "ui/icon.h"
#include "ui/icon_container.h"
#include "ui/portrait.h"
#include "unit/military_unit.h"
#include "unit/military_unit_domain.h"
#include "unit/military_unit_type.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/map_util.h"
#include "util/log_util.h"
#include "util/vector_util.h"

namespace metternich {

std::vector<const character *> army::get_characters(const std::vector<military_unit *> &military_units)
{
	std::vector<const character *> characters;

	for (const military_unit *military_unit : military_units) {
		characters.push_back(military_unit->get_character());
	}

	return characters;
}

army::army(const std::vector<military_unit *> &military_units, target_variant &&target)
	: military_units(military_units)
{
	assert_throw(!this->get_military_units().empty());

	this->domain = this->get_military_units().at(0)->get_owner();

	for (military_unit *military_unit : this->get_military_units()) {
		assert_throw(military_unit->get_army() == nullptr);
		military_unit->set_army(this);
	}

	this->set_target(std::move(target));
}

army::~army()
{
	if (!this->get_military_units().empty()) {
		log::log_error(std::format("Destroying army with {} military units (expected 0).", this->get_military_units().size()));
	}

	assert_log(std::holds_alternative<std::monostate>(this->target));
}

army::army(const gsml_data &scope)
{
	scope.process(this);
}

void army::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "domain") {
		this->domain = domain::get(value);
	} else if (key == "target_province") {
		this->set_target(province::get(value));
	} else if (key == "target_site") {
		this->set_target(site::get(value));
	} else {
		throw std::runtime_error(std::format("Invalid army property: \"{}\".", key));
	}
}

void army::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	throw std::runtime_error(std::format("Invalid army scope: \"{}\".", tag));
}

gsml_data army::to_gsml_data() const
{
	gsml_data data;

	data.add_property("domain", this->domain->get_identifier());

	if (this->get_target_province() != nullptr) {
		data.add_property("target_province", this->get_target_province()->get_identifier());
	} else if (this->get_target_site() != nullptr) {
		data.add_property("target_site", this->get_target_site()->get_identifier());
	}

	return data;
}

void army::clear()
{
	for (military_unit *military_unit : this->get_military_units()) {
		assert_throw(military_unit->get_army() == this);
		military_unit->set_army(nullptr);
	}
	this->military_units.clear();

	std::visit([this](auto &&target_value) {
		using target_type = std::decay_t<decltype(target_value)>;

		static_assert(std::is_same_v<target_type, std::monostate> || std::is_same_v<target_type, const province *> || std::is_same_v<target_type, const site *>, "Invalid target variant type.");

		if constexpr (std::is_same_v<target_type, const province *>) {
			target_value->get_game_data()->remove_entering_army(this);
		} else if constexpr (std::is_same_v<target_type, const site *>) {
			target_value->get_game_data()->remove_visiting_army(this);
		}
	}, this->target);

	this->target = std::monostate();
}

QCoro::Task<void> army::do_turn()
{
	if (this->get_target_province() != nullptr) {
		const province *target_province = this->get_target_province();

		const std::vector<military_unit *> &province_military_units = target_province->get_game_data()->get_military_units();

		std::vector<military_unit *> garrison;
		for (military_unit *military_unit : province_military_units) {
			if (military_unit->get_type()->is_transporter()) {
				//transporters cannot be used to defend provinces
				continue;
			}

			if (!target_province->is_water_zone() && military_unit->get_domain() == military_unit_domain::water) {
				//ships anchored in land provinces cannot be used to defend them
				continue;
			}

			if (military_unit->is_hostile_to(this->get_domain())) {
				garrison.push_back(military_unit);
			}
		}

		bool success = true;
		const bool can_conquer_province = this->get_domain()->get_diplomacy()->can_attack(target_province->get_game_data()->get_owner());

		if (!garrison.empty() || can_conquer_province) {
			if (!garrison.empty()) {
				auto defending_army = make_qunique<army>(garrison, std::monostate());
				auto battle = make_qunique<metternich::battle>(this, defending_army.get(), QSize());
				battle->set_location(target_province->get_game_data()->get_provincial_capital());

				const int fortification_defense = target_province->get_game_data()->get_fortification_defense();
				battle->set_fortification_defense(fortification_defense);

				const metternich::domain *scope = this->get_domain();
				if (defending_army->get_domain() == game::get()->get_player_domain()) {
					scope = defending_army->get_domain();
				}
				battle->set_scope(scope);
				context battle_ctx;
				battle_ctx.root_scope = scope;
				battle_ctx.in_combat = true;
				battle->set_context(battle_ctx);

				co_await battle->initialize();

				QFuture<bool> success_future = battle->get_future();

				if (this->get_domain() == game::get()->get_player_domain() || defending_army->get_domain() == game::get()->get_player_domain()) {
					game::get()->set_current_combat(std::move(battle));
				} else {
					QTimer::singleShot(0, [battle = std::move(battle)]() -> QCoro::Task<void> {
						co_await battle->start_coro();
					});
				}

				success = co_await success_future;

				defending_army->clear();
			} else {
				success = true;

				const portrait *war_minister_portrait = game::get()->get_player_domain()->get_government()->get_war_minister_portrait();
				if (this->get_domain() == game::get()->get_player_domain()) {
					engine_interface::get()->add_notification("Victory!", war_minister_portrait, std::format("We have won a battle in {}!", target_province->get_game_data()->get_current_cultural_name()));
				}
			}

			if (success && can_conquer_province) {
				co_await target_province->get_game_data()->set_owner(this->get_domain());
			}
		}

		if (success) {
			const std::vector<military_unit *> military_units = this->get_military_units();
			for (military_unit *military_unit : military_units) {
				this->remove_military_unit(military_unit);
				co_await military_unit->move_to_province(target_province);
			}
		}
	} else if (this->get_target_site() != nullptr) {
		const site *target_site = this->get_target_site();
		site_game_data *target_site_game_data = target_site->get_game_data();
		if (target_site_game_data->can_be_visited_by(this->get_domain())) {
			if (!this->get_military_units().empty()) {
				co_await target_site_game_data->explore_ruin(this);
			}
		}
	}
}

void army::set_target(target_variant &&target)
{
	this->target = std::move(target);

	std::visit([this](auto &&target_value) {
		using target_type = std::decay_t<decltype(target_value)>;

		static_assert(std::is_same_v<target_type, std::monostate> || std::is_same_v<target_type, const province *> || std::is_same_v<target_type, const site *>, "Invalid target variant type.");

		if constexpr (std::is_same_v<target_type, const province *>) {
			target_value->get_game_data()->add_entering_army(this);
		} else if constexpr (std::is_same_v<target_type, const site *>) {
			assert_throw(target_value->get_game_data()->can_be_visited_by(this->get_domain()));

			target_value->get_game_data()->add_visiting_army(this);
		}
	}, this->target);
}

QVariantList army::get_military_units_qvariant_list() const
{
	return container::to_qvariant_list(this->get_military_units());
}

void army::add_military_unit(military_unit *military_unit)
{
	if (vector::contains(this->get_military_units(), military_unit)) {
		throw std::runtime_error(std::format("Tried to add military unit \"{}\" to an army, but it is already a part of it.", military_unit->get_name()));
	}

	this->military_units.push_back(military_unit);

	military_unit->set_army(this);

	if (game::get()->is_running()) {
		emit military_units_changed();
	}
}

void army::remove_military_unit(military_unit *military_unit)
{
	if (!vector::contains(this->get_military_units(), military_unit)) {
		throw std::runtime_error(std::format("Tried to remove military unit \"{}\" from an army, but it is not a part of it.", military_unit->get_name()));
	}

	std::erase(this->military_units, military_unit);

	military_unit->set_army(nullptr);

	if (game::get()->is_running()) {
		emit military_units_changed();
	}
}

military_unit_type_map<int> army::get_military_unit_type_counts() const
{
	military_unit_type_map<int> type_counts;

	for (const military_unit *military_unit : this->get_military_units()) {
		++type_counts[military_unit->get_type()];
	}

	return type_counts;
}

int army::get_score() const
{
	int score = 0;

	for (const military_unit *military_unit : this->get_military_units()) {
		score += military_unit->get_score();
	}

	return score;
}

const character *army::get_commander() const
{
	for (const military_unit *military_unit : this->get_military_units()) {
		if (military_unit->get_character() == nullptr) {
			continue;
		}

		return military_unit->get_character();
	}

	return nullptr;
}

std::vector<const character *> army::get_characters() const
{
	return army::get_characters(this->get_military_units());
}

std::unique_ptr<party> army::to_party() const
{
	return std::make_unique<party>(this->get_characters());
}

QCoro::Task<void> army::gain_experience(int64_t experience)
{
	std::vector<const character *> commanders;
	for (const military_unit *military_unit : this->get_military_units()) {
		if (military_unit->get_character() != nullptr) {
			commanders.push_back(military_unit->get_character());
		}
	}

	if (!commanders.empty()) {
		//commanders get a 25% share of experience (plus their share as a fighting unit)
		const int64_t commander_experience = experience * 25 / 100;

		for (const character *commander : commanders) {
			co_await commander->get_game_data()->gain_experience(commander_experience / static_cast<int>(commanders.size()));
		}

		experience -= commander_experience;
	}

	for (military_unit *military_unit : this->get_military_units()) {
		co_await military_unit->gain_experience(experience / static_cast<int>(this->get_military_units().size()));
	}
}

const character *army::get_best_skill_character(const skill *skill) const
{
	int best_skill_value = 0;
	const character *best_skill_character = nullptr;

	for (const character *character : this->get_characters()) {
		if (best_skill_character == nullptr || character->get_game_data()->get_effective_skill_value(skill) > best_skill_value) {
			best_skill_character = character;
			best_skill_value = character->get_game_data()->get_effective_skill_value(skill);
		}
	}

	return best_skill_character;
}

const icon *army::get_military_unit_icon() const
{
	icon_map<int> icon_counts;

	for (const military_unit *military_unit : this->get_military_units()) {
		++icon_counts[military_unit->get_icon()];
	}

	const std::optional<const icon *> best_icon = archimedes::map::get_highest_value_key(icon_counts);
	assert_throw(best_icon.has_value() && best_icon.value() != nullptr);

	return best_icon.value();
}

}

#include "moc_army.cpp"
