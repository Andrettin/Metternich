#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "util/qunique_ptr.h"

namespace metternich {

class technology_group_history;

class technology_group final : public named_data_entry, public data_type<technology_group>
{
	Q_OBJECT

public:
	static constexpr const char class_identifier[] = "technology_group";
	static constexpr const char property_class_identifier[] = "metternich::technology_group*";
	static constexpr const char database_folder[] = "technology_groups";
	static constexpr bool history_enabled = true;

	explicit technology_group(const std::string &identifier);
	~technology_group();

	virtual data_entry_history *get_history_base() override;

	technology_group_history *get_history() const
	{
		return this->history.get();
	}

	virtual void reset_history() override;

signals:
	void changed();

private:
	qunique_ptr<technology_group_history> history;
};

}
