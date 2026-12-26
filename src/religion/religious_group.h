#pragma once

#include "database/data_type.h"
#include "religion/religion_base.h"

namespace metternich {

class religious_group final : public religion_base, public data_type<religious_group>
{
	Q_OBJECT

public:
	static constexpr const char class_identifier[] = "religious_group";
	static constexpr const char property_class_identifier[] = "metternich::religious_group*";
	static constexpr const char database_folder[] = "religious_groups";

	explicit religious_group(const std::string &identifier) : religion_base(identifier)
	{
	}

	const std::string &get_deity_name() const
	{
		if (!religion_base::get_deity_name().empty()) {
			return religion_base::get_deity_name();
		}

		static const std::string deity_name = "Deity";
		return deity_name;
	}
};

}
