#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view{argv[1]} == "--help") {
        std::cout << "Usage: cad5 --help\nCheckpoint 1: build and startup test only.\n";
        return 0;
    }
    std::cerr << "Usage: cad5 --help\n";
    return 1;
}
