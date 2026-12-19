#include "metternich.h"

#include "character/character_package.h"

#include "database/defines.h"
#include "economy/commodity.h"
#include "item/item_type.h"
#include "script/condition/and_condition.h"
#include "spell/spell.h"

namespace metternich {

character_package::character_package(const std::string &identifier) : data_entry(identifier)
{
}

character_package::~character_package()
{
}

void character_package::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();
	const std::string &value = property.get_value();

	if (key == "wealth") {
		const auto &[wealth_variant, wealth_unit] = defines::get()->get_wealth_commodity()->string_to_value_variant_with_unit(value);
		this->wealth_variant = wealth_variant;
		this->wealth_unit = wealth_unit;
	} else {
		data_entry::process_gsml_property(property);
	}
}

void character_package::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "conditions") {
		auto conditions = std::make_unique<and_condition<character>>();
		conditions->process_gsml_data(scope);
		this->conditions = std::move(conditions);
	} else if (tag == "items") {
		scope.to_vector(this->items);
	} else if (tag == "spells") {
		scope.to_vector(this->spells);
	} else {
		data_entry::process_gsml_scope(scope);
	}
}

}

#include "moc_character_package.cpp"
