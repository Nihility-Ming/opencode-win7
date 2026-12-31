<div align="center">
  <img src="docs/assets/banner.png" alt="OpenCode 2.7.0 on Windows 7 SP1 x64" width="100%">
</div>

# OpenCode 2.7.0 · Windows 7 SP1 x64 Port

**English** · [简体中文](README.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md) · [Русский](README.ru.md)

[![Release](https://img.shields.io/github/v/release/Nihility-Ming/opencode-win7?style=flat-square&label=release)](https://github.com/Nihility-Ming/opencode-win7/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%207%20SP1%20x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#-download--install)
[![Upstream](https://img.shields.io/badge/upstream-OpenCode%202.7.0-24292F?style=flat-square&logo=github)](https://github.com/anomalyco/opencode/releases/tag/v2.7.0)
[![CI](https://img.shields.io/github/actions/workflow/status/Nihility-Ming/opencode-win7/ci.yml?style=flat-square&label=CI)](https://github.com/Nihility-Ming/opencode-win7/actions)

**Run the official OpenCode Desktop 2.7.0 on Windows 7 SP1 x64 — no Windows 10/11 required.**

An unofficial, source-open port of [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 (MIT). The upstream binaries are patched at the PE level and paired with a small freestanding C shim (`win7compat.dll`) that backfills the Windows 8+/10-only APIs and runtime behaviours Windows 7 lacks. No upstream source code is changed, and the whole build is reproducible from this repository.

![OpenCode Desktop 2.7.0 running on Windows 7 SP1 x64](docs/assets/screenshot-win7.png)

*Real screenshot: OpenCode Desktop 2.7.0 answering a prompt inside a Windows 7 SP1 x64 virtual machine.*

---

## ✨ Highlights

- **Official 2.7.0, running on Windows 7.** The desktop shell, UI and agent CLI all start and work on a clean Windows 7 SP1 x64 install (after the runtime prerequisites below).
- **Zero upstream source changes.** No OpenCode source is rebuilt or forked: the official release binaries are patched with import rewrites + a few 2.7.0-specific RVA patches, and a single 37 KB shim provides everything Windows 7 is missing.
- **Truly one-click.** Just double-click `opencode-desktop.exe`. The shim hooks `CreateProcessW` and automatically drops a copy of itself next to the CLI that the shell stages in `%APPDATA%\rune-opencode.stable\cli\…` — no `.cmd` scripts, no manual copying.
- **Open and reproducible.** Every patch script, the shim's C source and the build tooling live in this repo. `build.py` reproduces the shipped build byte-for-byte from the official installer.
- **Lightweight.** Works with CPU rendering (tested in a VMware VM without GPU); the shim has no CRT dependency and needs no admin rights.

## 📥 Download & Install

Grab the assets from the [latest release](https://github.com/Nihility-Ming/opencode-win7/releases/latest):

| Asset | Size | Description |
| --- | --- | --- |
| `OpenCode-2.7.0-Win7-x64.zip` | ~199 MB | The patched OpenCode 2.7.0 app. Extract to `C:\OpenCode`. |
| `Win7-Runtime-Pack.zip` | ~182 MB | Windows 7 prerequisites: KB4490628, KB4474419 v3, KB3118401 / KB2999226 (UCRT), .NET Framework 4.8, the `Win7运行库检测与安装.exe` helper (built from [`port/runtime-checker`](port/runtime-checker)) and install notes. |
| `SHA256SUMS.txt` | 1 KB | SHA-256 checksums of the release assets. |

### Step 1 — Install the Windows 7 runtime prerequisites

On a fresh Windows 7 SP1 x64 system, the app needs **KB4490628** (servicing stack), **KB4474419 v3** (SHA-2 code signing), **UCRT** (KB3118401, fallback KB2999226) and **.NET Framework 4.8**.

- **Easiest:** extract `Win7-Runtime-Pack.zip`, then run `Win7运行库检测与安装.exe` (admin) → “自动安装缺失项”. The tool checks each item, installs them in the required order and resumes after the necessary reboots.
- **Manual:** install in this exact order, rebooting when noted: KB4490628 → reboot → KB4474419 v3 → reboot → KB3118401 (or KB2999226) → .NET Framework 4.8 → reboot. The detailed notes ship in the pack (`安装说明.txt`).

### Step 2 — Extract the app

Extract `OpenCode-2.7.0-Win7-x64.zip` to `C:\` and rename the folder to `OpenCode` (so you have `C:\OpenCode\opencode-desktop.exe`). Keep `win7compat.dll` next to `opencode-desktop.exe`.

### Step 3 — Double-click `opencode-desktop.exe`

That's it. On first launch the Rune shell copies `opencode-cli.exe` into `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`; the shim's `CreateProcessW` hook copies `win7compat.dll` beside it and the CLI starts in service mode on `127.0.0.1:28894`. The UI connects and the model picker loads. Stale or missing copies of the shim in the staging folder are repaired automatically on every launch.

Optional CLI check: `opencode-cli.exe --version` prints `opencode v2.7.0`.

## ✅ Verification status

Tested on a **Windows 7 SP1 x64** virtual machine (VMware Workstation, CPU rendering, no GPU):

| Test | Result |
| --- | --- |
| `opencode-cli.exe --version / --help / debug paths` | ✅ Pass (`opencode v2.7.0`) |
| `opencode-cli.exe serve --hostname 127.0.0.1 --port 4096` (default mode) | ✅ Pass — HTTP `200 OK` |
| `opencode-cli.exe serve --service` (mode used by the desktop shell, port 28894) | ✅ Pass — `GET /api/info` with Basic auth returns `200 OK` + JSON (version 2.7.0 / pid / urls / capabilities) |
| **Fresh first run** — delete `%APPDATA%\rune-opencode.stable\cli`, then launch `opencode-desktop.exe` | ✅ Pass — staging folder is recreated, `win7compat.dll` is auto-copied (MD5 `8b3b9f0d6a1b31f719dbe5f0e24b3e80`, 37,376 bytes), service starts, the desktop establishes multiple `ESTABLISHED` connections to port 28894 |
| Stale / broken `win7compat.dll` in the staging folder | ✅ Pass — overwritten on next launch, service healthy |
| Desktop shell UI (`opencode-desktop.exe`) | ✅ Pass — window opens, models load (e.g. *OpenCode / DeepSeek V4.1 Flash*), a prompt runs and returns a result, no “Restarting local server” |
| `Win7运行库检测与安装.exe` | ✅ Pass — same tool previously verified on a Win7 VM of the same architecture |

![Win7 SP1 x64 VM](docs/assets/screenshot-win7-vm.jpg)

*The same fresh first-run session inside the Windows 7 SP1 x64 VM (VMware Workstation).*

### ⚠️ Known limitations

- **Networked chat was not tested inside our VM** (the VM has no NIC driver / network, so browser-engine download, OAuth login and external model API calls were not exercised). Everything local — UI, model list, CLI service, a local prompt run — is verified.
- **Unsigned binaries.** Patching invalidates the Authenticode signature, so the built-in updater reports `updater: off` (expected). Update by downloading a new release from this repo.
- **Security software** that blocks process-creation / file-copy API hooks may prevent the auto-staging. Fallback: manually copy `win7compat.dll` from the install folder next to `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\opencode-cli.exe`.
- **Only Windows 7 SP1 x64 and only OpenCode 2.7.0.** On Windows 8/10/11 use the official OpenCode build instead. The shim checks the Windows 7 SP1 x64 prologues of `ws2_32` / `kernel32` and skips a hook gracefully if they don't match.

## 🔧 How it works

![Architecture](docs/assets/architecture.svg)

1. **Static PE patches** (`port/scripts/peshim.py`, `w7patch.py`, `patch_delay.py`, `patch_bc.py`) — rewrite the import tables and delay-load descriptors of `opencode-desktop.exe`, `opencode-desktop.dll` and `opencode-cli.exe` so every Windows 8+/10-only DLL/API resolves to `win7compat.dll`; rename the `bcryptprimitives` strings to `win7compat`; retarget the `WS2_32`, `powrprof`, `comctl32` and `uiautomationcore` delay imports. A handful of fixed RVAs are specific to the 2.7.0 build.
2. **`win7compat.dll`** (`port/shim/win7compat.c` + `w7crt.c`, freestanding C, built with Zig 0.13 for `x86_64-windows-gnu`, no CRT) — 105 exports implementing the APIs Windows 7 lacks: `ProcessPrng`, `WaitOnAddress`/`WakeByAddress*`, pseudo console, DPI, WinRT/COM, UIA / TaskDialog / power stubs, path helpers and `ws2_32` forwards. Plus runtime hooks: `ntdll!NtDeviceIoControlFile` (AFD_POLL sync completion), a `ws2_32!WSARecv` inline hook stripping `MSG_PUSH_IMMEDIATE` (rejected by Win7 with `WSAEOPNOTSUPP`), and the `kernel32!CreateProcessW` hook that auto-stages the DLL.
3. **First-run flow** — see the diagram below.

![First-run flow](docs/assets/workflow.svg)

Deeper engineering notes (in Chinese, including the v4/v5 debugging history): [README-Win7.md](README-Win7.md).

## 🏗️ Build from source

Prerequisites: **64-bit Windows**, **Python 3.10+** (`pip install pefile`), **Zig 0.13.x** (only for the shim) and ~2 GB free disk space.

```powershell
python port/scripts/fetch_upstream.py    # download + verify + extract official OpenCode 2.7.0 -> _work/app270
python port/scripts/build_shim.py        # compile port/shim/win7compat.dll with Zig
python port/scripts/build.py             # patch the app -> build/opencode-win7
python port/scripts/package_release.py   # -> dist/OpenCode-2.7.0-Win7-x64.zip + checksums
```

See [docs/BUILD.en.md](docs/BUILD.en.md) ([中文](docs/BUILD.md)) for the detailed guide, and `port/runtime-checker/` for the runtime helper's source (`build.cmd`).

## 📁 Repository layout

```text
.
├─ README.md（中文）· README.en.md · README.<lang>.md   README translations (10 languages)
├─ README-Win7.md                   detailed porting notes (Chinese)
├─ LICENSE · NOTICE.md · CHANGELOG.md · CONTRIBUTING.md
├─ docs/
│  ├─ BUILD.md · BUILD.en.md        build-from-source guide
│  └─ assets/                       banner, screenshots, architecture.svg, workflow.svg
├─ port/
│  ├─ shim/                         win7compat.c · w7crt.c · rename_exports.py
│  ├─ scripts/                      build.py · build_shim.py · fetch_upstream.py · package_release.py
│  │                                peshim.py · w7patch.py · patch_delay.py · patch_bc.py · win7check.py
│  └─ runtime-checker/              win7runtime.c · win7runtime.rc · win7runtime.manifest · build.cmd
└─ .github/                         CI workflow + issue templates
```

Build inputs/outputs (`_work/`, `build/`, `dist/`, `原安装包/`, compiled `*.dll`) are git-ignored; release binaries are attached to GitHub Releases instead of being committed.

## 🔑 Key checksums (OpenCode 2.7.0 Win7 port v5)

| File | Size (bytes) | MD5 |
| --- | ---: | --- |
| `opencode-cli.exe` | 276,822,528 | `AC7259B2A4258A6A0D7835CAEAA9CF6D` |
| `opencode-desktop.dll` | 174,029,312 | `47DF167E20EDC4D45B05B856F6976896` |
| `win7compat.dll` | 37,376 | `8B3B9F0D6A1B31F719DBE5F0E24B3E80` |

`win7compat.dll` SHA-256: `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`. SHA-256 of the release assets is in `SHA256SUMS.txt` on the release page.

## 📜 License & disclaimer

- **License:** [MIT](LICENSE). OpenCode is © 2026 Anomaly and contributors; the Windows 7 port modifications and tooling are © 2026 Nihility-Ming. The release app folder keeps the upstream `LICENSE` and `THIRD_PARTY_NOTICES.md`.
- **Unofficial:** this is a community port, **not affiliated with or endorsed by Anomaly / OpenCode**. “OpenCode” and its marks belong to their respective owners.
- **Modified binaries:** the release binaries are patched copies of the official OpenCode 2.7.0 Windows x64 release, redistributed under the MIT license.
- **Microsoft packages:** `Win7-Runtime-Pack.zip` contains unmodified Microsoft updates / .NET Framework 4.8, governed by Microsoft's own license terms; it is provided only as a convenience mirror (you can also download them from Microsoft Update Catalog / Microsoft Download Center).
- **No warranty:** provided “as is”; use at your own risk. Back up your system before installing system updates.

## 🙏 Credits

- [Anomaly / OpenCode](https://github.com/anomalyco/opencode) — the upstream project (MIT)
- [Zig](https://ziglang.org) — the C compiler used for the freestanding shim
- [pefile](https://github.com/erocarrera/pefile) — PE parsing/patching in Python

---

<sub>If this project helped you run OpenCode on Windows 7, consider giving it a ⭐ — and please report your hardware/Windows 7 build in the Discussions/Issues.</sub>
