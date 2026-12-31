# OpenCode Desktop 2.7.0 · Windows 7 SP1 x64 移植版

> 状态（2026-12-31 更新）：**已在 Win7 SP1 x64 真机（VMware 虚拟机）完整跑通，直接双击 `opencode-desktop.exe` 即可。**
> 无需运行任何 cmd 脚本：桌面壳会自动把 `win7compat.dll` 补进 CLI 暂存目录，再拉起暂存的 `opencode-cli.exe serve --service`
> （`127.0.0.1:28894` 建立多条 ESTABLISHED 连接；`/api/info` 带 Basic 认证返回 200 JSON；界面进入可用状态，模型选择器正常、可发消息）。

## 一、交付内容

```
dist\
├─ OpenCode-2.7.0-Win7-x64\        OpenCode 2.7.0 主程序（已打 Win7 兼容补丁）
│   ├─ opencode-cli.exe            2.7.0 CLI（Rust/Rune + 内嵌 Bun；原版仅支持 Win10+）
│   ├─ opencode-desktop.exe        2.7.0 桌面壳（Rune 壳）
│   ├─ opencode-desktop.dll        桌面壳主体（174MB）
│   ├─ win7compat.dll              Win7 兼容层（自研 shim，v5 37376 字节，正式版无日志，自动补齐暂存目录）
│   ├─ i18n\ / install.json / LICENSE / THIRD_PARTY_NOTICES.md / notification-icon.png / opencode-cli.version
├─ 运行库\
│   ├─ Win7运行库检测与安装.exe     双击运行，自动检测并安装下面 4 项缺失运行库
│   ├─ windows6.1-kb4490628-x64.msu / windows6.1-kb4474419-v3-x64.msu
│   ├─ Windows6.1-KB3118401-x64.msu / KB2999226-x64.msu
│   ├─ ndp48-x86-x64-allos-enu.exe  .NET Framework 4.8
│   └─ 安装说明.txt / 7zip解压.zip / SHA256SUMS.txt
├─ SHA256SUMS.txt                   全部交付文件的 SHA-256
└─ README-Win7.md                   本文档
```

