# Checkpoint 1 環境盤點

2026-12-16 本機紀錄。版本查詢與專案實測分開列示。

|項目|最低需求或規劃下限|預計相容範圍|本機查詢結果|
|---|---|---|---|
|平台|CPU，無指定架構|Linux 評分、macOS ARM64 開發|macOS 27.2.1，Darwin arm64|
|編譯器與標準庫|完整標準 C++17|GCC、Clang、Apple Clang|Apple Clang 21.0.0|
|建置|CMake 3.16，含 CTest|3.16 以上，另需可用建置工具|4.4.3|
|輔助腳本|規劃 Python 3.9，核心無需求|3.9 以上，標準庫與 venv|3.14.7|
|Git|解壓建置無需求|開發紀錄用|2.48.1|

版本查詢使用 `sw_vers`、`uname -sm`、`clang++ --version`、`cmake --version`、`python3 --version`、`git --version`。

本機依 README 執行 `cmake -S . -B build`、`cmake --build build` 成功，`./build/cad5 --help` 正常，`(cd build && ctest --output-on-failure)` 通過 1/1（cli_help）。`./build/cad5 solve` 退出碼 1，符合尚未提供此命令的預期。僅驗證 macOS ARM64 啟動。未測 Linux、GCC、CMake 下限或演算法正確性。

## 交付版本

Checkpoint 5 正式實驗使用上述 macOS 環境，CPU 為 Apple M4 Pro，Release 單執行緒。Checkpoint 6A 從新建置目錄重跑 15 項 CTest 均通過，範例 JSON 與預期相符。Linux、GCC 與最低工具版本尚未實測。重現命令見 README.md。
