import pathlib,struct,hashlib
p=pathlib.Path("prebuilt-librosco/librosco.dll"); b=p.read_bytes()
u16=lambda i:struct.unpack_from("<H",b,i)[0]
u32=lambda i:struct.unpack_from("<I",b,i)[0]
pe=u32(0x3c); opt=pe+24; assert u16(pe+4)==0x14c
sec=[]
for j in range(u16(pe+6)):
 i=opt+u16(pe+20)+40*j
 sec.append((u32(i+12),max(u32(i+8),u32(i+16)),u32(i+20)))
def off(r):
 for v,n,a in sec:
  if v<=r<v+n:return a+r-v
 raise ValueError(r)
e=off(u32(opt+96)); names=off(u32(e+32)); ords=off(u32(e+36)); base=u32(e+16)
exports={}
for j in range(u32(e+24)):
 i=off(u32(names+j*4)); exports[b[i:b.index(b"\0",i)].decode()]=base+u16(ords+2*j)
defs={s.split()[0]:int(s.split()[1][1:]) for s in pathlib.Path("librosco-x64/mems_manager_x64.def").read_text().splitlines() if s.strip().startswith("mems_")}
assert len(exports)==22 and all(defs.get(n)==v for n,v in exports.items())
print("ORIGINAL_SHA256",hashlib.sha256(b).hexdigest())
print("ORIGINAL_EXPORTS",len(exports),"MISSING",sorted(set(exports)-set(defs)),"ORDINALS_MATCH",len(exports),"ADDITIVE",sorted(set(defs)-set(exports)))
