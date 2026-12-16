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
    std::cout << "case method k cost connections mux inputs median_us verified\n";
    for (int i = 1; i < argc; ++i) {
        std::ifstream in(argv[i]);
        if (!in) throw std::runtime_error("cannot open case");
        const auto g = parse(in);
        const auto model = compatibility(g);
        std::vector<double> times[2];
        Metrics metrics[2];
        Cost costs[2]{};
        for (int round = 0; round <= 101; ++round) {
            for (int slot = 0; slot < 2; ++slot) {
                int j = (slot + round)%2;
                auto start = Clock::now();
                auto r = j ? cofamily(g) : BindingResult{left_edge(g),0,0};
                auto m = evaluate(g,r.solution);
                verify_no_pa(g,r.solution,m);
                const auto elapsed = Clock::now() - start;
                if (round) times[j].push_back(std::chrono::duration<double,std::micro>(elapsed).count());
                metrics[j] = m;
                costs[j] = chain_cost(model,r.solution);
                if (j && costs[j] != r.cost) throw std::logic_error("bad pairwise cost");
            }
        }
        for (int j = 0; j < 2; ++j) {
            auto& t = times[j];
            std::sort(t.begin(),t.end());
            const auto& m = metrics[j];
            std::cout << argv[i] << (j ? " M3 " : " M1 ") << m.registers << ' ' << costs[j]
                      << ' ' << m.connections() << ' ' << m.muxes() << ' ' << m.inputs()
                      << ' ' << std::fixed << std::setprecision(3) << t[t.size()/2] << " PASS\n";
        }
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
