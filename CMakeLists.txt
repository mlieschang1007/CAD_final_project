cmake_minimum_required(VERSION 3.16)
project(cad5 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(cad5_core src/parser.cpp src/binding.cpp src/evaluate.cpp src/verify.cpp src/cofamily.cpp src/flow.cpp src/ports.cpp)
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

add_executable(weighted_tests tests/weighted.cpp)
target_link_libraries(weighted_tests PRIVATE cad5_core)
foreach(group matching residual chains)
    add_test(NAME ${group} COMMAND weighted_tests ${group})
    set_tests_properties(${group} PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 60)
endforeach()
add_test(NAME cofamily_cli COMMAND cad5 solve --input "${CMAKE_CURRENT_SOURCE_DIR}/cases/cross.txt"
         --method cofamily --pa none --output cross.json)

add_executable(compare_small tests/compare.cpp)
target_link_libraries(compare_small PRIVATE cad5_core)

add_executable(port_tests tests/ports.cpp)
target_link_libraries(port_tests PRIVATE cad5_core)
foreach(group manual exhaustive)
    add_test(NAME pa_${group} COMMAND port_tests ${group})
    set_tests_properties(pa_${group} PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" TIMEOUT 60)
endforeach()
foreach(method leftedge cofamily)
    add_test(NAME pa_${method} COMMAND cad5 solve --input "${CMAKE_CURRENT_SOURCE_DIR}/cases/group.txt"
             --method ${method} --pa greedy --output ${method}_group.json)
endforeach()

add_executable(measure EXCLUDE_FROM_ALL scripts/measure.cpp)
target_link_libraries(measure PRIVATE cad5_core)
