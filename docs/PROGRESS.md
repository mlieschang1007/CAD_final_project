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
