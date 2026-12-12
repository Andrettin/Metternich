#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

namespace metternich {

class institution;

class institution_type final : public named_data_entry, public data_type<institution_type>
{
	Q_OBJECT

	Q_PROPERTY(QString slot_name READ get_slot_name_qstring NOTIFY changed)
	Q_PROPERTY(QVariantList institutions READ get_institutions_qvariant_list NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "institution_type";
	static constexpr const char property_class_identifier[] = "metternich::institution_type*";
	static constexpr const char database_folder[] = "institution_types";

	explicit institution_type(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void initialize() override;
	virtual void check() const override;

	const std::string &get_slot_name() const
	{
		return this->slot_name;
	}

	Q_INVOKABLE void set_slot_name(const std::string &slot_name)
	{
		this->slot_name = slot_name;
	}

	QString get_slot_name_qstring() const
	{
		return QString::fromStdString(this->get_slot_name());
	}

	const std::vector<const institution *> &get_institutions() const
	{
		return this->institutions;
	}

	QVariantList get_institutions_qvariant_list() const;

	void add_institution(const institution *institution)
	{
		this->institutions.push_back(institution);
	}

signals:
	void changed();

private:
	std::string slot_name;
	std::vector<const institution *> institutions;
};

}
