#include "cad5.hpp"
#include <algorithm>
#include <functional>
#include <queue>
#include <tuple>

namespace cad5 {
std::size_t minimum_registers(const Graph& g) {
    // A birth (false) sorts before a death (true) at the same cycle.
    std::vector<std::pair<Time, bool>> events;
    for (const auto& [id, v] : g.values) {
        events.emplace_back(v.birth, false);
        events.emplace_back(v.death, true);
    }
    std::sort(events.begin(), events.end());
    std::size_t live = 0, peak = 0;
    for (const auto& e : events) {
        if (e.second) --live;
        else peak = std::max(peak, ++live);
    }
    return peak;
}

Solution left_edge(const Graph& g) {
    std::vector<std::tuple<Time, Time, Id>> order;
    for (const auto& [id, v] : g.values) order.emplace_back(v.birth, v.death, id);
    std::sort(order.begin(), order.end());
    using End = std::pair<Time, Reg>;
    std::priority_queue<End, std::vector<End>, std::greater<End>> active;
    std::priority_queue<Reg, std::vector<Reg>, std::greater<Reg>> free_ids;
    Solution s;
    Reg next = 0;
    for (const auto& [birth, death, id] : order) {
        while (!active.empty() && active.top().first < birth) {
            free_ids.push(active.top().second);
            active.pop();
        }
        if (free_ids.empty()) free_ids.push(next++);
        Reg reg = free_ids.top();
        free_ids.pop();
        s.binding.emplace(id, reg);
        active.emplace(death, reg);
    }
    for (const auto& entry : g.ops) s.swap.emplace(entry.first, false);
    return s;
}
}
