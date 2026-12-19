#include "metternich.h"

#include "domain/law.h"

#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "domain/domain_government.h"
#include "domain/law_group.h"
#include "domain/succession_gender_type.h"
#include "domain/succession_type.h"
#include "economy/commodity.h"
#include "economy/province_taxation_type.h"
#include "script/condition/and_condition.h"
#include "script/effect/effect_list.h"
#include "util/map_util.h"
#include "util/string_util.h"

namespace metternich {

law::law(const std::string &identifier) : named_data_entry(identifier)
{
}

law::~law()
{
}

void law::process_gsml_property(const gsml_property &property)
{
	if (!idea::process_gsml_property(property)) {
		named_data_entry::process_gsml_property(property);
	}
}

void law::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "commodity_costs") {
		commodity::parse_values(scope, this->commodity_costs);
	} else if (tag == "gain_conditions") {
		auto conditions = std::make_unique<and_condition<domain>>();
		conditions->process_gsml_data(scope);
		this->gain_conditions = std::move(conditions);
	} else if (tag == "effects") {
		auto effects = std::make_unique<effect_list<const domain>>();
		effects->process_gsml_data(scope);
		this->effects = std::move(effects);
	} else if (!idea::process_gsml_scope(scope)) {
		named_data_entry::process_gsml_scope(scope);
	}
}

void law::initialize()
{
	if (this->group != nullptr) {
		this->group->add_law(this);
	}

	idea::initialize();

	named_data_entry::initialize();
}

void law::check() const
{
	if (this->get_group() == nullptr) {
		throw std::runtime_error(std::format("Law \"{}\" has no law group.", this->get_identifier()));
	}

	if (this->get_icon() == nullptr) {
		throw std::runtime_error(std::format("Law \"{}\" has no icon.", this->get_identifier()));
	}

	if (this->get_modifier() == nullptr && this->get_succession_type() == succession_type::none && this->get_succession_gender_type() == succession_gender_type::none && this->get_province_taxation_type() == province_taxation_type::none) {
		throw std::runtime_error(std::format("Law \"{}\" has no modifier, and does not affect succession or province taxation.", this->get_identifier()));
	}

	if (this->get_gain_conditions() != nullptr) {
		this->get_gain_conditions()->check_validity();
	}

	if (this->get_effects() != nullptr) {
		this->get_effects()->check();
	}

	idea::check();
}

const idea_slot *law::get_idea_slot() const
{
	return this->get_group();
}

QVariantList law::get_commodity_costs_qvariant_list() const
{
	return archimedes::map::to_qvariant_list(this->get_commodity_costs());
}

commodity_map<decimillesimal_int> law::get_commodity_costs_for_domain(const domain *domain) const
{
	commodity_map<decimillesimal_int> costs = this->get_commodity_costs();

	for (auto &[commodity, cost] : costs) {
		cost *= domain->get_government()->get_total_law_cost_modifier();
		cost /= 100;
	}

	domain->get_economy()->apply_inflation_to_costs(costs);

	return costs;
}

QString law::get_commodity_costs_for_domain_qstring(const metternich::domain *domain) const
{
	const commodity_map<decimillesimal_int> costs = this->get_commodity_costs_for_domain(domain);

	std::string str;

	for (const auto &[commodity, cost] : costs) {
		if (!str.empty()) {
			str += ", ";
		}

		str += commodity->value_to_string(cost, false);
	}

	return QString::fromStdString(str);
}

std::string law::get_modifier_string(const domain *domain, const bool single_line) const
{
	std::string str = idea::get_modifier_string(domain, single_line);

	const std::string_view separator = single_line ? ", " : "\n";

	if (this->get_succession_type() != succession_type::none) {
		if (!str.empty()) {
			str += separator;
		}

		str += std::format("{} Succession", string::from_snake_case(magic_enum::enum_name(this->get_succession_type())));
	}

	if (this->get_succession_gender_type() != succession_gender_type::none) {
		if (!str.empty()) {
			str += separator;
		}

		str += std::format("{} Succession", get_succession_gender_type_name(this->get_succession_gender_type()));
	}

	if (this->get_province_taxation_type() != province_taxation_type::none) {
		if (!str.empty()) {
			str += separator;
		}

		str += std::string(get_province_taxation_type_name(this->get_province_taxation_type()));
	}

	if (this->get_effects() != nullptr && !domain->get_government()->has_law(this)) {
		if (!str.empty()) {
			str += separator;
		}

		str += this->get_effects()->get_effects_single_line_string(domain, read_only_context(domain));
	}

	return str;
}

QString law::get_modifier_qstring(const domain *domain) const
{
	return QString::fromStdString(this->get_modifier_string(domain, true));
}

}

#include "moc_law.cpp"
