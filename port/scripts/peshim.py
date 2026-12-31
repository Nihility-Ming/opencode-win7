"""Retarget Win8/Win10-only imports of a PE file to win7compat.dll.

For each import descriptor:
  * API-set DLLs that do not exist on Win7 (api-ms-win-core-synch-l1-2-0, ...)
    and bcryptprimitives.dll  -> whole descriptor renamed to win7compat.dll
    (bcryptprimitives exists on Win7 but lacks ProcessPrng).
  * KERNEL32/USER32 descriptors that contain Win8+ functions -> those import
    names are rewritten in place to "w7k_<n>" style aliases are NOT possible
    without growing the table, so instead the descriptor is split: we add a
    new section containing a fresh import directory where the Win10-only
    thunks move to a win7compat.dll descriptor.

The rewrite keeps every original IAT slot address, so code that references
the IAT is untouched; only the loader's view (descriptor -> name / INT) moves.

Usage: python peshim.py <in.exe|dll|node> [<out>]   (in-place if no out)
"""
import os
import struct
import sys

import pefile

SHIM = b"win7compat.dll"

WHOLE_DLL = {
    "api-ms-win-core-synch-l1-2-0.dll",
    "api-ms-win-core-handle-l1-1-0.dll",
    "api-ms-win-core-path-l1-1-0.dll",
    "api-ms-win-core-com-l1-1-0.dll",
    "api-ms-win-core-winrt-l1-1-0.dll",
    "api-ms-win-core-winrt-error-l1-1-0.dll",
    "api-ms-win-core-winrt-string-l1-1-0.dll",
    "api-ms-win-shcore-scaling-l1-1-1.dll",
    "bcryptprimitives.dll",
    "combase.dll",  # Win8+; Win7 has no combase.dll at all
}
# Functions the shim implements that live in DLLs which otherwise exist on Win7.
SPLIT_FUNCS = {
    "kernel32.dll": {
        "GetSystemTimePreciseAsFileTime", "DiscardVirtualMemory", "PrefetchVirtualMemory",
        "GetCurrentPackageFullName", "GetPackageFamilyName", "GetProcessInformation",
        "SetProcessInformation", "SetThreadInformation", "GetProcessMitigationPolicy",
        "SetProcessMitigationPolicy", "CreateFile2", "WaitOnAddress", "WakeByAddressAll",
        "WakeByAddressSingle",
        # opencode 2.7.0 additions
        "GetCurrentThreadStackLimits", "SetThreadDescription", "GetThreadDescription",
        "CreatePseudoConsole", "ResizePseudoConsole", "ClosePseudoConsole",
    },
    "user32.dll": {"GetDpiForWindow", "SetThreadDpiAwarenessContext",
                   "AdjustWindowRectExForDpi", "GetSystemMetricsForDpi"},
    "ntdll.dll": {"RtlWaitOnAddress", "RtlWakeAddressAll", "RtlWakeAddressSingle",
                  "RtlAddGrowableFunctionTable", "RtlGrowFunctionTable", "RtlDeleteGrowableFunctionTable"},
    "powrprof.dll": {"PowerRegisterSuspendResumeNotification"},
}


def align(v, a):
    return (v + a - 1) & ~(a - 1)


