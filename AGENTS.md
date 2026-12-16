# CAD Project 5 工作原則

- 作業以 Project05.pdf 為準，選題 1 的原法以 1.pdf 為準。動工前閱讀兩份 PDF、PROJECT_SPEC.md、ALGORITHMS.md、EXPERIMENTS.md、ROADMAP.md。缺來源時說明限制。差異與簡化記入 docs/DECISIONS.md。
- 依 ROADMAP 分階段開發與測試。繁體中文回報實際結果、未驗項目和下一步，程式識別字與 CLI 用英文。保留兩項論文貢獻與正確性檢查，固定種子與同分規則，限制實驗時間。不捏造數據、成員或 AI 使用紀錄。
- 只在現有專案操作，先查 Git 狀態，保留無關變更。使用本地 Git。未經允許不推送、繳交、下載或破壞性操作。不使用 sudo 或變更全域環境。
- macOS 開發，Linux 評分。標準 C++17、CPU、標準庫、自行實作核心，不依賴外部 solver 或 Python。CMake 自動選編譯器，產物置於 build/。不用平台專屬 API、絕對路徑、架構旗標或精確版本綁定。
- 若需 Python，限輔助用途，依 README 使用 .venv 和標準庫。建置及執行命令記入 README。Linux 驗證方式不限，未測須明示。交付範圍依 PROJECT_SPEC.md。
