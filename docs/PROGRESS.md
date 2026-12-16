# Checkpoint 2 實測紀錄

起點 main e3ea584，macOS ARM64、Apple Clang 21.0.0、CMake 4.4.3。Linux 與 GCC 尚未實測。

## 模組與驗證

- src/cad5.hpp 定義 Graph、Value、Operation、Solution、Metrics。操作透過 FU 取得型別，消費紀錄保留操作 ID 與埠。
- src/parser.cpp 從文字建立已驗證的 Graph。src/binding.cpp 計算閉區間相容與存活峰值，兩個最小堆分別追蹤死亡時間、可重用編號。排序與分配共 O(n log n)，不建完整相容圖。
- src/evaluate.cpp 對 Graph 與 Solution 依目的地建立集合，產出 Metrics。src/verify.cpp 在輸出前獨立按暫存器排序檢查重疊，分開排序出生與死亡，以二分搜尋扣除嚴格較早死亡數，交叉核對事件掃描與暫存器數。從操作結果及消費紀錄重建唯一連線，再核對分項與總數。共用已解析的資料，未另寫外部 JSON 解析器。src/main.cpp 處理 CLI 與序列化。

## 命令與結果

初次接入核心後 CTest 2/2，加入測試後 7/7。調整驗證器後重建如下。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --clean-first
(cd build && ctest --output-on-failure)
./build/cad5 solve --input cases/sample.txt --method leftedge --pa none --output build/result.json
cmp cases/sample.json build/result.json
./build/cad5 solve --input cases/sample.txt --method leftedge --pa none --output "build/重跑 2.json"
cmp build/result.json "build/重跑 2.json"
sed 's/o4 3/o4 2/' cases/sample.txt > build/conflict.txt
./build/cad5 solve --input build/conflict.txt --method leftedge --pa none --output build/conflict.json
```

Release 建置成功，CTest 7/7，兩次 cmp 相同。最後一條故意製造 FU 衝突，第 14 行報錯並退出 1，符合預期。

| CTest | 手工案例與檢查 |
|---|---|
| cli_help | 啟動與用法 |
| sample、sample_json | 手寫兩個 FU、四次操作，重複連線、讀寫 MUX 並存，逐位元組比對預期 JSON |
| intervals | 手列空圖、單值、分離、全重疊、部分重疊、同出生、同端點、巢狀、最小空號及最大週期 |
| metrics | 手列重複讀寫、單來源直連、三來源 MUX、同值雙埠與反序列出的相依操作 |
| invalid | 從合法樣本逐項替換欄位，25 組非法格式與 DFG |
| corruption | 人為修改分配、順序、FU 引用與各項數值，確認驗證器拒絕 |

目前只驗證基準法。尚未進行加權流、埠最佳化或大規模比較。

## Checkpoint 3 實測紀錄

起點 main dd645c9。macOS ARM64、Apple Clang 21.0.0、CMake 4.4.3、Release。新核心接入後原有 7/7 通過。最終執行如下。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --clean-first
(cd build && ctest --output-on-failure)
./build/weighted_tests matching
./build/weighted_tests chains
./build/compare_small cases/sample.txt cases/figure2.txt cases/cross.txt cases/local.txt
```

建置成功，CTest 11/11，0.52 秒。新增 matching、residual、chains、cofamily_cli。CLI 實測 cross.json 的 a,d 在 R0，b,c 在 R1，D=11，成本 −32，所有 swap 為 false。

- matching 枚舉四頂點六條正向邊，每條為不存在、−3、0、2，共 4096 種圖。每圖暴力枚舉子集，分別檢查流量 0–3，共 16384 次。13870 個可行解成本符合最佳值，2514 個不可行要求均被拒絕。
- residual 測試 A→C、A→D、B→C、B→D 成本 −10、−9、−9、−2。第二輪撤銷 A→C，選 A→D 與 B→C 得 −18。另測最小負數、乘加與流總成本溢位。
- chains 使用空圖、四個檔案、1296 種四值區間、單鏈四值例與 64 種三波 FU 及埠排列，共 1366 例。獨立按出生次序枚舉 2428 個合法最少暫存器分組，從操作列重建成本與完整合法邊，核對實際分配、流成本及最低值，全部一致。涵蓋無流、同分、傳遞相容及不同成本。

