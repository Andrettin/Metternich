#pragma once

namespace metternich {

class idea;

class idea_slot
{
public:
	idea_slot();
	virtual ~idea_slot();

protected:
	const std::vector<const idea *> &get_ideas() const
	{
		return this->ideas;
	}

	void add_idea(const idea *idea)
	{
		this->ideas.push_back(idea);
	}

private:
	std::vector<const idea *> ideas;
};

}
