# Win7 运行库检测与安装工具

`win7runtime.c` —— 一个极小的 freestanding 32 位 Windows GUI 工具（无 C 运行时依赖，约 42 KB），
用于检测并安装本移植版所需的 Windows 7 SP1 x64 前置运行库：

| 项目 | 安装包文件 | 说明 |
| --- | --- | --- |
| KB4490628 | `windows6.1-kb4490628-x64.msu` | 服务堆栈更新 —— 装完**必须重启**再装 KB4474419 |
| KB4474419 v3 | `windows6.1-kb4474419-v3-x64.msu` | SHA-2 代码签名支持 |
| UCRT | `Windows6.1-KB3118401-x64.msu`（备用 `Windows6.1-KB2999226-x64.msu`） | 通用 C 运行时 |
| .NET Framework 4.8 | `ndp48-x86-x64-allos-enu.exe` | 离线安装包 |

工具必须与上述安装包放在同一目录。界面为中文（`Win7运行库检测与安装.exe`）；会自动提权，
按顺序安装缺失项，处理必要的重启，并在重新登录后自动续装。

## 编译

需要 Zig 0.13.x（见 [docs/BUILD.md](../../docs/BUILD.md) 第 5 节）：

```bat
set ZIG=C:\zig-0.13.0\zig.exe
build.cmd
:: -> win7runtime.exe （放入运行库包时改名为 "Win7运行库检测与安装.exe"）
```

`build.cmd` 以 `x86-windows-gnu`、`-nostdlib`、自定义入口（`entry`）编译，并链接
`win7runtime.rc` / `.manifest` 资源。

## 命令行参数

```text
Win7运行库检测与安装.exe               打开界面
Win7运行库检测与安装.exe /check        仅检测；退出码 0 = 全部已装，1 = 有缺失
Win7运行库检测与安装.exe /quiet        静默安装（需管理员）；0 = 完成，3010 = 已登记重启，1 = 失败，2 = 不是 Win7 x64
Win7运行库检测与安装.exe /continue     工具自身登记的重启续装入口
Win7运行库检测与安装.exe /install      打开界面并立即开始安装
```

日志文件：`%TEMP%\win7runtime.log`。

## 许可证

MIT（与本仓库其余部分相同）。

---

<details>
<summary>English version</summary>

`win7runtime.c` — a tiny freestanding 32-bit Windows GUI tool (no C runtime dependency, ~42 KB) that
checks and installs the Windows 7 SP1 x64 prerequisites required by this port:

| Item | Package file | Notes |
| --- | --- | --- |
| KB4490628 | `windows6.1-kb4490628-x64.msu` | servicing stack update — **must reboot** before KB4474419 |
| KB4474419 v3 | `windows6.1-kb4474419-v3-x64.msu` | SHA-2 code signing support |
| UCRT | `Windows6.1-KB3118401-x64.msu` (fallback `Windows6.1-KB2999226-x64.msu`) | Universal C Runtime |
| .NET Framework 4.8 | `ndp48-x86-x64-allos-enu.exe` | offline installer |

It must be placed in the same directory as those install files. The UI is in Chinese
(`Win7运行库检测与安装.exe`); it auto-elevates, installs missing items in order, handles the required
reboots and resumes after logon.

### Build

Requires Zig 0.13.x (see [docs/BUILD.en.md](../../docs/BUILD.en.md) §5):

```bat
set ZIG=C:\zig-0.13.0\zig.exe
build.cmd
:: -> win7runtime.exe  (rename to "Win7运行库检测与安装.exe" for the runtime pack)
```

`build.cmd` compiles for `x86-windows-gnu` with `-nostdlib`, a custom entry point (`entry`) and the
`win7runtime.rc` / `.manifest` resources.

### Command line

```text
Win7运行库检测与安装.exe               open the UI
Win7运行库检测与安装.exe /check         check only; exit code 0 = all present, 1 = something missing
Win7运行库检测与安装.exe /quiet         silent install (run as admin); 0 = done, 3010 = reboot scheduled, 1 = failed, 2 = not Win7 x64
Win7运行库检测与安装.exe /continue      used by the tool's own reboot-resume registration
Win7运行库检测与安装.exe /install       open the UI and start installing immediately
```

Log file: `%TEMP%\win7runtime.log`.

### License

MIT (same as the rest of this repository).

</details>
