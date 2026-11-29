import pathlib,struct,hashlib
root=pathlib.Path(__file__).parent
b=(root/'reference/rosco-45-x86.dll').read_bytes()
u16=lambda i:struct.unpack_from('<H',b,i)[0]
u32=lambda i:struct.unpack_from('<I',b,i)[0]
pe=u32(60); op=pe+24; assert u16(pe+4)==0x14c
sec=[]
for j in range(u16(pe+6)):
 i=op+u16(pe+20)+40*j
 sec.append((u32(i+12),max(u32(i+8),u32(i+16)),u32(i+20)))
def off(r):
 for v,n,a in sec:
  if v<=r<v+n:return a+r-v
 raise ValueError(r)
e=off(u32(op+96)); names=off(u32(e+32))
exports=set()
for j in range(u32(e+24)):
 i=off(u32(names+j*4)); exports.add(b[i:b.index(b'\0',i)].decode())
r43={x.strip() for x in (root/'reference/rosco-43-exports.def').read_text().splitlines() if x.strip().startswith(('mems_','temperature_'))}
ours={x.split()[0] for x in pathlib.Path('librosco-x64/mems_manager_x64.def').read_text().splitlines() if x.strip().startswith(('mems_','temperature_'))}
assert len(exports)==45 and len(r43)==43 and len(ours)==54
assert exports<=ours and r43<=ours
print('ROSCO45',hashlib.sha256(b).hexdigest(),'MISSING',sorted(exports-ours))
print('ROSCO43_DECLARED','MISSING',sorted(r43-ours))
print('ROSCO_NATIVE_TOTAL',len(ours))
