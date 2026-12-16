#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace cad5 {
using Id = std::string;
using Time = std::uint64_t;
using Reg = std::size_t;

enum class Type { Add, Mul, Sub, Div };
inline bool commutative(Type t) { return t == Type::Add || t == Type::Mul; }

struct Value {
    Id producer_fu;
    Time birth, death;
    Id producer_op;
    std::vector<std::pair<Id, unsigned>> consumers;
};
struct Operation {
    Time cycle;
    Id fu;
    std::array<Id, 2> operands;
    Id result;
};
struct Graph {
    std::map<Id, Type> units;
    std::map<Id, Value> values;
    std::map<Id, Operation> ops;
};
struct Solution {
    std::map<Id, Reg> binding;
    std::map<Id, bool> swap;
};
struct Metrics {
    std::size_t registers = 0, writes = 0, reads = 0;
    std::size_t write_muxes = 0, read_muxes = 0;
    std::size_t write_inputs = 0, read_inputs = 0;
    std::size_t max_width = 0, dual = 0;
    std::size_t connections() const { return writes + reads; }
    std::size_t muxes() const { return write_muxes + read_muxes; }
    std::size_t inputs() const { return write_inputs + read_inputs; }
};

Graph parse(std::istream&);
inline bool precedes(const Value& a, const Value& b) { return a.death < b.birth; }
std::size_t minimum_registers(const Graph&);
Solution left_edge(const Graph&);
Metrics evaluate(const Graph&, const Solution&);
Solution greedy_ports(const Graph&, const Solution&);
void verify_pa(const Graph&, const Solution& initial, const Solution&, const Metrics&);
void verify_no_pa(const Graph&, const Solution&, const Metrics&);
}
