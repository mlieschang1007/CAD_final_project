#include "cad5.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace cad5;

void check(bool ok, const std::string& msg) {
    if (!ok) throw std::runtime_error(msg);
}
template<class Action>
void reject(Action action, const std::string& label) {
    try { action(); }
    catch (const std::exception&) { return; }
    throw std::runtime_error("accepted invalid case: " + label);
}
Graph graph(const std::string& text) {
    std::istringstream in(text);
    return parse(in);
}
Metrics run(const Graph& g) {
    auto s = left_edge(g);
    auto m = evaluate(g, s);
    verify_baseline(g, s, m);
    return m;
}
void intervals() {
    auto test = [](const std::string& rows, std::size_t k, std::map<Id, Reg> expected) {
        auto g = graph("CAD5 1\nFU 0\nVALUE " + std::to_string(expected.size()) +
                       "\n" + rows + "OP 0\nEND\n");
        auto m = run(g);
        check(m.registers == k && minimum_registers(g) == k && !m.connections() &&
              !m.max_width && left_edge(g).binding == expected, rows);
    };
    test("", 0, {});
    test("a - 0 0\n", 1, {{"a",0}});
    test("a - 0 1\nb - 2 3\nc - 4 5\n", 1, {{"a",0},{"b",0},{"c",0}});
    test("c - 1 3\nb - 1 3\na - 1 3\n", 3, {{"a",0},{"b",1},{"c",2}});
    test("a - 0 2\nb - 2 4\nc - 3 5\n", 2, {{"a",0},{"b",1},{"c",0}});
    test("a - 0 9\nb - 0 5\nc - 2 3\nd - 6 7\n", 3, {{"a",1},{"b",0},{"c",2},{"d",0}});
    test("a - 0 5\nb - 1 2\nc - 6 8\n", 2, {{"a",0},{"b",1},{"c",0}});
    test("a - 0 18446744073709551615\nb - 18446744073709551615 18446744073709551615\n",
         2, {{"a",0},{"b",1}});
    Value a{"-",0,1,{},{}}, b{"-",1,3,{},{}}, c{"-",2,4,{},{}};
    check(!precedes(a,b) && precedes(a,c) && !precedes(c,a), "compatibility");
}
void metrics() {
    const auto g = graph("CAD5 1\nFU 1\nu MUL\nVALUE 4\na - 0 2\nb - 0 2\nc u 1 1\nd u 2 2\n"
                         "OP 2\nx 1 u a b c\ny 2 u a b d\nEND");
    auto m = run(g);
    check(m.registers == 3 && m.reads == 2 && m.writes == 1 && !m.muxes() &&
          !m.inputs() && !m.max_width && !m.dual, "duplicate wires or direct source");
    check(commutative(g.units.at("u")) && !commutative(Type::Div), "commutativity");
    m = run(graph("CAD5 1\nFU 1\nu SUB\nVALUE 3\na - 0 3\nb - 0 3\nc - 0 3\n"
                  "OP 3\nx 1 u a a -\ny 2 u b a -\nz 3 u c a -\nEND"));
    check(m.reads == 4 && m.read_muxes == 1 && m.inputs() == 3 &&
          m.max_width == 3 && m.dual == 1, "three sources");
    m = run(graph("CAD5 1\nFU 1\nu ADD\nVALUE 2\na - 0 1\nb u 1 2\n"
                  "OP 2\ny 2 u b b -\nx 1 u a a b\nEND"));
    check(m.dual == 2 && m.writes == 1 && m.reads == 4 && m.inputs() == 4, "data dependence");
}
const std::string valid = "CAD5 1\nFU 2\nu SUB\nv DIV\nVALUE 3\na - 0 2\nb - 0 2\nc u 1 1\n"
                          "OP 2\nx 1 u a b c\ny 2 u a b -\nEND\n";
void invalid() {
    auto bad = [](const std::string& before, const std::string& after) {
        auto text = valid;
        text.replace(text.find(before), before.size(), after);
        reject([&] { graph(text); }, text);
    };
    bad("CAD5 1","CAD5 2");
    bad("v DIV","u DIV");
    bad("v DIV","v XYZ");
    bad("b -","a -");
    bad("y 2","x 2");
    bad("a -","a! -");
    bad("c u","c z");
    bad("x 1 u","x 1 z");
    bad("a b c","a z c");
    bad("a b c","a b z");
    bad("a b c","a b -");
    bad("c u","c v");
    bad("c u","c -");
    bad("c u 1 1","c u 2 2");
    bad("y 2","y 1");
    bad("b - 0 2","b - 2 1");
    bad("b - 0 2","b - 1 2");
    bad("b - 0 2","b - 0 1");
    bad("a b c","c b c");
    bad("0 2","-1 2");
    bad("0 2","0 18446744073709551616");
    bad("OP 2","OP 3");
    bad("OP 2","OP 2 extra");
    bad("END","END\nextra");
    bad("END","");
}
void corruption() {
    auto g = graph(valid);
    auto s = left_edge(g);
    auto m = run(g);
    auto bad = [&](auto edit) {
        auto copy = s;
        edit(copy);
        reject([&] { verify_baseline(g,copy,m); }, "binding or order");
    };
    bad([](Solution& t) { t.binding.erase("a"); });
    bad([](Solution& t) { t.binding["extra"] = 0; });
    bad([](Solution& t) { t.binding["b"] = t.binding.at("a"); });
    bad([](Solution& t) { t.binding["a"] = 99; });
    bad([](Solution& t) { t.swap["x"] = true; });
    for (auto field : {&Metrics::registers, &Metrics::writes, &Metrics::reads,
                       &Metrics::write_muxes, &Metrics::read_muxes, &Metrics::write_inputs,
                       &Metrics::read_inputs, &Metrics::dual, &Metrics::max_width}) {
        auto wrong = m;
        ++(wrong.*field);
        reject([&] { verify_baseline(g,s,wrong); }, "metric");
    }
    std::swap(g.ops.at("x").operands[0], g.ops.at("x").operands[1]);
    reject([&] { verify_baseline(g,s,m); }, "operand order");
    g.ops.at("x").fu = "absent";
    reject([&] { verify_baseline(g,s,m); }, "unknown FU");
}
int main(int argc, char** argv) try {
    const std::map<std::string, void(*)()> tests{{"intervals",intervals},{"metrics",metrics},
                                                {"invalid",invalid},{"corruption",corruption}};
    if (argc != 2) return 1;
    tests.at(argv[1])();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
