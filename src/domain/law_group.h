#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "domain/idea_slot.h"

namespace metternich {

class law;

class law_group final : public named_data_entry, public idea_slot, public data_type<law_group>
{
	Q_OBJECT

	Q_PROPERTY(QVariantList laws READ get_laws_qvariant_list NOTIFY changed)
	Q_PROPERTY(const metternich::law* default_law MEMBER default_law READ get_default_law NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "law_group";
	static constexpr const char property_class_identifier[] = "metternich::law_group*";
	static constexpr const char database_folder[] = "law_groups";

	explicit law_group(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void check() const override;

	virtual std::string_view get_idea_slot_type_name() const override
	{
		return "Law Group";
	}

	virtual const std::string &get_identifier() const override
	{
		return named_data_entry::get_identifier();
	}

	const std::vector<const law *> &get_laws() const;
	QVariantList get_laws_qvariant_list() const;
	void add_law(const law *law);

	const law *get_default_law() const
	{
		return this->default_law;
	}

	[[nodiscard]] virtual QCoro::Task<void> on_idea_changed_for_domain(const domain *domain, const idea *old_idea, const idea *new_idea) const override;

signals:
	void changed();

private:
	const law *default_law = nullptr;
	std::vector<const law *> laws;
};

}
