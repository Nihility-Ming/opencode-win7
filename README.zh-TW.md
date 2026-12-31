<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Windows 7 SP1 x64 移植版

[English](README.en.md) · [简体中文](README.md) · **繁體中文** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-下載與安裝)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**在 Windows 7 SP1 x64 上執行官方 OpenCode Desktop 2.7.0 —— 不需要 Win10/11。**

這是一個非官方、開放原始碼的 [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 移植專案（MIT 授權）。不改動上游原始碼：直接對官方二進位檔做 PE 層級修補，搭配自行開發、不依賴 C 執行期（CRT）的 `win7compat.dll` 相容層，補齊 Windows 7 缺少的 Win8+/Win10+ API 與執行期行為。整套建置流程都能用本倉庫重現。

![OpenCode Desktop 2.7.0 在 Windows 7 SP1 x64 上執行](docs/assets/screenshot-win7.png)

*實機截圖：Windows 7 SP1 x64 虛擬機器中的 OpenCode Desktop 2.7.0 正在執行提示詞並回傳結果。*

---

## ✨ 重點特色

- **官方 2.7.0，跑在 Windows 7 上。** 桌面殼層、介面與 Agent CLI 在乾淨的 Windows 7 SP1 x64（安裝好下方執行期前置後）都能啟動並正常運作。
- **上游原始碼零改動。** 不重新編譯、不 fork：官方二進位檔只做匯入表重寫與少量 2.7.0 專用 RVA 修補，Windows 7 缺的功能由單一 37 KB 的 shim 提供。
- **真正一鍵啟動。** 雙擊 `opencode-desktop.exe` 即可。shim 會掛鉤 `CreateProcessW`，桌面殼層把 CLI 暫存到 `%APPDATA%\rune-opencode.stable\cli\…` 時，自動把自己複製到暫存目錄——不需要任何 `.cmd` 腳本，也不用人工複製。
- **開放且可重現。** 所有修補腳本、shim 的 C 原始碼、建置與打包工具都在倉庫裡；`build.py` 可以從官方安裝程式逐位元組重現發佈建置。
- **輕量。** 沒有 GPU 時以 CPU 繪製（在 VMware 虛擬機器實測）；shim 不依賴 CRT，應用程式本身也不需要管理員權限。

## 📥 下載與安裝

從 [最新 Release](https://github.com/Nihility-Ming/opencode-win7/releases/latest) 下載附件：

| 附件 | 大小 | 說明 |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | 約 199 MB | 已套用 Win7 相容修補的 OpenCode 2.7.0 主程式，解壓縮到 `C:\OpenCode` |
| `Win7-Runtime-Pack.zip` | 約 182 MB | Win7 執行期前置：KB4490628、KB4474419 v3、KB3118401 / KB2999226（UCRT）、.NET Framework 4.8，以及 `Win7运行库检测与安装.exe`（原始碼見 [`port/runtime-checker`](port/runtime-checker)）與安裝說明 |
| `SHA256SUMS.txt` | 1 KB | 發佈附件的 SHA-256 校驗值 |

### 第 1 步 — 安裝 Windows 7 執行期前置

全新的 Windows 7 SP1 x64 需要：**KB4490628**（服務堆疊更新）、**KB4474419 v3**（SHA-2 程式碼簽章支援）、**UCRT**（KB3118401，備用 KB2999226）與 **.NET Framework 4.8**。

- **最省事**：解壓縮 `Win7-Runtime-Pack.zip`，以管理員身分執行 `Win7运行库检测与安装.exe` → 點「自动安装缺失项」。工具會逐項偵測、依正確順序靜默安裝，並在需要時自動登記重開機續裝。
- **手動**：嚴格依此順序安裝，並在標示處重新開機：KB4490628 → 重開機 → KB4474419 v3 → 重開機 → KB3118401（或 KB2999226）→ .NET Framework 4.8 → 重開機。詳細說明見執行期套件內的 `安装说明.txt`。

### 第 2 步 — 解壓縮主程式

把 `OpenCode-2.7.0-Win7-x64.zip` 解壓縮到 `C:\`，將資料夾改名為 `OpenCode`（即得到 `C:\OpenCode\opencode-desktop.exe`）。請確認 `win7compat.dll` 與 `opencode-desktop.exe` 在同一目錄。

### 第 3 步 — 雙擊 `opencode-desktop.exe`

就這一步。首次啟動時 Rune 殼層會把 `opencode-cli.exe` 複製到 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`；shim 的 `CreateProcessW` 掛鉤會把 `win7compat.dll` 複製到它旁邊，接著 CLI 以服務模式啟動於 `127.0.0.1:28894`，介面連線成功並載入模型選擇器。暫存目錄裡的 `win7compat.dll` 若缺失、損毀或版本不一致，每次啟動都會自動修復。

可選的 CLI 驗證：執行 `opencode-cli.exe --version` 應輸出 `opencode v2.7.0`。

## ✅ 驗證狀態

在 **Windows 7 SP1 x64** 虛擬機器（VMware Workstation，無 GPU、CPU 繪製）上實測：

| 測試項 | 結果 |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ 通過（`opencode v2.7.0`） |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096`（預設模式） | ✅ 通過 —— HTTP `200 OK` |
| `opencode-cli.exe serve --service`（桌面殼層使用的服務模式，28894 連接埠） | ✅ 通過 —— 帶 Basic 驗證的 `GET /api/info` 回傳 `200 OK` + JSON（version 2.7.0 / pid / urls / capabilities） |
| **全新首次啟動** —— 刪除 `%APPDATA%\rune-opencode.stable\cli` 後雙擊 `opencode-desktop.exe` | ✅ 通過 —— 暫存目錄自動重建，`win7compat.dll` 自動補齊（MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`，37,376 位元組），服務正常啟動，桌面殼層與 28894 連接埠建立多條 `ESTABLISHED` 連線 |
| 暫存目錄已有損毀 / 舊版 `win7compat.dll` | ✅ 通過 —— 下次啟動自動覆蓋，服務正常 |
| 桌面殼層介面（`opencode-desktop.exe`） | ✅ 通過 —— 視窗正常開啟、模型清單載入（如 *OpenCode / DeepSeek V4.1 Flash*），可送出訊息並取得結果，無 “Restarting local server” |
| `Win7运行库检测与安装.exe` | ✅ 通過 —— 此工具先前已在同架構 Win7 虛擬機器驗證 |

![Win7 SP1 x64 虛擬機器](docs/assets/screenshot-win7-vm.jpg)

*同一台 Windows 7 SP1 x64 虛擬機器裡的全新首次啟動畫面（VMware Workstation）。*

### ⚠️ 已知限制

- **虛擬機器裡沒有實測聯網對話**（VM 未安裝網路卡驅動、無網路，瀏覽器引擎下載 147MB、OAuth 登入、呼叫外部模型 API 都沒有跑過）。所有本機功能——介面、模型清單、CLI 服務、本機提示詞執行——均已驗證。
- **二進位檔已無簽章。** 修補會使 Authenticode 簽章失效，內建更新器會顯示 `updater: off`（正常現象）。更新請直接下載本倉庫的新 Release。
- **安全軟體**若攔截「建立處理程序 / 複製檔案」類 API 掛鉤，可能導致自動暫存失效。備援：人工把安裝目錄的 `win7compat.dll` 複製到 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe` 旁邊。
- **僅支援 Windows 7 SP1 x64 與 OpenCode 2.7.0。** Windows 8/10/11 請使用官方 OpenCode 建置。shim 會檢查 Win7 SP1 x64 的 `ws2_32` / `kernel32` 函式開頭位元組，不符時自動略過對應掛鉤，不影響啟動。

## 🔧 運作原理

![架構圖](docs/assets/architecture.svg)

1. **靜態 PE 修補**（`port/scripts/peshim.py`、`w7patch.py`、`patch_delay.py`、`patch_bc.py`）—— 重寫 `opencode-desktop.exe`、`opencode-desktop.dll`、`opencode-cli.exe` 的匯入表與延遲載入描述元，把 Win8+/Win10+ 專屬 DLL/API 全部指向 `win7compat.dll`；將 `bcryptprimitives` 字串改名為 `win7compat`；重定向 `WS2_32`、`powrprof`、`comctl32`、`uiautomationcore` 延遲匯入。少數固定 RVA 為 2.7.0 專用。
2. **`win7compat.dll`**（`port/shim/win7compat.c` + `w7crt.c`，freestanding C，Zig 0.13 交叉編譯至 `x86_64-windows-gnu`，無 CRT）—— 105 個匯出，補齊 Win7 缺少的 API：`ProcessPrng`、`WaitOnAddress`/`WakeByAddress*`、虛擬控制台、DPI、WinRT/COM、UIA / TaskDialog / 電源通知樁、路徑函式與 `ws2_32` 轉發等。另有執行期掛鉤：`ntdll!NtDeviceIoControlFile`（AFD_POLL 同步完成）、`ws2_32!WSARecv` 內聯掛鉤（移除 Win7 會報 `WSAEOPNOTSUPP` 的 `MSG_PUSH_IMMEDIATE`），以及負責自動暫存的 `kernel32!CreateProcessW` 掛鉤。
3. **首次啟動流程** —— 見下圖。

![首次啟動流程](docs/assets/workflow.svg)

更深入的工程筆記（含 v4/v5 除錯過程）：[README-Win7.md](README-Win7.md)。

## 🏗️ 從原始碼建置

前置：**64 位元 Windows**、**Python 3.10+**（`pip install pefile`）、**Zig 0.13.x**（僅編譯 shim 時需要）、約 2 GB 磁碟空間。

```powershell
python port/scripts/fetch_upstream.py    # 下載 + 驗證 + 解出官方 OpenCode 2.7.0 -> _work/app270
python port/scripts/build_shim.py        # 用 Zig 編譯 port/shim/win7compat.dll
python port/scripts/build.py             # 套用修補 -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip 及校驗檔
```

詳細步驟見 [docs/BUILD.md](docs/BUILD.md)（[English](docs/BUILD.en.md)）；執行期檢測工具原始碼在 `port/runtime-checker/`（`build.cmd`）。

## 📁 倉庫結構

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   多語言 README（共 10 種語言）
├─ README-Win7.md                   詳細移植筆記（中文）
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        從原始碼建置指南
│  └─ assets/                       banner、截圖、architecture.svg、workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         CI 工作流程 + Issue 範本
```

建置輸入/輸出（`_work/`、`build/`、`dist/`、`原安装包/` 及編譯出的 `*.dll`）皆已加入 git 忽略；發佈二進位檔透過 GitHub Releases 分發，不提交進倉庫。

## 🔑 關鍵校驗值（OpenCode 2.7.0 Win7 移植版 v5）

| 檔案 | 大小（位元組） | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276,822,528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174,029,312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37,376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

`win7compat.dll` SHA-256：`7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`。發佈附件的 SHA-256 見 Release 頁面的 `SHA256SUMS.txt`。

## 📜 授權與免責聲明

- **授權：** [MIT](LICENSE)。OpenCode 版權歸 © 2026 Anomaly 及貢獻者所有；Windows 7 移植改動與工具 © 2026 Nihility-Ming。發佈包內保留上游原始 `LICENSE` 與 `THIRD_PARTY_NOTICES.md`。
- **非官方：** 本專案是社群移植，**與 Anomaly / OpenCode 官方無關，也未獲其背書**。「OpenCode」名稱及相關標誌歸各自權利人所有。
- **修改過的二進位檔：** 發佈二進位檔是官方 OpenCode 2.7.0 Windows x64 版本的修補副本，依 MIT 授權再散布。
- **Microsoft 安裝程式：** `Win7-Runtime-Pack.zip` 中的 Windows 更新與 .NET Framework 4.8 來自 Microsoft，未做任何修改，受 Microsoft 自身授權條款約束，僅作便利鏡像（也可自行從 Microsoft Update Catalog / Microsoft 下載中心取得）。
- **無擔保：** 依「現狀」提供，使用風險自負。安裝系統更新前請先備份。

## 🙏 致謝

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) —— 上游專案（MIT）
- [Zig](https://ziglang.org) —— 編譯 freestanding shim 的 C 編譯器
- [pefile](https://github.com/erocarrera/pefile) —— Python 端的 PE 解析 / 修補函式庫

---

<sub>如果這個專案幫你在 Windows 7 上用上了 OpenCode，歡迎給個 ⭐，也歡迎在 Issues 回報你的硬體與 Windows 7 版本。</sub>
