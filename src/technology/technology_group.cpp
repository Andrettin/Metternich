#include "metternich.h"

#include "technology/technology_group.h"

#include "technology/technology_group_history.h"

namespace metternich {

technology_group::technology_group(const std::string &identifier) : named_data_entry(identifier)
{
}

technology_group::~technology_group()
{
}

data_entry_history *technology_group::get_history_base()
{
	return this->history.get();
}

void technology_group::reset_history()
{
	this->history = make_qunique<technology_group_history>();
}

}

#include "moc_technology_group.cpp"
