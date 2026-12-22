#pragma once

#include "database/data_entry_container.h"
#include "database/data_type.h"
#include "database/named_data_entry.h"

namespace archimedes {
	enum class gender;
}

namespace metternich {

enum class domain_tier;

class government_group final : public named_data_entry, public data_type<government_group>
{
	Q_OBJECT

	Q_PROPERTY(QColor color MEMBER color READ get_color NOTIFY changed)
	Q_PROPERTY(bool tribal MEMBER tribal READ is_tribal NOTIFY changed)
	Q_PROPERTY(bool clade MEMBER clade READ is_clade NOTIFY changed)
	Q_PROPERTY(bool religious MEMBER religious READ is_religious NOTIFY changed)

public:
	using title_name_map = std::map<domain_tier, std::string>;
	using site_title_name_map = std::map<int, std::string>;
	using office_title_inner_name_map = std::map<domain_tier, std::map<gender, std::string>>;
	using office_title_name_map = data_entry_map<office, office_title_inner_name_map>;

	static constexpr const char class_identifier[] = "government_group";
	static constexpr const char property_class_identifier[] = "metternich::government_group*";
	static constexpr const char database_folder[] = "government_groups";

	explicit government_group(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void check() const override;

	const QColor &get_color() const
	{
		return this->color;
	}

	bool is_tribal() const
	{
		return this->tribal;
	}

	bool is_clade() const
	{
		return this->clade;
	}

	bool is_religious() const
	{
		return this->religious;
	}

	const std::vector<const government_type *> &get_government_types() const
	{
		return this->government_types;
	}

	void add_government_type(const government_type *government_type)
	{
		this->government_types.push_back(government_type);
	}

	const std::string &get_title_name(const domain_tier tier) const;
	const std::string &get_site_title_name(const int tier) const;
	const std::string &get_office_title_name(const office *office, const domain_tier tier, const gender gender) const;
	const std::string &get_form_of_address(const domain_tier tier, const gender gender) const;

signals:
	void changed();

private:
	QColor color;
	bool tribal = false; //tribal domains do not need to be declared war upon to be attacked, nor is war necessary for them to attack others
	bool clade = false; //clade domains cannot attack non-clade domains, and do not need war declaration to be attacked
	bool religious = false; //religious government types use the title names from their religion, rather than culture
	std::vector<const government_type *> government_types;
	title_name_map title_names;
	site_title_name_map site_title_names;
	office_title_name_map office_title_names;
	office_title_inner_name_map forms_of_address;
};

}
