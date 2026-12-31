import sys, struct, pefile
TARGETS = {b"powrprof.dll", b"comctl32.dll", b"uiautomationcore.dll"}
path = sys.argv[1]
pe = pefile.PE(path)
compat = None
for e in pe.DIRECTORY_ENTRY_IMPORT:
    if e.dll and e.dll.lower() == b"win7compat.dll":
        compat = e.struct.Name; break
print("win7compat name RVA = %x" % compat)
pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT"]])
dd = pe.OPTIONAL_HEADER.DATA_DIRECTORY[13]
f = open(path, "r+b")
n = 0
for e in pe.DIRECTORY_ENTRY_DELAY_IMPORT:
    dll = e.dll.lower()
    if dll in TARGETS:
        for i in range(dd.Size // 32):
            drva = dd.VirtualAddress + i * 32
            if pe.get_dword_at_rva(drva + 4) == e.struct.szName:
                off = pe.get_offset_from_rva(drva + 4)
                f.seek(off); f.write(struct.pack("<I", compat)); f.flush()
                n += 1; print("retargeted", dll.decode(), "desc@%x" % drva); break
f.close()
pe.close()
pe2 = pefile.PE(path, fast_load=True)
pe2.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT"]])
for e in pe2.DIRECTORY_ENTRY_DELAY_IMPORT:
    if e.dll.lower() == b"win7compat.dll":
        print("verify: -> win7compat.dll", len(e.imports), [i.name.decode() for i in e.imports][:4])
print("patched", n)
