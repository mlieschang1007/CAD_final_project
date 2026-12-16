#include "checked.hpp"
#include <algorithm>
#include <functional>
#include <queue>

namespace cad5 {
Flow min_cost_flow(std::size_t n, const std::vector<Edge>& edges, std::size_t required) {
    using Index = std::size_t;
    struct Arc { Index to, reverse; Cost cost; bool available; };
    if (n > (std::numeric_limits<Index>::max()-2)/2)
        throw std::overflow_error("split graph too large");
    if (required > n) throw std::runtime_error("infeasible required flow");
    const Index source = 2*n, sink = source+1, size = sink+1;
    std::vector<std::vector<Arc>> adj(size);
    auto link = [&](Index u, Index v, Cost cost) {
        Index i = adj[u].size(), j = adj[v].size();
        adj[u].push_back({v,j,checked(cost),true});
        adj[v].push_back({u,i,-cost,false});
        return i;
    };
    std::vector<Index> original;
    std::vector<Cost> potential(size,0);
    for (Index i = 0; i < n; ++i) {
        link(source,i,0);
        link(n+i,sink,0);
    }
    // Topological relaxation from a virtual source with zero edges to all vertices.
    for (const auto& e : edges) {
        if (e.from >= n || e.to >= n || e.from == e.to)
            throw std::invalid_argument("invalid split edge");
        original.push_back(link(e.from,n+e.to,e.cost));
        potential[n+e.to] = std::min(potential[n+e.to],e.cost);
    }
    for (Index i = 0; i < n; ++i)
        potential[sink] = std::min(potential[sink],potential[n+i]);

    Flow result;
    for (Index sent = 0; sent < required; ++sent) {
        std::vector<Index> parent(size,size), arc(size);
        std::vector<Cost> dist(size);
        using Item = std::pair<Cost,Index>;
        std::priority_queue<Item,std::vector<Item>,std::greater<Item>> queue;
        parent[source] = source;
        queue.emplace(0,source);
        while (!queue.empty()) {
            auto [d,u] = queue.top();
            queue.pop();
            if (d != dist[u]) continue;
            for (Index i = 0; i < adj[u].size(); ++i) {
                const auto& a = adj[u][i];
                if (!a.available) continue;
                Cost reduced = add(add(a.cost,potential[u]),-potential[a.to]);
                if (reduced < 0) throw std::logic_error("negative reduced cost");
                Cost candidate = add(d,reduced);
                if (parent[a.to] != size && candidate >= dist[a.to]) continue;
                parent[a.to] = u;
                arc[a.to] = i;
                dist[a.to] = candidate;
                queue.emplace(candidate,a.to);
            }
        }
        if (parent[sink] == size) throw std::runtime_error("infeasible required flow");
        for (Index i = 0; i < size; ++i)
            if (parent[i] != size) potential[i] = add(potential[i],dist[i]);
        for (Index v = sink; v != source; v = parent[v]) {
            auto& a = adj[parent[v]][arc[v]];
            auto& reverse = adj[v][a.reverse];
            if (!a.available || reverse.available || reverse.to != parent[v] ||
                reverse.reverse != arc[v] || reverse.cost != -a.cost)
                throw std::logic_error("broken residual pair");
            result.cost = add(result.cost,a.cost);
            a.available = false;
            reverse.available = true;
        }
    }
    Cost total = 0;
    for (Index i = 0; i < edges.size(); ++i) {
        const auto& e = edges[i];
        if (adj[e.from][original[i]].available) continue;
        total = add(total,e.cost);
        result.selected.push_back(e);
    }
    if (result.selected.size() != required || total != result.cost)
        throw std::logic_error("flow cardinality or cost mismatch");
    return result;
}
}
