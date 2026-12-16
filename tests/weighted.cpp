#include "checked.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <optional>
#include <set>
#include <sstream>

using namespace cad5;
namespace {
void require(bool b, const char* message) {
    if (!b) throw std::logic_error(message);
}
template<class F>
void overflow(F fn) {
    try { fn(); } catch (const std::overflow_error&) { return; }
    throw std::logic_error("missing overflow check");
}

// Enumerate all subsets of the six forward edges on four vertices.
void matching_oracle() {
    int feasible = 0, infeasible = 0;
    for (int code = 0; code < 4096; ++code) {
        int digits = code;
        std::vector<Edge> edges;
        for (std::size_t i = 0; i < 4; ++i) {
            for (std::size_t j = i+1; j < 4; ++j) {
                const Cost weights[] = {0,-3,0,2};
                if (digits%4) edges.push_back({i,j,weights[digits%4]});
                digits /= 4;
            }
        }
        std::optional<Cost> best[4];
        for (unsigned subset = 0; subset < (1u << edges.size()); ++subset) {
            unsigned left = 0, right = 0, count = 0;
            Cost sum = 0;
            bool valid = true;
            for (unsigned i = 0; i < edges.size(); ++i) {
                if (!(subset & (1u << i))) continue;
                const auto& e = edges[i];
                if ((left & (1u << e.from)) || (right & (1u << e.to))) valid = false;
                left |= 1u << e.from;
                right |= 1u << e.to;
                ++count;
                sum += e.cost;
            }
            if (valid && (!best[count] || sum < *best[count])) best[count] = sum;
        }
        for (unsigned f = 0; f <= 3; ++f) {
            try {
                auto flow = min_cost_flow(4,edges,f);
                require(best[f] && *best[f] == flow.cost && flow.selected.size() == f,
                        "matching optimum mismatch");
                ++feasible;
            } catch (const std::runtime_error& e) {
                require(!best[f] && std::string(e.what()) == "infeasible required flow",
                        "unexpected solver error");
                ++infeasible;
            }
        }
    }
    std::cout << "matching feasible=" << feasible << " infeasible=" << infeasible << '\n';
}

void residual() {
    auto flow = min_cost_flow(4,{{0,2,-10},{0,3,-9},{1,2,-9},{1,3,-2}},2);
    require(flow.cost == -18 && flow.selected[0].to == 3 && flow.selected[1].to == 2,
            "reverse edge reroute");
    overflow([] { min_cost_flow(2,{{0,1,std::numeric_limits<Cost>::min()}},1); });
    overflow([] { min_cost_flow(4,{{0,2,-limit},{1,3,-limit}},2); });
    overflow([] { scale_by(limit,2); });
    overflow([] { add(limit,1); });
    require(scale_by(limit,-1) == -limit && add(-limit,limit) == 0, "integer boundary");
}

// Recompute all weights from operand rows without the production fanout profiles.
using Pair = std::pair<Id,Id>;
std::map<Pair,Cost> reference(const Graph& g, std::size_t f, Cost& scale) {
    std::map<Pair,Cost> savings, bonus;
    Cost maximum = 0;
    for (const auto& [a,x] : g.values) for (const auto& [b,y] : g.values) {
        if (x.death >= y.birth) continue;
        Pair key{a,b};
        Cost mux = 0, connections = 0, units = 0;
        for (const auto& unit : g.units) {
            bool used = false;
            for (int p = 0; p < 2; ++p) {
                std::set<Id> inputs;
                for (const auto& [id, op] : g.ops)
                    if (op.fu == unit.first && (op.operands[p] == a || op.operands[p] == b))
                        inputs.insert(op.operands[p]);
                connections += inputs.size();
                mux += inputs.size() == 2;
                used |= !inputs.empty();
            }
            units += used;
        }
        std::set<Id> writers{x.producer_fu,y.producer_fu};
        writers.erase("-");
        savings[key] = mux - (writers.size() == 2);
        bonus[key] = 2*connections + units;
        maximum = std::max(maximum,bonus[key]);
    }
    scale = static_cast<Cost>(f)*maximum + 1;
    for (auto& [key,value] : savings) value = -scale*value - bonus.at(key);
    return savings;
}

std::size_t check_chains(const Graph& g) {
    std::vector<Id> ids;
    std::size_t k = 0;
    for (const auto& [id,x] : g.values) {
        ids.push_back(id);
        std::size_t live = 0;
        for (const auto& item : g.values)
            live += item.second.birth <= x.birth && x.birth <= item.second.death;
        k = std::max(k,live);
    }
    std::sort(ids.begin(),ids.end(),[&](auto& a, auto& b) {
        return g.values.at(a).birth < g.values.at(b).birth;
    });
    Cost scale;
    auto weights = reference(g,ids.size()-k,scale);
    auto m = compatibility(g);
    require(m.scale == scale && m.required == ids.size()-k, "scale or flow mismatch");
    std::map<Pair,Cost> actual;
    for (const auto& e : m.edges)
        require(actual.emplace(Pair{m.ids.at(e.from),m.ids.at(e.to)},e.cost).second,"duplicate edge");
    require(actual == weights, "missing, illegal or wrong-weight compatibility edge");

    // Assign each successive birth to any free chain or a single new chain.
    std::vector<Id> tails;
    std::size_t covers = 0;
    Cost best = limit;
    auto enumerate = [&](auto&& self, std::size_t i, Cost cost) -> void {
        if (i == ids.size()) {
            if (tails.size() == k) { ++covers; best = std::min(best,cost); }
            return;
        }
        for (std::size_t r = 0; r < tails.size(); ++r) {
            Id old = tails[r];
            if (g.values.at(old).death >= g.values.at(ids[i]).birth) continue;
            tails[r] = ids[i];
            self(self,i+1,cost + weights.at({old,ids[i]}));
            tails[r] = old;
        }
        if (tails.size() < k) {
            tails.push_back(ids[i]);
            self(self,i+1,cost);
            tails.pop_back();
        }
    };
    enumerate(enumerate,0,0);
    auto result = cofamily(g);
    verify_no_pa(g,result.solution,evaluate(g,result.solution));
    std::map<Reg,Id> previous;
    Cost reconstructed = 0;
    for (const auto& id : ids) {
        Reg reg = result.solution.binding.at(id);
        if (previous.count(reg)) reconstructed += weights.at({previous.at(reg),id});
        previous[reg] = id;
    }
    require(covers && reconstructed == best && result.cost == best && result.scale == scale,
            "chain optimum mismatch");
    require(result.solution.binding == cofamily(g).solution.binding,"nondeterministic");
    return covers;
}

void chains() {
    std::size_t total = 0, cases = 0;
    auto run = [&](const Graph& g) { ++cases; total += check_chains(g); };
    run(Graph{});
    for (const auto& name : {"sample","figure2","local","cross"}) {
        std::ifstream in(std::string("cases/")+name+".txt");
        auto g = parse(in);
        run(g);
        if (std::string(name) == "figure2") require(cofamily(g).cost == -21,"Fig 2");
        if (std::string(name) == "cross") require(cofamily(g).cost == -32,"cross");
    }
    // Four named values independently take one of six closed intervals on 0..2.
    for (int code = 0; code < 1296; ++code) {
        Graph g;
        int digits = code;
        const Time first[] = {0,0,0,1,1,2}, last[] = {0,1,2,1,2,2};
        for (int i = 0; i < 4; ++i) {
            int d = digits%6;
            g.values.emplace(std::to_string(i),Value{"-",first[d],last[d],{},{}});
            digits /= 6;
        }
        run(g);
    }
    std::istringstream one("CAD5 1\nFU 0\nVALUE 4\nz - 0 0\na - 1 1\nd - 2 2\nb - 3 3\nOP 0\nEND");
    run(parse(one));
    // Three waves with all operand orders and FU reuse choices.
    for (unsigned mask = 0; mask < 64; ++mask) {
        std::ostringstream text;
        text << "CAD5 1\nFU 2\nu SUB\nv MUL\nVALUE 6\n";
        for (int i = 0; i < 6; ++i)
            text << i << " - " << i/2*2 << ' ' << i/2*2+1 << '\n';
        text << "OP 3\n";
        for (int i = 0; i < 3; ++i) {
            int bit = (mask >> i)&1;
            text << i << ' ' << 2*i+1 << ((mask >> (3+i))&1 ? " u " : " v ")
                 << 2*i+bit << ' ' << 2*i+1-bit << " -\n";
        }
        text << "END";
        std::istringstream input(text.str());
        run(parse(input));
    }
    std::cout << "graphs=" << cases << " covers=" << total << '\n';
}
}

int main(int argc, char** argv) try {
    if (argc != 2) return 1;
    std::string mode = argv[1];
    if (mode == "matching") matching_oracle();
    else if (mode == "residual") residual();
    else if (mode == "chains") chains();
    else return 1;
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
