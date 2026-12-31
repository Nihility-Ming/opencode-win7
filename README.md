<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 · Windows 7 SP1 x64 移植版" width="100%">
</div>

# OpenCode 2.7.0 · Windows 7 SP1 x64 移植版

[English](README.en.md) · **简体中文** · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-下载与安装)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**在 Windows 7 SP1 x64 上运行官方 OpenCode Desktop 2.7.0 —— 不需要 Win10/11。**

这是一个非官方的、开放源码的 [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 移植项目（MIT 协议）。不改动上游源码：直接对官方二进制做 PE 级补丁，并配上一个自研的无 CRT 依赖 C 兼容层 `win7compat.dll`，补齐 Windows 7 缺少的 Win8+/Win10+ API 与运行时行为。整个构建流程都可以用本仓库复现。

![OpenCode Desktop 2.7.0 在 Windows 7 SP1 x64 上运行](docs/assets/screenshot-win7.png)

*真实截图：Windows 7 SP1 x64 虚拟机里的 OpenCode Desktop 2.7.0 正在执行提示词并返回结果。*

---

## ✨ 亮点

- **官方 2.7.0，跑在 Windows 7 上。** 桌面壳、界面和 Agent CLI 在干净的 Windows 7 SP1 x64（装好下方运行库前置后）上都能启动并正常工作。
- **上游源码零改动。** 不重新编译、不 fork：官方发布二进制只做导入表重写 + 少量 2.7.0 专用的 RVA 补丁，Windows 7 缺的东西由单个 37 KB 的 shim 全部提供。
- **真正的一键启动。** 双击 `opencode-desktop.exe` 即可。shim 挂钩 `CreateProcessW`，桌面壳把 CLI 暂存到 `%APPDATA%\rune-opencode.stable\cli\…` 时，自动把自身复制到暂存目录——不需要任何 `.cmd` 脚本，也不用手工复制。
- **开放、可复现。** 所有补丁脚本、shim 的 C 源码、构建与打包工具都在仓库里；`build.py` 可以从官方安装包逐字节复现发布构建。
- **轻量。** 无 GPU 时走 CPU 渲染（在 VMware 虚拟机里实测）；shim 无 CRT 依赖，应用本身也不需要管理员权限。

## 📥 下载与安装

从 [最新 Release](https://github.com/Nihility-Ming/opencode-win7/releases/latest) 下载附件：

| 附件 | 大小 | 说明 |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | 约 199 MB | 已打 Win7 兼容补丁的 OpenCode 2.7.0 主程序，解压到 `C:\OpenCode` |
| `Win7-Runtime-Pack.zip` | 约 182 MB | Win7 运行库前置：KB4490628、KB4474419 v3、KB3118401 / KB2999226（UCRT）、.NET Framework 4.8，以及 `Win7运行库检测与安装.exe`（源码见 [`port/runtime-checker`](port/runtime-checker)）和安装说明 |
| `SHA256SUMS.txt` | 1 KB | 发布附件的 SHA-256 校验值 |

### 第 1 步 — 安装 Windows 7 运行库前置

全新 Windows 7 SP1 x64 需要：**KB4490628**（服务堆栈更新）、**KB4474419 v3**（SHA-2 代码签名支持）、**UCRT**（KB3118401，备用 KB2999226）和 **.NET Framework 4.8**。

- **最省事**：解压 `Win7-Runtime-Pack.zip`，以管理员运行 `Win7运行库检测与安装.exe` → 点「自动安装缺失项」。工具会逐项检测，按正确顺序静默安装，并在需要时自动登记重启续装。
- **手动**：严格按此顺序安装并在标注处重启：KB4490628 → 重启 → KB4474419 v3 → 重启 → KB3118401（或 KB2999226）→ .NET Framework 4.8 → 重启。详细说明见运行库包里的 `安装说明.txt`。

### 第 2 步 — 解压主程序

把 `OpenCode-2.7.0-Win7-x64.zip` 解压到 `C:\`，把文件夹重命名为 `OpenCode`（即得到 `C:\OpenCode\opencode-desktop.exe`）。确保 `win7compat.dll` 和 `opencode-desktop.exe` 在同一目录。

### 第 3 步 — 双击 `opencode-desktop.exe`

就这一步。首次启动时 Rune 壳会把 `opencode-cli.exe` 复制到 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`；shim 的 `CreateProcessW` 挂钩会把 `win7compat.dll` 复制到它旁边，随后 CLI 以服务模式启动在 `127.0.0.1:28894`，界面连接成功并加载模型选择器。暂存目录里的 `win7compat.dll` 缺失、损坏或版本不一致时，每次启动都会自动修复。

可选的 CLI 验证：运行 `opencode-cli.exe --version` 应输出 `opencode v2.7.0`。

## ✅ 验证状态

在 **Windows 7 SP1 x64** 虚拟机（VMware Workstation，无 GPU、CPU 渲染）上实测：

| 测试项 | 结果 |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ 通过（`opencode v2.7.0`） |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096`（默认模式） | ✅ 通过 —— HTTP `200 OK` |
| `opencode-cli.exe serve --service`（桌面壳使用的服务模式，28894 端口） | ✅ 通过 —— 带 Basic 认证的 `GET /api/info` 返回 `200 OK` + JSON（version 2.7.0 / pid / urls / capabilities） |
| **全新首次运行** —— 删除 `%APPDATA%\rune-opencode.stable\cli` 后双击 `opencode-desktop.exe` | ✅ 通过 —— 暂存目录自动重建，`win7compat.dll` 自动补齐（MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`，37,376 字节），服务正常启动，桌面壳与 28894 端口建立多条 `ESTABLISHED` 连接 |
| 暂存目录已有损坏 / 旧版 `win7compat.dll` | ✅ 通过 —— 下次启动自动覆盖，服务正常 |
| 桌面壳界面（`opencode-desktop.exe`） | ✅ 通过 —— 窗口正常打开、模型列表加载（如 *OpenCode / DeepSeek V4.1 Flash*），可发消息并返回结果，无 “Restarting local server” |
| `Win7运行库检测与安装.exe` | ✅ 通过 —— 该工具此前已在同架构 Win7 虚拟机验证 |

![Win7 SP1 x64 虚拟机](docs/assets/screenshot-win7-vm.jpg)

*同一台 Windows 7 SP1 x64 虚拟机里的全新首次运行画面（仅截取虚拟机内的 Win7 桌面画面）。*

### ⚠️ 已知限制

- **虚拟机里没有实测联网对话**（VM 未装网卡驱动、无网络，浏览器引擎下载 147MB、OAuth 登录、请求外部模型 API 都没有跑过）。所有本地功能——界面、模型列表、CLI 服务、本地提示词执行——均已验证。
- **二进制已无签名。** 打补丁会让 Authenticode 签名失效，内置更新器会显示 `updater: off`（属预期）。更新请直接下载本仓库的新 Release。
- **安全软件**如果拦截“进程创建 / 文件复制”类 API 挂钩，可能导致自动暂存失效。兜底：手工把安装目录的 `win7compat.dll` 复制到 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe` 旁边。
- **仅支持 Windows 7 SP1 x64 与 OpenCode 2.7.0。** Windows 8/10/11 请使用官方 OpenCode 构建。shim 会校验 Win7 SP1 x64 的 `ws2_32` / `kernel32` 函数序言字节，不匹配时自动跳过对应挂钩，不影响启动。

## 🔧 工作原理

![架构图](docs/assets/architecture.svg)

1. **静态 PE 补丁**（`port/scripts/peshim.py`、`w7patch.py`、`patch_delay.py`、`patch_bc.py`）—— 重写 `opencode-desktop.exe`、`opencode-desktop.dll`、`opencode-cli.exe` 的导入表和延迟导入描述符，把 Win8+/Win10+ 专属 DLL/API 全部指向 `win7compat.dll`；把 `bcryptprimitives` 字符串改名为 `win7compat`；重定向 `WS2_32`、`powrprof`、`comctl32`、`uiautomationcore` 延迟导入。少量固定 RVA 为 2.7.0 专用。
2. **`win7compat.dll`**（`port/shim/win7compat.c` + `w7crt.c`，freestanding C，Zig 0.13 交叉编译到 `x86_64-windows-gnu`，无 CRT）—— 105 个导出，补齐 Win7 缺失的 API：`ProcessPrng`、`WaitOnAddress`/`WakeByAddress*`、伪控制台、DPI、WinRT/COM、UIA / TaskDialog / 电源通知桩、路径函数和 `ws2_32` 转发等。另有运行时挂钩：`ntdll!NtDeviceIoControlFile`（AFD_POLL 同步完成）、`ws2_32!WSARecv` 内联钩子（去掉 Win7 会报 `WSAEOPNOTSUPP` 的 `MSG_PUSH_IMMEDIATE`），以及负责自动暂存的 `kernel32!CreateProcessW` 挂钩。
3. **首次运行流程** —— 见下图。

![首次运行流程](docs/assets/workflow.svg)

更深入的工程笔记（含 v4/v5 调试过程）：[README-Win7.md](README-Win7.md)。

## 🏗️ 从源码构建

前置：**64 位 Windows**、**Python 3.10+**（`pip install pefile`）、**Zig 0.13.x**（仅编译 shim 时需要）、约 2 GB 磁盘空间。

```powershell
python port/scripts/fetch_upstream.py    # 下载 + 校验 + 解出官方 OpenCode 2.7.0 -> _work/app270
python port/scripts/build_shim.py        # 用 Zig 编译 port/shim/win7compat.dll
python port/scripts/build.py             # 打补丁 -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip 及校验文件
```

详细步骤见 [docs/BUILD.md](docs/BUILD.md)（[English](docs/BUILD.en.md)）；运行库检测工具源码在 `port/runtime-checker/`（`build.cmd`）。

## 📁 仓库结构

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   多语言 README（共 10 种语言）
├─ README-Win7.md                   详细移植笔记（中文）
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        从源码构建指南
│  └─ assets/                       banner、截图、architecture.svg、workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         CI 工作流 + Issue 模板
```

构建输入/输出（`_work/`、`build/`、`dist/`、`原安装包/` 以及编译出的 `*.dll`）均已加入 git 忽略；发布二进制通过 GitHub Releases 分发，不提交进仓库。

## 🔑 关键校验值（OpenCode 2.7.0 Win7 移植版 v5）

| 文件 | 大小（字节） | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276,822,528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174,029,312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37,376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

`win7compat.dll` SHA-256：`7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`。发布附件的 SHA-256 见 Release 页面的 `SHA256SUMS.txt`。

## 📜 许可证与免责声明

- **许可证：** [MIT](LICENSE)。OpenCode 版权归 © 2026 Anomaly 及贡献者所有；Windows 7 移植改动与工具 © 2026 Nihility-Ming。发布包内保留上游原始 `LICENSE` 与 `THIRD_PARTY_NOTICES.md`。
- **非官方：** 本项目是社区移植，**与 Anomaly / OpenCode 官方无关，也未获其认可**。“OpenCode” 名称及相关标识归各自权利人所有。
- **修改过的二进制：** 发布二进制是官方 OpenCode 2.7.0 Windows x64 版本的补丁副本，依据 MIT 协议再分发。
- **Microsoft 安装包：** `Win7-Runtime-Pack.zip` 中的 Windows 更新与 .NET Framework 4.8 来自 Microsoft，未做任何修改，受 Microsoft 自身许可条款约束，仅作便利镜像（也可自行从 Microsoft Update Catalog / Microsoft 下载中心获取）。
- **无担保：** 按“现状”提供，使用风险自负。安装系统更新前请先备份。

## 🙏 致谢

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) —— 上游项目（MIT）
- [Zig](https://ziglang.org) —— 编译 freestanding shim 的 C 编译器
- [pefile](https://github.com/erocarrera/pefile) —— Python 侧的 PE 解析 / 修补库

---

<sub>如果这个项目帮你在 Windows 7 上用上了 OpenCode，欢迎点个 ⭐，也欢迎在 Issues 里反馈你的硬件与 Windows 7 版本。</sub>
