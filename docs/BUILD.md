# Building the Windows 7 port from source

This guide rebuilds everything in this repository from the **official OpenCode Desktop 2.7.0 Windows x64 installer**:

1. `_work/app270/` — the untouched official app (extracted by the official installer)
2. `port/shim/win7compat.dll` — the Windows 7 compatibility shim (compiled from C with Zig)
3. `build/opencode-win7/` — the patched app
4. `dist/OpenCode-2.7.0-Win7-x64.zip` (+ `Win7-Runtime-Pack.zip`) — GitHub Release assets

## Requirements

| Tool | Version | Needed for |
| --- | --- | --- |
| Windows x64 (10/11 recommended as build host) | — | running the official installer and the build scripts |
| Python | 3.10+ | all scripts |
| `pefile` | any recent | `pip install pefile` |
| Zig | **0.13.x** (tested 0.13.0) | compiling `port/shim/win7compat.dll` and the runtime checker |
| Free disk space | ~2 GB | installer extraction + build output |

No 7-Zip or Visual Studio is required: the official installer unpacks itself with `--dir`, and the shim is freestanding C compiled by Zig (no MSVC/CRT needed).

## 1. Get the official OpenCode 2.7.0 app

```powershell
python port/scripts/fetch_upstream.py
```

What it does:

- downloads `opencode-desktop-win-x64.exe` from the upstream GitHub release
  (`anomalyco/opencode` tag `v2.7.0`) into `原安装包\`;
- verifies its SHA-256: `ba880e36b44b92181ad9f9fcc6a0d6e0899c2f28fe4d5dcaad211f692cee22a6` (170,144,136 bytes);
- runs `opencode-desktop-win-x64.exe --dir <repo>\_work\app270 --log <repo>\_work\install.log`.

Manual alternative: download the installer yourself from
`https://github.com/anomalyco/opencode/releases/download/v2.7.0/opencode-desktop-win-x64.exe`,
check the hash above, then run:

```powershell
.\原安装包\opencode-desktop-win-x64.exe --dir "$PWD\_work\app270" --log "$PWD\_work\install.log"
```

The result is 135 files (~441 MB) in `_work\app270`, including `opencode-desktop.exe`,
`opencode-desktop.dll`, `opencode-cli.exe`, `i18n\`, `LICENSE` and `THIRD_PARTY_NOTICES.md`.
If SmartScreen or your antivirus blocks the installer, allow it once (the file is signed by the upstream release).

## 2. Build the shim (`win7compat.dll`)

```powershell
python port/scripts/build_shim.py
# or, if zig is not on PATH:
python port/scripts/build_shim.py --zig "C:\zig-0.13.0\zig.exe"
```

It compiles `port/shim/win7compat.c` + `w7crt.c` exactly like this:

```text
zig cc -target x86_64-windows-gnu -O2 -fno-builtin -nostdlib -shared -DW7_NOLOG ^
       -isystem <zig>\lib\libc\include\any-windows-any ^
       -o win7compat_raw.dll win7compat.c w7crt.c ^
       -Wl,-e,DllMainCRTStartup -lkernel32 -lshlwapi -lole32 -luser32 -lgdi32
