#pragma once

#include "database/data_entry_container.h"
#include "database/named_data_entry.h"

namespace archimedes {
	enum class gender;
}

namespace metternich {

class government_group;
class government_type;
class office;
enum class domain_tier;

class religion_base : public named_data_entry
{
	Q_OBJECT

	Q_PROPERTY(bool monotheistic READ is_monotheistic WRITE set_monotheistic NOTIFY changed)
	Q_PROPERTY(std::string deity_name MEMBER deity_name NOTIFY changed)

public:
	using government_variant = std::variant<const government_type *, const government_group *>;
	using title_name_map = std::map<government_variant, std::map<domain_tier, std::string>>;
	using office_title_name_map = data_entry_map<office, std::map<government_variant, std::map<domain_tier, std::map<gender, std::string>>>>;

	explicit religion_base(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void process_gsml_scope(const gsml_data &scope) override;

	bool is_monotheistic() const
	{
		return this->monotheistic;
	}

	void set_monotheistic(const bool value)
	{
		this->monotheistic = value;
	}

	const std::string &get_deity_name() const
	{
		return this->deity_name;
	}

	const std::string &get_title_name(const government_type *government_type, const domain_tier tier) const;
	const std::string &get_office_title_name(const office *office, const government_type *government_type, const domain_tier tier, const gender gender) const;

signals:
	void changed();

private:
	bool monotheistic = false;
	std::string deity_name; //name for deities with a lower rank than overdeity (e.g. saints)
	title_name_map title_names;
	office_title_name_map office_title_names;
};

}
