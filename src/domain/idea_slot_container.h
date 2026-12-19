#pragma once

namespace metternich {

class idea_slot;

struct idea_slot_compare final
{
	bool operator()(const idea_slot *lhs, const idea_slot *rhs) const;
};

using idea_slot_set = std::set<const idea_slot *, idea_slot_compare>;

template <typename T>
using idea_slot_map = std::map<const idea_slot *, T, idea_slot_compare>;

}
