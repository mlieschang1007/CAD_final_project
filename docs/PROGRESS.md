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
