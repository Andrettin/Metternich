#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "domain/idea.h"

Q_MOC_INCLUDE("domain/ideology.h")
Q_MOC_INCLUDE("domain/institution_type.h")
Q_MOC_INCLUDE("technology/technology.h")
Q_MOC_INCLUDE("ui/portrait.h")

namespace metternich {

class ideology;
class institution_trait;
class institution_type;
class portrait;
class technology;

class institution final : public named_data_entry, public idea, public data_type<institution>
{
	Q_OBJECT

	Q_PROPERTY(metternich::institution_type* type MEMBER type NOTIFY changed)
	Q_PROPERTY(const metternich::portrait* portrait MEMBER portrait READ get_portrait NOTIFY changed)
	Q_PROPERTY(const metternich::ideology* ideology MEMBER ideology READ get_ideology NOTIFY changed)
	Q_PROPERTY(metternich::technology* obsolescence_technology MEMBER obsolescence_technology NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "institution";
	static constexpr const char property_class_identifier[] = "metternich::institution*";
	static constexpr const char database_folder[] = "institutions";

	explicit institution(const std::string &identifier);
	~institution();

	virtual void process_gsml_property(const gsml_property &property) override;
	virtual void process_gsml_scope(const gsml_data &scope) override;
	virtual void initialize() override;
	virtual void check() const override;

	virtual std::string_view get_idea_type_name(const domain *domain) const override
	{
		Q_UNUSED(domain);

		return "Institution";
	}

	virtual const std::string &get_identifier() const override
	{
		return named_data_entry::get_identifier();
	}

	virtual const std::string &get_name() const override
	{
		return named_data_entry::get_name();
	}

	const institution_type *get_type() const
	{
		return this->type;
	}

	virtual const idea_slot *get_idea_slot() const override;

	const portrait *get_portrait() const
	{
		return this->portrait;
	}

	const ideology *get_ideology() const
	{
		return this->ideology;
	}

	const technology *get_obsolescence_technology() const
	{
		return this->obsolescence_technology;
	}

	bool has_trait(const institution_trait *trait) const;

	const std::vector<const institution_trait *> &get_traits() const
	{
		return this->traits;
	}

	[[nodiscard]] virtual QCoro::Task<void> apply_modifier(const domain *domain, const int multiplier) const override;
	virtual std::string get_modifier_string(const domain *domain, const bool single_line) const override;
	Q_INVOKABLE QString get_modifier_qstring(const metternich::domain *domain, const bool single_line) const;

	virtual decimillesimal_int calculate_ai_chance(const domain *domain) const override;

signals:
	void changed();

private:
	institution_type *type = nullptr;
	const metternich::portrait *portrait = nullptr;
	const metternich::ideology *ideology = nullptr;
	technology *obsolescence_technology = nullptr;
	std::vector<const institution_trait *> traits;
};

}
