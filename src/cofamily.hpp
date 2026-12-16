#pragma once
#include "cad5.hpp"

namespace cad5 {
using Cost = std::int64_t;
struct Edge {
    std::size_t from, to;
    Cost cost;
};
struct Model {
    std::vector<Id> ids;
    std::vector<Edge> edges;
    std::size_t required;
    Cost scale;
};
struct Flow {
    Cost cost = 0;
    std::vector<Edge> selected;
};
struct BindingResult {
    Solution solution;
    Cost cost, scale;
};
Model compatibility(const Graph&);
Flow min_cost_flow(std::size_t n, const std::vector<Edge>&, std::size_t required);
Cost chain_cost(const Model&, const Solution&);
BindingResult cofamily(const Graph&);
}
