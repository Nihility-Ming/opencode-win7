"""Win7 compatibility post-patch for opencode-cli.exe (bun RNG resolvers).

Background: bun's compiled exe resolves a system RNG at startup (and again from the
TLS callback of the main thread):
  * GetModuleHandleW("bcryptprimitives.dll") -> GetProcAddress("ProcessPrng")
  * LoadLibraryExW("bcryptprimitives.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) -> "ProcessPrng"
  * LoadLibraryExW("bcrypt.dll", NULL, 0x800) -> "BCryptGenRandom"
On Windows 7 bcryptprimitives.dll does not exist (ProcessPrng is Win10+), and bcrypt.dll's
lazy init blocks on a threadpool wait that can never complete while the loader lock is
held -> the process deadlocks inside the TLS callback.  advapi32!SystemFunction036
(RtlGenRandom) is no help either: on Win7 it too ends up in bcrypt.dll.

Fix (this script, run on the peshim'ed exe):
  1. Rename the wide DLL name strings "bcryptprimitives.dll" (0x68c11f8) and
     "bcryptprimitives" (0x68c02f8) in .rdata to "win7compat.dll" / "win7compat".
     All three loaders then find the already-loaded win7compat.dll (which exports a
     self-contained xoshiro256** ProcessPrng that never touches bcrypt/threadpool).
  2. Retarget the 5 RIP-relative leas of the first resolver from
     "bcryptprimitives.dll"+"ProcessPrng" / "bcrypt.dll"+"BCryptGenRandom"
     to "win7compat.dll"+"ProcessPrng".
"""
import sys, struct, os, time
import pefile

DLL_WIDE_RVA = 0x68c11f8      # wide "bcryptprimitives.dll" (longest; also used by 2 other loaders)
DLL_BARE_RVA = 0x68c02f8      # wide "bcryptprimitives" (no extension; used via LoadLibraryW)
PROC_ASCII_RVA = 0x68622b0    # ascii "ProcessPrng"

PATCHES = [
    # (insn_rva, orig_modrm, target_kind)
    (0x3aaa, 0x0d, "wide"),   # lea rcx, [rip+disp] -> DLL name (GetModuleHandleW)
    (0x3abc, 0x0d, "wide"),   # lea rcx, [rip+disp] -> DLL name (LoadLibraryExW)
    (0x3ad6, 0x15, "ascii"),  # lea rdx, [rip+disp] -> proc name
    (0x3af2, 0x0d, "wide"),   # fallback: LoadLibraryExW
    (0x3b0c, 0x15, "ascii"),  # fallback: GetProcAddress
]


def main(path):
    raw = open(path, "rb").read()
    pe = pefile.PE(data=raw, fast_load=True)
    data = bytearray(raw)

    def off(rva):
        return pe.get_offset_from_rva(rva)

    # 1. rename the bcryptprimitives wide strings
    old_wide = "bcryptprimitives.dll".encode("utf-16le") + b"\0\0"
    o = off(DLL_WIDE_RVA)
    new_wide = "win7compat.dll".encode("utf-16le") + b"\0\0"
    already_wide = data[o:o + len(old_wide)] == new_wide + b"\0" * (len(old_wide) - len(new_wide))
    if not already_wide and data[o:o + len(old_wide)] != old_wide:
        raise SystemExit("unexpected bytes at bcryptprimitives wide string: %s" % data[o:o + 44].hex())
    data[o:o + len(old_wide)] = new_wide + b"\0" * (len(old_wide) - len(new_wide))
    print("renamed wide dll string -> win7compat.dll")

    old_bare = "bcryptprimitives".encode("utf-16le") + b"\0\0"
    o = off(DLL_BARE_RVA)
    new_bare = "win7compat".encode("utf-16le") + b"\0\0"
    already_bare = data[o:o + len(old_bare)] == new_bare + b"\0" * (len(old_bare) - len(new_bare))
    if not already_bare and data[o:o + len(old_bare)] != old_bare:
        raise SystemExit("unexpected bytes at bcryptprimitives bare string: %s" % data[o:o + 34].hex())
    data[o:o + len(old_bare)] = new_bare + b"\0" * (len(old_bare) - len(new_bare))
    print("renamed wide bare dll string -> win7compat")

    # 2. retarget the resolver's leas
    for ins, modrm, kind in PATCHES:
        o = off(ins)
        if data[o:o + 3] != bytes([0x48, 0x8d, modrm]):
            raise SystemExit("unexpected bytes at %x: %s" % (ins, data[o:o + 7].hex()))
        tgt = DLL_WIDE_RVA if kind == "wide" else PROC_ASCII_RVA
        disp = tgt - (ins + 7)
        data[o + 3:o + 7] = struct.pack("<i", disp)
        print("patched %x -> %x" % (ins, tgt))

    # 3. point the WS2_32 delay-load descriptor at win7compat.dll
    #    (Win7's ws2_32.dll lacks GetHostNameW; win7compat re-exports the other 16
    #     ws2 functions as thin forwarders and implements GetHostNameW itself)
    pe_fi = pefile.PE(data=raw)
    compat_rva = None
    for entry in pe_fi.DIRECTORY_ENTRY_IMPORT:
        if entry.dll and entry.dll.lower() == b"win7compat.dll":
            compat_rva = entry.struct.Name
            break
    if compat_rva is None:
        raise SystemExit("win7compat.dll import descriptor not found (peshim step missing?)")
    pe_fi.close()
    DELAY_DESC_RVA = 0x68f6ad8
    o = off(DELAY_DESC_RVA)
    cur = struct.unpack_from("<I", data, o + 4)[0]
    if cur == 0x68f7544:            # ascii "WS2_32.dll"
        struct.pack_into("<I", data, o + 4, compat_rva)
        print("retargeted WS2_32 delay descriptor -> win7compat.dll @%x" % compat_rva)
    elif cur == compat_rva:
        print("WS2_32 delay descriptor already -> win7compat.dll")
    else:
        raise SystemExit("unexpected delay descriptor szName: %x" % cur)

    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(data)
    for attempt in range(15):
        try:
            os.replace(tmp, path)
            break
        except PermissionError:
            if attempt == 14:
                raise
            time.sleep(1.0)
    print("w7patch ok")


if __name__ == "__main__":
    import os as _os
    _proj = _os.path.dirname(_os.path.dirname(_os.path.dirname(_os.path.abspath(__file__))))
    main(sys.argv[1] if len(sys.argv) > 1 else _os.path.join(_proj, "build", "opencode-win7", "opencode-cli.exe"))
