#pragma once

#include "database/data_type.h"
#include "religion/religion_base.h"
#include "util/color_container.h"

Q_MOC_INCLUDE("religion/religious_group.h")
Q_MOC_INCLUDE("ui/icon.h")

namespace metternich {

class deity;
class divine_domain;
class icon;
class office;
class religious_group;
class spell;

class religion final : public religion_base, public data_type<religion>
{
	Q_OBJECT

	Q_PROPERTY(metternich::religious_group* group MEMBER group NOTIFY changed)
	Q_PROPERTY(QColor color MEMBER color READ get_color NOTIFY changed)
	Q_PROPERTY(const metternich::icon* icon MEMBER icon READ get_icon NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "religion";
	static constexpr const char property_class_identifier[] = "metternich::religion*";
	static constexpr const char database_folder[] = "religions";

private:
	static inline color_set religion_colors;

public:
	explicit religion(const std::string &identifier) : religion_base(identifier)
	{
	}

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const religious_group *get_group() const
	{
		return this->group;
	}

	const QColor &get_color() const
	{
		return this->color;
	}

	const icon *get_icon() const
	{
		return this->icon;
	}

	const std::string &get_deity_name() const;

	Q_INVOKABLE QString get_deity_name_qstring() const
	{
		return QString::fromStdString(this->get_deity_name());
	}

	const std::vector<const divine_domain *> &get_major_divine_domains() const
	{
		return this->major_divine_domains;
	}

	const std::vector<const divine_domain *> &get_minor_divine_domains() const
	{
		return this->minor_divine_domains;
	}

	const std::vector<const deity *> &get_deities() const
	{
		return this->deities;
	}

	void add_deity(const deity *deity)
	{
		this->deities.push_back(deity);
	}

	bool can_grant_spell(const spell *spell) const;

	const std::string &get_title_name(const government_type *government_type, const domain_tier tier) const;
	const std::string &get_office_title_name(const office *office, const government_type *government_type, const domain_tier tier, const gender gender) const;

signals:
	void changed();

private:
	religious_group *group = nullptr;
	QColor color;
	const metternich::icon *icon = nullptr;
	std::vector<const divine_domain *> major_divine_domains;
	std::vector<const divine_domain *> minor_divine_domains;
	std::vector<const deity *> deities;
};

}
