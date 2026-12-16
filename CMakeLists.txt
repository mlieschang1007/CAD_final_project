cmake_minimum_required(VERSION 3.16)
project(cad5 LANGUAGES CXX)

add_executable(cad5 src/main.cpp)
set_target_properties(cad5 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO)

enable_testing()
add_test(NAME cli_help COMMAND cad5 --help)
set_tests_properties(cli_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: cad5 --help")
