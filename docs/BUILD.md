# 从源码构建 Win7 移植版

本指南从 **OpenCode Desktop 2.7.0 官方 Windows x64 安装包** 出发，重新生成仓库里的全部产物：

1. `_work/app270/` —— 官方安装包解出的原始程序（未改动）
2. `port/shim/win7compat.dll` —— Win7 兼容层（C 源码 + Zig 编译）
3. `build/opencode-win7/` —— 打完补丁的程序
4. `dist/OpenCode-2.7.0-Win7-x64.zip`（以及 `Win7-Runtime-Pack.zip`）—— GitHub Release 附件

## 环境要求

| 工具 | 版本 | 用途 |
| --- | --- | --- |
| Windows x64（建议 10/11 作为构建机） | — | 运行官方安装包与构建脚本 |
| Python | 3.10+ | 所有构建脚本 |
| `pefile` | 较新版本即可 | `pip install pefile` |
| Zig | **0.13.x**（实测 0.13.0） | 编译 `port/shim/win7compat.dll` 和运行库检测工具 |
| 可用磁盘空间 | 约 2 GB | 解包安装包 + 构建输出 |

不需要 7-Zip，也不需要 Visual Studio：官方安装包用 `--dir` 参数自解包；shim 是无 C 运行库依赖的 freestanding C，由 Zig 直接交叉编译。

## 1. 获取 OpenCode 2.7.0 官方程序

```powershell
python port/scripts/fetch_upstream.py
```

脚本会：

- 从上游 GitHub Release（`anomalyco/opencode` 标签 `v2.7.0`）下载 `opencode-desktop-win-x64.exe` 到 `原安装包\`；
- 校验 SHA-256：`ba880e36b44b92181ad9f9fcc6a0d6e0899c2f28fe4d5dcaad211f692cee22a6`（170,144,136 字节）；
- 执行 `opencode-desktop-win-x64.exe --dir <仓库>\_work\app270 --log <仓库>\_work\install.log` 解出程序目录。

手动方式：自行从
`https://github.com/anomalyco/opencode/releases/download/v2.7.0/opencode-desktop-win-x64.exe`
下载并核对上面的哈希，然后执行：

```powershell
.\原安装包\opencode-desktop-win-x64.exe --dir "$PWD\_work\app270" --log "$PWD\_work\install.log"
```

完成后 `_work\app270` 下有 135 个文件（约 441 MB），包含 `opencode-desktop.exe`、`opencode-desktop.dll`、
`opencode-cli.exe`、`i18n\`、`LICENSE`、`THIRD_PARTY_NOTICES.md` 等。若被 SmartScreen 或杀毒软件拦截，
放行一次即可（安装包为上游官方签名文件）。

## 2. 编译兼容层 `win7compat.dll`

```powershell
python port/scripts/build_shim.py
# zig 不在 PATH 时：
python port/scripts/build_shim.py --zig "C:\zig-0.13.0\zig.exe"
```

核心等价命令：

```text
zig cc -target x86_64-windows-gnu -O2 -fno-builtin -nostdlib -shared -DW7_NOLOG ^
       -isystem <zig>\lib\libc\include\any-windows-any ^
       -o win7compat_raw.dll win7compat.c w7crt.c ^
       -Wl,-e,DllMainCRTStartup -lkernel32 -lshlwapi -lole32 -luser32 -lgdi32
```

随后由 `port/shim/rename_exports.py` 把 `w7_*` 导出名改成真正的 API 名称。

- 输出：`port/shim/win7compat.dll`（约 37 KB，105 个导出）。支持 `ZIG` 环境变量；`--debug-log` 表示**不**加 `-DW7_NOLOG`，运行时会写 `C:\oc\w7shim.log`（仅调试用，需要存在 `C:\oc`）。
- 随 Release 发布的 `win7compat.dll` 为 37,376 字节，MD5 `8B3B9F0D6A1B31F719DBE5F0E24B3E80`，SHA-256 `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`。
- 本地重新编译的结果功能等价，但字节可能与发布版略有差异（编译器嵌入的构建路径 / 段布局不同），不必强求哈希一致。

## 3. 打补丁生成可运行目录

```powershell
python port/scripts/build.py
# 可选参数：--src <目录> --out <目录>
```

流程（每一步也可单独运行）：

1. 复制 `_work/app270` → `build/opencode-win7`，并放入 `win7compat.dll`；
2. `peshim.py` 重写 `opencode-desktop.exe`、`opencode-desktop.dll`、`opencode-cli.exe` 的导入表，把 Win8+/Win10+ 的 DLL/API 指向 `win7compat.dll`（并安全去掉失效的 Authenticode 签名）；
3. `w7patch.py` 修改 `opencode-cli.exe`（`bcryptprimitives` 字符串改名、`WS2_32` 延迟导入改指向 shim）；
4. `patch_delay.py` + `patch_bc.py` 修改 `opencode-desktop.dll`（`powrprof` / `comctl32` / `uiautomationcore` 延迟导入描述符、bcrypt 导入字符串）；
5. `win7check.py` 静态检查所有二进制，确认没有残留 Win8+/Win10+ 专属 DLL/API（输出 `0 file(s) with hard Win7 incompatibilities`）。

> **注意：** `w7patch.py`、`patch_delay.py`、`patch_bc.py` 里的 RVA 是 OpenCode 2.7.0 这一版固定写死的；换其它版本会拒绝或失败，属预期行为。

成功输出示例：

```text
[1/4] copy upstream app -> ...\build\opencode-win7
[2/4] rewrite imports -> win7compat.dll
      opencode-desktop.exe     -> KERNEL32.dll, win7compat.dll, ...
      ...