### M1 與 M3 初步比較

手寫小例，固定輸入順序，無 PA。tests/compare.cpp 單程序、單執行緒，兩法各暖身一次，再交替先後次序各測 101 次。steady_clock 中位數含從 Graph 開始的完整綁定、評估、共用驗證，M3 含自身建圖與還原。排除解析、檔案 I/O、為比較另做的配對成本重算。與後續完整實驗的端到端計時分開。

|案例|方法|k|配對成本|連線|MUX|MUX 輸入|微秒|驗證|
|---|---|---:|---:|---:|---:|---:|---:|---|
|sample|M1|3|1|8|3|6|4.875|通過|
|sample|M3|3|1|8|3|6|8.042|通過|
|figure2|M1|2|−21|10|1|2|7.959|通過|
|figure2|M3|2|−21|10|1|2|12.042|通過|
|cross|M1|2|−10|4|2|4|3.125|通過|
|cross|M3|2|−32|2|0|0|6.834|通過|
|local|M1|2|−186|10|2|4|9.375|通過|
|local|M3|2|−316|12|4|8|20.166|通過|

sample 與 figure2 各僅一種最低暫存器分組。cross 的第二次操作反向讀取，M3 交叉配對消除兩顆 MUX。local 的三波值為 (a,b)、(c,d)、(e,f)。M1 的 a,c,e 與 b,d,f 讓 v 多兩條線。M3 的 a,d,f 與 b,c,e 改善相鄰波的 v 且維持 w，但首尾波共用的 u、t 各多兩條線。這些非相鄰效應未計入鏈邊成本。四例 M3 均較慢，資料太小，無法據此推論一般效能。未測 Linux、GCC 或大規模輸入，未實作 PA。

## Checkpoint 4 實測紀錄

