#pragma once

namespace metternich {

enum class luxury_type {
	none,
	alcohol
};

inline std::string_view get_luxury_type_name(const luxury_type type)
{
	switch (type) {
		case luxury_type::alcohol:
			return "Alcohol";
		default:
			break;
	}

	throw std::runtime_error(std::format("Invalid luxury type: \"{}\".", std::to_underlying(type)));
}

}

Q_DECLARE_METATYPE(metternich::luxury_type)
