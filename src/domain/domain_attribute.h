#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "util/dice.h"

Q_MOC_INCLUDE("ui/icon.h")

namespace metternich {

class domain;
class icon;

template <typename scope_type>
class modifier;

class domain_attribute final : public named_data_entry, public data_type<domain_attribute>
{
	Q_OBJECT

	Q_PROPERTY(const metternich::icon *tiny_icon MEMBER tiny_icon READ get_tiny_icon NOTIFY changed)
	Q_PROPERTY(archimedes::dice check_dice MEMBER check_dice READ get_check_dice NOTIFY changed)
	Q_PROPERTY(bool taxable MEMBER taxable READ is_taxable NOTIFY changed)
	Q_PROPERTY(bool law_enforcement MEMBER law_enforcement READ enforces_laws NOTIFY changed)
	Q_PROPERTY(bool stability MEMBER stability READ is_stability NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "domain_attribute";
	static constexpr const char property_class_identifier[] = "metternich::domain_attribute*";
	static constexpr const char database_folder[] = "domain_attributes";

	explicit domain_attribute(const std::string &identifier);
	~domain_attribute();

	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void check() const override;

	const metternich::icon *get_tiny_icon() const
	{
		return this->tiny_icon;
	}

	const dice &get_check_dice() const
	{
		return this->check_dice;
	}

	bool is_taxable() const
	{
		return this->taxable;
	}

	bool enforces_laws() const
	{
		return this->law_enforcement;
	}

	bool is_stability() const
	{
		return this->stability;
	}

	const modifier<const domain> *get_value_modifier(const int value) const
	{
		const auto find_iterator = this->value_modifiers.find(value);
		if (find_iterator != this->value_modifiers.end()) {
			return find_iterator->second.get();
		}

		return nullptr;
	}

signals:
	void changed();

private:
	const metternich::icon *tiny_icon = nullptr;
	dice check_dice;
	bool taxable = false;
	bool law_enforcement = false;
	bool stability = false; //used for stability checks
	std::map<int, std::unique_ptr<modifier<const domain>>> value_modifiers; //the domain modifiers applied for each value; these are cumulative
};

}
