cmake_minimum_required(VERSION 3.16)
project(cad5 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cad5_core src/parser.cpp src/binding.cpp src/evaluate.cpp src/verify.cpp)
target_include_directories(cad5_core PUBLIC src)
add_executable(cad5 src/main.cpp)
target_link_libraries(cad5 PRIVATE cad5_core)

enable_testing()
add_test(NAME cli_help COMMAND cad5 --help)
set_tests_properties(cli_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: cad5 --help")
add_test(NAME sample COMMAND cad5 solve --input "${CMAKE_CURRENT_SOURCE_DIR}/cases/sample.txt"
         --method leftedge --pa none --output sample.json)
add_test(NAME sample_json COMMAND ${CMAKE_COMMAND} -E compare_files sample.json
         "${CMAKE_CURRENT_SOURCE_DIR}/cases/sample.json")
set_tests_properties(sample_json PROPERTIES DEPENDS sample)

add_executable(unit_tests tests/test.cpp)
target_link_libraries(unit_tests PRIVATE cad5_core)
foreach(group intervals metrics invalid corruption)
    add_test(NAME ${group} COMMAND unit_tests ${group})
endforeach()
