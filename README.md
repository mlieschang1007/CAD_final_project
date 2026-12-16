# CAD Project 5

Chen 與 Cong（ASP-DAC 2004）的暫存器綁定與輸入埠指派。Checkpoint 1 僅提供啟動測試，尚無求解器。

## 建置與執行

在專案根目錄使用支援 C++17 的編譯器、CMake 3.16 以上及其建置工具。下列命令適用於單一組態產生器。

```sh
cmake -S . -B build
cmake --build build
./build/cad5 --help
(cd build && ctest --output-on-failure)
```

預期印出 Usage 與階段說明，cli_help 通過。無需 Python。日後若需輔助腳本，以 `python3 -m venv .venv` 建立環境，使用 `.venv/bin/python` 執行。

[預定 I/O 與繳交規格](PROJECT_SPEC.md) · [模型](ALGORITHMS.md) · [實驗](EXPERIMENTS.md) · [環境紀錄](docs/ENVIRONMENT.md) · [Linux 狀態](docs/LINUX_VALIDATION.md)

本階段使用 Codex 協助核對 PDF、整理規格、建立 C++ 骨架及執行測試。組員姓名學號待提供。