```

and then runs `port/shim/rename_exports.py` to rename the `w7_*` export prefixes to the real API names.

- Output: `port/shim/win7compat.dll` (~37 KB, 105 exports). `ZIG` environment variable is honoured; `--debug-log` compiles **without** `-DW7_NOLOG` (the shim then writes `C:\oc\w7shim.log` at runtime — debug only, requires `C:\oc` to exist).
- The shipped `win7compat.dll` is 37,376 bytes, MD5 `8B3B9F0D6A1B31F719DBE5F0E24B3E80`, SHA-256 `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`.
- A local rebuild is functionally equivalent; its bytes can differ slightly from the shipped DLL (compiler build paths / section layout), so do not expect a hash match.

## 3. Patch the app

```powershell
python port/scripts/build.py
# optional: --src <dir> --out <dir>
```

The pipeline (each step is also runnable on its own):

1. copies `_work/app270` → `build/opencode-win7` and drops `win7compat.dll` there;
2. `peshim.py` rewrites the import tables of `opencode-desktop.exe`, `opencode-desktop.dll`, `opencode-cli.exe` to `win7compat.dll` (and strips the now-invalid Authenticode signature safely);
3. `w7patch.py` patches `opencode-cli.exe` (renames `bcryptprimitives` strings, retargets `WS2_32` delay import);
4. `patch_delay.py` + `patch_bc.py` patch `opencode-desktop.dll` (delay-load descriptors for `powrprof` / `comctl32` / `uiautomationcore`, bcrypt import string);
5. `win7check.py` statically verifies that no binary still imports a Windows 8+/10-only DLL or function (`0 file(s) with hard Win7 incompatibilities`).

> **Note:** `w7patch.py`, `patch_delay.py` and `patch_bc.py` contain RVAs fixed to the OpenCode 2.7.0 build. They will refuse or fail on other versions — that is expected.

A successful run looks like:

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

With the shipped `win7compat.dll`, this step is deterministic: rebuilding produces the same 135 files as the release build.

## 4. Package the release assets

```powershell
python port/scripts/package_release.py
```

- copies `build/opencode-win7` → `dist/OpenCode-2.7.0-Win7-x64/` and rewrites `install.json` `"root"` to `C:\OpenCode` (the path documented in the README);
- if `dist/运行库/` exists (runtime pack folder, not in git), refreshes its `SHA256SUMS.txt` and zips it as `dist/Win7-Runtime-Pack.zip`;
- creates `dist/OpenCode-2.7.0-Win7-x64.zip` and `dist/SHA256SUMS.txt`.

Upload the two zips and `SHA256SUMS.txt` to the GitHub Release (tag `v2.7.0`).

## 5. Build the runtime checker (optional)

`port/runtime-checker/win7runtime.c` is a freestanding 32-bit GUI tool (~42 KB) that detects and installs the
Windows 7 prerequisites (KB4490628, KB4474419 v3, UCRT, .NET 4.8) in the right order, including reboot-resume.

```bat
cd port\runtime-checker
set ZIG=C:\zig-0.13.0\zig.exe
build.cmd                     :: produces win7runtime.exe
```

Rename the result to `Win7运行库检测与安装.exe` and put it next to the Microsoft packages in `dist\运行库\`.
It must sit in the same directory as `windows6.1-kb4490628-x64.msu`, `windows6.1-kb4474419-v3-x64.msu`,
`Windows6.1-KB3118401-x64.msu`, `Windows6.1-KB2999226-x64.msu` and `ndp48-x86-x64-allos-enu.exe`.
Command line: `/check`, `/quiet`, `/continue`, `/install` (see `安装说明.txt` in the runtime pack).

## Testing a build on Windows 7 SP1 x64

1. Copy `build\opencode-win7` to the Win7 machine as `C:\OpenCode`.
2. Delete `%APPDATA%\rune-opencode.stable\cli` to simulate a first run.
3. Double-click `C:\OpenCode\opencode-desktop.exe`.
4. Check that the UI opens, the model picker loads, and `netstat -ano | findstr 28894` shows `ESTABLISHED` connections.

```bat
opencode-cli.exe --version                     :: opencode v2.7.0
opencode-cli.exe serve --hostname 127.0.0.1 --port 4096
```

Useful when debugging: `opencode-cli.exe serve --service --print-logs --log-level debug`,
`%USERPROFILE%\.local\state\opencode\service.json` (pid / url / password), and a `--debug-log` shim build.

## Troubleshooting

| Symptom | Fix |
| --- | --- |
| `ModuleNotFoundError: pefile` | `pip install pefile` |
| `zig not found` | install Zig 0.13.x, add it to `PATH`, set `ZIG`, or pass `--zig` |
| `error: ... does not look like an extracted OpenCode 2.7.0 app directory` | run `fetch_upstream.py` first (or fix `--src`) |
| `error: port\shim\win7compat.dll not found` | run `build_shim.py` first |
| Installer is blocked by SmartScreen / antivirus | allow it once (it is the signed official upstream installer) |
| `win7check` reports errors | the source directory is not the untouched 2.7.0 build (wrong version or already patched) |
| On Win7 the app shows “win7compat.dll not found” for `opencode-cli.exe` | security software blocked the `CreateProcessW` hook — copy `win7compat.dll` next to `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe` manually |
