#include "cofamily.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>

using namespace cad5;
namespace {
void check(bool ok, const char* msg) {
    if (!ok) throw std::logic_error(msg);
}
Graph sample(const Id& name) {
    std::ifstream input("cases/" + name + ".txt");
    return parse(input);
}
Graph graph(const std::string& body) {
    std::istringstream in("CAD5 1\n" + body + "END\n");
    return parse(in);
}
Solution run(const Graph& g, const Solution& base) {
    const auto before = evaluate(g,base);
    verify_no_pa(g,base,before);
    auto result = greedy_ports(g,base);
    const auto after = evaluate(g,result);
    verify_pa(g,base,result,after);
    check(result.binding == base.binding && after.registers == before.registers &&
          before.writes == after.writes && before.write_inputs == after.write_inputs &&
          before.write_muxes == after.write_muxes, "changed binding or writes");
    check(after.dual <= before.dual && after.reads <= before.reads &&
          before.reads-after.reads == before.dual-after.dual, "wrong gain");
    check(greedy_ports(g,base).swap == result.swap, "unstable swap");
    return result;
}
void reject(const Graph& g, const Solution& base, const Solution& bad, const Metrics& m) {
    try { verify_pa(g,base,bad,m); }
    catch (const std::runtime_error&) { return; }
    throw std::logic_error("invalid PA accepted");
}

void manual() {
    const auto cross = sample("cross");
    const auto fixed = cofamily(cross).solution;
    check(run(cross,fixed).swap == fixed.swap,"no dual");
    auto one = run(cross,left_edge(cross));
    check(!one.swap.at("x") && one.swap.at("y") && evaluate(cross,one).reads == 2,
          "shared register single swap");
    const auto group = sample("group");
    auto base = left_edge(group);
    auto s = run(group,base);
    check(s.swap == std::map<Id,bool>{{"p",false},{"q",true},{"r",false},{"s",true},{"t",false}},
          "mixed group");
    auto m = evaluate(group,s);
    check(m.reads == 2 && m.dual == 0 && !m.muxes() && !m.inputs(), "group metrics");
    auto wrong = m;
    ++wrong.reads;
    reject(group,base,s,wrong);
    auto rebound = s;
    std::swap(rebound.binding.at("x"),rebound.binding.at("a"));
    rebound.binding.at("b") = rebound.binding.at("a");
    reject(group,base,rebound,evaluate(group,rebound));
    for (Id op : {"q","s"}) {
        auto partial = base;
        partial.swap.at(op) = true;
        check(evaluate(group,partial).reads == 4,"single flip should stall");
        reject(group,base,partial,evaluate(group,partial));
    }
    auto width = sample("width");
    auto w = run(width,left_edge(width));
    auto wm = evaluate(width,w);
    check(wm.max_width == 4 && wm.inputs() == 4 && wm.muxes() == 1 && wm.reads == 5,
          "wider mux");
    const auto multi = graph("FU 3\nu ADD\nv MUL\nw ADD\nVALUE 3\na - 0 2\nb - 0 2\nc - 0 2\n"
                             "OP 5\np 1 u a b -\nq 2 u b a -\nr 1 v b c -\ns 2 v c b -\nt 1 w c a -\n");
    auto start = left_edge(multi);
    auto end = run(multi,start);
    check(evaluate(multi,start).dual == 4 && evaluate(multi,end).dual == 0 &&
          !end.swap.at("t") && end.swap.at("p") != end.swap.at("q") &&
          end.swap.at("r") != end.swap.at("s"), "independent FUs");
    for (Id type : {"SUB","DIV"}) {
        auto g = graph("FU 1\nu " + type + "\nVALUE 2\na - 0 2\nb - 0 2\nOP 2\nx 1 u a b -\ny 2 u b a -\n");
        auto init = left_edge(g);
        check(run(g,init).swap == init.swap,"fixed operation");
        auto illegal = init;
        illegal.swap.at("x") = true;
        reject(g,init,illegal,evaluate(g,init));
    }
    auto same = graph("FU 1\nu ADD\nVALUE 1\na - 0 1\nOP 1\nx 1 u a a -\n");
    check(evaluate(same,run(same,left_edge(same))).dual == 1, "same register");
    auto blocked = sample("blocked");
    auto initial = left_edge(blocked);
    check(run(blocked,initial).swap == initial.swap,"rollback");
    for (Id id : {"x","z"}) {
        auto trial = initial;
        trial.swap.at(id) = true;
        reject(blocked,initial,trial,evaluate(blocked,trial));
    }
}

// Independent enumeration of every commutative operand orientation for small inputs.
std::size_t optimum(const Graph& g, const Solution& s, std::size_t& assignments) {
    std::vector<Id> ids;
    for (const auto& [id,op] : g.ops) {
        Type t = g.units.at(op.fu);
        if (t == Type::Add || t == Type::Mul) ids.push_back(id);
    }
    check(ids.size() <= 10,"oracle size");
    std::size_t best = 2*g.ops.size();
    for (unsigned mask = 0; mask < (1u << ids.size()); ++mask) {
        std::set<std::tuple<Id,unsigned,Reg>> wires;
        std::size_t bit = 0;
        for (const auto& [id,op] : g.ops) {
            bool swap = false;
            if (bit < ids.size() && ids[bit] == id) {
                swap = (mask >> bit) & 1;
                ++bit;
            }
            wires.emplace(op.fu,swap ? 1 : 0,s.binding.at(op.operands[0]));
            wires.emplace(op.fu,swap ? 0 : 1,s.binding.at(op.operands[1]));
        }
        ++assignments;
        best = std::min(best,wires.size());
    }
    return best;
}

void exhaustive() {
    std::size_t assignments = 0, cases = 0, gaps = 0;
    auto compare = [&](const Graph& g, const Solution& base) {
        auto pa = run(g,base);
        auto best = optimum(g,base,assignments);
        auto m = evaluate(g,pa);
        check(m.reads >= best,"below oracle");
        ++cases;
        gaps += m.reads > best;
        return std::make_pair(best,m.reads);
    };
    for (Id name : {"group","blocked","width","triangle","sample","cross","local","figure2"}) {
        auto g = sample(name);
        for (const auto& base : {left_edge(g),cofamily(g).solution}) {
            auto [best,reads] = compare(g,base);
            if (name == "triangle") check(best == 4 && reads == 4,"odd cycle");
            if (name == "blocked") check(best == 5 && reads == 6,"expected greedy gap");
        }
    }
    // Every ordered sequence of three binary operations over a,b,c.
    for (int code = 0; code < 729; ++code) {
        std::ostringstream body;
        body << "FU 1\nu ADD\nVALUE 3\na - 0 3\nb - 0 3\nc - 0 3\nOP 3\n";
        int digits = code;
        for (int i = 1; i <= 3; ++i) {
            body << i << ' ' << i << " u " << char('a'+digits%3) << ' '
                 << char('a'+digits/3%3) << " -\n";
            digits /= 9;
        }
        auto g = graph(body.str());
        compare(g,left_edge(g));
    }
    std::cout << "cases=" << cases << " orientations=" << assignments
              << " greedy_above_optimum=" << gaps << '\n';
}
}

int main(int argc, char** argv) try {
    if (argc != 2) return 1;
    if (Id(argv[1]) == "manual") manual();
    else if (Id(argv[1]) == "exhaustive") exhaustive();
    else return 1;
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
