"""Inspect PE bytes and verify the historic name/ordinal contract."""
import hashlib,pathlib,struct,sys
p=pathlib.Path(sys.argv[1]); b=p.read_bytes()
u16=lambda i:struct.unpack_from("<H",b,i)[0]
u32=lambda i:struct.unpack_from("<I",b,i)[0]
assert b[:2]==b"MZ"
pe=u32(0x3c); assert b[pe:pe+4]==b"PE\0\0"
opt=pe+24
assert u16(pe+4)==0x8664 and u16(opt)==0x20b
sections=[]
for j in range(u16(pe+6)):
    i=opt+u16(pe+20)+40*j
    sections.append((u32(i+12),max(u32(i+8),u32(i+16)),u32(i+20)))
def off(rva):
    for va,n,raw in sections:
        if va<=rva<va+n:return raw+rva-va
    raise ValueError(rva)
e=off(u32(opt+112)); names=off(u32(e+32)); ords=off(u32(e+36)); base=u32(e+16)
exports={}
for j in range(u32(e+24)):
    pos=off(u32(names+4*j))
    exports[b[pos:b.index(b"\0",pos)].decode("ascii")]=base+u16(ords+2*j)
expected={s.split()[0]:int(s.split()[1][1:]) for s in pathlib.Path("librosco-x64/mems_manager_x64.def").read_text().splitlines() if s.strip().startswith(("mems_", "temperature_"))}
assert len(exports)==54 and exports==expected, (exports,expected)
print("AUDIT_NATIVE_PE32PLUS_AMD64_OK")
print("AUDIT_NATIVE_SIZE",len(b))
print("AUDIT_NATIVE_SHA256",hashlib.sha256(b).hexdigest())
print("AUDIT_NATIVE_EXPORTS",len(exports),exports)
