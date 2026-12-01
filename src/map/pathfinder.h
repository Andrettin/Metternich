#pragma once

namespace metternich {

class province;

struct find_movement_path_result final
{
	explicit find_movement_path_result(const bool success) : success(success)
	{
	}

	bool success = false;
	int movement_cost = 0; //the resulting movement cost
	std::vector<const province *> path; //the resulting movement path
};

class pathfinder final
{
	class impl;

public:
	explicit pathfinder(const std::set<const province *> &provinces);
	~pathfinder();

	find_movement_path_result find_movement_path(const province *start_province, const province *goal_province) const;

private:
	std::unique_ptr<impl> implementation;
};

}
