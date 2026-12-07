#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

Q_MOC_INCLUDE("technology/technology.h")
Q_MOC_INCLUDE("ui/icon.h")

namespace metternich {

class domain;
class icon;
class holding_type;
class site;
class terrain_type;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class modifier;

class site_feature final : public named_data_entry, public data_type<site_feature>
{
	Q_OBJECT

	Q_PROPERTY(const metternich::icon *icon MEMBER icon READ get_icon NOTIFY changed)
	Q_PROPERTY(bool resource MEMBER resource READ is_resource NOTIFY changed)
	Q_PROPERTY(const metternich::technology* discovery_technology MEMBER discovery_technology READ get_discovery_technology NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "site_feature";
	static constexpr const char property_class_identifier[] = "metternich::site_feature*";
	static constexpr const char database_folder[] = "site_features";

	explicit site_feature(const std::string &identifier);
	~site_feature();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void check() const override;

	const metternich::icon *get_icon() const
	{
		return this->icon;
	}

	bool is_resource() const
	{
		return this->resource;
	}

	const technology *get_discovery_technology() const
	{
		return this->discovery_technology;
	}

	const std::vector<const holding_type *> &get_holding_types() const
	{
		return this->holding_types;
	}

	const std::vector<const terrain_type *> &get_terrain_types() const
	{
		return this->terrain_types;
	}

	const and_condition<site> *get_conditions() const
	{
		return this->conditions.get();
	}

	const modifier<const site> *get_modifier() const
	{
		return this->modifier.get();
	}

	const modifier<const domain> *get_domain_modifier() const
	{
		return this->domain_modifier.get();
	}

	Q_INVOKABLE QString get_modifier_string(const metternich::site *site) const;

signals:
	void changed();

private:
	const metternich::icon *icon = nullptr;
	bool resource = false;
	const technology *discovery_technology = nullptr; //technology which is obtained when holdings with this feature are explored
	std::vector<const holding_type *> holding_types;
	std::vector<const terrain_type *> terrain_types;
	std::unique_ptr<and_condition<site>> conditions;
	std::unique_ptr<metternich::modifier<const site>> modifier;
	std::unique_ptr<metternich::modifier<const domain>> domain_modifier;
};

}
