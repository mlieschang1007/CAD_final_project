# CAD Design Project 5

Project05.pdf 第 1–2 頁，選題 1。Chen 與 Cong，Register Binding and Port Assignment for Multiplexer Optimization，ASP-DAC 2004，DOI 10.1109/ASPDAC.2004.173。

已排程、指定功能單元（FU）的直線資料流圖，先用最少暫存器完成 binding，再調整可交換運算的輸入埠以降低連線。團隊自行以 CPU C++17 實作兩階段。模型見 ALGORITHMS.md，驗證與比較見 EXPERIMENTS.md。

## I/O v1

純文字，空白分欄，每筆一行。忽略空白行，無註解語法。ID 為一個以上 ASCII 英數字或底線，大小寫有別，同一類別不可重複。數量與週期為無正負號的十進位整數，範圍 0 到 2^64−1。嚴格依序讀取以下區段，筆數須相符。

1. 固定首列 `CAD5 1`。
2. `FU m` 後 m 列 `id type`。型別 ADD、MUL、SUB、DIV，操作繼承 FU 型別，前兩者可交換。初始 lhs 接埠 0，rhs 接埠 1。
3. `VALUE n` 後 n 列 `id producer_fu birth death`。producer_fu 必須存在或以 - 表外部輸入。每值佔暫存器，birth ≤ death。允許無讀者、單點存活和零值空圖。death 為最後讀取或指定保留週期，無需等於最後使用時間。
4. `OP q` 後 q 列 `id cycle fu lhs rhs result`。同 FU 同週期至多一筆。fu 與兩個 operand 必須存在，允許左右同值。每次讀取均須 birth < cycle ≤ death。result 為 - 表不存回，否則必須是已宣告的內部值，恰由一個操作產生，FU 一致且 cycle = birth。外部值不可被產生。相依關係因週期嚴格遞增而無環，操作列不必排序。
5. 固定結尾 `END`，後面只允許空白。非法格式、數量、ID、參照、型別或時序皆拒絕。

### 分配及輸出

leftedge 按 (birth, death, ID) 升序，ID 用字典序。閉區間僅在前值 death < 後值 birth 時可依序共用，取最小空閒編號，否則從 0 起依序新增。JSON 欄位如下。

| 欄位 | 定義 |
|---|---|
| version、method、pa | 1、leftedge 或 cofamily、none 或 greedy |
| pairwise_cost、cost_scale | 僅 cofamily 輸出，分別為初始埠順序下相鄰鏈邊的整數成本總和與 D，定義見 ALGORITHMS.md |
| binding、swap | 每值到暫存器編號的映射，每操作到交換旗標的映射。none 皆 false，greedy 的 true 表示相對原始輸入交換左右埠，限 ADD、MUL |
| register_count | 使用的不同暫存器數，等於最大同時存活數 |
| write_connections | 對各暫存器加總不同生產 FU 數，排除外部輸入 |
| read_connections | 對各 (FU,埠) 加總不同來源暫存器數 |
| connectivity_total | 寫入加讀取，包含直接連線 |
| write_mux_count、read_mux_count、physical_mux_count | 寫入、讀取及合計的邏輯 MUX 數，每個不同來源數至少 2 的目的地算一顆 |
| write_mux_inputs、read_mux_inputs、physical_mux_inputs | 上述目的地的來源數分別加總及合計 |
| max_mux_width | 兩類 MUX 的最大來源數，無 MUX 時為 0 |
| dual_port_count | 各 FU 兩埠來源暫存器交集大小之和，同一暫存器可在不同 FU 分別計數 |

所有來源均跨週期去重。physical_mux_count 沿用 v1 欄名，僅為邏輯估計，無面積意涵。

### 完整範例

```text
CAD5 1
FU 2
u ADD
v SUB
VALUE 4
a - 0 3
b - 0 3
c u 1 1
d v 2 2
OP 4
o1 1 u a b c
o2 2 v a b d
o3 2 u b a -
o4 3 u a b -
END
```

```json
{
  "version":1,"method":"leftedge","pa":"none",
  "register_count":3,
  "binding":{"a":0,"b":1,"c":2,"d":2},
  "swap":{"o1":false,"o2":false,"o3":false,"o4":false},
  "write_connections":2,"read_connections":6,"connectivity_total":8,
  "write_mux_count":1,"read_mux_count":2,"physical_mux_count":3,
  "write_mux_inputs":2,"read_mux_inputs":4,"physical_mux_inputs":6,
  "max_mux_width":2,"dual_port_count":2
}
```

## 繳交

2026-12-23 23:59 截止，至多四人。單一 PDF 最多五頁含圖表，自述問題、原法與修改、驗證結果、實驗方法、量化比較與限制。另交單一 .tgz，含 C++ 原始碼、建置檔、README 編譯執行指令、I/O 規格、測例、重現腳本及全員姓名學號（待提供）。註明外部程式、函式庫、工具與 AI 協助。排除本機產物及參考 PDF。公開案例與視覺化屬鼓勵項目，課程建議自願。
