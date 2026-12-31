"""Download the official OpenCode Desktop 2.7.0 installer and extract it.

The Windows 7 port is built from the *official, unmodified* OpenCode Desktop
2.7.0 Windows x64 installer.  This script downloads that installer from the
upstream GitHub release, verifies its SHA-256, then runs the installer's
silent/portable mode (``--dir <path> --log <file>``) to unpack the app into
``_work/app270``.

Usage::

    python port/scripts/fetch_upstream.py [--dest DIR] [--installer PATH] [--force]

The installer must run on 64-bit Windows.  If you already ran the installer
manually, just point ``--installer`` at it (or use ``--skip-run`` when the
destination is already populated).
"""
import argparse
import hashlib
import os
import subprocess
import sys
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
PROJ = os.path.dirname(PORT)

VERSION = "2.7.0"
ASSET = "opencode-desktop-win-x64.exe"
URL = "https://github.com/anomalyco/opencode/releases/download/v%s/%s" % (VERSION, ASSET)
SHA256 = "ba880e36b44b92181ad9f9fcc6a0d6e0899c2f28fe4d5dcaad211f692cee22a6"
SIZE = 170144136

DEFAULT_DEST = os.path.join(PROJ, "_work", "app270")
DEFAULT_INSTALLER = os.path.join(PROJ, "原安装包", ASSET)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def download(url, dest):
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    part = dest + ".part"
    print("downloading %s" % url)
    req = urllib.request.Request(url, headers={"User-Agent": "opencode-win7-build/1.0"})
    with urllib.request.urlopen(req, timeout=60) as r, open(part, "wb") as f:
        total = int(r.headers.get("Content-Length") or 0)
        done = 0
        t0 = time.time()
        while True:
            chunk = r.read(1 << 20)
            if not chunk:
                break
            f.write(chunk)
            done += len(chunk)
            if total:
                print("\r  %5.1f%%  %d / %d MB" % (done * 100.0 / total, done >> 20, total >> 20), end="")
        print("\r  %d MB in %.1fs" % (done >> 20, time.time() - t0))
    os.replace(part, dest)


def main(argv=None):
    ap = argparse.ArgumentParser(description="Download + extract the official OpenCode Desktop 2.7.0 installer")
    ap.add_argument("--dest", default=DEFAULT_DEST, help="target app directory (default: _work/app270)")
    ap.add_argument("--installer", default=DEFAULT_INSTALLER,
                    help="path of the official installer (downloaded when missing)")
    ap.add_argument("--force", action="store_true", help="re-download the installer even if it exists")
    ap.add_argument("--skip-run", action="store_true", help="only download, do not run the installer")
    args = ap.parse_args(argv)

    installer = os.path.abspath(args.installer)
    dest = os.path.abspath(args.dest)

    if args.force or not os.path.isfile(installer):
        download(URL, installer)

    digest = sha256_file(installer)
    if digest.lower() != SHA256:
        sys.exit("error: SHA-256 mismatch for %s\n  expected %s\n  got      %s"
                 % (installer, SHA256, digest))
    print("installer ok: %s (%d bytes)" % (installer, os.path.getsize(installer)))

    if args.skip_run:
        return 0
    if os.name != "nt":
        sys.exit("The OpenCode installer is a Windows executable; run this step on 64-bit Windows "
                 "(or copy an already-extracted app directory to %s and use --skip-run)." % dest)

    os.makedirs(os.path.dirname(dest), exist_ok=True)
    log = os.path.join(PROJ, "_work", "install.log")
    os.makedirs(os.path.dirname(log), exist_ok=True)
    print("running installer ->", dest)
    rc = subprocess.run([installer, "--dir", dest, "--log", log]).returncode
    if rc != 0:
        sys.exit("error: installer exited with code %d (see %s)" % (rc, log))
    if not os.path.isfile(os.path.join(dest, "opencode-cli.exe")):
        sys.exit("error: installation finished but %s\\opencode-cli.exe is missing" % dest)
    print("extracted app ok ->", dest)
    return 0


if __name__ == "__main__":
    sys.exit(main())
