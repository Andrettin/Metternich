#include "metternich.h"

#include "domain/institution_type.h"

#include "database/defines.h"
#include "domain/domain.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/institution.h"
#include "engine_interface.h"
#include "game/game.h"
#include "ui/portrait.h"
#include "util/container_util.h"

namespace metternich {

void institution_type::initialize()
{
	if (this->get_slot_name().empty()) {
		this->set_slot_name(this->get_name());
	}

	named_data_entry::initialize();
}

void institution_type::check() const
{
	if (this->get_institutions().empty()) {
		throw std::runtime_error(std::format("Institution type \"{}\" has no institutions.", this->get_identifier()));
	}

	named_data_entry::check();
}

const std::vector<const institution *> &institution_type::get_institutions() const
{
	return this->institutions;
}

QVariantList institution_type::get_institutions_qvariant_list() const
{
	return container::to_qvariant_list(this->get_institutions());
}

void institution_type::add_institution(const institution *institution)
{
	this->institutions.push_back(institution);

	this->add_idea(institution);
}

QCoro::Task<void> institution_type::on_idea_changed_for_domain(const domain *domain, const idea *old_idea, const idea *new_idea) const
{
	if (domain == game::get()->get_player_domain()) {
		const metternich::portrait *interior_minister_portrait = domain->get_government()->get_interior_minister_portrait();

		if (new_idea != nullptr) {
			const std::string modifier_string = new_idea->get_modifier_string(domain, false);

			if (static_cast<const institution *>(new_idea)->get_type() == defines::get()->get_ruling_party_institution_type()) {
				engine_interface::get()->add_notification(std::format("The {} Rises to Power", new_idea->get_name()), interior_minister_portrait, std::format("{}, the {} has become our ruling party!{}{}", domain->get_game_data()->get_form_of_address(), new_idea->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
			} else {
				engine_interface::get()->add_notification(std::format("The {} Becomes Influential", new_idea->get_name()), interior_minister_portrait, std::format("{}, the {} has become influential with our government!{}{}", domain->get_game_data()->get_form_of_address(), new_idea->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
			}
		} else if (old_idea != nullptr) {
			engine_interface::get()->add_notification(std::format("{} Abolished", old_idea->get_name()), interior_minister_portrait, std::format("{}, despite a long and proud history in our nation, the {} has lost its ability to function, and has been abolished.", domain->get_game_data()->get_form_of_address(), old_idea->get_name()));
		}
	}

	co_return;
}

}

#include "moc_institution_type.cpp"
