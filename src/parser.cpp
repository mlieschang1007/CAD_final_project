#include "cad5.hpp"
#include <charconv>
#include <set>
#include <sstream>
#include <stdexcept>

namespace cad5 {
namespace {
struct Reader {
    std::istream& in;
    std::size_t line = 0;

    [[noreturn]] void fail(const std::string& msg) const {
        throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
    }
    std::vector<Id> row(std::size_t fields) {
        std::string raw;
        while (std::getline(in, raw)) {
            ++line;
            std::istringstream stream(raw);
            std::vector<Id> tokens;
            for (Id s; stream >> s;) tokens.push_back(s);
            if (tokens.empty()) continue;
            if (tokens.size() != fields) fail("unexpected field count");
            return tokens;
        }
        if (!in.eof() || in.bad()) fail("input read error");
        if (fields) fail("unexpected end of file");
        return {};
    }
    Time number(const Id& s) const {
        Time n;
        auto end = s.data() + s.size();
        auto result = std::from_chars(s.data(), end, n);
        if (result.ec != std::errc{} || result.ptr != end) fail("invalid integer " + s);
        return n;
    }
    Time section(const Id& name) {
        auto r = row(2);
        if (r[0] != name) fail("expected " + name);
        return number(r[1]);
    }
    void id(const Id& s) const {
        if (s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")
            != Id::npos) fail("invalid ID " + s);
    }
};
}

Graph parse(std::istream& in) {
    Reader r{in};
    Graph g;
    const std::map<Id, Type> types{{"ADD", Type::Add}, {"MUL", Type::Mul},
                                   {"SUB", Type::Sub}, {"DIV", Type::Div}};
    if (r.row(2) != std::vector<Id>{"CAD5", "1"}) r.fail("expected CAD5 1");
    for (auto n = r.section("FU"); n; --n) {
        auto f = r.row(2);
        r.id(f[0]);
        if (!types.count(f[1])) r.fail("unknown FU type");
        if (!g.units.emplace(f[0], types.at(f[1])).second) r.fail("duplicate FU");
    }
    for (auto n = r.section("VALUE"); n; --n) {
        auto v = r.row(4);
        r.id(v[0]);
        if (v[1] != "-" && !g.units.count(v[1])) r.fail("unknown producer FU");
        Value value{v[1], r.number(v[2]), r.number(v[3]), {}, {}};
        if (value.birth > value.death) r.fail("reversed lifetime");
        if (!g.values.emplace(v[0], value).second) r.fail("duplicate value");
    }
    std::set<std::pair<Id, Time>> occupied;
    for (auto n = r.section("OP"); n; --n) {
        auto o = r.row(6);
        r.id(o[0]);
        Operation op{r.number(o[1]), o[2], {o[3], o[4]}, o[5]};
        if (!g.ops.emplace(o[0], op).second) r.fail("duplicate operation");
        if (!g.units.count(op.fu)) r.fail("unknown FU");
        if (!occupied.emplace(op.fu, op.cycle).second) r.fail("FU cycle conflict");
        for (unsigned p = 0; p < 2; ++p) {
            if (!g.values.count(op.operands[p])) r.fail("unknown operand");
            auto& v = g.values.at(op.operands[p]);
            if (op.cycle <= v.birth || op.cycle > v.death) r.fail("invalid read cycle");
            v.consumers.emplace_back(o[0], p);
        }
        if (op.result != "-") {
            if (!g.values.count(op.result)) r.fail("unknown result");
            auto& v = g.values.at(op.result);
            if (v.producer_fu != op.fu || v.birth != op.cycle || !v.producer_op.empty())
                r.fail("inconsistent or duplicate producer");
            v.producer_op = o[0];
        }
    }
    if (r.row(1)[0] != "END") r.fail("expected END");
    r.row(0);
    for (const auto& [id, v] : g.values)
        if (v.producer_fu != "-" && v.producer_op.empty()) r.fail("missing producer of " + id);
    return g;
}
}
