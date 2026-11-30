#pragma once

#include "database/data_entry_container.h"
#include "database/named_data_entry.h"
#include "database/data_type.h"

Q_MOC_INCLUDE("character/character.h")
Q_MOC_INCLUDE("character/trait.h")
Q_MOC_INCLUDE("religion/pantheon.h")

namespace metternich {

class character;
class culture_base;
class divine_domain;
class domain;
class pantheon;
class religion;
class spell;
class trait;
enum class divine_rank;

template <typename scope_type>
class and_condition;

class deity final : public named_data_entry, public data_type<deity>
{
	Q_OBJECT

	Q_PROPERTY(const metternich::pantheon* pantheon MEMBER pantheon READ get_pantheon NOTIFY changed)
	Q_PROPERTY(int divine_level MEMBER divine_level READ get_divine_level NOTIFY changed)
	Q_PROPERTY(bool apotheosis MEMBER apotheosis READ is_apotheotic NOTIFY changed)
	Q_PROPERTY(const metternich::character* character READ get_character CONSTANT)

public:
	static constexpr const char class_identifier[] = "deity";
	static constexpr const char property_class_identifier[] = "metternich::deity*";
	static constexpr const char database_folder[] = "deities";
	static constexpr int base_deity_major_domains = 3;

	static const std::set<std::string> database_dependencies;

	static void process_database(const bool definition, const data_module_map<std::vector<gsml_data>> &gsml_data_to_process, const data_type_metadata *metadata);

	explicit deity(const std::string &identifier);
	~deity();

	virtual void process_gsml_property(const gsml_property &property) override;
	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	const std::string &get_cultural_name(const culture_base *culture) const;

	const portrait *get_portrait() const;

	const metternich::pantheon *get_pantheon() const
	{
		return this->pantheon;
	}

	int get_divine_level() const
	{
		return this->divine_level;
	}

	divine_rank get_divine_rank() const;
	std::string_view get_divine_rank_name() const;

	bool is_apotheotic() const
	{
		return this->apotheosis;
	}

	const std::vector<const religion *> &get_religions() const
	{
		return this->religions;
	}

	const metternich::character *get_character() const
	{
		return this->character;
	}

	const std::vector<const divine_domain *> &get_major_domains() const
	{
		return this->major_domains;
	}

	const std::vector<const divine_domain *> &get_minor_domains() const
	{
		return this->minor_domains;
	}

	const std::vector<const trait *> &get_traits() const
	{
		return this->traits;
	}

	const and_condition<domain> *get_domain_conditions() const
	{
		return this->domain_conditions.get();
	}

	const and_condition<character> *get_worshiper_conditions() const
	{
		return this->worshiper_conditions.get();
	}

	bool can_grant_spell(const spell *spell) const;

signals:
	void changed();

private:
	const metternich::pantheon *pantheon = nullptr;
	int divine_level = 0;
	bool apotheosis = false;
	std::vector<const religion *> religions;
	metternich::character *character = nullptr;
	std::vector<const divine_domain *> major_domains;
	std::vector<const divine_domain *> minor_domains;
	data_entry_map<culture_base, std::string> cultural_names;
	std::vector<const trait *> traits;
	std::unique_ptr<const and_condition<metternich::domain>> domain_conditions; //conditions for this deity to be the patron of a domain
	std::unique_ptr<const and_condition<metternich::character>> worshiper_conditions;
};

}
