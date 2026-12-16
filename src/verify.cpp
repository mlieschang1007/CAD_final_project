#include "cad5.hpp"
#include <algorithm>
#include <set>
#include <stdexcept>
#include <tuple>

namespace cad5 {
static void verify(const Graph& g, const Solution& s, const Metrics& m, const Solution* initial) {
    auto require = [](bool ok, const char* msg) {
        if (!ok) throw std::runtime_error(msg);
    };
    require(s.binding.size() == g.values.size() && s.swap.size() == g.ops.size(),
            "incorrect solution size");
    if (initial) require(initial->binding == s.binding && initial->swap.size() == g.ops.size(),
                         "port assignment changed binding or operation count");

    // At each birth, subtract strictly earlier deaths from births so far.
    std::vector<Time> starts, ends;
    std::map<Reg, std::vector<std::pair<Time, Time>>> intervals;
    for (const auto& [id, a] : g.values) {
        require(s.binding.count(id) && s.binding.at(id) < m.registers, "invalid binding");
        starts.push_back(a.birth);
        ends.push_back(a.death);
        intervals[s.binding.at(id)].emplace_back(a.birth, a.death);
    }
    std::sort(starts.begin(), starts.end());
    std::sort(ends.begin(), ends.end());
    std::size_t peak = 0;
    for (std::size_t i = 0; i < starts.size(); ++i) {
        auto expired = std::lower_bound(ends.begin(), ends.end(), starts[i]) - ends.begin();
        peak = std::max(peak, i + 1 - static_cast<std::size_t>(expired));
    }
    for (auto& [reg, spans] : intervals) {
        std::sort(spans.begin(), spans.end());
        for (std::size_t i = 1; i < spans.size(); ++i)
            require(spans[i-1].second < spans[i].first, "register overlap");
    }
    require(intervals.size() == m.registers, "unused register");
    require(peak == m.registers && peak == minimum_registers(g), "wrong register count");

    // Reconstruct wires from producing operations and consumer records.
    std::set<std::pair<Reg, Id>> writes;
    std::set<std::tuple<Id, unsigned, Reg>> reads, original;
    std::set<Id> changed, improved;
    std::set<std::pair<Id, unsigned>> seen;
    for (const auto& [id, op] : g.ops) {
        require(g.units.count(op.fu) && s.swap.count(id), "invalid FU or swap");
        if (initial) require(!initial->swap.at(id), "incorrect initial order");
        if (s.swap.at(id)) {
            const auto type = g.units.at(op.fu);
            require(initial && (type == Type::Add || type == Type::Mul), "illegal operand swap");
            changed.insert(op.fu);
        }
        if (op.result != "-") {
            const auto& v = g.values.at(op.result);
            require(v.producer_op == id && v.producer_fu == op.fu, "wrong producer");
            writes.emplace(s.binding.at(op.result), op.fu);
        }
    }
    for (const auto& [id, v] : g.values) {
        if (v.producer_fu != "-")
            require(g.units.count(v.producer_fu) && g.ops.at(v.producer_op).result == id,
                    "invalid write reference");
        for (const auto& [op_id, p] : v.consumers) {
            const auto& op = g.ops.at(op_id);
            require(p < 2 && op.operands[p] == id && seen.emplace(op_id, p).second,
                    "wrong operand order");
            original.emplace(op.fu, p, s.binding.at(id));
            reads.emplace(op.fu, s.swap.at(op_id) ? 1-p : p, s.binding.at(id));
        }
    }
    require(seen.size() == 2 * g.ops.size(), "missing consumer");
    std::map<Reg, std::size_t> write_width;
    std::map<std::pair<Id, unsigned>, std::size_t> read_width;
    std::size_t dual = 0, widest = 0;
    for (const auto& w : writes) ++write_width[w.first];
    for (const auto& [fu, p, reg] : reads) {
        ++read_width[{fu, p}];
        if (p == 0 && reads.count({fu, 1, reg})) {
            require(original.count({fu,0,reg}) && original.count({fu,1,reg}), "new dual register");
            ++dual;
        }
    }
    std::size_t removed = 0;
    for (const auto& [fu,p,reg] : original) {
        if (p == 0 && original.count({fu,1,reg}) &&
            !(reads.count({fu,0,reg}) && reads.count({fu,1,reg}))) {
            improved.insert(fu);
            ++removed;
        }
    }
    require(changed == improved && original.size() == reads.size() + removed, "invalid port gain");
    auto check = [&](const auto& widths, std::size_t muxes, std::size_t inputs) {
        std::size_t count = 0, sum = 0;
        for (const auto& entry : widths) {
            if (entry.second <= 1) continue;
            ++count;
            sum += entry.second;
            widest = std::max(widest, entry.second);
        }
        require(count == muxes && sum == inputs, "wrong MUX metrics");
    };
    check(write_width, m.write_muxes, m.write_inputs);
    check(read_width, m.read_muxes, m.read_inputs);
    require(widest == m.max_width && dual == m.dual, "wrong width or dual count");
    require(writes.size() == m.writes && reads.size() == m.reads &&
            m.connections() == writes.size() + reads.size(), "wrong connectivity");
}

void verify_no_pa(const Graph& g, const Solution& s, const Metrics& m) {
    verify(g,s,m,nullptr);
}

void verify_pa(const Graph& g, const Solution& initial, const Solution& s, const Metrics& m) {
    verify(g,s,m,&initial);
}
}
