# port/

Windows 7 兼容层与构建 / 发布工具的源码。
这里没有任何东西在 OpenCode 这边的构建期被编进上游应用 —— 移植版的做法是给 **OpenCode Desktop 2.7.0 官方二进制**打补丁，并把 `win7compat.dll` 放在它们旁边。

## 目录结构

```text
port/
├─ shim/                    Windows 7 兼容层（C 语言，无 C 运行时依赖）
│  ├─ win7compat.c          API 实现、运行时挂钩、导出（w7_ 前缀）
│  ├─ w7crt.c               freestanding 的 CRT 小件（DllMainCRTStartup、字符串函数等）
│  └─ rename_exports.py     在 PE 导出目录里把 w7_* 导出名改回真正的 API 名
├─ scripts/                 构建与补丁流水线
│  ├─ fetch_upstream.py     下载 + 校验 + 解出官方 OpenCode 2.7.0 -> _work/app270
│  ├─ build_shim.py         用 Zig 0.13 编译 shim/win7compat.dll
│  ├─ build.py              打补丁 -> build/opencode-win7（依次跑下面 4 个脚本 + win7check）
│  ├─ peshim.py             重写导入表指向 win7compat.dll（新增 .w7imp 节）
│  ├─ w7patch.py            opencode-cli.exe 补丁（bcrypt 字符串、WS2_32 延迟导入）
│  ├─ patch_delay.py        opencode-desktop.dll 延迟加载重定向（powrprof/comctl32/uia）
│  ├─ patch_bc.py           opencode-desktop.dll bcrypt 导入字符串补丁
│  ├─ win7check.py          静态 PE 兼容性检查器（确认不残留 Win8+/Win10+ 专属导入）
│  └─ package_release.py    生成 dist/ 目录、两个 zip 与 SHA256SUMS.txt
└─ runtime-checker/         Win7 运行库前置检测与安装工具（32 位 freestanding GUI）
   ├─ win7runtime.c         源码
   ├─ win7runtime.rc        图标 / 清单 / 版本资源
   ├─ win7runtime.manifest  UAC asInvoker + Win7 supportedOS + comctl32 v6
   └─ build.cmd             zig cc 构建脚本 -> win7runtime.exe
```

## 快速开始

```powershell
pip install pefile
python port/scripts/fetch_upstream.py     # 需要 64 位 Windows + 联网
python port/scripts/build_shim.py         # 需要 Zig 0.13.x（PATH、%ZIG% 或 --zig）
python port/scripts/build.py
python port/scripts/package_release.py
```

详细步骤见 [docs/BUILD.md](../docs/BUILD.md)；更深入的工程笔记与调试历程见 [README-Win7.md](../README-Win7.md)。

## 说明

- `w7patch.py`、`patch_delay.py`、`patch_bc.py` 里是 **OpenCode 2.7.0 专用的固定 RVA**。
  它们不是通用补丁器，换一个上游版本会失败。
- `win7compat.c` 是 freestanding 的：不能依赖 UCRT 或任何 C++ 运行时，因为它要在一个还没装 UCRT 的系统上先被二进制加载。
- 随包发布的 `win7compat.dll`（v5）为 37,376 字节，MD5 `8B3B9F0D6A1B31F719DBE5F0E24B3E80`，
  SHA-256 `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`，共 105 个导出。
- 调试构建（`build_shim.py --debug-log`，即不带 `-DW7_NOLOG`）会写 `C:\oc\w7shim.log`；
  发布版 shim 是静默的，永远不写文件。

---

<details>
<summary>English version</summary>

Source code for the Windows 7 compatibility layer and the build/release tooling.
Nothing here is compiled into the upstream app at build time on OpenCode's side — the port works
by patching the **official OpenCode Desktop 2.7.0 binaries** and shipping `win7compat.dll` beside them.

See [docs/BUILD.en.md](../docs/BUILD.en.md) for details and [README-Win7.md](../README-Win7.md) (Chinese) for
the deep engineering notes and debugging history.

- `w7patch.py`, `patch_delay.py` and `patch_bc.py` contain **fixed RVAs for OpenCode 2.7.0**.
  They are not generic patchers; a different upstream version will fail.
- `win7compat.c` is freestanding: it must not depend on the UCRT or any C++ runtime because it is
  loaded by binaries on systems before UCRT is installed.
- The shipped `win7compat.dll` (v5) is 37,376 bytes, MD5 `8B3B9F0D6A1B31F719DBE5F0E24B3E80`,
  SHA-256 `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`, with 105 exports.
- Debug builds (`build_shim.py --debug-log`, i.e. without `-DW7_NOLOG`) write `C:\oc\w7shim.log`.
- With `C:\oc\w7shim.log` in mind: the release shim is silent and never writes files.

</details>
