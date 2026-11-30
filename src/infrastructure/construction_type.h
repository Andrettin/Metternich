#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "economy/commodity_container.h"
#include "util/decimillesimal_int.h"

namespace metternich {

class domain;
class site;

template <typename scope_type>
class modifier;

class construction_type final : public named_data_entry, public data_type<construction_type>
{
	Q_OBJECT

	Q_PROPERTY(bool show_level MEMBER show_level READ shows_level NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "construction_type";
	static constexpr const char property_class_identifier[] = "metternich::construction_type*";
	static constexpr const char database_folder[] = "construction_types";

	static const std::set<std::string> database_dependencies;

	explicit construction_type(const std::string &identifier);
	~construction_type();

	virtual void process_gsml_scope(const gsml_data &scope) override;

	bool shows_level() const
	{
		return this->show_level;
	}

	const commodity_map<decimillesimal_int> &get_level_commodity_costs() const;
	const commodity_map<decimillesimal_int> &get_level_commodity_costs_per_level() const;

	const modifier<const site> *get_level_modifier(const int construction_level) const
	{
		const auto find_iterator = this->level_modifiers.find(construction_level);
		if (find_iterator != this->level_modifiers.end()) {
			return find_iterator->second.get();
		}

		return nullptr;
	}

	const modifier<const domain> *get_level_domain_modifier(const int construction_level) const
	{
		const auto find_iterator = this->level_domain_modifiers.find(construction_level);
		if (find_iterator != this->level_domain_modifiers.end()) {
			return find_iterator->second.get();
		}

		return nullptr;
	}

signals:
	void changed();

private:
	bool show_level = false;
	commodity_map<decimillesimal_int> level_commodity_costs;
	commodity_map<decimillesimal_int> level_commodity_costs_per_level;
	std::map<int, std::unique_ptr<const modifier<const site>>> level_modifiers;
	std::map<int, std::unique_ptr<const modifier<const domain>>> level_domain_modifiers;
};

}
