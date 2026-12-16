#include "cofamily.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace cad5 {
void write_json(std::ostream& out, const Solution& s, const Metrics& m,
                const BindingResult* result, bool greedy) {
    // Input IDs are restricted to ASCII letters, digits and underscores.
    auto object = [&](const auto& entries) {
        out << "{";
        bool first = true;
        for (const auto& [id, value] : entries) {
            if (!first) out << ",";
            out << '"' << id << "\":" << std::boolalpha << value;
            first = false;
        }
        out << "}";
    };
    out << "{\n  \"version\":1,\"method\":\"" << (result ? "cofamily" : "leftedge")
        << "\",\"pa\":\"" << (greedy ? "greedy" : "none") << "\",\n";
    if (result)
        out << "  \"pairwise_cost\":" << result->cost << ",\"cost_scale\":" << result->scale << ",\n";
    out << "  \"register_count\":" << m.registers << ",\n  \"binding\":";
    object(s.binding);
    out << ",\n  \"swap\":";
    object(s.swap);
    out << ",\n  \"write_connections\":" << m.writes
        << ",\"read_connections\":" << m.reads << ",\"connectivity_total\":" << m.connections()
        << ",\n  \"write_mux_count\":" << m.write_muxes << ",\"read_mux_count\":" << m.read_muxes
        << ",\"physical_mux_count\":" << m.muxes()
        << ",\n  \"write_mux_inputs\":" << m.write_inputs << ",\"read_mux_inputs\":" << m.read_inputs
        << ",\"physical_mux_inputs\":" << m.inputs()
        << ",\n  \"max_mux_width\":" << m.max_width << ",\"dual_port_count\":" << m.dual << "\n}\n";
}
}

int main(int argc, char** argv) try {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        std::cout << "Usage: cad5 --help\n"
                     "       cad5 solve --input FILE --method METHOD --pa MODE --output FILE\n"
                     "METHOD: leftedge or cofamily\nMODE: none or greedy\n";
        return 0;
    }
    if (argc != 10 || std::string(argv[1]) != "solve")
        throw std::runtime_error("expected solve and four options, see --help");
    std::map<std::string, std::string> args;
    for (int i = 2; i < argc; i += 2) args.emplace(argv[i], argv[i+1]);
    if (!args.count("--input") || !args.count("--output") ||
        (args["--method"] != "leftedge" && args["--method"] != "cofamily") ||
        (args["--pa"] != "none" && args["--pa"] != "greedy"))
        throw std::runtime_error("invalid options, see --help");
    std::ifstream in(args.at("--input"));
    if (!in) throw std::runtime_error("cannot open input");
    const auto g = cad5::parse(in);
    const bool weighted = args.at("--method") == "cofamily";
    const auto result = weighted ? cad5::cofamily(g) : cad5::BindingResult{cad5::left_edge(g),0,0};
    const bool greedy = args.at("--pa") == "greedy";
    cad5::Solution optimized;
    if (greedy) optimized = cad5::greedy_ports(g,result.solution);
    const auto& s = greedy ? optimized : result.solution;
    const auto m = cad5::evaluate(g, s);
    if (greedy) cad5::verify_pa(g,result.solution,s,m);
    else cad5::verify_no_pa(g,s,m);
    const auto& path = args.at("--output");
    if (std::filesystem::exists(path) && std::filesystem::equivalent(path, args.at("--input")))
        throw std::runtime_error("output must differ from input");
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot open output");
    cad5::write_json(out, s, m, weighted ? &result : nullptr, greedy);
    out.close();
    if (!out) throw std::runtime_error("output write failed");
    return 0;
} catch (const std::exception& e) {
    std::cerr << "cad5: " << e.what() << '\n';
    return 1;
}
