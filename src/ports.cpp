#include "cad5.hpp"
#include <algorithm>
#include <set>
#include <stdexcept>

namespace cad5 {
namespace {
struct Row {
    Id id;
    std::array<Reg,2> ports;
    bool flipped = false;
};
struct State {
    std::set<Reg> dual;
    std::size_t reads = 0;
};
State inspect(const std::vector<Row>& rows) {
    std::map<Reg,unsigned> masks;
    for (const auto& row : rows) {
        masks[row.ports[0]] |= 1;
        masks[row.ports[1]] |= 2;
    }
    State state;
    for (const auto& [reg,mask] : masks) {
        if (mask == 3) state.dual.insert(reg);
        state.reads += mask == 3 ? 2 : 1;
    }
    return state;
}

void optimize(std::vector<Row>& rows) {
    std::set<Reg> fixed;
    for (const auto& row : rows)
        if (row.ports[0] == row.ports[1]) fixed.insert(row.ports[0]);

    for (;;) {
        const State before = inspect(rows);
        std::size_t best_gain = 0;
        std::vector<Row> best;
        for (Reg target : before.dual) {
            if (fixed.count(target)) continue;
            for (unsigned p = 0; p < 2; ++p) {
                // A whole register can carry both dual and single-port values.
                // Stage every required flip together; rejection leaves rows intact.
                auto trial = rows;
                for (auto& row : trial) {
                    if (row.ports[1-p] != target) continue;
                    std::swap(row.ports[0],row.ports[1]);
                    row.flipped = !row.flipped;
                }
                const State after = inspect(trial);
                if (after.dual.count(target) || after.reads >= before.reads ||
                    !std::includes(before.dual.begin(),before.dual.end(),
                                   after.dual.begin(),after.dual.end())) continue;
                const auto gain = before.reads - after.reads;
                if (before.dual.size() - after.dual.size() != gain)
                    throw std::logic_error("inconsistent port gain");
                // Iteration order breaks ties by register and then destination port.
                if (gain > best_gain) {
                    best_gain = gain;
                    best = std::move(trial);
                }
            }
        }
        if (!best_gain) return;
        rows = std::move(best);
    }
}
}

Solution greedy_ports(const Graph& g, const Solution& initial) {
    Solution result = initial;
    std::map<Id,std::vector<Row>> groups;
    for (const auto& [id,op] : g.ops) {
        if (initial.swap.at(id)) throw std::invalid_argument("expected original operand order");
        if (!commutative(g.units.at(op.fu))) continue;
        groups[op.fu].push_back({id,{initial.binding.at(op.operands[0]),
                                    initial.binding.at(op.operands[1])}});
    }
    for (auto& [fu,rows] : groups) {
        optimize(rows);
        for (const auto& row : rows) result.swap.at(row.id) = row.flipped;
    }
    return result;
}
}
