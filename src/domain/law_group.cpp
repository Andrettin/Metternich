#include "metternich.h"

#include "domain/law_group.h"

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "domain/domain_game_data.h"
#include "domain/domain_government.h"
#include "domain/law.h"
#include "domain/succession_gender_type.h"
#include "domain/succession_type.h"
#include "economy/province_taxation_type.h"
#include "engine_interface.h"
#include "game/game.h"
#include "ui/portrait.h"
#include "util/container_util.h"

namespace metternich {

void law_group::check() const
{
	if (this->get_laws().empty()) {
		throw std::runtime_error(std::format("Law group \"{}\" has no laws.", this->get_identifier()));
	}

	if (this->get_default_law() == nullptr) {
		throw std::runtime_error(std::format("Law group \"{}\" has no default law.", this->get_identifier()));
	}

	if (this->get_default_law()->get_group() != this) {
		throw std::runtime_error(std::format("The default law for law group \"{}\" does not belong to the group.", this->get_identifier()));
	}
}

const std::vector<const law *> &law_group::get_laws() const
{
	return this->laws;
}

QVariantList law_group::get_laws_qvariant_list() const
{
	return container::to_qvariant_list(this->get_laws());
}

void law_group::add_law(const law *law)
{
	this->laws.push_back(law);

	this->add_idea(law);
}

QCoro::Task<void> law_group::on_idea_changed_for_domain(const domain *domain, const idea *old_idea, const idea *new_idea) const
{
	Q_UNUSED(old_idea);

	if (new_idea != nullptr) {
		const law *new_law = static_cast<const law *>(new_idea);

		if (new_law->get_succession_type() != succession_type::none) {
			co_await domain->get_government()->set_succession_type(new_law->get_succession_type());
		}

		if (new_law->get_succession_gender_type() != succession_gender_type::none) {
			co_await domain->get_government()->set_succession_gender_type(new_law->get_succession_gender_type());
		}

		if (new_law->get_province_taxation_type() != province_taxation_type::none) {
			domain->get_economy()->set_province_taxation_type(new_law->get_province_taxation_type());
		}

		if (domain == game::get()->get_player_domain()) {
			const portrait *interior_minister_portrait = domain->get_government()->get_interior_minister_portrait();
			const std::string modifier_string = new_law->get_modifier_string(domain, false);

			engine_interface::get()->add_notification(std::format("{} Enacted", new_law->get_name()), interior_minister_portrait, std::format("{}, the {} law has come into effect!{}{}", domain->get_game_data()->get_form_of_address(), new_law->get_name(), !modifier_string.empty() ? "\n\n" : "", modifier_string));
		}
	}

	co_await domain->get_game_data()->check_government_type();

	if (game::get()->is_running()) {
		co_await domain->get_government()->check_institutions();
	}
}

}

#include "moc_law_group.cpp"
