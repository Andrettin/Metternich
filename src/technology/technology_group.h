#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "util/color_container.h"
#include "util/qunique_ptr.h"

namespace metternich {

class technology_group_history;

class technology_group final : public named_data_entry, public data_type<technology_group>
{
	Q_OBJECT

	Q_PROPERTY(QColor color MEMBER color READ get_color NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "technology_group";
	static constexpr const char property_class_identifier[] = "metternich::technology_group*";
	static constexpr const char database_folder[] = "technology_groups";
	static constexpr bool history_enabled = true;

private:
	static inline color_set technology_group_colors;

public:
	explicit technology_group(const std::string &identifier);
	~technology_group();

	virtual void initialize() override;
	virtual void check() const override;
	virtual data_entry_history *get_history_base() override;

	technology_group_history *get_history() const
	{
		return this->history.get();
	}

	virtual void reset_history() override;

	const QColor &get_color() const
	{
		return this->color;
	}

signals:
	void changed();

private:
	QColor color;
	qunique_ptr<technology_group_history> history;
};

}
