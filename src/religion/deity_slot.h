#pragma once

#include "database/data_type.h"
#include "database/named_data_entry.h"
#include "domain/idea_slot.h"

namespace metternich {

class deity;

class deity_slot final : public named_data_entry, public idea_slot, public data_type<deity_slot>
{
	Q_OBJECT

	Q_PROPERTY(QVariantList deities READ get_deities_qvariant_list NOTIFY changed)

public:
	static constexpr const char class_identifier[] = "deity_slot";
	static constexpr const char property_class_identifier[] = "metternich::deity_slot*";
	static constexpr const char database_folder[] = "deity_slots";

	explicit deity_slot(const std::string &identifier) : named_data_entry(identifier)
	{
	}

	virtual void check() const override;

	virtual std::string_view get_idea_slot_type_name() const override
	{
		return "Deity Slot";
	}

	virtual const std::string &get_identifier() const override
	{
		return named_data_entry::get_identifier();
	}

	std::string get_slot_name(const domain *domain) const;

	Q_INVOKABLE QString get_slot_name_qstring(const metternich::domain *domain) const
	{
		return QString::fromStdString(this->get_slot_name(domain));
	}

	const std::vector<const deity *> &get_deities() const;
	QVariantList get_deities_qvariant_list() const;
	void add_deity(const deity *deity);

	[[nodiscard]] virtual QCoro::Task<void> on_idea_changed_for_domain(const domain *domain, const idea *old_idea, const idea *new_idea) const override;

signals:
	void changed();

private:
	std::vector<const deity *> deities;
};

}
