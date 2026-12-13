#include "metternich.h"

#include "domain/policy_type.h"

#include "domain/policy.h"

namespace metternich {

void policy_type::check() const
{
	if (this->get_policies().empty()) {
		throw std::runtime_error(std::format("Policy type \"{}\" has no policies.", this->get_identifier()));
	}

	named_data_entry::check();
}

}

#include "moc_policy_type.cpp"
