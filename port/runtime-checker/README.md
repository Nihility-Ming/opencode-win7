# Win7 runtime checker & installer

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

## Build

Requires Zig 0.13.x (see [docs/BUILD.md](../../docs/BUILD.md) §5):

```bat
set ZIG=C:\zig-0.13.0\zig.exe
build.cmd
:: -> win7runtime.exe  (rename to "Win7运行库检测与安装.exe" for the runtime pack)
```

`build.cmd` compiles for `x86-windows-gnu` with `-nostdlib`, a custom entry point (`entry`) and the
`win7runtime.rc` / `.manifest` resources.

## Command line

```text
Win7运行库检测与安装.exe               open the UI
Win7运行库检测与安装.exe /check         check only; exit code 0 = all present, 1 = something missing
Win7运行库检测与安装.exe /quiet         silent install (run as admin); 0 = done, 3010 = reboot scheduled, 1 = failed, 2 = not Win7 x64
Win7运行库检测与安装.exe /continue      used by the tool's own reboot-resume registration
Win7运行库检测与安装.exe /install       open the UI and start installing immediately
```

Log file: `%TEMP%\win7runtime.log`.

## License

MIT (same as the rest of this repository).
