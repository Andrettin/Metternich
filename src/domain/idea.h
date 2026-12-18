#pragma once

namespace metternich {

class domain;

template <typename scope_type>
class and_condition;

template <typename scope_type>
class factor;

template <typename scope_type>
class modifier;

class idea
{
public:
	explicit idea();
	virtual ~idea();

	bool process_gsml_scope(const gsml_data &scope);
	void initialize();
	void check() const;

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
	virtual [[nodiscard]] QCoro::Task<void> apply_modifier(const domain *domain, const int multiplier) const;

protected:
	const factor<domain> *get_ai_chance() const
	{
		return this->ai_chance.get();
	}

public:
	virtual decimillesimal_int calculate_ai_chance(const domain *domain) const;

signals:
	void changed();

private:
	std::unique_ptr<const and_condition<domain>> conditions;
	std::unique_ptr<const modifier<const domain>> modifier;
	std::unique_ptr<const factor<domain>> ai_chance;
};

}
