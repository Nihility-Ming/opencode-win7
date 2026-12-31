# Changelog

All notable changes to this port are documented here.
The version tag follows the **upstream OpenCode release** (`v2.7.0` = OpenCode Desktop 2.7.0).
The compatibility shim itself is versioned separately (`win7compat.dll` v5 in this release).

## [v2.7.0] — 2026-12-31

First public release: **OpenCode Desktop 2.7.0 running on Windows 7 SP1 x64** (shim v5).

### Added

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

### Fixed (shim v5)

- Desktop shell stages `opencode-cli.exe` under `%APPDATA%\rune-opencode.stable\cli\2.7.0-x64-798b216f5c79\`
  and launches it from there, where `win7compat.dll` was missing on first run. The shim now hooks
  `CreateProcessW` and copies itself beside the staged CLI automatically (also repairs missing,
  corrupt or older copies on every launch). No manual `Fix-CLI-Stage.cmd` step any more.

### Fixed (shim v4)

- `w7_mod_size` read `SizeOfImage` as 8 bytes instead of a DWORD, breaking bun's recv-slot lookup.
- `AFD_POLL` (`IOCTL 0x12024`) synchronous completion: backfill `iosb` and the polled events
  (via `select()`) instead of returning stale/zero events that made bun close the socket (10054).
- `MSG_PUSH_IMMEDIATE` (0x20) in recv flags is rejected by Win7 with `WSAEOPNOTSUPP` (10045):
  stripped via the bun recv slot (default mode) and a `ws2_32!WSARecv` inline hook (`--service` mode).

### Fixed (shim v3)

- Delay-load failure `0xC06D007F`: redirect `powrprof!PowerRegisterSuspendResumeNotification`,
  `comctl32!TaskDialogIndirect`, `uiautomationcore!UiaDisconnectProvider` (plus 10 `Uia*` fallbacks) to `win7compat.dll`.
- `SIGABRT` in `bcryptprimitives`: rename the DLL strings to `win7compat` and export `ProcessPrng`.

### Verified

- Windows 7 SP1 x64 VM (VMware Workstation): CLI `--version/--help/debug paths`, default `serve`
  (HTTP 200), `serve --service` (`/api/info` 200 JSON), fresh first run (stage dir deleted → shim
  auto-copied, service healthy), stale shim overwrite, desktop UI + model picker + local prompt run.

### Known limitations

- Networked chat (browser engine download, OAuth, external model API) was not tested in the VM
  (no NIC driver / network).
- Patched binaries are unsigned; upstream auto-update reports `updater: off`.
- Windows 7 SP1 x64 and OpenCode 2.7.0 only.
