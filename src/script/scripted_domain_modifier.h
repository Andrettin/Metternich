#pragma once

#include "database/data_type.h"
#include "script/scripted_modifier.h"
#include "script/scripted_scoped_modifier.h"

Q_MOC_INCLUDE("domain/domain.h")

namespace metternich {

class domain;

template <typename scope_type>
class modifier;

class scripted_domain_modifier final : public scripted_modifier, public data_type<scripted_domain_modifier>, public scripted_scoped_modifier<domain>
{
	Q_OBJECT

public:
	static constexpr const char class_identifier[] = "scripted_domain_modifier";
	static constexpr const char property_class_identifier[] = "metternich::scripted_domain_modifier*";
	static constexpr const char database_folder[] = "scripted_modifiers/domain";

	explicit scripted_domain_modifier(const std::string &identifier) : scripted_modifier(identifier)
	{
	}

	virtual void process_gsml_scope(const gsml_data &scope) override
	{
		if (!scripted_scoped_modifier::process_gsml_scope(scope)) {
			named_data_entry::process_gsml_scope(scope);
		}
	}

	virtual void check() const override
	{
		scripted_modifier::check();
		scripted_scoped_modifier::check();
	}

	Q_INVOKABLE QString get_modifier_string(const metternich::domain *scope) const
	{
		return scripted_scoped_modifier::get_modifier_string(scope);
	}
};

}
