# CAD Project 5

Chen 與 Cong（ASP-DAC 2004）的暫存器綁定與輸入埠指派。本專案支援 Left-edge 與 k-cofamily，兩者皆可搭配貪婪埠指派。核心只需 CPU 與 C++17 標準庫。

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

編譯與求解不需 Python。執行實驗輔助腳本時，以 `python3 -m venv .venv` 建立環境，使用 `.venv/bin/python` 執行。

[模型](ALGORITHMS.md) · [決策](docs/DECISIONS.md) · [實測進度](docs/PROGRESS.md) · [環境紀錄](docs/ENVIRONMENT.md) · [Linux 狀態](docs/LINUX_VALIDATION.md)

使用 Codex 協助核讀 PDF、規格設計、C++ 實作與測試。

## 組員姓名與學號

待提供。

## Checkpoint 3

完成上方 Release 建置後，在專案根目錄執行以下命令。以下範例保留原始順序。

```sh
./build/cad5 solve --input cases/cross.txt --method cofamily --pa none --output build/cross.json
./build/weighted_tests matching
./build/weighted_tests residual
./build/weighted_tests chains
./build/compare_small cases/sample.txt cases/figure2.txt cases/cross.txt cases/local.txt
```

cofamily 的 JSON 另含配對總成本 pairwise_cost 與整數縮放因子 cost_scale。此成本依綁定時的初始埠計算，PA 後不更新。只在同一輸入內比較此值，實際連線及 MUX 由共用評估器另算。窮舉範圍、計時及反例見 [實測進度](docs/PROGRESS.md)。

## Checkpoint 4

兩種 binding 都從原始左右運算元順序開始。M1、M2 用 leftedge，M3、M4 用 cofamily。M1、M3 關閉 PA，M2、M4 開啟 greedy。從根目錄重現成組交換及小型比較：

```sh
./build/cad5 solve --input cases/group.txt --method leftedge --pa none --output build/m1.json
./build/cad5 solve --input cases/group.txt --method leftedge --pa greedy --output build/m2.json
./build/cad5 solve --input cases/group.txt --method cofamily --pa none --output build/m3.json
./build/cad5 solve --input cases/group.txt --method cofamily --pa greedy --output build/m4.json
./build/port_tests manual
./build/port_tests exhaustive
./build/compare_small cases/sample.txt cases/cross.txt cases/group.txt cases/triangle.txt cases/blocked.txt cases/width.txt
```

group 的 M2、M4 只交換 q、s，讀取連線由 4 降至 2。compare_small 輸出四組方法，時間單位為微秒。結果與限制見 [實測紀錄](docs/PROGRESS.md)。本階段使用 Codex 協助核對論文、設計案例、撰寫 C++ 與分析結果，使用本機 Apple Clang、CMake、CTest 與 Git，無外部求解器或第三方程式庫。

## Checkpoint 5 系統化實驗

完成上方 Release 建置及 CTest 後，可直接閱讀 [方法與結果](EXPERIMENTS.md)、[原始量測](results/formal/raw.csv)、[摘要](results/formal/summary.csv) 及 [圖表](results/formal/figures)。重跑會更新 results 下對應的實驗檔，若要保留本次數據，可在另一份乾淨工作副本重跑。

從專案根目錄執行。只有實驗輔助腳本需要 Python（建議 3.9 以上，實測 3.14.7），只用標準庫，requirements.txt 無第三方相依。已有 .venv 時略過建立步驟。驗證腳本須以一般模式執行，勿用 -O 或設定 PYTHONOPTIMIZE。

```sh
cmake --build build --target measure
python3 -m venv .venv
.venv/bin/python scripts/experiment.py pilot --timeout 15
.venv/bin/python scripts/experiment.py formal --timeout 60
.venv/bin/python scripts/summarize.py
.venv/bin/python scripts/check_outputs.py
.venv/bin/python scripts/figures.py
```

僅重算已保存的統計與圖表可直接執行 summarize.py、figures.py。check_outputs.py 會用建置好的 cad5 逐一核對 JSON，暫存檔在 build/。measure 為額外計時目標，核心不依賴 Python。四種方法、控制變因、時間單位與已知限制見 EXPERIMENTS.md。Linux 與 GCC 尚未實測。

## 從 GitHub 取得原始碼後驗證

在專案根目錄執行 `sh scripts/check_build.sh`。此腳本在 build/ 下開新目錄，以 CMake 偵測的編譯器進行 Release 建置、CTest、範例 JSON 比對、四種方法試跑及正式案例 M4 量測。使用單一組態產生器（例如 Make 或 Ninja）。不需要 Python 或原開發機上的任何檔案。

Linux 若有安裝 GCC 或 Clang，可以分別指定：

```sh
CXX=g++ sh scripts/check_build.sh
CXX=clang++ sh scripts/check_build.sh
```

編譯器名稱只用於選擇測試環境，未指定時由 CMake 自動偵測。以往實驗的機器與版本僅為紀錄。Git 內含 report/report.html 和重現所需資料。參考 PDF、生成的 delivery/、build/ 和 .venv/ 均不隨 Git 散布。根目錄的 check_submission.sh 專供本機已有交付檔時驗收，不是從 GitHub 編譯的步驟。
