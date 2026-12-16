# CAD Project 5

Chen 與 Cong（ASP-DAC 2004）的暫存器綁定與輸入埠指派。Checkpoint 3 提供 Left-edge 基準法與 k-cofamily 加權綁定，保持輸入埠順序。核心只需 CPU 與 C++17 標準庫。

## 編譯、測試及執行

從專案根目錄使用 CMake 3.16 以上、可用的建置工具與完整支援 C++17（含 filesystem）的 GCC 或 Clang。以下使用單一組態產生器。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --clean-first
(cd build && ctest --output-on-failure)
./build/cad5 --help
./build/cad5 solve --input cases/sample.txt --method leftedge --pa none --output build/result.json
cmake -E compare_files cases/sample.json build/result.json
```

最後一行相同時回傳 0。四組選項皆必填，順序可調。請指定已存在的輸出目錄。驗證通過後才寫 JSON，既有輸出會覆寫。失敗會寫 stderr 並非零退出，勿將舊輸出當成本次結果。

[範例輸入](cases/sample.txt)中 a、b 活到週期 3，c 與 d 分別只在週期 1、2 存活，因此峰值為 3。兩個生產 FU 共用寫入 R2，u 的兩埠各讀 R0、R1，v 的兩埠各有單一來源。故連線 2+4+2=8，邏輯 MUX 1+2=3，MUX 輸入 2+4=6。完整欄位見 [I/O 規格](PROJECT_SPEC.md) 與 [手算輸出](cases/sample.json)。

不需 Python。日後若需輔助腳本，以 `python3 -m venv .venv` 建立環境，使用 `.venv/bin/python` 執行。

[模型](ALGORITHMS.md) · [決策](docs/DECISIONS.md) · [實測進度](docs/PROGRESS.md) · [環境紀錄](docs/ENVIRONMENT.md) · [Linux 狀態](docs/LINUX_VALIDATION.md)

使用 Codex 協助核讀 PDF、規格設計、C++ 實作與測試。組員姓名學號待提供。

## Checkpoint 3

完成上方 Release 建置後，在專案根目錄執行以下命令。兩種方法都只支援 `--pa none`。

```sh
./build/cad5 solve --input cases/cross.txt --method cofamily --pa none --output build/cross.json
./build/weighted_tests matching
./build/weighted_tests residual
./build/weighted_tests chains
./build/compare_small cases/sample.txt cases/figure2.txt cases/cross.txt cases/local.txt
```

cofamily 的 JSON 另含配對總成本 pairwise_cost 與整數縮放因子 cost_scale。compare_small 會在計時外為兩種解重算相同成本。只在同一輸入內比較此值，實際連線及 MUX 由共用評估器另算。窮舉範圍、計時及反例見 [實測進度](docs/PROGRESS.md)。
