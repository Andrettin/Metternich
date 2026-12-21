#include "metternich.h"

#include "domain/subject_type.h"

#include "database/gsml_data.h"
#include "script/modifier.h"

namespace metternich {

subject_type::subject_type(const std::string &identifier) : named_data_entry(identifier)
{
}

subject_type::~subject_type()
{
}

void subject_type::process_gsml_scope(const gsml_data &scope)
{
	const std::string &tag = scope.get_tag();

	if (tag == "modifier") {
		auto modifier = std::make_unique<metternich::modifier<const domain>>();
		modifier->process_gsml_data(scope);
		this->modifier = std::move(modifier);
	} else {
		named_data_entry::process_gsml_scope(scope);
	}
}

}

#include "moc_subject_type.cpp"
