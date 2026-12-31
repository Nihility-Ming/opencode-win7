"""Package the Windows 7 port into GitHub Release assets.

Inputs
------
* ``build/opencode-win7``   - output of ``port/scripts/build.py``
* ``dist/运行库``            - optional Win7 runtime pack (Microsoft KB packages,
                              .NET 4.8 and the Win7 runtime checker)

Outputs (under ``dist/``)
-------------------------
* ``OpenCode-2.7.0-Win7-x64/``      unpacked app, ready to copy to ``C:\\OpenCode``
* ``OpenCode-2.7.0-Win7-x64.zip``   release asset
* ``Win7-Runtime-Pack.zip``         release asset (if ``dist/运行库`` exists)
* ``SHA256SUMS.txt``                SHA-256 of the release assets

Usage::

    python port/scripts/package_release.py [--build DIR] [--dist DIR] [--skip-zip]
"""
import argparse
import hashlib
import json
import os
import shutil
import sys
import time
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
PROJ = os.path.dirname(PORT)
sys.path.insert(0, HERE)

DEFAULT_BUILD = os.path.join(PROJ, "build", "opencode-win7")
DEFAULT_DIST = os.path.join(PROJ, "dist")
APP_NAME = "OpenCode-2.7.0-Win7-x64"
RUNTIME_DIR_NAME = "运行库"
RUNTIME_ZIP_NAME = "Win7-Runtime-Pack.zip"
DEFAULT_INSTALL_ROOT = r"C:\OpenCode"
ZIP_DATE = (2026, 12, 31, 0, 0, 0)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def zip_tree(src_dir, zip_path, arc_root):
    """Create a deterministic .zip of src_dir placed under arc_root/."""
    files = []
    for d, _, fs in os.walk(src_dir):
        for f in fs:
            full = os.path.join(d, f)
            rel = os.path.relpath(full, src_dir).replace("\\", "/")
            files.append((full, rel))
    files.sort(key=lambda x: x[1])
    total = sum(os.path.getsize(f) for f, _ in files)
    print("zipping %s (%d files, %.1f MB) -> %s" % (os.path.basename(src_dir), len(files),
                                                    total / 1048576.0, os.path.basename(zip_path)))
    t0 = time.time()
    done = 0
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED, allowZip64=True, compresslevel=6) as z:
        for full, rel in files:
            info = zipfile.ZipInfo(arc_root + "/" + rel, date_time=ZIP_DATE)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            with open(full, "rb") as f, z.open(info, "w") as w:
                while True:
                    chunk = f.read(1 << 20)
                    if not chunk:
                        break
                    w.write(chunk)
                    done += len(chunk)
            print("\r  %5.1f%%  %s" % (done * 100.0 / max(total, 1), rel[:60]), end="")
    print("\r  done in %.1fs, %.1f MB" % (time.time() - t0, os.path.getsize(zip_path) / 1048576.0))


def write_checksums(path, entries):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for name, digest in entries:
            f.write("%s  %s\n" % (digest, name))


def main(argv=None):
    ap = argparse.ArgumentParser(description="Package OpenCode 2.7.0 Win7 port release assets")
    ap.add_argument("--build", default=DEFAULT_BUILD, help="build output directory")
    ap.add_argument("--dist", default=DEFAULT_DIST, help="dist directory")
    ap.add_argument("--name", default=APP_NAME, help="release asset base name")
    ap.add_argument("--install-root", default=DEFAULT_INSTALL_ROOT,
                    help=r'value written to install.json "root" (default: C:\OpenCode)')
    ap.add_argument("--skip-zip", action="store_true", help="prepare the folder only, do not create zips")
    args = ap.parse_args(argv)

    build = os.path.abspath(args.build)
    dist = os.path.abspath(args.dist)
    if not os.path.isfile(os.path.join(build, "opencode-cli.exe")):
        sys.exit("error: %s is not a build output (run build.py first)" % build)

    import win7check
    if win7check.main([build]):
        sys.exit("error: win7check reported problems in the build output")

    os.makedirs(dist, exist_ok=True)
    appdir = os.path.join(dist, args.name)
    if os.path.exists(appdir):
        shutil.rmtree(appdir)
    shutil.copytree(build, appdir)

    # install.json: replace the build-machine path with the documented install path.
    inst = os.path.join(appdir, "install.json")
    if os.path.isfile(inst):
        meta = json.load(open(inst, "r", encoding="utf-8"))
        meta["root"] = args.install_root
        with open(inst, "w", encoding="utf-8", newline="") as f:
            json.dump(meta, f, separators=(",", ":"))
        print("install.json root ->", args.install_root)

    readme = os.path.join(PROJ, "README-Win7.md")
    if os.path.isfile(readme):
        shutil.copy2(readme, os.path.join(dist, "README-Win7.md"))

    if args.skip_zip:
        print("prepared", appdir)
        return 0

    app_zip = os.path.join(dist, args.name + ".zip")
    zip_tree(appdir, app_zip, args.name)

    assets = [(os.path.basename(app_zip), sha256_file(app_zip))]

    runtime = os.path.join(dist, RUNTIME_DIR_NAME)
    if os.path.isdir(runtime):
        # refresh the runtime pack's own checksum list (all files except itself)
        rt_entries = []
        for d, _, fs in os.walk(runtime):
            for f in sorted(fs):
                if f == "SHA256SUMS.txt":
                    continue
                full = os.path.join(d, f)
                rt_entries.append((f, sha256_file(full)))
        rt_entries.sort(key=lambda x: x[0].lower())
        with open(os.path.join(runtime, "SHA256SUMS.txt"), "w", encoding="utf-8", newline="\n") as fh:
            for n, d in rt_entries:
                fh.write("%s *%s\n" % (d, n))
        rt_zip = os.path.join(dist, RUNTIME_ZIP_NAME)
        zip_tree(runtime, rt_zip, "Win7-Runtime-Pack")
        assets.append((RUNTIME_ZIP_NAME, sha256_file(rt_zip)))

    write_checksums(os.path.join(dist, "SHA256SUMS.txt"), assets)
    print("release assets:")
    for n, d in assets:
        print("  %s  %s" % (d, n))
    print("wrote", os.path.join(dist, "SHA256SUMS.txt"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