def patch(path, out=None):
    out = out or path
    pe = pefile.PE(path)
    is64 = pe.OPTIONAL_HEADER.Magic == 0x20B
    tsz = 8 if is64 else 4
    ord_flag = 0x8000000000000000 if is64 else 0x80000000

    if not hasattr(pe, "DIRECTORY_ENTRY_IMPORT"):
        return False

    descs = []   # (dll_name_bytes, [(thunk_value_or_name, iat_rva)])
    changed = False
    for e in pe.DIRECTORY_ENTRY_IMPORT:
        dll = e.dll.decode().lower()
        items = []
        for imp in e.imports:
            items.append((imp.name, imp.ordinal, imp.import_by_ordinal, imp.address - pe.OPTIONAL_HEADER.ImageBase))
        if dll in WHOLE_DLL:
            descs.append((SHIM, items))
            changed = True
            continue
        split = SPLIT_FUNCS.get(dll)
        if split and any(n and n.decode() in split for n, *_ in items):
            keep = [it for it in items if not (it[0] and it[0].decode() in split)]
            move = [it for it in items if it[0] and it[0].decode() in split]
            # Each IAT range must stay contiguous per descriptor: we emit one
            # descriptor per contiguous run so original IAT slots are reused.
            descs.append((e.dll, keep))
            descs.append((SHIM, move))
            changed = True
            continue
        descs.append((e.dll, items))

    if not changed:
        return False

    # Split every descriptor into runs of consecutive IAT slots (loader writes
    # FirstThunk[i] sequentially, so a descriptor's slots must be contiguous).
    runs = []
    for name, items in descs:
        items = sorted(items, key=lambda x: x[3])
        cur = []
        for it in items:
            if cur and it[3] != cur[-1][3] + tsz:
                runs.append((name, cur)); cur = []
            cur.append(it)
        if cur:
            runs.append((name, cur))

    # ---- build the new .w7imp section -------------------------------------
    sec_align = pe.OPTIONAL_HEADER.SectionAlignment
    file_align = pe.OPTIONAL_HEADER.FileAlignment
    last = pe.sections[-1]
    new_rva = align(last.VirtualAddress + max(last.Misc_VirtualSize, last.SizeOfRawData), sec_align)

    blob = bytearray()
    desc_size = 20 * (len(runs) + 1)
    blob += b"\0" * desc_size
    name_rvas = {}
    hint_rvas = {}

    def add(b, al=2):
        nonlocal blob
        while len(blob) % al:
            blob += b"\0"
        off = len(blob)
        blob += b
        return new_rva + off

    for name, _ in runs:
        if name not in name_rvas:
            name_rvas[name] = add(name + b"\0")
    for _, items in runs:
        for n, o, byord, _ in items:
            if not byord and n not in hint_rvas:
                hint_rvas[n] = add(struct.pack("<H", 0) + n + b"\0")

    int_rvas = []
    for _, items in runs:
        while len(blob) % tsz:
            blob += b"\0"
        start = new_rva + len(blob)
        for n, o, byord, _ in items:
            val = (ord_flag | o) if byord else hint_rvas[n]
            blob += struct.pack("<Q" if is64 else "<I", val)
        blob += b"\0" * tsz
        int_rvas.append(start)

    for i, (name, items) in enumerate(runs):
        struct.pack_into("<IIIII", blob, 20 * i, int_rvas[i], 0, 0, name_rvas[name], items[0][3])

    raw_size = align(len(blob), file_align)
    blob += b"\0" * (raw_size - len(blob))

    # ---- rewrite IAT slots so they hold INT values pre-binding --------------
    data = bytearray(pe.__data__)
    for (name, items), int_rva in zip(runs, int_rvas):
        for k, (n, o, byord, iat_rva) in enumerate(items):
            val = (ord_flag | o) if byord else hint_rvas[n]
            off = pe.get_offset_from_rva(iat_rva)
            struct.pack_into("<Q" if is64 else "<I", data, off, val)

    # ---- append section header --------------------------------------------
    nt_off = pe.DOS_HEADER.e_lfanew
    fh_off = nt_off + 4
    opt_off = fh_off + 20
    sec_tbl = opt_off + pe.FILE_HEADER.SizeOfOptionalHeader
    nsec = pe.FILE_HEADER.NumberOfSections
    hdr_off = sec_tbl + 40 * nsec
    first_raw = min(s.PointerToRawData for s in pe.sections if s.PointerToRawData)
    if hdr_off + 40 > first_raw:
        raise RuntimeError("no room for a new section header")
    if any(data[hdr_off:hdr_off + 40]):
        raise RuntimeError("section header slot not empty")

    # Place raw data at end of file (after any overlay/cert we keep order: we
    # strip the Authenticode signature because it is invalid after patching).
    sec_dir = pe.OPTIONAL_HEADER.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_SECURITY"]]
    end_of_image_data = max(s.PointerToRawData + s.SizeOfRawData for s in pe.sections)
    overlay = bytes(data[end_of_image_data:])
    if sec_dir.VirtualAddress and sec_dir.Size:
        cert_start = sec_dir.VirtualAddress
        overlay = bytes(data[end_of_image_data:cert_start]) if cert_start >= end_of_image_data else b""
        sec_dir_off = sec_dir.get_file_offset()
        struct.pack_into("<II", data, sec_dir_off, 0, 0)
    data = data[:end_of_image_data]
    raw_ptr = align(len(data), file_align)
    data += b"\0" * (raw_ptr - len(data))
    data += blob
    tail = overlay

    struct.pack_into("<8sIIIIIIHHI", data, hdr_off, b".w7imp\0\0", len(blob), new_rva, raw_size, raw_ptr,
                     0, 0, 0, 0, 0xC0000040)  # INITIALIZED_DATA | READ | WRITE
    struct.pack_into("<H", data, fh_off + 2, nsec + 1)
    size_of_image = align(new_rva + len(blob), sec_align)
    pe_opt = pe.OPTIONAL_HEADER
    struct.pack_into("<I", data, pe_opt.get_field_absolute_offset("SizeOfImage"), size_of_image)

    imp_dir = pe_opt.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]]
    struct.pack_into("<II", data, imp_dir.get_file_offset(), new_rva, desc_size)
    # Bound imports would be stale; clear them.
    bnd = pe_opt.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_BOUND_IMPORT"]]
    struct.pack_into("<II", data, bnd.get_file_offset(), 0, 0)
    # Checksum is not verified for user-mode images; zero it.
    struct.pack_into("<I", data, pe_opt.get_field_absolute_offset("CheckSum"), 0)

    data += tail
    tmp = out + ".w7tmp"
    with open(tmp, "wb") as f:
        f.write(data)
    pe.close()
    os.replace(tmp, out)
    # validate
    chk = pefile.PE(out)
    dlls = [e.dll.decode() for e in chk.DIRECTORY_ENTRY_IMPORT]
    chk.close()
    return dlls


if __name__ == "__main__":
    r = patch(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else None)
    print("patched" if r else "unchanged", sys.argv[1], r if r else "")
