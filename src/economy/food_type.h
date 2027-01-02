#pragma once

namespace metternich {

enum class food_type {
	none,
	starch,
	meat,
	fruit
};

inline std::string_view get_food_type_name(const food_type type)
{
	switch (type) {
		case food_type::starch:
			return "Starch";
		case food_type::meat:
			return "Meat";
		case food_type::fruit:
			return "Fruit";
		default:
			break;
	}

	throw std::runtime_error(std::format("Invalid food type: \"{}\".", std::to_underlying(type)));
}

}

Q_DECLARE_METATYPE(metternich::food_type)
