# NOTICE

## Upstream project

This repository is an **unofficial Windows 7 port** of **OpenCode Desktop 2.7.0**.

- Upstream: <https://github.com/anomalyco/opencode> (release tag `v2.7.0`)
- Upstream license: MIT — Copyright (c) 2026 Anomaly
- Upstream is **not** affiliated with this repository; “OpenCode” and its marks belong to their respective owners.

The release binaries in `OpenCode-2.7.0-Win7-x64.zip` are **modified copies** of the official
OpenCode Desktop 2.7.0 Windows x64 release. Modifications are limited to:

- rewriting import tables / delay-load descriptors of `opencode-desktop.exe`, `opencode-desktop.dll`
  and `opencode-cli.exe` to route Windows 8+/10-only APIs to `win7compat.dll`;
- a few binary patches in `opencode-cli.exe` and `opencode-desktop.dll` (documented in
  [`port/scripts/`](port/scripts));
- removing the Authenticode signature (invalid after patching);
- adding the original `win7compat.dll` compatibility shim and a sanitised `install.json`.

The original upstream `LICENSE` and `THIRD_PARTY_NOTICES.md` are kept unmodified inside the release
app folder. The MIT license of OpenCode permits modification and redistribution provided the
copyright and permission notice are retained (see [LICENSE](LICENSE)).

## This repository's own work

The Windows 7 compatibility shim (`port/shim/`), the patch scripts (`port/scripts/`), the runtime
checker (`port/runtime-checker/`) and the documentation are licensed under the MIT license —
Copyright (c) 2026 Nihility-Ming.

## Third-party software

| Component | Use | License / terms |
| --- | --- | --- |
| [OpenCode](https://github.com/anomalyco/opencode) 2.7.0 | the ported application | MIT (© 2026 Anomaly) |
| [Zig](https://ziglang.org) 0.13 | compiler for the freestanding shim and runtime checker (build-time only) | MIT |
| [pefile](https://github.com/erocarrera/pefile) | PE parsing / patching in the build scripts (build-time only) | MIT |

## Microsoft packages in `Win7-Runtime-Pack.zip`

The runtime pack contains **unmodified** Microsoft files (Windows 6.1 updates KB4490628, KB4474419 v3,
KB3118401, KB2999226 and the .NET Framework 4.8 offline installer). They are **not** covered by this
repository's MIT license; they remain governed by Microsoft's own license terms and are included
only as a convenience mirror of files available from Microsoft Update Catalog / Microsoft Download
Center. Remove them if you redistribute a modified pack.
