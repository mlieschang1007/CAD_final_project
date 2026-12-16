# CAD Design Project 5

Project05.pdf 第 1–2 頁，選題 1。Chen 與 Cong，Register Binding and Port Assignment for Multiplexer Optimization，ASP-DAC 2004，DOI 10.1109/ASPDAC.2004.173。

已排程、指定功能單元（FU）的直線資料流圖，先用最少暫存器完成 binding，再調整可交換運算的輸入埠以降低連線。團隊自行以 CPU C++17 實作兩階段。模型見 ALGORITHMS.md，驗證與比較見 EXPERIMENTS.md。

## 預定 I/O v1

規格已定，尚未實作。純文字，空白分欄，每筆一行。ID 為英數字或底線，區分大小寫，同類唯一。數量與週期為非負十進位整數。範例輸入如下。

```text
CAD5 1
FU 1
u ADD
VALUE 3
a - 0 1
b - 0 1
c u 1 2
OP 1
o 1 u a b c
END
```

依序為版本、FU 數與各列 (id type)、值數與各列 (id producer_fu birth death)、操作數與各列 (id cycle fu lhs rhs result)、END。類型 ADD、MUL、SUB、DIV，只有前兩者允許交換。producer_fu 的 - 表外部輸入，result 的 - 表不存回。每個內部值恰有一個對應結果，出生於產生週期，讀取須在出生後且不晚於死亡。死亡為最後讀取或指定輸出保留週期。所有值佔暫存器。同 FU 每週期至多一個操作。拒絕非法參照、區間、計數、重複定義及時序衝突，錯誤寫 stderr 並非零退出。

預定命令為 `cad5 solve --input case.txt --method leftedge --pa none --output result.json`。method 可選 leftedge 或 cofamily，pa 可選 none 或 greedy。下列為手算的 JSON 範例，暫存器從 0 編號，swap 為相對輸入順序的交換旗標。時間由實驗腳本另記。

```json
{"version":1,"method":"leftedge","pa":"none","register_count":3,
 "binding":{"a":0,"b":1,"c":2},"swap":{"o":false},
 "read_connections":2,"write_connections":1,"connectivity_total":3,
 "physical_mux_count":0,"physical_mux_inputs":0}
```

## 繳交

2026-12-23 23:59 截止，至多四人。單一 PDF 最多五頁含圖表，自述問題、原法與修改、驗證結果、實驗方法、量化比較與限制。另交單一 .tgz，含 C++ 原始碼、建置檔、README 編譯執行指令、I/O 規格、測例、重現腳本及全員姓名學號（待提供）。註明外部程式、函式庫、工具與 AI 協助。排除本機產物及參考 PDF。公開案例與視覺化屬鼓勵項目，課程建議自願。
