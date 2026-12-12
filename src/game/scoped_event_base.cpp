#include "metternich.h"

#include "game/scoped_event_base.h"

#include "database/gsml_data.h"
#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "domain/domain_technology.h"
#include "domain/domain_turn_data.h"
#include "game/event.h"
#include "game/event_instance.h"
#include "game/event_option.h"
#include "game/event_random_group.h"
#include "game/event_trigger.h"
#include "game/game.h"
#include "game/province_event.h"
#include "map/province.h"
#include "map/province_game_data.h"
#include "map/province_map_data.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "script/condition/and_condition.h"
#include "script/context.h"
#include "script/effect/delayed_effect_instance.h"
#include "script/effect/effect_list.h"
#include "script/factor.h"
#include "script/mean_time_to_happen.h"
#include "technology/technology.h"
#include "util/assert_util.h"
#include "util/map_util.h"
#include "util/random.h"
#include "util/vector_random_util.h"

#include <QCoroSignal>

namespace metternich {

template <typename scope_type>
const std::vector<const scoped_event_base<scope_type> *> &scoped_event_base<scope_type>::get_trigger_events(const event_trigger trigger)
{
	static const std::vector<const scoped_event_base *> empty_list;
	return archimedes::map::get_or_default(scoped_event_base::trigger_events, trigger, empty_list);
}

template <typename scope_type>
const std::vector<const scoped_event_base<scope_type> *> &scoped_event_base<scope_type>::get_trigger_random_events(const event_trigger trigger)
{
	static const std::vector<const scoped_event_base *> empty_list;
	return archimedes::map::get_or_default(scoped_event_base::trigger_random_events, trigger, empty_list);
}

template <typename scope_type>
const scope_type *scoped_event_base<scope_type>::get_scope_from_context(const read_only_context &ctx)
{
	return std::get<const scope_type *>(ctx.root_scope);
}

template <typename scope_type>
bool scoped_event_base<scope_type>::is_player_scope(const scope_type *scope)
{
	if constexpr (std::is_same_v<scope_type, const character>) {
		return scope == game::get()->get_player_character();
	} else if constexpr (std::is_same_v<scope_type, const domain>) {
		return scope == game::get()->get_player_domain();
	} else if constexpr (std::is_same_v<scope_type, const province>) {
		return scope->get_game_data()->get_owner() == game::get()->get_player_domain();
	} else if constexpr (std::is_same_v<scope_type, const site>) {
		return scope->get_game_data()->get_owner() == game::get()->get_player_domain();
	}
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::check_events_for_scope(const scope_type *scope, const event_trigger trigger, const context &ctx)
{
	assert_throw(trigger != event_trigger::none);

	for (const scoped_event_base *event : scoped_event_base::get_trigger_events(trigger)) {
		if (!event->can_fire(scope, ctx)) {
			continue;
		}

		co_await event->fire(scope, ctx);
	}

	co_await scoped_event_base::check_random_events_for_scope(scope, ctx, scoped_event_base::get_trigger_random_events(trigger), 0);
	co_await scoped_event_base::check_random_event_groups_for_scope(scope, trigger, ctx);

	if (trigger == event_trigger::per_turn_pulse) {
		co_await scoped_event_base::check_mtth_events_for_scope(scope);
	}
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::check_events_for_scope(const scope_type *scope, const event_trigger trigger)
{
	co_await scoped_event_base<scope_type>::check_events_for_scope(scope, trigger, context(scope));
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::check_random_events_for_scope(const scope_type *scope, const context &ctx, const std::vector<const scoped_event_base *> &potential_events, const int delay)
{
	std::vector<const scoped_event_base *> random_events;

	for (const scoped_event_base *event : potential_events) {
		if (event == nullptr) {
			random_events.push_back(event);
			continue;
		}

		const int weight = event->get_random_weight_factor()->calculate(scope).to_int();

		for (int i = 0; i < weight; ++i) {
			random_events.push_back(event);
		}
	}

	while (!random_events.empty()) {
		const scoped_event_base *event = vector::get_random(random_events);

		if (event == nullptr) {
			//a null event represents no event happening for the player for this check
			break;
		}

		if (event->can_fire(scope, ctx)) {
			if (delay > 0) {
				auto delayed_effect = std::make_unique<delayed_effect_instance<scope_type>>(event, scope, ctx, delay);
				game::get()->add_delayed_effect(std::move(delayed_effect));
			} else {
				co_await event->fire(scope, ctx);
			}
			break;
		}

		std::erase(random_events, event);
	}
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::check_random_event_groups_for_scope(const scope_type *scope, const event_trigger trigger, const context &ctx)
{
	for (const event_random_group *random_group : event_random_group::get_all_of_trigger(trigger)) {
		const std::vector<const scoped_event_base *> &potential_events = random_group->get_events<scope_type>();
		if (potential_events.empty()) {
			continue;
		}

		co_await scoped_event_base::check_random_events_for_scope(scope, ctx, potential_events, random_group->get_delay(game::get()->get_year()));
	}
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::check_mtth_events_for_scope(const scope_type *scope)
{
	const read_only_context ctx(scope);

	for (const scoped_event_base *event : scoped_event_base::mtth_events) {
		if constexpr (std::is_same_v<scope_type, const province>) {
			if (event->is_from_neighbor()) {
				for (const province *nearby_province : scope->get_map_data()->get_nearby_provinces()) {
					if (scope->get_game_data()->get_owner() != nullptr && !scope->get_game_data()->get_owner()->get_game_data()->is_province_explored(nearby_province)) {
						continue;
					}

					read_only_context event_ctx(scope);
					event_ctx.source_scope = nearby_province;
					co_await scoped_event_base::check_mtth_event_for_scope(event, scope, event_ctx);
				}

				continue;
			}
		}

		co_await scoped_event_base::check_mtth_event_for_scope(event, scope, ctx);
	}
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::check_mtth_event_for_scope(const scoped_event_base *event, const scope_type *scope, const read_only_context &ctx)
{
	if (!event->can_fire(scope, ctx)) {
		co_return;
	}

	const std::optional<decimillesimal_int> mtth = event->calculate_mean_time_to_happen(scope);
	if (!mtth.has_value()) {
		co_return;
	}

	bool should_fire = false;

	if (mtth <= 1) {
		should_fire = true;
	} else {
		const int64_t fire_chance = (decimillesimal_int(1) / mtth.value()).get_value();
		assert_throw(fire_chance > 0);
		should_fire = random::get()->generate(10000) < fire_chance;
	}

	if (should_fire) {
		co_await event->fire(scope, context(scope));

		if constexpr (std::is_same_v<scope_type, const province>) {
			const province_event *province_event = static_cast<const metternich::province_event *>(event);
			if (province_event->get_spread_technology() != nullptr && scope->get_game_data()->get_owner() != nullptr) {
				scope->get_game_data()->get_owner()->get_turn_data()->add_province_spread_technology(scope, province_event->get_spread_technology());
			}
		}
	}
}

template <typename scope_type>
scoped_event_base<scope_type>::scoped_event_base()
{
}

template <typename scope_type>
scoped_event_base<scope_type>::~scoped_event_base()
{
}

template <typename scope_type>
bool scoped_event_base<scope_type>::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "random_weight_factor") {
		this->random_weight_factor = std::make_unique<factor<std::remove_const_t<scope_type>>>();
		this->random_weight_factor->process_gsml_data(scope);
		return true;
	} else if (tag == "mean_time_to_happen") {
		this->mean_time_to_happen = std::make_unique<metternich::mean_time_to_happen<std::remove_const_t<scope_type>>>();
		scope.process(this->mean_time_to_happen.get());
		return true;
	} else if (tag == "monthly_chance") {
		this->monthly_chance = std::make_unique<metternich::factor<std::remove_const_t<scope_type>>>();
		scope.process(this->monthly_chance.get());
		return true;
	} else if (tag == "yearly_chance") {
		this->yearly_chance = std::make_unique<metternich::factor<std::remove_const_t<scope_type>>>();
		scope.process(this->yearly_chance.get());
		return true;
	} else if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<std::remove_const_t<scope_type>>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
		return true;
	} else if (tag == "immediate_effects") {
		this->immediate_effects = std::make_unique<effect_list<scope_type>>();
		this->immediate_effects->process_gsml_data(scope);
		return true;
	} else if (tag == "option") {
		auto option = std::make_unique<event_option<scope_type>>();
		scope.process(option.get());
		this->add_option(std::move(option));
		return true;
	} else {
		return false;
	}
}

template <typename scope_type>
void scoped_event_base<scope_type>::initialize()
{
	if (this->get_random_group() != nullptr) {
		this->get_random_group()->add_event(this);
	} else if (this->get_trigger() != event_trigger::none) {
		if (this->is_random()) {
			scoped_event_base::trigger_random_events[this->get_trigger()].push_back(this);
		} else {
			scoped_event_base::trigger_events[this->get_trigger()].push_back(this);
		}
	} else if (this->get_mean_time_to_happen() != nullptr || this->get_monthly_chance() != nullptr || this->get_yearly_chance() != nullptr) {
		scoped_event_base::mtth_events.push_back(this);
	}

	if (this->get_option_count() == 0) {
		//add an empty option
		this->add_option(std::make_unique<event_option<scope_type>>());
	}
}

template <typename scope_type>
void scoped_event_base<scope_type>::check() const
{
	if (this->get_random_weight_factor() != nullptr) {
		this->get_random_weight_factor()->check();
	}

	if (this->get_mean_time_to_happen() != nullptr) {
		this->get_mean_time_to_happen()->check();

		if (this->get_trigger() != event_trigger::none) {
			throw std::runtime_error("Event \"" + this->get_identifier() + "\" has both a mean time to happen and a trigger.");
		}

		if (this->get_random_group() != nullptr) {
			throw std::runtime_error("Event \"" + this->get_identifier() + "\" has both a mean time to happen and a random group.");
		}
	}

	if (this->get_monthly_chance() != nullptr) {
		this->get_monthly_chance()->check();
	}

	if (this->get_yearly_chance() != nullptr) {
		this->get_yearly_chance()->check();
	}

	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}

	if (this->immediate_effects != nullptr) {
		this->immediate_effects->check();
	}

	for (const std::unique_ptr<event_option<scope_type>> &option : this->get_options()) {
		option->check();
	}
}

template <typename scope_type>
void scoped_event_base<scope_type>::set_random_weight(const int weight)
{
	if (weight != 0) {
		this->random_weight_factor = std::make_unique<factor<std::remove_const_t<scope_type>>>(weight);
	} else {
		this->random_weight_factor.reset();
	}
}

template <typename scope_type>
void scoped_event_base<scope_type>::set_mean_time_to_happen(std::unique_ptr<metternich::mean_time_to_happen<std::remove_const_t<scope_type>>> &&mtth)
{
	this->mean_time_to_happen = std::move(mtth);
}

template <typename scope_type>
void scoped_event_base<scope_type>::set_monthly_chance(std::unique_ptr<metternich::factor<std::remove_const_t<scope_type>>> &&monthly_chance)
{
	this->monthly_chance = std::move(monthly_chance);
}

template <typename scope_type>
void scoped_event_base<scope_type>::set_yearly_chance(std::unique_ptr<metternich::factor<std::remove_const_t<scope_type>>> &&yearly_chance)
{
	this->yearly_chance = std::move(yearly_chance);
}

template <typename scope_type>
std::optional<decimillesimal_int> scoped_event_base<scope_type>::calculate_mean_time_to_happen(const scope_type *scope) const
{
	decimillesimal_int mtth;

	if (this->get_mean_time_to_happen() != nullptr) {
		mtth = this->get_mean_time_to_happen()->calculate(scope, game::get()->get_year());
	} else if (this->get_monthly_chance() != nullptr) {
		const decimillesimal_int monthly_chance = this->get_monthly_chance()->calculate(scope);
		if (monthly_chance <= 0) {
			return std::nullopt;
		}

		mtth = decimillesimal_int(100) / monthly_chance;
		mtth /= game::get()->get_current_months_per_turn();
	} else if (this->get_yearly_chance() != nullptr) {
		const decimillesimal_int yearly_chance = this->get_yearly_chance()->calculate(scope);
		if (yearly_chance <= 0) {
			return std::nullopt;
		}

		const decimillesimal_int quarterly_chance = yearly_chance / 4;
		mtth = decimillesimal_int(100) / quarterly_chance;
		mtth /= game::get()->get_current_quarters_per_turn();
	} else {
		assert_throw(false);
	}

	if constexpr (std::is_same_v<scope_type, const province>) {
		const province_event *province_event = static_cast<const metternich::province_event *>(this);
		if (province_event->get_discovery_technology() != nullptr && scope->get_game_data()->get_owner() != nullptr) {
			const domain *province_owner = scope->get_game_data()->get_owner();
			const decimillesimal_int research_speed_modifier = decimillesimal_int(province_owner->get_technology()->get_research_speed_modifier() + province_owner->get_technology()->get_technology_category_research_speed_modifier(province_event->get_discovery_technology()->get_category()) + province_owner->get_technology()->get_technology_subcategory_research_speed_modifier(province_event->get_discovery_technology()->get_subcategory()));
			if (research_speed_modifier != 0) {
				mtth *= 100;
				mtth /= decimillesimal_int::max(100 + research_speed_modifier, 1);
			}
		} else if (province_event->get_spread_technology() != nullptr && scope->get_game_data()->get_technology_category_spread_modifier(province_event->get_spread_technology()->get_category()) != 0) {
			mtth *= 100;
			mtth /= std::max(100 + scope->get_game_data()->get_technology_category_spread_modifier(province_event->get_spread_technology()->get_category()), 1);
		}
	}

	return mtth;
}

template <typename scope_type>
void scoped_event_base<scope_type>::set_conditions(std::unique_ptr<and_condition<std::remove_const_t<scope_type>>> &&conditions)
{
	this->conditions = std::move(conditions);
}

template <typename scope_type>
bool scoped_event_base<scope_type>::can_fire(const scope_type *scope, const read_only_context &ctx) const
{
	if (this->fires_only_once() && game::get()->has_fired_event(this->get_event_pointer())) {
		return false;
	}

	if (this->get_conditions() != nullptr && !this->get_conditions()->check(scope, ctx)) {
		return false;
	}

	return true;
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::do_immediate_effects(scope_type *scope, context &ctx) const
{
	if (this->immediate_effects != nullptr) {
		co_await this->immediate_effects->do_effects(scope, ctx);
	}
}

template <typename scope_type>
void scoped_event_base<scope_type>::add_option(std::unique_ptr<event_option<scope_type>> &&option)
{
	this->options.push_back(std::move(option));
}

template <typename scope_type>
bool scoped_event_base<scope_type>::is_option_available(const int option_index, const read_only_context &ctx) const
{
	const and_condition<std::remove_const_t<scope_type>> *conditions = this->get_options().at(option_index)->get_conditions();

	if (conditions == nullptr) {
		return true;
	}

	const scope_type *scope = scoped_event_base::get_scope_from_context(ctx);

	return conditions->check(scope, ctx);
}

template <typename scope_type>
const std::string &scoped_event_base<scope_type>::get_option_name(const int option_index) const
{
	return this->get_options().at(option_index)->get_name();
}

template <typename scope_type>
std::string scoped_event_base<scope_type>::get_option_tooltip(const int option_index, const read_only_context &ctx) const
{
	return this->get_options().at(option_index)->get_tooltip(ctx);
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::do_option_effects(const int option_index, context &ctx) const
{
	const scope_type *scope = scoped_event_base::get_scope_from_context(ctx);
	co_await this->get_options().at(option_index)->do_effects(scope, ctx);
}

template <typename scope_type>
QCoro::Task<void> scoped_event_base<scope_type>::fire(const scope_type *scope, const context &ctx) const
{
	if (this->fires_only_once()) {
		assert_throw(!game::get()->has_fired_event(this->get_event_pointer()));
	}

	game::get()->add_fired_event(this->get_event_pointer());

	context event_ctx = ctx;

	co_await this->do_immediate_effects(scope, event_ctx);

	if (scoped_event_base::is_player_scope(scope) && !this->is_hidden()) {
		event_instance *event_instance = this->create_instance(event_ctx);
		co_await qCoro(const_cast<metternich::event_instance *>(event_instance), &event_instance::finished);
	} else {
		//the event doesn't need to be displayed for AIs; instead, it is processed immediately
		//pick a random option out of the available ones
		std::vector<const event_option<scope_type> *> options;

		for (const std::unique_ptr<event_option<scope_type>> &option : this->get_options()) {
			if (option->get_conditions() != nullptr && !option->get_conditions()->check(scope, event_ctx)) {
				continue;
			}

			options.push_back(option.get());
		}

		if (!options.empty()) {
			const event_option<scope_type> *option = vector::get_random(options);
			co_await option->do_effects(scope, event_ctx);
		}
	}
}

template class scoped_event_base<const character>;
template class scoped_event_base<const domain>;
template class scoped_event_base<const province>;
template class scoped_event_base<const site>;

}
