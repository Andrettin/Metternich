#include "metternich.h"

#include "domain/institution.h"

#include "database/defines.h"
#include "domain/institution_trait.h"
#include "domain/institution_type.h"
#include "domain/policy.h"
#include "domain/policy_type.h"
#include "script/condition/and_condition.h"
#include "script/factor.h"
#include "script/modifier.h"
#include "technology/technology.h"
#include "util/string_util.h"
#include "util/vector_util.h"

namespace metternich {

institution::institution(const std::string &identifier) : named_data_entry(identifier)
{
}

institution::~institution()
{
}

void institution::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();
	const std::vector<std::string> &values = scope.get_values();

	if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<domain>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "traits") {
		for (const std::string &value : values) {
			this->traits.push_back(institution_trait::get(value));
		}
	} else if (tag == "modifier") {
		auto modifier = std::make_unique<metternich::modifier<const domain>>();
		modifier->process_gsml_data(scope);
		this->modifier = std::move(modifier);
	} else if (tag == "ai_chance") {
		auto factor = std::make_unique<metternich::factor<domain>>(100);
		factor->process_gsml_data(scope);
		this->ai_chance = std::move(factor);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void institution::initialize()
{
	if (this->type != nullptr) {
		this->type->add_institution(this);
	}

	if (this->required_technology != nullptr) {
		this->required_technology->add_enabled_institution(this);
	}

	if (this->obsolescence_technology != nullptr) {
		this->obsolescence_technology->add_disabled_institution(this);
	}

	std::sort(this->traits.begin(), this->traits.end(), [this](const institution_trait *lhs, const institution_trait *rhs) {
		if (lhs->get_policy() != rhs->get_policy()) {
			if (lhs->get_policy() == nullptr) {
				return false;
			} else if (rhs->get_policy() == nullptr) {
				return true;
			}

			return lhs->get_policy()->get_type()->get_identifier() < rhs->get_policy()->get_type()->get_identifier();
		}

		return lhs->get_identifier() < rhs->get_identifier();
	});

	if (this->ai_chance == nullptr) {
		this->ai_chance = std::make_unique<factor<domain>>(100);
	}

	named_data_entry::initialize();
}

void institution::check() const
{
	if (this->get_type() == nullptr) {
		throw std::runtime_error(std::format("Institution \"{}\" has no institution type.", this->get_identifier()));
	}

	if (this->get_portrait() == nullptr) {
		throw std::runtime_error(std::format("Institution \"{}\" has no portrait.", this->get_identifier()));
	}

	if (this->get_type() == defines::get()->get_ruling_party_institution_type()) {
		if (this->get_ideology() == nullptr) {
			throw std::runtime_error(std::format("Institution \"{}\" belongs to the party institution type, but has no ideology.", this->get_identifier()));
		}
	} else {
		if (this->get_ideology() != nullptr) {
			throw std::runtime_error(std::format("Institution \"{}\" has an ideology, but does not belong to the party institution type.", this->get_identifier()));
		}

		for (const institution_trait *trait : this->get_traits()) {
			if (trait->get_policy() != nullptr) {
				throw std::runtime_error(std::format("Institution \"{}\" has a policy trait, but does not belong to the party institution type.", this->get_identifier()));
			}
		}
	}

	if (this->get_modifier() == nullptr && this->get_traits().empty()) {
		throw std::runtime_error(std::format("Institution \"{}\" has neither a modifier nor traits.", this->get_identifier()));
	}

	std::map<const institution_trait *, int> trait_counts;
	std::map<const policy_type *, int> policy_type_counts;
	for (const institution_trait *trait : this->get_traits()) {
		const int &trait_count = ++trait_counts[trait];
		if (trait_count > 1) {
			throw std::runtime_error(std::format("Institution \"{}\" has the trait \"{}\" multiple times.", this->get_identifier(), trait->get_identifier()));
		}

		if (trait->get_policy() != nullptr) {
			const int &policy_type_count = ++policy_type_counts[trait->get_policy()->get_type()];
			if (policy_type_count > 1) {
				throw std::runtime_error(std::format("Institution \"{}\" has multiple policy traits of the same type.", this->get_identifier()));
			}
		}
	}

	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}

	named_data_entry::check();
}

bool institution::has_trait(const institution_trait *trait) const
{
	return vector::contains(this->get_traits(), trait);
}

QString institution::get_modifier_string(const metternich::domain *domain, const bool single_line) const
{
	std::string str;

	if (this->get_modifier() != nullptr) {
		str += single_line ? this->get_modifier()->get_single_line_string(domain) : this->get_modifier()->get_string(domain);
	}

	for (const institution_trait *trait : this->get_traits()) {
		if (!single_line) {
			if (!str.empty()) {
				str += "\n\n";
			}

			str += string::highlight(trait->get_name());
		}

		if (trait->get_modifier() != nullptr) {
			if (single_line) {
				if (!str.empty()) {
					str += ", ";
				}
			} else {
				str += "\n";
			}

			str += single_line ? trait->get_modifier()->get_single_line_string(domain) : trait->get_modifier()->get_string(domain, 1, 1);
		}
	}

	return QString::fromStdString(str);
}

QCoro::Task<void> institution::apply_modifier(const domain *domain, const int multiplier) const
{
	if (this->get_modifier() != nullptr) {
		co_await this->get_modifier()->apply(domain, multiplier);
	}

	for (const institution_trait *trait : this->get_traits()) {
		if (trait->get_modifier() != nullptr) {
			co_await trait->get_modifier()->apply(domain, multiplier);
		}
	}
}

decimillesimal_int institution::calculate_ai_chance(const domain *domain) const
{
	decimillesimal_int ai_chance;
	if (this->ai_chance != nullptr) {
		ai_chance = this->ai_chance->calculate(domain);
	}

	for (const institution_trait *trait : this->get_traits()) {
		if (trait->get_ai_chance() != nullptr) {
			ai_chance = trait->get_ai_chance()->calculate(domain, ai_chance);
		}
	}

	return ai_chance;
}

}

#include "moc_institution.cpp"
