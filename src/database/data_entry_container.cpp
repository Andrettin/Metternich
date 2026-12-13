#include "metternich.h"

#include "database/data_entry_container.h"

#include "character/character_attribute.h"
#include "character/character_stat.h"
#include "character/damage_reduction_type.h"
#include "character/domain_skill.h"
#include "character/monster_type.h"
#include "character/save_type.h"
#include "character/skill.h"
#include "character/skill_group.h"
#include "character/status_effect.h"
#include "character/trait.h"
#include "character/trait_type.h"
#include "culture/cultural_group.h"
#include "culture/culture_base.h"
#include "domain/domain_attribute.h"
#include "domain/institution_type.h"
#include "domain/office.h"
#include "domain/policy.h"
#include "domain/subject_type.h"
#include "economy/commodity_unit.h"
#include "economy/employment_capacity_type.h"
#include "economy/employment_type.h"
#include "game/game_rule.h"
#include "infrastructure/construction_type.h"
#include "infrastructure/holding_type.h"
#include "item/enchantment.h"
#include "item/item_class.h"
#include "item/item_creation_type.h"
#include "item/item_material.h"
#include "item/item_slot.h"
#include "item/item_type.h"
#include "item/object_type.h"
#include "map/province_feature.h"
#include "map/site_attribute.h"
#include "map/site_feature.h"
#include "religion/divine_domain.h"
#include "species/species.h"
#include "technology/technology_category.h"
#include "technology/technology_subcategory.h"
#include "unit/civilian_unit_type.h"

namespace metternich {

template <typename T>
bool data_entry_compare<T>::operator()(const T *lhs, const T *rhs) const
{
	if (lhs == nullptr || rhs == nullptr) {
		return lhs == nullptr && rhs != nullptr;
	}

	return lhs->get_identifier() < rhs->get_identifier();
}

template struct data_entry_compare<character_attribute>;
template struct data_entry_compare<character_stat>;
template struct data_entry_compare<civilian_unit_type>;
template struct data_entry_compare<commodity_unit>;
template struct data_entry_compare<construction_type>;
template struct data_entry_compare<cultural_group>;
template struct data_entry_compare<culture_base>;
template struct data_entry_compare<damage_reduction_type>;
template struct data_entry_compare<divine_domain>;
template struct data_entry_compare<domain_attribute>;
template struct data_entry_compare<domain_skill>;
template struct data_entry_compare<employment_capacity_type>;
template struct data_entry_compare<employment_type>;
template struct data_entry_compare<enchantment>;
template struct data_entry_compare<game_rule>;
template struct data_entry_compare<holding_type>;
template struct data_entry_compare<institution_type>;
template struct data_entry_compare<item_class>;
template struct data_entry_compare<item_creation_type>;
template struct data_entry_compare<item_material>;
template struct data_entry_compare<item_slot>;
template struct data_entry_compare<item_type>;
template struct data_entry_compare<monster_type>;
template struct data_entry_compare<named_data_entry>;
template struct data_entry_compare<object_type>;
template struct data_entry_compare<office>;
template struct data_entry_compare<policy>;
template struct data_entry_compare<province_feature>;
template struct data_entry_compare<save_type>;
template struct data_entry_compare<site_attribute>;
template struct data_entry_compare<site_feature>;
template struct data_entry_compare<skill>;
template struct data_entry_compare<skill_group>;
template struct data_entry_compare<species>;
template struct data_entry_compare<status_effect>;
template struct data_entry_compare<subject_type>;
template struct data_entry_compare<technology_category>;
template struct data_entry_compare<technology_subcategory>;
template struct data_entry_compare<trait>;
template struct data_entry_compare<trait_type>;

}
