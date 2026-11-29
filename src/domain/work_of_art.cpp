#include "metternich.h"

#include "domain/work_of_art.h"

#include "database/gsml_data.h"
#include "domain/work_of_art_type.h"
#include "game/domain_event.h"
#include "game/event_option.h"
#include "game/event_trigger.h"
#include "script/condition/and_condition.h"
#include "script/condition/has_character_condition.h"
#include "script/effect/effect_list.h"
#include "script/mean_time_to_happen.h"
#include "util/string_util.h"

namespace metternich {

work_of_art::work_of_art(const std::string &identifier)
	: named_data_entry(identifier)
{
}

work_of_art::~work_of_art()
{
}

void work_of_art::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<domain>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "effects") {
		auto effects = std::make_unique<effect_list<const domain>>();
		effects->process_gsml_data(scope);
		this->effects = std::move(effects);
	} else if (tag == "mean_time_to_happen") {
		this->mean_time_to_happen = std::make_unique<metternich::mean_time_to_happen<domain>>();
		scope.process(this->mean_time_to_happen.get());
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void work_of_art::initialize()
{
	domain_event *event = domain_event::add(this->get_identifier(), this->get_module());
	event->set_name(this->get_name());
	event->set_portrait(this->get_portrait());
	if (!this->get_description().empty()) {
		event->set_description(this->get_description());
	} else {
		if (this->get_creator() != nullptr) {
			event->set_description(std::format("{} has {} a new {}, {}!", this->get_creator()->get_full_name(), get_work_of_art_type_creation_adjective(this->get_type()), string::lowered(get_work_of_art_type_name(this->get_type())), this->get_name()));
		} else {
			event->set_description(std::format("A new {}, {}, has been {}!", string::lowered(get_work_of_art_type_name(this->get_type())), this->get_name(), get_work_of_art_type_creation_adjective(this->get_type())));
		}
	}
	event->set_only_once(true);

	if (this->mean_time_to_happen != nullptr) {
		event->set_mean_time_to_happen(std::move(this->mean_time_to_happen));
	} else {
		event->set_trigger(event_trigger::per_turn_pulse);
	}

	auto event_conditions = std::make_unique<and_condition<domain>>();
	if (this->get_creator() != nullptr) {
		event_conditions->add_condition(std::make_unique<has_character_condition>(this->get_creator()));
	}
	if (this->conditions != nullptr) {
		event_conditions->add_condition(std::move(this->conditions));
		this->conditions = nullptr;
	}
	event->set_conditions(std::move(event_conditions));

	auto event_option = std::make_unique<metternich::event_option<const domain>>();
	if (this->effects != nullptr) {
		event_option->add_effects(std::move(this->effects));
		this->effects = nullptr;
	}
	event->add_option(std::move(event_option));

	event->initialize();

	this->event = event;

	named_data_entry::initialize();
}

void work_of_art::check() const
{
	if (this->get_type() == work_of_art_type::none) {
		throw std::runtime_error(std::format("Work of art \"{}\" has no type.", this->get_identifier()));
	}

	if (this->get_portrait() == nullptr) {
		throw std::runtime_error(std::format("Work of art \"{}\" has no portrait.", this->get_identifier()));
	}

	named_data_entry::check();
}

}

#include "moc_work_of_art.cpp"
