#!/bin/sh
# Run from the project root. Only the extracted copy is built and tested.
set -eu
mkdir -p build
work=$(mktemp -d build/submission.XXXXXX)
echo "Test directory: $work"
archive=delivery/CAD_Project5.tgz
report=delivery/CAD_Project5_Report.pdf
test -s "$report"
gzip -t "$archive"
tar -tzf "$archive" > "$work/files.txt"
if grep -Ev '^CAD_Project5(/|$)' "$work/files.txt" ||
   grep -E '(^|/)(\.\.|build|\.venv|\.git|__pycache__|__MACOSX|\.DS_Store)(/|$)|(^|/)\._|\.(pyc|pdf|o|a|so|dylib|exe)$' "$work/files.txt"; then
    echo "Unexpected archive entries" >&2
    exit 1
fi
tar -xzf "$archive" -C "$work"
cd "$work/CAD_Project5"
for f in README.md PROJECT_SPEC.md CMakeLists.txt scripts/measure.cpp scripts/experiment.py scripts/summarize.py scripts/check_outputs.py scripts/figures.py results/formal/raw.csv; do
    test -s "$f" || { echo "Missing $f"; exit 1; }
done
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
cmake --build build --target measure
(cd build && ctest --output-on-failure)
./build/cad5 solve --input cases/sample.txt --method leftedge --pa none --output build/sample_check.json
cmake -E compare_files cases/sample.json build/sample_check.json
for method in leftedge cofamily; do
    for pa in none greedy; do
        ./build/cad5 solve --input cases/group.txt --method "$method" --pa "$pa" --output "build/${method}_${pa}.json"
    done
done
./build/measure results/formal/cases/base_20_42.txt M4 > build/measurement.txt
head -1 build/measurement.txt
echo "Build, CTest, sample JSON and four methods completed."
echo "Check names and student IDs manually:"
grep -A 3 '組員姓名與學號' README.md || true
if grep -Eq '待提供|待補' README.md; then
    echo "INCOMPLETE: README contains placeholders." >&2
    exit 2
fi
echo "Inspect PDF pages and confirm team details before submission."
