#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"

namespace metternich {

class domain;

template <typename scope_type>
class modifier;

class subject_type final : public named_data_entry, public data_type<subject_type>
{
	Q_OBJECT

public:
	static constexpr const char class_identifier[] = "subject_type";
	static constexpr const char property_class_identifier[] = "metternich::subject_type*";
	static constexpr const char database_folder[] = "subject_types";

	explicit subject_type(const std::string &identifier);
	~subject_type();

	virtual void process_gsml_scope(const gsml_data &scope) override;

	const modifier<const domain> *get_modifier() const
	{
		return this->modifier.get();
	}

signals:
	void changed();

private:
	std::unique_ptr<const modifier<const domain>> modifier;
};

}
