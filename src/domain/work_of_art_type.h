#pragma once

namespace metternich {

enum class work_of_art_type {
	none,
	chronicle,
	hymnal,
	icon,
	motet,
	novel,
	painting,
	play,
	poem,
	prayer_book,
	scripture,
	statue,
	symphony,
	treatise
};

inline std::string_view get_work_of_art_type_name(const work_of_art_type type)
{
	switch (type) {
		case work_of_art_type::chronicle:
			return "Chronicle";
		case work_of_art_type::hymnal:
			return "Hymnal";
		case work_of_art_type::icon:
			return "Icon";
		case work_of_art_type::motet:
			return "Motet";
		case work_of_art_type::novel:
			return "Novel";
		case work_of_art_type::painting:
			return "Painting";
		case work_of_art_type::play:
			return "Play";
		case work_of_art_type::poem:
			return "Poem";
		case work_of_art_type::prayer_book:
			return "Prayer Book";
		case work_of_art_type::scripture:
			return "Scripture";
		case work_of_art_type::statue:
			return "Statue";
		case work_of_art_type::symphony:
			return "Symphony";
		case work_of_art_type::treatise:
			return "Treatise";
		default:
			break;
	}

	throw std::runtime_error(std::format("Invalid work of art type: {}", std::to_underlying(type)));
}

inline std::string_view get_work_of_art_type_creation_adjective(const work_of_art_type type)
{
	switch (type) {
		case work_of_art_type::chronicle:
		case work_of_art_type::play:
		case work_of_art_type::prayer_book:
		case work_of_art_type::scripture:
			return "written";
		case work_of_art_type::hymnal:
		case work_of_art_type::motet:
		case work_of_art_type::poem:
		case work_of_art_type::symphony:
			return "composed";
		case work_of_art_type::icon:
		case work_of_art_type::painting:
			return "painted";
		case work_of_art_type::novel:
		case work_of_art_type::treatise:
			return "published";
		case work_of_art_type::statue:
			return "sculpted";
		default:
			break;
	}

	throw std::runtime_error(std::format("Invalid work of art type: {}", std::to_underlying(type)));
}

}

Q_DECLARE_METATYPE(metternich::work_of_art_type)
