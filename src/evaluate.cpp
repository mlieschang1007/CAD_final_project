#include "cad5.hpp"
#include <algorithm>
#include <set>
#include <stdexcept>

namespace cad5 {
Metrics evaluate(const Graph& g, const Solution& s) {
    std::map<Reg, std::set<Id>> writers;
    std::map<Id, std::array<std::set<Reg>, 2>> ports;
    for (const auto& [id, v] : g.values) {
        auto& sources = writers[s.binding.at(id)];
        if (v.producer_fu != "-") sources.insert(v.producer_fu);
    }
    for (const auto& [id, op] : g.ops) {
        const bool flip = s.swap.at(id);
        if (flip && !commutative(g.units.at(op.fu))) throw std::runtime_error("illegal swap");
        for (unsigned p = 0; p < 2; ++p)
            ports[op.fu][p].insert(s.binding.at(op.operands[p ^ flip]));
    }
    Metrics m;
    m.registers = writers.size();
    auto count = [&](std::size_t width, bool write) {
        (write ? m.writes : m.reads) += width;
        if (width < 2) return;
        ++(write ? m.write_muxes : m.read_muxes);
        (write ? m.write_inputs : m.read_inputs) += width;
        m.max_width = std::max(m.max_width, width);
    };
    for (const auto& entry : writers) count(entry.second.size(), true);
    for (const auto& [fu, pair] : ports) {
        for (const auto& port : pair) count(port.size(), false);
        for (Reg r : pair[0]) m.dual += pair[1].count(r);
    }
    return m;
}
}