[3/4] binary patches
      ...
[4/4] static Win7 compatibility check
== 0 file(s) with hard Win7 incompatibilities
build OK -> ...\build\opencode-win7
```

使用随仓库发布流程一致的 `win7compat.dll` 时，这一步是确定性的：重新构建得到的 135 个文件与发布构建逐字节一致。

## 4. 打包 Release 附件

```powershell
python port/scripts/package_release.py
```

- 复制 `build/opencode-win7` → `dist/OpenCode-2.7.0-Win7-x64/`，并把 `install.json` 的 `"root"` 改为 `C:\OpenCode`（与 README 的安装路径一致）；
- 若存在 `dist/运行库/`（运行库素材目录，不在 git 中），刷新其 `SHA256SUMS.txt` 并打成 `dist/Win7-Runtime-Pack.zip`；
- 生成 `dist/OpenCode-2.7.0-Win7-x64.zip` 与 `dist/SHA256SUMS.txt`。

把两个 zip 和 `SHA256SUMS.txt` 上传到 GitHub Release（标签 `v2.7.0`）即可。

## 5. 编译运行库检测工具（可选）

`port/runtime-checker/win7runtime.c` 是一个 freestanding 的 32 位 GUI 小工具（约 42 KB），按正确顺序检测并安装
Win7 运行库前置（KB4490628、KB4474419 v3、UCRT、.NET 4.8），支持重启续装。

```bat
cd port\runtime-checker
set ZIG=C:\zig-0.13.0\zig.exe
build.cmd                     :: 生成 win7runtime.exe
```

把生成的 exe 改名为 `Win7运行库检测与安装.exe`，与 Microsoft 安装包一起放进 `dist\运行库\`：
`windows6.1-kb4490628-x64.msu`、`windows6.1-kb4474419-v3-x64.msu`、`Windows6.1-KB3118401-x64.msu`、
`Windows6.1-KB2999226-x64.msu`、`ndp48-x86-x64-allos-enu.exe` 必须与本工具同目录。
命令行参数：`/check`、`/quiet`、`/continue`、`/install`（详见运行库包里的 `安装说明.txt`）。

## 在 Windows 7 SP1 x64 上验证构建结果

1. 把 `build\opencode-win7` 复制到 Win7 机器，例如 `C:\OpenCode`；
2. 删除 `%APPDATA%\rune-opencode.stable\cli` 模拟首次运行；
3. 双击 `C:\OpenCode\opencode-desktop.exe`；
4. 界面正常打开、模型选择器加载，`netstat -ano | findstr 28894` 能看到 `ESTABLISHED` 连接即为通过。

```bat
opencode-cli.exe --version                     :: opencode v2.7.0
opencode-cli.exe serve --hostname 127.0.0.1 --port 4096
```

调试手段：`opencode-cli.exe serve --service --print-logs --log-level debug`、
`%USERPROFILE%\.local\state\opencode\service.json`（pid / url / password），以及带 `--debug-log` 的 shim 构建。

## 常见问题

| 现象 | 处理 |
| --- | --- |
| `ModuleNotFoundError: pefile` | `pip install pefile` |
| `zig not found` | 安装 Zig 0.13.x 并加入 `PATH`，或设置 `ZIG`、或传 `--zig` |
| `error: ... does not look like an extracted OpenCode 2.7.0 app directory` | 先运行 `fetch_upstream.py`（或修正 `--src`） |
| `error: port\shim\win7compat.dll not found` | 先运行 `build_shim.py` |
| 安装包被 SmartScreen / 杀毒拦截 | 放行一次（它是上游官方签名的安装包） |
| `win7check` 报错 | 源目录不是原版 2.7.0 构建（版本不对或已经被打过补丁） |
| Win7 上提示 `opencode-cli.exe` 找不到 `win7compat.dll` | 安全软件拦截了 `CreateProcessW` 挂钩——手工把 `win7compat.dll` 复制到 `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe` 旁边 |
