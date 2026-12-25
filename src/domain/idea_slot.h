#pragma once

namespace metternich {

class domain;
class idea;

class idea_slot
{
public:
	idea_slot();
	virtual ~idea_slot();

	virtual std::string_view get_idea_slot_type_name() const = 0;

	virtual const std::string &get_identifier() const = 0;

protected:
	const std::vector<const idea *> &get_ideas() const
	{
		return this->ideas;
	}

	void add_idea(const idea *idea)
	{
		this->ideas.push_back(idea);
	}

public:
	[[nodiscard]] virtual QCoro::Task<void> on_idea_changed_for_domain(const domain *domain, const idea *old_idea, const idea *new_idea) const
	{
		Q_UNUSED(domain);
		Q_UNUSED(old_idea);
		Q_UNUSED(new_idea);

		co_return;
	}

private:
	std::vector<const idea *> ideas;
};

}
