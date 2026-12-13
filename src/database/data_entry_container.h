#pragma once

namespace archimedes {
	class game_rule;
	class named_data_entry;
}

namespace metternich {

template <typename T>
struct data_entry_compare final
{
	bool operator()(const T *lhs, const T *rhs) const;
};

template <typename T>
using data_entry_set = std::set<const T *, data_entry_compare<T>>;

template <typename T, typename U>
using data_entry_map = std::map<const T *, U, data_entry_compare<T>>;

class character_attribute;
class character_class;
class character_stat;
class civilian_unit_type;
class commodity_unit;
class construction_type;
class cultural_group;
class culture_base;
class damage_reduction_type;
class divine_domain;
class domain_attribute;
class domain_skill;
class employment_capacity_type;
class employment_type;
class enchantment;
class holding_type;
class institution_type;
class item_class;
class item_creation_type;
class item_material;
class item_slot;
class item_type;
class monster_type;
class object_type;
class office;
class policy;
class province_feature;
class save_type;
class site_attribute;
class site_feature;
class skill;
class skill_group;
class species;
class status_effect;
class subject_type;
class technology_category;
class technology_subcategory;
class trait;
class trait_type;

extern template struct data_entry_compare<character_attribute>;
extern template struct data_entry_compare<character_class>;
extern template struct data_entry_compare<character_stat>;
extern template struct data_entry_compare<civilian_unit_type>;
extern template struct data_entry_compare<commodity_unit>;
extern template struct data_entry_compare<construction_type>;
extern template struct data_entry_compare<cultural_group>;
extern template struct data_entry_compare<culture_base>;
extern template struct data_entry_compare<damage_reduction_type>;
extern template struct data_entry_compare<divine_domain>;
extern template struct data_entry_compare<domain_attribute>;
extern template struct data_entry_compare<domain_skill>;
extern template struct data_entry_compare<employment_capacity_type>;
extern template struct data_entry_compare<employment_type>;
extern template struct data_entry_compare<enchantment>;
extern template struct data_entry_compare<game_rule>;
extern template struct data_entry_compare<holding_type>;
extern template struct data_entry_compare<institution_type>;
extern template struct data_entry_compare<item_class>;
extern template struct data_entry_compare<item_creation_type>;
extern template struct data_entry_compare<item_material>;
extern template struct data_entry_compare<item_slot>;
extern template struct data_entry_compare<item_type>;
extern template struct data_entry_compare<monster_type>;
extern template struct data_entry_compare<named_data_entry>;
extern template struct data_entry_compare<object_type>;
extern template struct data_entry_compare<office>;
extern template struct data_entry_compare<policy>;
extern template struct data_entry_compare<province_feature>;
extern template struct data_entry_compare<save_type>;
extern template struct data_entry_compare<site_attribute>;
extern template struct data_entry_compare<site_feature>;
extern template struct data_entry_compare<skill>;
extern template struct data_entry_compare<skill_group>;
extern template struct data_entry_compare<species>;
extern template struct data_entry_compare<status_effect>;
extern template struct data_entry_compare<subject_type>;
extern template struct data_entry_compare<technology_category>;
extern template struct data_entry_compare<technology_subcategory>;
extern template struct data_entry_compare<trait>;
extern template struct data_entry_compare<trait_type>;

}
