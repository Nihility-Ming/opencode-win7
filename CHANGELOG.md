# 更新日志

本文件记录 Win7 移植版的所有重要变更。
版本号跟随**上游 OpenCode 发行版**（`v2.7.0` = OpenCode Desktop 2.7.0）。
兼容层本身单独编号（本次发布为 `win7compat.dll` v5）。

## [v2.7.0] — 2026-12-31

首个公开版本：**在 Windows 7 SP1 x64 上运行 OpenCode Desktop 2.7.0**（shim v5）。

### 新增

- `win7compat.dll` —— 无 CRT 依赖的 Windows 7 兼容层（105 个导出，约 37 KB，Zig 0.13 编译）：
  - 补齐仅 Win8+/Win10+ 才有的 API：`ProcessPrng`、`WaitOnAddress`/`WakeByAddress*`、
    `GetSystemTimePreciseAsFileTime`、伪控制台、DPI API、WinRT/COM、UIA/TaskDialog 桩、电源通知桩、
    路径函数、`ws2_32` 转发以及 `GetHostNameW`。
  - 运行时挂钩：`ntdll!NtDeviceIoControlFile`（AFD_POLL 同步完成）、`ws2_32!WSARecv`
    （去掉 `MSG_PUSH_IMMEDIATE`）、`kernel32!CreateProcessW` 内联钩子 + `CreateProcessW` /
    `CopyFileExW` 的 IAT 挂钩，用于把 shim 自动暂存到 CLI 副本旁。
- 静态 PE 补丁流水线：`peshim.py`、`w7patch.py`、`patch_delay.py`、`patch_bc.py`、`win7check.py`。
- 构建工具：`build.py`、`build_shim.py`、`fetch_upstream.py`、`package_release.py`。
- Win7 运行库检测与安装工具（`port/runtime-checker/`，32 位 freestanding GUI）及运行库包。
- 文档：10 种语言的 README（**以简体中文为主文档**）、架构图 / 流程图、构建指南、CI 工作流。

### 修复（shim v5）

