#include "cofamily.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace cad5;
int main(int argc, char** argv) try {
    if (argc != 3) throw std::runtime_error("usage: measure CASE M1|M2|M3|M4");
    const std::string method = argv[2];
    if (method != "M1" && method != "M2" && method != "M3" && method != "M4")
        throw std::invalid_argument("bad method");
    const bool weighted = method == "M3" || method == "M4";
    const bool pa = method == "M2" || method == "M4";
    std::ifstream file(argv[1]);
    if (!file) throw std::runtime_error("missing input");
    const Graph g = parse(file);
    using Clock = std::chrono::steady_clock;
    using Ns = std::chrono::nanoseconds;
    Solution optimized;
    auto start = Clock::now();
    auto r = weighted ? cofamily(g) : BindingResult{left_edge(g),0,0};
    auto bound = Clock::now();
    if (pa) optimized = greedy_ports(g,r.solution);
    auto end = pa ? Clock::now() : bound;
    const auto& s = pa ? optimized : r.solution;
    const auto m = evaluate(g,s);
    if (pa) verify_pa(g,r.solution,s,m);
    else verify_no_pa(g,s,m);
    std::cout << std::chrono::duration_cast<Ns>(bound-start).count() << ' '
              << std::chrono::duration_cast<Ns>(end-bound).count() << ' '
              << m.registers << ' ' << m.writes << ' ' << m.reads << ' ' << m.connections()
              << ' ' << m.muxes() << ' ' << m.inputs() << ' ' << m.max_width << ' ' << m.dual
              << ' ' << (weighted ? std::to_string(r.cost) : "NA") << '\n';
    for (const auto& [id,reg] : s.binding) std::cout << id << ' ' << reg << '\n';
    for (const auto& [id,flip] : s.swap) std::cout << id << ' ' << flip << '\n';
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
