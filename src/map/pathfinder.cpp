#include "map/pathfinder.h"

#include "map/province.h"
#include "map/province_game_data.h"
#include "map/province_map_data.h"
#include "unit/military_unit.h"
#include "unit/military_unit_domain.h"
#include "unit/military_unit_stat.h"
#include "util/assert_util.h"
#include "util/vector_util.h"

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/astar_search.hpp>

namespace metternich {

class pathfinder::impl final
{
	using cost = int64_t;
	using graph = boost::adjacency_list<boost::vecS, boost::vecS, boost::directedS, boost::no_property, boost::property<boost::edge_weight_t, cost>>;
	using vertex = graph::vertex_descriptor;
	using edge = graph::edge_descriptor;

public:
	explicit impl(const std::vector<province *> &provinces);

	find_movement_path_result find_movement_path(const province *start_province, const province *goal_province, const military_unit *military_unit) const;

private:
	size_t get_province_index(const province *province) const
	{
		return this->province_to_index.find(province)->second;
	}

	cost get_movement_cost(const edge e, const military_unit *military_unit, const vertex start, const vertex goal) const;

private:
	const std::vector<province *> &provinces;
	std::map<const province *, size_t> province_to_index;
	graph province_graph;
};

template <class graph, class cost>
class movement_path_heuristic final : public boost::astar_heuristic<graph, cost>
{
public:
	using vertex = typename boost::graph_traits<graph>::vertex_descriptor;

	explicit movement_path_heuristic(vertex goal, const std::vector<province *> &provinces)
		: goal(goal), provinces(provinces)
	{
	}

	cost operator()(vertex v)
	{
		Q_UNUSED(v);

		const province *goal_province = this->provinces[this->goal];
		return goal_province->get_game_data()->get_movement_cost().get_value();
	}

private:
	vertex goal;
	const std::vector<province *> &provinces;
};

struct found_goal final
{
};

template <class vertex>
class astar_visitor final : public boost::default_astar_visitor
{
public:
	astar_visitor(vertex goal) : goal(goal)
	{}

	template <class graph>
	void examine_vertex(vertex v, graph &g) {
		Q_UNUSED(g)

		if (v == this->goal) {
			throw found_goal();
		}
	}

private:
	vertex goal;
};

pathfinder::pathfinder(const std::vector<province *> &provinces)
{
	this->implementation = std::make_unique<impl>(provinces);
}

pathfinder::~pathfinder()
{
}

find_movement_path_result pathfinder::find_movement_path(const province *start_province, const province *goal_province, const military_unit *military_unit) const
{
	return this->implementation->find_movement_path(start_province, goal_province, military_unit);
}

pathfinder::impl::impl(const std::vector<province *> &provinces)
	: provinces(provinces), province_graph(provinces.size())
{
	for (size_t i = 0; i < this->provinces.size(); ++i) {
		const province *province = this->provinces[i];
		this->province_to_index[province] = i;
	}

	for (const province *province : this->provinces) {
		const size_t province_index = this->province_to_index.find(province)->second;

		for (const metternich::province *neighbor_province : province->get_map_data()->get_neighbor_provinces()) {
			const auto neighbor_find_iterator = this->province_to_index.find(neighbor_province);
			assert_throw(neighbor_find_iterator != this->province_to_index.end());
			const size_t neighbor_index = neighbor_find_iterator->second;

			boost::add_edge(province_index, neighbor_index, this->province_graph);
		}
	}
}

find_movement_path_result pathfinder::impl::find_movement_path(const province *start_province, const province *goal_province, const military_unit *military_unit) const
{
	vertex start = this->get_province_index(start_province);
	vertex goal = this->get_province_index(goal_province);

	assert_throw(goal != start);

	std::vector<vertex> vertex_predecessors(boost::num_vertices(this->province_graph));
	std::vector<cost> vertex_costs(boost::num_vertices(this->province_graph));

	auto weight_function = boost::make_function_property_map<edge, cost>([this, military_unit, start, goal](edge e) {
		return this->get_movement_cost(e, military_unit, start, goal);
	});

	try {
		astar_search(this->province_graph, start, movement_path_heuristic<graph, cost>(goal, this->provinces),
			weight_map(weight_function).
			predecessor_map(make_iterator_property_map(vertex_predecessors.begin(), get(boost::vertex_index, this->province_graph))).
			distance_map(make_iterator_property_map(vertex_costs.begin(), get(boost::vertex_index, this->province_graph))).
			visitor(astar_visitor<vertex>(goal)));
	} catch (found_goal) {
		const int max_movement_cost = military_unit->get_effective_stat(military_unit_stat::movement).to_int();
		const int total_movement_cost = std::max(decimillesimal_int::from_value(vertex_costs[goal]).to_ceil_int(), 1);

		if (total_movement_cost > max_movement_cost) {
			//a neighboring province to the start province can always be moved to, regardless of its movement cost
			if (vector::contains(start_province->get_map_data()->get_neighbor_provinces(), goal_province) && military_unit->can_move_between(start_province, goal_province)) {
				find_movement_path_result result(true);
				result.path = { start_province, goal_province };
				result.movement_cost = std::max(goal_province->get_game_data()->get_movement_cost().to_ceil_int(), 1);
				return result;
			}

			return find_movement_path_result(false);
		}

		find_movement_path_result result(true);
		for (vertex v = goal;; v = vertex_predecessors[v]) {
			result.path.push_back(this->provinces[v]);
			if (vertex_predecessors[v] == v) {
				break;
			}
		}
		std::reverse(result.path.begin(), result.path.end());
		result.movement_cost = total_movement_cost;

		return result;
	}

	return find_movement_path_result(false);
}

pathfinder::impl::cost pathfinder::impl::get_movement_cost(const edge e, const military_unit *military_unit, const vertex start, const vertex goal) const
{
	const size_t source_index = boost::source(e, this->province_graph);
	const province *source_province = this->provinces[source_index];
	const size_t target_index = boost::target(e, this->province_graph);
	const province *target_province = this->provinces[target_index];

	static constexpr cost impassable_cost = std::numeric_limits<cost>::max();

	if (!military_unit->can_move_between(source_province, target_province)) {
		return impassable_cost;
	}

	//ships can only undock from a land province if it was the starting point for the movement
	if (military_unit->get_domain() == military_unit_domain::water && !source_province->is_water_zone() && source_index != start) {
		return impassable_cost;
	}

	//can only enter hostile provinces if they are the goal
	if (target_index != goal && target_province->get_game_data()->get_owner() != nullptr && military_unit->is_hostile_to(target_province->get_game_data()->get_owner())) {
		return impassable_cost;
	}

	return target_province->get_game_data()->get_movement_cost().get_value();
}

}
