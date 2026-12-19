#include "metternich.h"

#include "domain/domain_rank.h"

#include "script/condition/and_condition.h"

namespace metternich {

domain_rank::domain_rank(const std::string &identifier) : named_data_entry(identifier)
{
}

domain_rank::~domain_rank()
{
}

void domain_rank::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<domain>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

void domain_rank::check() const
{
	if (this->get_conditions() != nullptr) {
		this->get_conditions()->check_validity();
	}
}

}

#include "moc_domain_rank.cpp"
