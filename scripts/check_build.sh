#!/bin/sh
# Run from the repository root. CMake detects the compiler or honors CXX.
set -eu
mkdir -p build
work=$(mktemp -d "build/clean build.XXXXXX")
uname -sm
cmake --version
cmake -S . -B "$work" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work" --parallel 2
cmake --build "$work" --target measure
(cd "$work" && ctest --output-on-failure)
"$work/cad5" solve --input cases/sample.txt --method leftedge --pa none --output "$work/reference.json"
cmake -E compare_files cases/sample.json "$work/reference.json"
for method in leftedge cofamily; do
    for mode in none greedy; do
        "$work/cad5" solve --input cases/group.txt --method "$method" --pa "$mode" --output "$work/${method}_${mode}.json"
    done
done
"$work/compare_small" cases/group.txt cases/cross.txt
"$work/measure" results/formal/cases/base_20_42.txt M4 > "$work/measurement.txt"
head -n 1 "$work/measurement.txt"
echo "Build and tests passed in $work"