起點 main b268206。macOS ARM64、Apple Clang 21.0.0、CMake 4.4.3，Release。初次整合 11/11，新測試 15/15。最後執行：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --clean-first
(cd build && ctest --output-on-failure)
./build/port_tests exhaustive
./build/compare_small cases/sample.txt cases/cross.txt cases/group.txt cases/triangle.txt cases/blocked.txt cases/width.txt
```

重建成功，CTest 15/15，0.41 秒。原有 cli_help、sample、sample_json、intervals、metrics、invalid、corruption、matching、residual、chains、cofamily_cli 全數通過。新增 pa_manual、pa_exhaustive、pa_leftedge、pa_cofamily 通過。手算測試包含無雙埠、共享暫存器、同值重複、單次與成組交換、同源、SUB/DIV、多 FU、拒絕回復、竄改綁定與指標。CLI 兩法在 group 只交換 q、s。

獨立窮舉固定 binding 下的合法交換位元，逐條列舉唯一連線。三個值、三次 ADD 的 729 種有序操作組合，加上 group、blocked、width、triangle、sample、cross、local、figure2 各兩種綁定，共 745 組，6040 種埠排列。743 組達最少讀取連線，兩組差距皆為 blocked。此樣本包含相同綁定的不同方法，不能解讀為一般最佳率。

### 四種方法小型比較

M1/M2 為 Left-edge，M3/M4 為 k-cofamily，偶數方法開啟 PA。每組各暖身一次、循環輪換先後順序測量 101 次，以 steady_clock 取中位數。計時含綁定、適用的 PA、評估及驗證，排除解析、檔案 I/O 及與參考解的配對核查。每輪確認初始埠和綁定與各自參考相同。24 組全數通過。欄位依序為暫存器、寫、讀、總連線、邏輯 MUX、MUX 輸入、最大寬度、雙埠及微秒。

```text
case      method k write read total mux inputs width dual median_us
sample    M1     3 2 6 8 3 6 2 2 6.416
sample    M2     3 2 4 6 1 2 2 0 7.958
sample    M3     3 2 6 8 3 6 2 2 9.458
sample    M4     3 2 4 6 1 2 2 0 10.959
cross     M1     2 0 4 4 2 4 2 2 3.709
cross     M2     2 0 2 2 0 0 0 0 5.083
cross     M3     2 0 2 2 0 0 0 0 6.667
cross     M4     2 0 2 2 0 0 0 0 7.291
group     M1     2 0 4 4 2 4 2 2 4.875
group     M2     2 0 2 2 0 0 0 0 6.417
group     M3     2 0 4 4 2 4 2 2 7.291
group     M4     2 0 2 2 0 0 0 0 8.875
triangle  M1     3 0 6 6 2 6 3 3 4.125
triangle  M2     3 0 4 4 2 4 2 1 6.708
triangle  M3     3 0 6 6 2 6 3 3 5.667
triangle  M4     3 0 4 4 2 4 2 1 8.250
blocked   M1     5 0 6 6 2 6 3 1 4.709
blocked   M2     5 0 6 6 2 6 3 1 6.167
blocked   M3     5 0 6 6 2 6 3 1 6.667
blocked   M4     5 0 6 6 2 6 3 1 8.166
width     M1     5 0 6 6 2 6 3 1 4.833
width     M2     5 0 5 5 1 4 4 0 6.292
width     M3     5 0 6 6 2 6 3 1 6.833
width     M4     5 0 5 5 1 4 4 0 8.333
```

手工案例 group 中 a、b 共用 R0，x 在 R1，q、s 單獨交換均無效，合併才使兩埠各剩單一來源。triangle 奇環最低 4 條，blocked 只翻 x 或 z 會新增雙埠，停在 6 條，若同時翻 x、y 可達 5 條。width 的埠寬由 (3,3) 變 (1,4)，MUX 輸入從 6 降到 4，最大寬度增加。cross 的 M3 已無雙埠。六例沒有推估實體 FPGA 效能。Linux、GCC 與大規模實驗仍未測試。

## Checkpoint 5 系統化實驗

起點 main 838b3ea。未發現需修正的核心錯誤，src/ 未變更。macOS 27.2.1 Darwin arm64、Apple M4 Pro、Apple Clang 21.0.0 (clang-2100.4.1.1)、CMake 4.4.3、Git 2.48.1、專案 .venv Python 3.14.7。版本僅為實測紀錄。Linux 和 GCC 尚未實測。使用 Codex 協助設計、撰寫實驗腳本與檢查資料。Python 僅標準庫，SVG 預覽使用本機既有 rsvg-convert，重現不依賴此工具。

### 執行紀錄

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --clean-first
(cd build && ctest --output-on-failure)
./build/weighted_tests matching
./build/weighted_tests chains
./build/weighted_tests residual
./build/port_tests manual
./build/port_tests exhaustive
./build/compare_small cases/sample.txt cases/local.txt cases/blocked.txt
python3 -m venv .venv
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target measure
./build/measure cases/group.txt M4
.venv/bin/python scripts/experiment.py pilot --timeout 15
.venv/bin/python scripts/experiment.py formal
.venv/bin/python scripts/summarize.py
.venv/bin/python scripts/figures.py
.venv/bin/python scripts/check_outputs.py
```

前測 CTest 15/15，1.64 秒。三例四法 12 組通過。加入 measure 後重跑 CTest 15/15，0.14 秒，詳見 [日誌](../results/tests.txt)。試跑 24/24，正式 504/504，逾時及失敗均為 0，獨立 CLI 輸出核對 168/168。每個正式案例三次取中位數。M4 對 M1 全部 42 例平均改善 9.15%，18 例規模組平均 5.82%，1000 值組平均退步 3.02%。四張 SVG 已檢視及解析。方法、案例限制與詳細結論見 [EXPERIMENTS.md](../EXPERIMENTS.md)。

### 產物

- results/pilot/ 與 results/formal/ 下的 cases/、benchmarks.csv、raw.csv 保存原始案例、設定及每次量測。
- results/formal/ 下的 summary.csv、verification.csv、paired.csv、pa.csv 保存各方法中位數、獨立核對、逐例配對及 PA 上界。
- results/formal/ 下的 quality.csv、contributions.csv、characteristics.csv 保存分組品質與時間、貢獻與實測特性。
- results/formal/figures/ 下的 connectivity.svg、contributions.svg、runtime.svg、characteristics.svg 由正式統計生成。

僅完成實驗與分析，未製作正式研究報告或繳交包。
