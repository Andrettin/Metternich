#pragma once

#include "economy/transaction.h"
#include "util/decimillesimal_int.h"

namespace metternich {

enum class income_transaction_type;

class income_transaction final : public transaction
{
	Q_OBJECT

public:
	explicit income_transaction(const income_transaction_type type, const decimillesimal_int &amount, const object_variant &object, const decimillesimal_int &object_quantity, const metternich::domain *domain)
		: transaction(amount, object, object_quantity, domain), type(type)
	{
	}

	income_transaction_type get_type() const
	{
		return this->type;
	}

	void set_inflation_change(const decimillesimal_int &inflation_change)
	{
		this->inflation_change = inflation_change;
	}

	virtual QString get_name() const override;
	virtual const icon *get_icon() const override;
	virtual QString get_description() const override;

private:
	income_transaction_type type{};
	decimillesimal_int inflation_change;
};

}