- 桌面壳会把 `opencode-cli.exe` 暂存到 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`
  并从那里启动，而该目录首次运行时缺少 `win7compat.dll`。现在 shim 挂钩 `CreateProcessW`，
  自动把自己复制到暂存的 CLI 旁边（并且每次启动都会修复缺失、损坏或旧版本的副本）。不再需要手工执行
  `Fix-CLI-Stage.cmd`。

### 修复（shim v4）

- `w7_mod_size` 把 `SizeOfImage` 当成 8 字节读取（实际是 DWORD），导致 bun 的 recv slot 查找失败。
- `AFD_POLL`（`IOCTL 0x12024`）同步完成：回填 `iosb` 与轮询事件（通过 `select()`），
  不再返回陈旧 / 全零事件导致 bun 关闭 socket（10054）。
- recv 标志里的 `MSG_PUSH_IMMEDIATE`（0x20）会被 Win7 以 `WSAEOPNOTSUPP`（10045）拒绝：
  默认模式下通过 bun recv slot 去掉，`--service` 模式下通过 `ws2_32!WSARecv` 内联钩子去掉。

### 修复（shim v3）

- 延迟加载失败 `0xC06D007F`：把 `powrprof!PowerRegisterSuspendResumeNotification`、
  `comctl32!TaskDialogIndirect`、`uiautomationcore!UiaDisconnectProvider`（外加 10 个 `Uia*` 兜底）
  重定向到 `win7compat.dll`。
- `bcryptprimitives` 里的 `SIGABRT`：把 DLL 字符串改名为 `win7compat` 并导出 `ProcessPrng`。

### 已验证

- Windows 7 SP1 x64 虚拟机（VMware Workstation）：CLI `--version/--help/debug paths`、
  默认 `serve`（HTTP 200）、`serve --service`（`/api/info` 返回 200 JSON）、全新首次运行
  （删除暂存目录 → shim 自动补齐、服务正常）、旧 shim 自动覆盖、桌面界面 + 模型选择器 + 本地提示词执行。

### 已知限制

- 虚拟机内未实测联网对话（浏览器引擎下载、OAuth、外部模型 API）——VM 没有网卡驱动 / 无网络。
- 打过补丁的二进制没有签名；上游自动更新会显示 `updater: off`。
- 仅支持 Windows 7 SP1 x64 与 OpenCode 2.7.0。

---

<details>
<summary>English version</summary>

All notable changes to this port are documented here.
The version tag follows the **upstream OpenCode release** (`v2.7.0` = OpenCode Desktop 2.7.0).
The compatibility shim itself is versioned separately (`win7compat.dll` v5 in this release).

### [v2.7.0] — 2026-12-31

First public release: **OpenCode Desktop 2.7.0 running on Windows 7 SP1 x64** (shim v5).

#### Added

- `win7compat.dll` — freestanding Windows 7 compatibility shim (105 exports, ~37 KB, built with Zig 0.13):
  - Win8+/Win10-only API implementations: `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`,
    `GetSystemTimePreciseAsFileTime`, pseudo console, DPI APIs, WinRT/COM, UIA/TaskDialog stubs,
    power notification stubs, path helpers, `ws2_32` forwards and `GetHostNameW`.
  - Runtime hooks: `ntdll!NtDeviceIoControlFile` (AFD_POLL sync completion), `ws2_32!WSARecv`
    (strip `MSG_PUSH_IMMEDIATE`), `kernel32!CreateProcessW` inline hook + `CreateProcessW` /
    `CopyFileExW` IAT hooks to auto-stage the shim next to the CLI copy.
- Static PE patch pipeline: `peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`, `win7check.py`.
- Build tooling: `build.py`, `build_shim.py`, `fetch_upstream.py`, `package_release.py`.
- Win7 runtime checker & installer (`port/runtime-checker/`, 32-bit freestanding GUI) + runtime pack.
- Documentation in 10 languages, architecture/flow diagrams, build guides, CI workflow.

#### Fixed (shim v5)

- Desktop shell stages `opencode-cli.exe` under `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`
  and launches it from there, where `win7compat.dll` was missing on first run. The shim now hooks
  `CreateProcessW` and copies itself beside the staged CLI automatically (also repairs missing,
  corrupt or older copies on every launch). No manual `Fix-CLI-Stage.cmd` step any more.

#### Fixed (shim v4)

- `w7_mod_size` read `SizeOfImage` as 8 bytes instead of a DWORD, breaking bun's recv-slot lookup.
- `AFD_POLL` (`IOCTL 0x12024`) sync completion: backfill `iosb` and polled events (via `select()`)
  instead of returning stale/zero events that made bun close the socket (10054).
- `MSG_PUSH_IMMEDIATE` (0x20) in recv flags is rejected by Win7 with `WSAEOPNOTSUPP` (10045):
  stripped via the bun recv slot (default mode) and a `ws2_32!WSARecv` inline hook (`--service` mode).

#### Fixed (shim v3)

- Delay-load failure `0xC06D007F`: redirect `powrprof!PowerRegisterSuspendResumeNotification`,
  `comctl32!TaskDialogIndirect`, `uiautomationcore!UiaDisconnectProvider` (plus 10 `Uia*` fallbacks) to `win7compat.dll`.
- `SIGABRT` in `bcryptprimitives`: rename the DLL strings to `win7compat` and export `ProcessPrng`.

#### Verified

- Windows 7 SP1 x64 VM (VMware Workstation): CLI `--version/--help/debug paths`, default `serve`
  (HTTP 200), `serve --service` (`/api/info` 200 JSON), fresh first run (stage dir deleted → shim
  auto-copied, service healthy), stale shim overwrite, desktop UI + model picker + local prompt run.

#### Known limitations

- Networked chat (browser engine download, OAuth, external model API) was not tested in the VM
  (no NIC driver / network).
- Patched binaries are unsigned; upstream auto-update reports `updater: off`.
- Windows 7 SP1 x64 and OpenCode 2.7.0 only.

</details>