源码与脚本：`port\shim`（win7compat.c / w7crt.c / rename_exports.py）、`port\scripts`（build.py / peshim.py / w7patch.py /
patch_delay.py / patch_bc.py / win7check.py）；中间产物与调试工具：`_work\`；原始安装包：`原安装包\`。

## 二、安装步骤（Win7 SP1 x64，管理员账户）

1. **装依赖库**：管理员运行 `dist\运行库\Win7运行库检测与安装.exe` →「自动安装缺失项」。
   工具按 KB4490628 → 重启 → KB4474419 v3 → 重启 → UCRT(KB3118401/2999226) → .NET 4.8 的顺序自动推进并登记重启续装。
2. **拷主程序**：把 `dist\OpenCode-2.7.0-Win7-x64\` 整个目录拷到 Win7，例如 `C:\OpenCode\`（`win7compat.dll` 必须和 `opencode-desktop.exe` 同级）。
3. **直接双击 `C:\OpenCode\opencode-desktop.exe`**，就这一步：
   - 首次启动时桌面壳会把 `opencode-cli.exe` 复制到 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\` 暂存目录，
     **并在拉起这份暂存 CLI 的前一刻自动把同目录的 `win7compat.dll` 复制进去**，随后启动 `opencode-cli.exe serve --service`（127.0.0.1:28894）。
   - 无需退出重开，也无需运行任何 `.cmd` 脚本（旧的 `Fix-CLI-Stage.cmd` 已删除）。
   - 以后每次启动沿用该暂存目录；若暂存目录里的 `win7compat.dll` 缺失、损坏或与安装目录版本不一致（例如旧版 v4 的 31232 字节），启动时会自动被当前版本覆盖。
4. 可选 CLI 单独验证：`opencode-cli.exe --version` → `opencode v2.7.0`；`--help`、`debug paths` 正常。

## 三、当前状态（Win7 SP1 x64 真机 / VMware 实测）

| 功能 | 结果 |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | 通过（`opencode v2.7.0`） |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096`（默认模式） | 通过：HTTP 请求返回 `200 OK` |
| `opencode-cli.exe serve --service`（桌面壳用的服务模式，28894 端口） | **通过**：`GET /api/info` 带 Basic 认证返回 `200 OK` + JSON（version 2.7.0 / pid / urls / capabilities） |
| **全新首次运行**：先删除 `%APPDATA%\rune-opencode.stable\cli` 模拟首次双击 `opencode-desktop.exe` | **通过**：暂存目录自动生成；暂存 `win7compat.dll` 自动出现，MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`（37376 字节，与安装目录一致）；`opencode-cli.exe serve --service` 正常运行；桌面壳与 `28894` 建立多条 ESTABLISHED 连接；`/api/info` 返回 200 JSON |
| 暂存目录已有损坏/旧版 `win7compat.dll` 时再次启动 | **通过**：启动时自动覆盖为 v5 并以新 DLL 拉起 CLI，服务正常 |
| `opencode-desktop.exe` 桌面壳 UI | **通过**：正常打开；无 GPU 时走 CPU 渲染；模型选择器加载出后端模型（OpenCode / DeepSeek V4.1 Flash 1214 Free 等）；无 "Restarting local server" 提示 |
| `Win7运行库检测与安装.exe` | 沿用已在同架构 Win7 虚拟机验证过的工具（本轮未改动） |

### 未验证 / 已知限制
- 真实联网对话（浏览器引擎下载 147MB、OAuth 登录、请求外部模型 API）未在 VM 里实测：VMware 虚拟机未装网卡驱动/未配网络（需先装 VMware Tools 并联网）。
- 原版自带签名校验：已打补丁的 exe 无签名，自动更新会显示 `updater: off`（属预期）。
- 针对 Win7 SP1 x64 的 ws2_32.dll / kernel32.dll 序言字节做了特征校验，不匹配（其它系统版本）时会自动跳过对应挂钩，不影响启动。
- 外部杀毒/安全软件若拦截“进程创建/文件复制”类 API 挂钩，可能导致自动暂存失效；此时把安装目录的 `win7compat.dll` 手工复制到暂存目录仍可作为兜底。

## 四、v5 更新：去掉 `Fix-CLI-Stage.cmd`，自动补齐暂存目录

**问题**：桌面壳首次运行会把 `opencode-cli.exe` 复制到 `%APPDATA%\rune-opencode.stable\cli\<版本>-x64-<hash>\` 并**从那里启动**。
官方 CLI 不需要额外 DLL，而移植版 CLI 静态依赖 `win7compat.dll`，暂存目录里没有它 → 系统错误「无法启动此程序，因为计算机中丢失 win7compat.dll」。
v4 时代靠用户退出后运行 `Fix-CLI-Stage.cmd` 手工复制，v5 把这件事做进已经加载到桌面壳进程里的 `win7compat.dll` 自身：

1. **定位真正的调用点**：实测暂存动作与 CLI 拉起由桌面壳自重启出来的子进程 `opencode-desktop.exe` 完成，且创建 CLI 进程的调用
   是运行时解析 `kernel32!CreateProcessW` 得到的（只改 IAT 看不到）。因此 v5 对 Win7 SP1 x64 的 `kernel32!CreateProcessW` 入口做
   **inline hook**：校验序言 `48 83 EC 68 48 8B 84 24 B8 00 00 00`（12 字节，无 RIP 相对指令）→ 搬进 trampoline（用
   `jmp qword ptr [rip+0]` 跳回，避免破坏原指令要用的 RAX）→ 入口写 12 字节绝对跳转。凡是该进程里任何模块、任何方式调用
   `CreateProcessW` 都会先经过 shim。
2. **三重兜底**：同时保留 `opencode-desktop.exe` / `opencode-desktop.dll` 的 `CreateProcessW` IAT 钩子，以及 `CopyFileExW` 的
   IAT 钩子（若发现刚复制出 `opencode-cli.exe`，立即在其旁边补一份 `win7compat.dll`）。任一机制生效都能完成自动暂存。
3. **只做该做的事**：仅当目标 exe 基名为 `opencode-cli.exe` 时才动作——在真正创建进程前，把自身（安装目录里的 `win7compat.dll`）
   复制到目标 exe 同目录的 `win7compat.dll`；目标已存在且大小相同则跳过，大小不同（旧版/损坏）则覆盖；全程保存并恢复
   `GetLastError`，不修改原调用参数与返回值。
4. **作用范围**：上述逻辑只在主模块名为 `opencode-desktop.exe` 的进程里启用（`DllMain` 中同步装 inline hook，并起线程持续补
   IAT 钩子/重试）；`opencode-cli.exe` 自身加载 shim 时不做任何暂存操作。正式构建带 `-DW7_NOLOG`，不写日志文件。

## 五、v4 兼容层修了什么（上一轮解决本地服务连不上的全链路）

1. **`w7_mod_size` 读错 SizeOfImage**：把 PE OptionalHeader.SizeOfImage 按 8 字节读成了 `0x40000057000`（多吞了 SizeOfHeaders），
   导致 CLI 内 recv 槽位判定失败、桌面壳里直接访问违例。改为按 DWORD 读。
2. **AFD_POLL (`IOCTL 0x12024`) 同步完成语义差异**：Win7 上 `NtDeviceIoControlFile(AFD_POLL)` 同步完成时
   **不回填 iosb 与 AFD_POLL_HANDLE_INFO 的 Events**，bun 把 Events=0/旧值当作「就绪」误判后立刻 `closesocket`（客户端收到 10054）。
   shim 在 `NtDeviceIoControlFile` 挂钩里识别 `0x12024` 的同步完成，用 `select()` 探测真实就绪事件并回填 iosb / pollinfo。
3. **`MSG_PUSH_IMMEDIATE` (0x20) 标志**：bun 读取 socket 时带 `flags=0x20`，Win10 接受，Win7 一律 `WSAEOPNOTSUPP(10045)`。
   - 默认模式走 bun 的 recv 槽（CLI RVA `0x69AD798`），shim 把该槽替换为去 0x20 的包装（`w7_recv_hook`）。
   - **`--service` 模式**下 bun 直接调用 `ws2_32!WSARecv`（不经过上面的槽，也不走 GetProcAddress 解析），
     shim 对 `ws2_32!WSARecv` 入口做 15 字节 inline hook（trampoline + 机器码小桩：从栈上第 5 参 `lpFlags` 去掉 0x20 后跳回原函数），
     Win7 的 ws2_32 不再在参数校验阶段拒绝，服务模式才真正能应答请求。
4. 之前版本（v3）已修的桌面壳问题保持不变：
   - `0xC06D007F` 延迟加载失败：`powrprof!PowerRegisterSuspendResumeNotification`、`comctl32!TaskDialogIndirect`、
     `uiautomationcore!UiaDisconnectProvider` 重定向到 `win7compat.dll`（含 10 个 `Uia*` 兜底）。
   - `SIGABRT`：`bcryptprimitives` 字样改为 `win7compat` + shim 导出 `ProcessPrng`。
   - 暂存目录缺 `win7compat.dll`：v3/v4 需手工运行 `Fix-CLI-Stage.cmd`；**v5 起已自动补齐，无需任何手工步骤**。

## 六、移植原理（总）

1. **静态补丁**（`port\scripts\w7patch.py`）：改写 exe 导入/延迟导入（bcryptprimitives → win7compat、WS2_32 延迟导入 → shim、改 lea 指令）——只对 `opencode-cli.exe`。
2. **Win7 兼容层 `win7compat.dll`**（`port\shim\win7compat.c` + `w7crt.c`，zig 0.13 `x86_64-windows-gnu`，无 CRT 依赖）：
   实现 Win7 缺失导出（`ProcessPrng`、`WaitOnAddress`、`GetSystemTimePreciseAsFileTime`、伪控制台、DPI、`RoGetActivationFactory`、
   `CoIncrementMTAUsage`、UIA/TaskDialog、`PowerRegisterSuspendResumeNotification` 等 105 个导出）；
   运行时挂钩：`ntdll!NtDeviceIoControlFile`（AFD_POLL 同步完成回填）、bun recv 槽、`ws2_32!WSARecv` inline hook、
   `kernel32!CreateProcessW` inline hook + `CreateProcessW`/`CopyFileExW` IAT 钩子（自动把 shim 补进 CLI 暂存目录）。正式构建无日志（`-DW7_NOLOG`）。
3. `opencode-desktop.exe`（壳）与 `opencode-desktop.dll`（主体）用 `peshim.py` 做导入重定向（44 处）+ `patch_delay.py` + `patch_bc.py`。

## 七、校验值

完整 SHA-256 见 `dist\SHA256SUMS.txt`。关键文件（MD5）：

| 文件 | 大小 | MD5 |
| --- | --- | --- |
| opencode-cli.exe | 276,822,528 | AC7259B2A4258A6A0D7835CAEAA9CF6D |
| opencode-desktop.dll（已打延迟导入+bc补丁） | 174,029,312 | 47DF167E20EDC4D45B05B856F6976896 |
| win7compat.dll（v5，本轮终版） | 37,376 | 8B3B9F0D6A1B31F719DBE5F0E24B3E80 |

`win7compat.dll`（v5）SHA-256：`7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`

## 八、排查备忘（若后续再遇到问题）

- 调试手段：`_work\w7bp_slot.exe`（自制调试器，环境变量 `W7_BP=dll!func`、`W7_BP_HIT=N`、`W7_TRACE=1`，
  断到目标命中后 dump 栈/寄存器并写 `C:\oc\bp.dmp`；已加崩溃时自动 dump 寄存器 + `C:\oc\crash.dmp`）。
- 调试版 shim（不带 `-DW7_NOLOG` 的构建，例如 `port\shim\win7compat_v5j.dll`）会写 `C:\oc\w7shim.log`，其中
  `CPWINL installed` / `CPWINL pid` / `CPW ...` / `STAGECOPY ok` 是自动暂存链路的关键日志；正式验收请用静默版 `win7compat.dll`。
- 自动暂存是否成功：看 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\` 下是否有 `win7compat.dll`
  （应与安装目录同大小 37376、同哈希）；`netstat -ano | findstr 28894` 应有 ESTABLISHED；服务状态见
  `%USERPROFILE%\.local\state\opencode\service.json`（pid / url / password）。
- 服务模式日志：`opencode-cli.exe serve --service --print-logs --log-level debug`。
