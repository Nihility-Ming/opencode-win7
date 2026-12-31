"""Build the Windows 7 compatibility shim: port/shim/win7compat.dll.

The shim is freestanding C (no C runtime) compiled with Zig's clang driver for
``x86_64-windows-gnu``.  ``win7compat.c`` declares its exports with a ``w7_``
prefix so the linker keeps them; ``rename_exports.py`` then renames the export
names in the PE export directory to the real Windows API names.

Requirements
------------
* Python 3 with ``pefile``  (``pip install pefile``)
* Zig 0.13.x (tested with 0.13.0) - https://ziglang.org/download/

Usage::

    python port/scripts/build_shim.py [--zig PATH_TO_ZIG] [--out PATH] [--debug-log]

``--debug-log`` compiles without ``-DW7_NOLOG`` so the shim writes
``C:\\oc\\w7shim.log`` at runtime (useful when debugging, requires C:\\oc).
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
PROJ = os.path.dirname(PORT)
SHIM_DIR = os.path.join(PORT, "shim")
SRC_C = os.path.join(SHIM_DIR, "win7compat.c")
SRC_CRT = os.path.join(SHIM_DIR, "w7crt.c")
RENAME = os.path.join(SHIM_DIR, "rename_exports.py")
DEFAULT_OUT = os.path.join(SHIM_DIR, "win7compat.dll")


def find_zig(explicit=None):
    candidates = [explicit, os.environ.get("ZIG"), shutil.which("zig")]
    for c in candidates:
        if not c:
            continue
        if os.path.isdir(c):
            c = os.path.join(c, "zig.exe" if os.name == "nt" else "zig")
        if os.path.isfile(c):
            return os.path.abspath(c)
        found = shutil.which(c)
        if found:
            return found
    sys.exit("error: zig not found. Install Zig 0.13.0 and add it to PATH, "
             "set the ZIG environment variable, or pass --zig.")


def zig_lib_dir(zig):
    out = subprocess.run([zig, "env"], capture_output=True, text=True, check=True).stdout
    try:
        return json.loads(out)["lib_dir"]
    except Exception:
        sys.exit("error: could not parse 'zig env' output:\n" + out)


def build(zig, out, debug_log=False):
    lib_dir = zig_lib_dir(zig)
    inc = os.path.join(lib_dir, "libc", "include", "any-windows-any")
    if not os.path.isdir(inc):
        sys.exit("error: zig libc include dir not found: " + inc)

    ver = subprocess.run([zig, "version"], capture_output=True, text=True).stdout.strip()
    if not ver.startswith("0.13"):
        print("warning: shim was developed with Zig 0.13.0 (found %s); "
              "the binary layout may differ." % ver)

    out = os.path.abspath(out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    tmpdir = tempfile.mkdtemp(prefix="w7shim_")
    raw = os.path.join(tmpdir, "win7compat_raw.dll")
    try:
        cmd = [
            zig, "cc",
            "-target", "x86_64-windows-gnu",
            "-O2", "-fno-builtin", "-nostdlib", "-shared",
            "-isystem", inc,
            "-o", raw,
            SRC_C, SRC_CRT,
            "-Wl,-e,DllMainCRTStartup",
            "-lkernel32", "-lshlwapi", "-lole32", "-luser32", "-lgdi32",
        ]
        if not debug_log:
            cmd.insert(7, "-DW7_NOLOG")
        print("+ zig cc ->", os.path.basename(raw))
        subprocess.run(cmd, check=True)

        # Rename w7_* exports to the real API names (needs pefile).
        subprocess.run([sys.executable, RENAME, raw, out], check=True)
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)

    data = open(out, "rb").read()
    print("built %s (%d bytes)" % (out, len(data)))
    print("sha256 %s" % hashlib.sha256(data).hexdigest())
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description="Build port/shim/win7compat.dll with Zig")
    ap.add_argument("--zig", help="path to the zig executable (default: $ZIG or PATH)")
    ap.add_argument("--out", default=DEFAULT_OUT, help="output DLL path")
    ap.add_argument("--debug-log", action="store_true",
                    help="compile without -DW7_NOLOG (writes C:\\oc\\w7shim.log)")
    args = ap.parse_args(argv)
    build(find_zig(args.zig), args.out, args.debug_log)
    return 0


if __name__ == "__main__":
    sys.exit(main())
