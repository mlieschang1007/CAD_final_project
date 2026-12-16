#include "cofamily.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace cad5;
int main(int argc, char** argv) try {
    if (argc < 2) throw std::runtime_error("usage: compare_small CASE...");
    using Clock = std::chrono::steady_clock;
    std::cout << "case method k write read total mux inputs width dual median_us verified\n";
    for (int i = 1; i < argc; ++i) {
        std::ifstream in(argv[i]);
        if (!in) throw std::runtime_error("cannot open case");
        const auto g = parse(in);
        const Solution reference[] = {left_edge(g),cofamily(g).solution};
        std::vector<double> times[4];
        Metrics metrics[4];
        for (int round = 0; round <= 101; ++round) {
            for (int slot = 0; slot < 4; ++slot) {
                int j = (slot + round)%4;
                auto start = Clock::now();
                auto r = j >= 2 ? cofamily(g) : BindingResult{left_edge(g),0,0};
                Solution optimized;
                if (j%2) optimized = greedy_ports(g,r.solution);
                const auto& s = j%2 ? optimized : r.solution;
                auto m = evaluate(g,s);
                if (j%2) verify_pa(g,r.solution,s,m);
                else verify_no_pa(g,s,m);
                const auto elapsed = Clock::now() - start;
                if (s.binding != reference[j/2].binding || r.solution.swap != reference[j/2].swap)
                    throw std::logic_error("different binding or initial ports");
                if (round) times[j].push_back(std::chrono::duration<double,std::micro>(elapsed).count());
                metrics[j] = m;
            }
        }
        for (int j = 0; j < 4; ++j) {
            auto& t = times[j];
            std::sort(t.begin(),t.end());
            const auto& m = metrics[j];
            std::cout << argv[i] << " M" << j+1 << ' ' << m.registers << ' ' << m.writes
                      << ' ' << m.reads << ' ' << m.connections() << ' ' << m.muxes()
                      << ' ' << m.inputs() << ' ' << m.max_width << ' ' << m.dual
                      << ' ' << std::fixed << std::setprecision(3) << t[t.size()/2] << " PASS\n";
        }
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
