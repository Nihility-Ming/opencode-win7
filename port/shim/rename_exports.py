"""Rename w7_XXX exports of a PE DLL to XXX in-place (same-length-or-shorter names).
Rebuilds the export name table into a new section-free location by reusing the
existing string space: new names are always shorter (prefix removed)."""
import sys, pefile
src, dst = sys.argv[1], sys.argv[2]
pe = pefile.PE(src)
exp = pe.DIRECTORY_ENTRY_EXPORT
names = []
for s in exp.symbols:
    if s.name and s.name.startswith(b"w7_"):
        names.append((s, s.name[3:]))
data = bytearray(pe.__data__)
for s, new in names:
    off = pe.get_offset_from_rva(s.name_offset if hasattr(s, "name_offset") else 0) if False else None
# pefile exposes name RVA via the address of names table
d = exp.struct
num = d.NumberOfNames
names_rva = d.AddressOfNames
ord_rva = d.AddressOfNameOrdinals
entries = []
for i in range(num):
    nrva = pe.get_dword_at_rva(names_rva + 4 * i)
    ordv = pe.get_word_at_rva(ord_rva + 2 * i)
    name = pe.get_string_at_rva(nrva)
    entries.append([name, ordv, nrva])
# rewrite each string in place (shorter) and pad with zeros
for e in entries:
    if e[0].startswith(b"w7_"):
        new = e[0][3:]
        off = pe.get_offset_from_rva(e[2])
        data[off:off + len(e[0]) + 1] = new + b"\0" * (len(e[0]) - len(new) + 1)
        e[0] = new
# names table must be sorted lexicographically (binary search by loader)
entries.sort(key=lambda x: x[0])
nt_off = pe.get_offset_from_rva(names_rva)
ot_off = pe.get_offset_from_rva(ord_rva)
for i, (name, ordv, nrva) in enumerate(entries):
    data[nt_off + 4 * i: nt_off + 4 * i + 4] = nrva.to_bytes(4, "little")
    data[ot_off + 2 * i: ot_off + 2 * i + 2] = ordv.to_bytes(2, "little")
open(dst, "wb").write(data)
chk = pefile.PE(dst)
print("exports:", len(chk.DIRECTORY_ENTRY_EXPORT.symbols), sorted(s.name.decode() for s in chk.DIRECTORY_ENTRY_EXPORT.symbols if s.name)[:8])
