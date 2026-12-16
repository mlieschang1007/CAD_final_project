#include "checked.hpp"
#include <algorithm>
#include <set>
#include <tuple>

namespace cad5 {
namespace {
struct Profile {
    const Value& value;
    std::set<std::pair<Id,unsigned>> ports;
    std::set<Id> units;
};
template<class Set>
Cost common(const Set& a, const Set& b) {
    auto i = a.begin(), j = b.begin();
    std::size_t n = 0;
    while (i != a.end() && j != b.end()) {
        if (*i < *j) ++i;
        else if (*j < *i) ++j;
        else { ++i; ++j; ++n; }
    }
    return count_cost(n);
}
}

Model compatibility(const Graph& g) {
    Model model{{}, {}, g.values.size() - minimum_registers(g), 1};
    std::vector<Profile> profiles;
    for (const auto& [id, v] : g.values) {
        model.ids.push_back(id);
        Profile profile{v, {}, {}};
        for (const auto& [op, port] : v.consumers) {
            const auto& fu = g.ops.at(op).fu;
            profile.ports.emplace(fu, port);
            profile.units.insert(fu);
        }
        profiles.push_back(std::move(profile));
    }
    Cost maximum = 0;
    std::vector<Cost> secondary;
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        const auto& a = profiles[i];
        for (std::size_t j = 0; j < profiles.size(); ++j) {
            const auto& b = profiles[j];
            if (!precedes(a.value, b.value)) continue;
            // Each common destination saves one read MUX in the two-value model.
            const Id& x = a.value.producer_fu;
            const Id& y = b.value.producer_fu;
            const bool extra_write = x != "-" && y != "-" && x != y;
            Cost savings = common(a.ports, b.ports) - extra_write;
            Cost connections = add(count_cost(a.ports.size()), count_cost(b.ports.size()));
            Cost units = add(count_cost(a.units.size()), count_cost(b.units.size()))
                         - common(a.units, b.units);
            Cost bonus = add(scale_by(2, connections), units);
            maximum = std::max(maximum, bonus);
            secondary.push_back(bonus);
            model.edges.push_back({i,j,savings});
        }
    }
    model.scale = add(scale_by(count_cost(model.required), maximum), 1);
    for (std::size_t i = 0; i < model.edges.size(); ++i) {
        auto& e = model.edges[i];
        e.cost = -add(scale_by(model.scale, e.cost), secondary[i]);
    }
    return model;
}

Cost chain_cost(const Model& model, const Solution& s) {
    // Sort each reconstructed register by compatibility, independent of flow order.
    std::map<Reg, std::vector<std::size_t>> chains;
    std::vector<std::size_t> predecessors(model.ids.size());
    for (const auto& e : model.edges) ++predecessors[e.to];
    for (std::size_t i = 0; i < model.ids.size(); ++i)
        chains[s.binding.at(model.ids[i])].push_back(i);
    Cost cost = 0;
    if (chains.size() != model.ids.size() - model.required)
        throw std::logic_error("wrong chain count");
    for (auto& [reg, chain] : chains) {
        // In a transitively closed DAG each successor has strictly more ancestors.
        std::sort(chain.begin(), chain.end(), [&](auto i, auto j) {
            return predecessors[i] < predecessors[j];
        });
        for (std::size_t i = 1; i < chain.size(); ++i) {
            auto key = std::make_pair(chain[i-1], chain[i]);
            auto it = std::lower_bound(model.edges.begin(), model.edges.end(), key,
                [](const Edge& e, auto k) { return std::make_pair(e.from,e.to) < k; });
            if (it == model.edges.end() || it->from != key.first || it->to != key.second)
                throw std::logic_error("invalid chain link");
            cost = add(cost, it->cost);
        }
    }
    return cost;
}

BindingResult cofamily(const Graph& g) {
    auto model = compatibility(g);
    const auto n = model.ids.size();
    auto flow = min_cost_flow(n, model.edges, model.required);
    std::vector<std::size_t> next(n,n), prev(n,n);
    for (const auto& e : flow.selected) {
        if (next.at(e.from) != n || prev.at(e.to) != n ||
            !precedes(g.values.at(model.ids[e.from]), g.values.at(model.ids[e.to])))
            throw std::logic_error("invalid flow link");
        next[e.from] = e.to;
        prev[e.to] = e.from;
    }
    Solution s;
    Reg reg = 0;
    for (std::size_t head = 0; head < n; ++head) {
        if (prev[head] != n) continue;
        for (auto i = head; i != n; i = next[i])
            if (!s.binding.emplace(model.ids[i],reg).second)
                throw std::logic_error("repeated chain member");
        ++reg;
    }
    if (s.binding.size() != n || reg != n - model.required || chain_cost(model,s) != flow.cost)
        throw std::logic_error("chain coverage or cost mismatch");
    for (const auto& op : g.ops) s.swap.emplace(op.first,false);
    return {std::move(s),flow.cost,model.scale};
}
}
