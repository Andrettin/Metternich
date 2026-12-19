#include "metternich.h"

#include "domain/idea_slot_container.h"

#include "domain/idea_slot.h"

namespace metternich {

bool idea_slot_compare::operator()(const idea_slot *lhs, const idea_slot *rhs) const
{
	if (lhs->get_idea_slot_type_name() != rhs->get_idea_slot_type_name()) {
		return lhs->get_idea_slot_type_name() < rhs->get_idea_slot_type_name();
	}

	return lhs->get_identifier() < rhs->get_identifier();
}

}
