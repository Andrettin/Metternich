#include "metternich.h"

#include "religion/deity_slot.h"

#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "engine_interface.h"
#include "game/game.h"
#include "religion/deity.h"
#include "ui/portrait.h"
#include "util/container_util.h"

namespace metternich {

void deity_slot::check() const
{
	if (this->get_deities().empty()) {
		throw std::runtime_error(std::format("Deity slot \"{}\" has no deities.", this->get_identifier()));
	}

	named_data_entry::check();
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
			const std::string modifier_string = new_idea->get_modifier_string(domain, false);

			engine_interface::get()->add_notification(std::format("{} Becomes Patron Deity", new_idea->get_name()), interior_minister_portrait, std::format("{}, {} has become a patron deity of our nation!{}{}", domain->get_game_data()->get_form_of_address(), new_idea->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
		} else if (old_idea != nullptr) {
			engine_interface::get()->add_notification(std::format("{} No Longer Patron Deity", old_idea->get_name()), interior_minister_portrait, std::format("{}, despite a long and proud history of being worshiped in our nation, the cult of {} has lost favor amongst our people, and declined to nothingness.", domain->get_game_data()->get_form_of_address(), old_idea->get_name()));
		}
	}

	co_return;
}

}

#include "moc_deity_slot.cpp"
