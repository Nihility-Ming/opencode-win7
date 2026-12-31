# port/

Source code for the Windows 7 compatibility layer and the build/release tooling.
Nothing here is compiled into the upstream app at build time on OpenCode's side — the port works
by patching the **official OpenCode Desktop 2.7.0 binaries** and shipping `win7compat.dll` beside them.

## Layout

```text
port/
├─ shim/                    the Windows 7 compatibility shim (C, no C runtime)
│  ├─ win7compat.c          API implementations, hooks, exports (w7_* prefix)
│  ├─ w7crt.c               freestanding CRT bits (DllMainCRTStartup, string helpers, …)
│  └─ rename_exports.py     renames w7_* exports to the real API names in the PE export directory
├─ scripts/                 build & patch pipeline
│  ├─ fetch_upstream.py     download + verify + extract official OpenCode 2.7.0 -> _work/app270
│  ├─ build_shim.py         compile shim/win7compat.dll with Zig 0.13
│  ├─ build.py              patch the app -> build/opencode-win7  (runs the 4 scripts below + win7check)
│  ├─ peshim.py             rewrite import tables to win7compat.dll (adds a .w7imp section)
│  ├─ w7patch.py            opencode-cli.exe patches (bcrypt strings, WS2_32 delay import)
│  ├─ patch_delay.py        opencode-desktop.dll delay-load retarget (powrprof/comctl32/uia)
│  ├─ patch_bc.py           opencode-desktop.dll bcrypt import string patch
│  ├─ win7check.py          static PE compatibility checker (no Win8+/Win10-only imports left)
│  └─ package_release.py    build dist/ tree, zips and SHA256SUMS.txt
└─ runtime-checker/         Win7 runtime prerequisites checker/installer (32-bit freestanding GUI)
   ├─ win7runtime.c         source
   ├─ win7runtime.rc        icon/manifest/version resources
   ├─ win7runtime.manifest  UAC asInvoker + Win7 supportedOS + comctl32 v6
   └─ build.cmd             zig cc build script -> win7runtime.exe
```

## Quick start

```powershell
pip install pefile
python port/scripts/fetch_upstream.py     # needs 64-bit Windows + internet
python port/scripts/build_shim.py         # needs Zig 0.13.x (PATH, %ZIG% or --zig)
python port/scripts/build.py
python port/scripts/package_release.py
```

See [docs/BUILD.md](../docs/BUILD.md) for details and [README-Win7.md](../README-Win7.md) (Chinese) for
the deep engineering notes and debugging history.

## Notes

- `w7patch.py`, `patch_delay.py` and `patch_bc.py` contain **fixed RVAs for OpenCode 2.7.0**.
  They are not generic patchers; a different upstream version will fail.
- `win7compat.c` is freestanding: it must not depend on the UCRT or any C++ runtime because it is
  loaded by binaries on systems before UCRT is installed.
- The shipped `win7compat.dll` (v5) is 37,376 bytes, MD5 `8B3B9F0D6A1B31F719DBE5F0E24B3E80`,
  SHA-256 `7445f5076c5ca6229310d283060bfb816568ea3eeb46b29ae64cc91aeef15ec2`, with 105 exports.
- Debug builds (`build_shim.py --debug-log`, i.e. without `-DW7_NOLOG`) write `C:\oc\w7shim.log`.
- With `C:\oc\w7shim.log` in mind: the release shim is silent and never writes files.
