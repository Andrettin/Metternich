#include "metternich.h"

#include "infrastructure/building_item_slot.h"

#include "character/character.h"
#include "character/character_game_data.h"
#include "database/gsml_data.h"
#include "domain/domain.h"
#include "domain/domain_economy.h"
#include "infrastructure/building_slot.h"
#include "item/item.h"
#include "item/item_creation_type.h"
#include "map/site.h"
#include "map/site_game_data.h"
#include "util/assert_util.h"
#include "util/container_util.h"
#include "util/dice.h"
#include "util/random.h"

namespace metternich {

std::map<item_key, std::vector<building_item_slot *>> building_item_slot::item_slots_to_map(const std::vector<building_item_slot *> &item_slots)
{
	std::map<item_key, std::vector<building_item_slot *>> item_slot_map;

	for (building_item_slot *item_slot : item_slots) {
		if (item_slot->get_item() == nullptr) {
			continue;
		}

		item_slot_map[item_slot->get_item()->to_item_key()].push_back(item_slot);
	}

	return item_slot_map;
}

QVariantList building_item_slot::item_slots_to_qvariant_list(const std::vector<building_item_slot *> &item_slots)
{
	const std::map<item_key, std::vector<building_item_slot *>> item_slot_map = building_item_slot::item_slots_to_map(item_slots);

	QVariantList qvariant_list;

	for (const auto &[item_key, keyed_item_slots] : item_slot_map) {
		QVariantMap qvariant_map;

		qvariant_map["key"] = item_key.to_qvariant_map();
		qvariant_map["value"] = container::to_qvariant_list(keyed_item_slots);

		qvariant_list.push_back(std::move(qvariant_map));
	}

	return qvariant_list;
}

building_item_slot::building_item_slot(const metternich::item_creation_type *item_creation_type, const metternich::building_slot *building_slot)
	: item_creation_type(item_creation_type), building_slot(building_slot)
{
	assert_throw(this->get_item_creation_type() != nullptr);
	assert_throw(this->get_building_slot() != nullptr);
}

building_item_slot::building_item_slot(const gsml_data &scope, const metternich::building_slot *building_slot)
	: building_item_slot(item_creation_type::get(scope.get_tag()), building_slot)
{
	scope.process(this);
}

building_item_slot::~building_item_slot()
{
}

void building_item_slot::process_gsml_property(const gsml_property &property)
{
	const std::string &key = property.get_key();

	throw std::runtime_error(std::format("Invalid building item slot property: \"{}\".", key));
}

void building_item_slot::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "item") {
		this->item = make_qunique<metternich::item>(scope);
	} else {
		throw std::runtime_error(std::format("Invalid building item slot scope: \"{}\".", tag));
	}
}

gsml_data building_item_slot::to_gsml_data() const
{
	gsml_data data(this->get_item_creation_type()->get_identifier());

	if (this->get_item() != nullptr) {
		data.add_child("item", this->get_item()->to_gsml_data());
	}

	return data;
}

void building_item_slot::create_item()
{
	static constexpr dice creation_chance_dice(1, 100);

	if (!this->get_item_creation_type()->is_mundane()) { //mundane item slots are always refilled
		const int creation_chance_result = random::get()->roll_dice(creation_chance_dice);

		if (creation_chance_result <= 50) {
			return;
		}
	}

	auto created_item = this->get_item_creation_type()->create_item(this->get_building_slot()->get_holding());

	if (created_item == nullptr) {
		return;
	}

	this->set_item(std::move(created_item));
}

void building_item_slot::set_item(qunique_ptr<metternich::item> &&item)
{
	this->item = std::move(item);
	emit item_changed();
}

qunique_ptr<item> building_item_slot::take_item()
{
	assert_throw(this->get_item() != nullptr);

	auto item = std::move(this->item);
	emit item_changed();
	return item;
}

bool building_item_slot::can_buy_item(const metternich::character *buyer)
{
	if (this->get_item() == nullptr) {
		return false;
	}

	if (!this->get_building_slot()->get_holding()->get_game_data()->is_accessible_for_character(buyer)) {
		return false;
	}
	
	decimillesimal_int item_price = this->get_item()->get_price();
	if (buyer->get_game_data()->is_ruler()) {
		item_price = buyer->get_game_data()->get_domain()->get_economy()->get_inflated_value(item_price);
	}

	return buyer->get_game_data()->get_wealth() >= item_price;
}

QCoro::Task<void> building_item_slot::buy_item_coro(const metternich::character *buyer)
{
	decimillesimal_int item_price = this->get_item()->get_price();
	if (buyer->get_game_data()->is_ruler()) {
		item_price = buyer->get_game_data()->get_domain()->get_economy()->get_inflated_value(item_price);
	}

	buyer->get_game_data()->change_wealth(-item_price);
	co_await buyer->get_game_data()->add_item(this->take_item());
}

}

#include "moc_building_item_slot.cpp"
