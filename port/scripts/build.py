"""Build the Windows 7 port of OpenCode Desktop 2.7.0.

Pipeline
--------
1. Copy the extracted upstream app directory (default: ``_work/app270``) to the
   output directory (default: ``build/opencode-win7``).
2. Put ``port/shim/win7compat.dll`` next to the binaries.
3. Rewrite Windows 8+/10-only imports of ``opencode-desktop.exe``,
   ``opencode-desktop.dll`` and ``opencode-cli.exe`` to ``win7compat.dll``
   (``peshim.py``).
4. Apply the binary patches to ``opencode-cli.exe`` (``w7patch.py``) and
   ``opencode-desktop.dll`` (``patch_delay.py`` + ``patch_bc.py``). Those
   patches use fixed RVAs and only work with the OpenCode 2.7.0 build.
5. Run the static Windows 7 compatibility checker (``win7check.py``).

Usage::

    python port/scripts/build_shim.py
    python port/scripts/build.py [--src DIR] [--out DIR]
"""
import argparse
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
PROJ = os.path.dirname(PORT)
DEFAULT_SRC = os.path.join(PROJ, "_work", "app270")
DEFAULT_OUT = os.path.join(PROJ, "build", "opencode-win7")
SHIM = os.path.join(PORT, "shim", "win7compat.dll")
TARGETS = ["opencode-desktop.exe", "opencode-desktop.dll", "opencode-cli.exe"]

sys.path.insert(0, HERE)


def main(argv=None):
    ap = argparse.ArgumentParser(description="Build the Windows 7 port of OpenCode 2.7.0")
    ap.add_argument("--src", default=DEFAULT_SRC,
                    help="extracted upstream app directory (default: _work/app270)")
    ap.add_argument("--out", default=DEFAULT_OUT,
                    help="output directory (default: build/opencode-win7)")
    args = ap.parse_args(argv)

    src = os.path.abspath(args.src)
    out = os.path.abspath(args.out)

    if not os.path.isfile(os.path.join(src, "opencode-cli.exe")):
        sys.exit("error: %s does not look like an extracted OpenCode 2.7.0 app directory.\n"
                 "       Run 'python port/scripts/fetch_upstream.py' first, or pass --src." % src)
    if not os.path.isfile(SHIM):
        sys.exit("error: %s not found.\n"
                 "       Run 'python port/scripts/build_shim.py' first." % SHIM)

    import peshim
    import w7patch
    import win7check

    print("[1/4] copy upstream app ->", out)
    if os.path.exists(out):
        shutil.rmtree(out)
    shutil.copytree(src, out)
    shutil.copy2(SHIM, os.path.join(out, "win7compat.dll"))

    print("[2/4] rewrite imports -> win7compat.dll")
    for name in TARGETS:
        path = os.path.join(out, name)
        dlls = peshim.patch(path)
        if not dlls:
            sys.exit("error: no import changes applied to %s "
                     "(already patched or unexpected build?)" % name)
        print("      %-24s -> %s" % (name, ", ".join(dict.fromkeys(dlls))))

    print("[3/4] binary patches")
    print("      w7patch.py opencode-cli.exe")
    w7patch.main(os.path.join(out, "opencode-cli.exe"))
    dll = os.path.join(out, "opencode-desktop.dll")
    for script in ("patch_delay.py", "patch_bc.py"):
        print("      %s opencode-desktop.dll" % script)
        subprocess.check_call([sys.executable, os.path.join(HERE, script), dll])

    print("[4/4] static Win7 compatibility check")
    bad = win7check.main([out])
    if bad:
        sys.exit("error: win7check found %d file(s) with hard Win7 incompatibilities" % bad)

    print("build OK ->", out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
