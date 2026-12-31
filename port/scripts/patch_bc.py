import pefile, os
import sys
_DEFAULT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                        "build", "opencode-win7", "opencode-desktop.dll")
P=sys.argv[1] if len(sys.argv)>1 else _DEFAULT
pe=pefile.PE(P, fast_load=True)
f=open(P,"r+b")
o=pe.get_offset_from_rva(0x92c94b0)
f.seek(o); f.write("win7compat".encode("utf-16le")+b"\0\0"+b"\0"*8)
o=pe.get_offset_from_rva(0x92db388)
f.seek(o); f.write(b"win7compat\0"+b"\0"*4)
f.close()
raw=open(P,"rb").read()
print("wide ok:", "win7compat".encode("utf-16le") in raw[pe.get_offset_from_rva(0x92c94b0):pe.get_offset_from_rva(0x92c94b0)+30])
print("ascii ok:", raw[pe.get_offset_from_rva(0x92db388):pe.get_offset_from_rva(0x92db388)+12])

