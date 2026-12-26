#include "metternich.h"

#include "religion/deity_slot.h"

#include "culture/culture.h"
#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "engine_interface.h"
#include "game/game.h"
#include "religion/deity.h"
#include "religion/religion.h"
#include "ui/portrait.h"
#include "util/container_util.h"
#include "util/string_util.h"
#include "util/vector_util.h"

namespace metternich {

void deity_slot::check() const
{
	if (this->get_deities().empty()) {
		throw std::runtime_error(std::format("Deity slot \"{}\" has no deities.", this->get_identifier()));
	}

	named_data_entry::check();
}

std::string deity_slot::get_slot_name(const domain *domain) const
{
	std::string slot_name = this->get_name();
	if (domain != nullptr && domain->get_game_data()->get_religion() != nullptr) {
		string::replace(slot_name, "Deity", domain->get_game_data()->get_religion()->get_deity_name());
	}
	return slot_name;
}

const std::vector<const deity *> &deity_slot::get_deities() const
{
	return this->deities;
}

QVariantList deity_slot::get_deities_qvariant_list() const
{
	return container::to_qvariant_list(this->get_deities());
}

void deity_slot::add_deity(const deity *deity)
{
	this->deities.push_back(deity);

	this->add_idea(deity);
}

QCoro::Task<void> deity_slot::on_idea_changed_for_domain(const domain *domain, const idea *old_idea, const idea *new_idea) const
{
	if (domain == game::get()->get_player_domain()) {
		const metternich::portrait *interior_minister_portrait = domain->get_government()->get_interior_minister_portrait();

		if (new_idea != nullptr) {
			const deity *new_deity = static_cast<const deity *>(new_idea);
			const std::string &deity_name = new_deity->get_cultural_name(domain->get_game_data()->get_culture());
			const std::string modifier_string = new_idea->get_modifier_string(domain, false);

			engine_interface::get()->add_notification(std::format("{} Becomes Patron {}", deity_name, new_idea->get_idea_type_name(domain)), interior_minister_portrait, std::format("{}, {} has become a patron {} of our nation!{}{}", domain->get_game_data()->get_form_of_address(), deity_name, string::lowered(new_idea->get_idea_type_name(domain)), !modifier_string.empty() ? "\n\n" : "", modifier_string));
		} else if (old_idea != nullptr) {
			const deity *old_deity = static_cast<const deity *>(old_idea);
			const std::string &deity_name = old_deity->get_cultural_name(domain->get_game_data()->get_culture());
			const religion *deity_religion = vector::contains(old_deity->get_religions(), domain->get_game_data()->get_religion()) ? domain->get_game_data()->get_religion() : old_deity->get_religions().front();
			const std::string_view religion_deity_name = deity_religion->get_deity_name();

			engine_interface::get()->add_notification(std::format("{} No Longer Patron {}", deity_name, religion_deity_name), interior_minister_portrait, std::format("{}, despite a long and proud history of being {} in our nation, the cult of {} has lost favor amongst our people, and declined to nothingness.", domain->get_game_data()->get_form_of_address(), deity_religion->is_monotheistic() ? "venerated" : "worshiped", deity_name));
		}
	}

	co_return;
}

}

#include "moc_deity_slot.cpp"
