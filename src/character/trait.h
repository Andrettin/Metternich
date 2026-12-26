#pragma once

#include "database/data_entry_container.h"
#include "database/data_type.h"
#include "database/named_data_entry.h"

Q_MOC_INCLUDE("religion/divine_domain.h")
Q_MOC_INCLUDE("ui/icon.h")

namespace archimedes {
	enum class gender;
}

namespace metternich {

class character;
class character_attribute;
class character_stat;
class divine_domain;
class domain;
class icon;
class military_unit;
class office;
class skill;
class taxon_base;
class trait_type;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class factor;

template <typename scope_type>
class modifier;

class trait final : public named_data_entry, public data_type<trait>
{
	Q_OBJECT

	Q_PROPERTY(const metternich::icon* icon MEMBER icon READ get_icon NOTIFY changed)
	Q_PROPERTY(int level MEMBER level READ get_level NOTIFY changed)
	Q_PROPERTY(bool unlimited MEMBER unlimited READ is_unlimited NOTIFY changed)
	Q_PROPERTY(const metternich::divine_domain* divine_domain MEMBER divine_domain READ get_divine_domain NOTIFY changed)
	Q_PROPERTY(int same_opinion MEMBER same_opinion READ get_same_opinion NOTIFY changed)
	Q_PROPERTY(int opposite_opinion MEMBER opposite_opinion READ get_opposite_opinion NOTIFY changed)
	Q_PROPERTY(QString modifier_string READ get_modifier_qstring CONSTANT)
	Q_PROPERTY(QString military_unit_modifier_string READ get_military_unit_modifier_string CONSTANT)

public:
	static constexpr const char class_identifier[] = "trait";
	static constexpr const char property_class_identifier[] = "metternich::trait*";
	static constexpr const char database_folder[] = "traits";

	explicit trait(const std::string &identifier);
	~trait();

	virtual void process_gsml_property(const gsml_property &property) override;
	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void check() const override;

	const std::string &get_name(const taxon_base *taxon, const gender gender) const;

	const metternich::icon *get_icon() const
	{
		return this->icon;
	}

	const std::vector<const trait_type *> &get_types() const
	{
		return this->types;
	}

	void add_type(const trait_type *type)
	{
		this->types.push_back(type);
	}

	int get_level() const
	{
		return this->level;
	}

	bool is_unlimited() const
	{
		return this->unlimited;
	}

	const metternich::divine_domain *get_divine_domain() const
	{
		return this->divine_domain;
	}

	const character_stat *get_scaling_stat() const
	{
		return this->scaling_stat;
	}

	int get_same_opinion() const
	{
		return this->same_opinion;
	}

	int get_opposite_opinion() const
	{
		return this->opposite_opinion;
	}

	const std::vector<const trait *> &get_opposite_traits() const
	{
		return this->opposite_traits;
	}

	const data_entry_map<character_attribute, int> &get_attribute_bonuses() const
	{
		return this->attribute_bonuses;
	}

	int get_attribute_bonus(const character_attribute *attribute) const;

	const and_condition<character> *get_conditions() const
	{
		return this->conditions.get();
	}

	const and_condition<character> *get_gain_conditions() const
	{
		return this->gain_conditions.get();
	}

	const metternich::modifier<const character> *get_modifier() const
	{
		return this->modifier.get();
	}

	std::string get_modifier_string(const int multiplier, const bool single_line) const;
	QString get_modifier_qstring() const;

	const std::map<int, std::unique_ptr<const metternich::modifier<const character>>> &get_per_mythic_tier_modifiers() const
	{
		return this->per_mythic_tier_modifiers;
	}

	const std::map<int, std::unique_ptr<const metternich::modifier<const character>>> &get_per_divine_rank_modifiers() const
	{
		return this->per_divine_rank_modifiers;
	}

	const metternich::modifier<const domain> *get_office_modifier(const office *office) const
	{
		const auto find_iterator = this->office_modifiers.find(office);
		if (find_iterator != this->office_modifiers.end()) {
			return find_iterator->second.get();
		}

		return nullptr;
	}

	const metternich::modifier<const domain> *get_scaled_office_modifier(const office *office) const
	{
		const auto find_iterator = this->scaled_office_modifiers.find(office);
		if (find_iterator != this->scaled_office_modifiers.end()) {
			return find_iterator->second.get();
		}

		return nullptr;
	}

	const metternich::modifier<const domain> *get_patron_deity_modifier() const
	{
		return this->patron_deity_modifier.get();
	}

	const metternich::modifier<military_unit> *get_military_unit_modifier() const
	{
		return this->military_unit_modifier.get();
	}

	QString get_military_unit_modifier_string() const;

	const factor<character> *get_weight_factor() const
	{
		return this->weight_factor.get();
	}

	bool enables_stat(const character_stat *stat) const;
	int get_stat_change(const character_stat *stat) const;

signals:
	void changed();

private:
	const metternich::icon *icon = nullptr;
	std::map<const taxon_base *, std::map<gender, std::string>> variant_names;
	std::vector<const trait_type *> types;
	int level = 1;
	bool unlimited = false;
	const metternich::divine_domain *divine_domain = nullptr;
	const character_stat *scaling_stat = nullptr;
	int same_opinion = 0;
	int opposite_opinion = 0;
	std::vector<const trait *> opposite_traits;
	data_entry_map<character_attribute, int> attribute_bonuses;
	std::unique_ptr<const and_condition<character>> conditions;
	std::unique_ptr<const and_condition<character>> gain_conditions;
	std::unique_ptr<const metternich::modifier<const character>> modifier;
	std::map<int, std::unique_ptr<const metternich::modifier<const character>>> per_mythic_tier_modifiers;
	std::map<int, std::unique_ptr<const metternich::modifier<const character>>> per_divine_rank_modifiers;
	data_entry_map<office, std::unique_ptr<const metternich::modifier<const domain>>> office_modifiers;
	data_entry_map<office, std::unique_ptr<const metternich::modifier<const domain>>> scaled_office_modifiers;
	std::unique_ptr<const metternich::modifier<const domain>> patron_deity_modifier;
	std::unique_ptr<const metternich::modifier<military_unit>> military_unit_modifier;
	std::unique_ptr<factor<character>> weight_factor;
};

}
