# Contributing

[简体中文](CONTRIBUTING.md) · **English**

Thanks for helping keep OpenCode alive on Windows 7! Bug reports, test results on real hardware,
documentation fixes and translations are all welcome.

## Reporting issues

Please use the [issue templates](.github/ISSUE_TEMPLATE) and include:

- your Windows 7 edition/build (`winver`), CPU architecture (x64 only) and RAM;
- whether the runtime prerequisites are installed (KB4490628, KB4474419 v3, KB3118401/KB2999226, .NET 4.8);
- exact steps to reproduce, what you expected and what happened;
- logs when relevant:
  - `opencode-cli.exe serve --service --print-logs --log-level debug`
  - a debug shim build (`python port/scripts/build_shim.py --debug-log`) writing `C:\oc\w7shim.log`
  - `%USERPROFILE%\.local\state\opencode\service.json`
- whether the issue also happens in a *fresh* profile (`%APPDATA%\rune-opencode.stable\cli` deleted).

Please report bugs of OpenCode itself (not caused by the Windows 7 port) to the
[upstream project](https://github.com/anomalyco/opencode/issues).

## Development workflow

1. Fork the repo and create a topic branch.
2. Set up the build (see [docs/BUILD.en.md](docs/BUILD.en.md), or the Chinese primary [docs/BUILD.md](docs/BUILD.md)):
   `pip install pefile`, Zig 0.13.x, then run `fetch_upstream.py`, `build_shim.py`, `build.py`.
3. Make your change. Keep patches tied to **OpenCode 2.7.0** — fixed RVAs live in
   `w7patch.py`, `patch_delay.py` and `patch_bc.py`; if you touch them, document the offset and how
   you found it.
4. Validate before opening a PR:

   ```powershell
   python -m py_compile port/scripts/*.py port/shim/rename_exports.py
   python port/scripts/build_shim.py
   python port/scripts/build.py
   # optional, on real Windows 7 SP1 x64:
   #   copy build\opencode-win7 to C:\OpenCode, delete %APPDATA%\rune-opencode.stable\cli, launch
   ```

   CI also compiles the shim with Zig 0.13.0 and syntax-checks all Python scripts.
5. Describe what you tested and on which Windows 7 build.

## Repository conventions

- **Never commit binaries or build outputs.** `_work/`, `build/`, `dist/`, `原安装包/` and compiled
  `*.dll`/`*.exe` are git-ignored; release binaries belong in GitHub Releases.
- Keep the shim freestanding: no C runtime, no C++ — it must load before UCRT exists on a clean Win7.
- Keep `win7check.py` clean (`0 file(s) with hard Win7 incompatibilities`).
- If you add or change an export in `win7compat.c`, rebuild and update the checksum/export-count
  mentions in the README files.
- Documentation: `README.md` is the **Simplified Chinese primary** document, `README.en.md` is the
  English version and the remaining `README.<lang>.md` files are translations. When you change
  `README.md`, update the translations you can (note unfinished ones in the PR). Keep the language
  switcher line intact.
- Code style: plain Python 3 standard library + `pefile`; no new runtime dependencies for build scripts.

## Translations

Translations of the README live at the repository root (`README.en.md`, `README.zh-TW.md`, `README.ja.md`, …).
Please keep the same section order, image paths, commands and links; machine translation is fine as a
starting point but fix terminology (e.g. *shim* → 兼容层, *stage* → 暂存).
