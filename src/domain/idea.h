#pragma once

#include "economy/commodity_container.h"
#include "util/decimillesimal_int.h"

namespace archimedes {
	class gsml_data;
	class gsml_property;
}

namespace metternich {

class domain;
class idea_slot;
class technology;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class effect_list;

template <typename scope_type>
class factor;

template <typename scope_type>
class modifier;

class idea
{
public:
	idea();
	virtual ~idea();

	bool process_gsml_property(const gsml_property &property);
	bool process_gsml_scope(const gsml_data &scope);
	void initialize();
	void check() const;

	virtual std::string_view get_idea_type_name(const domain *domain) const = 0;

	virtual const std::string &get_identifier() const = 0;
	virtual const std::string &get_name() const = 0;

	virtual const std::string &get_name_for_domain(const domain *domain) const
	{
		Q_UNUSED(domain);

		return this->get_name();
	}

	virtual const idea_slot *get_idea_slot() const = 0;

	const technology *get_required_technology() const
	{
		return this->required_technology;
	}

	virtual commodity_map<decimillesimal_int> get_commodity_costs_for_domain(const domain *domain) const;

	const and_condition<domain> *get_conditions() const
	{
		return this->conditions.get();
	}

protected:
	const modifier<const domain> *get_modifier() const
	{
		return this->modifier.get();
	}

public:
	[[nodiscard]] virtual QCoro::Task<void> apply_modifier(const domain *domain, const int multiplier) const;

	const effect_list<const domain> *get_effects() const
	{
		return this->effects.get();
	}

	virtual std::string get_modifier_string(const domain *domain, const bool single_line) const;

protected:
	const factor<domain> *get_ai_chance() const
	{
		return this->ai_chance.get();
	}

public:
	virtual decimillesimal_int calculate_ai_chance(const domain *domain) const;

	virtual bool has_definite_article() const
	{
		return true;
	}

private:
	const technology *required_technology = nullptr;
	std::unique_ptr<const and_condition<domain>> conditions;
	std::unique_ptr<const modifier<const domain>> modifier;
	std::unique_ptr<const effect_list<const domain>> effects;
	std::unique_ptr<const factor<domain>> ai_chance;
};

}
