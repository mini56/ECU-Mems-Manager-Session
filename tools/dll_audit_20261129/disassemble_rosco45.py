import pathlib,struct,subprocess,hashlib
p=pathlib.Path(__file__).parent/'reference/rosco-45-x86.dll'; b=p.read_bytes()
u16=lambda i:struct.unpack_from('<H',b,i)[0]
u32=lambda i:struct.unpack_from('<I',b,i)[0]
pe=u32(60); op=pe+24; assert u16(pe+4)==0x14c
base=u32(op+28); sec=[]
for j in range(u16(pe+6)):
 i=op+u16(pe+20)+40*j
 sec.append((u32(i+12),max(u32(i+8),u32(i+16)),u32(i+20)))
def off(r):
 for v,n,a in sec:
  if v<=r<v+n:return a+r-v
 raise ValueError(r)
e=off(u32(op+96)); names=off(u32(e+32)); ords=off(u32(e+36)); funcs=off(u32(e+28))
exports={}
for j in range(u32(e+24)):
 i=off(u32(names+j*4)); exports[b[i:b.index(b'\0',i)].decode()]=base+u32(funcs+4*u16(ords+2*j))
ours={s.split()[0] for s in pathlib.Path('librosco-x64/mems_manager_x64.def').read_text().splitlines() if s.strip() and s.strip()!='EXPORTS' and not s.startswith('LIBRARY')}
print('REFERENCE SHA256',hashlib.sha256(b).hexdigest(),'EXPORTS',len(exports),'MISSING',sorted(set(exports)-ours))
ordered=sorted(set(exports.values()))
for n,addr in sorted(exports.items()):
 if n in ours and n not in ['mems_reset_ECU','mems_read','mems_init_link']:continue
 end=min([v for v in ordered if v>addr]+[addr+400])
 print('FUNCTION',n,hex(addr),hex(end),flush=True)
 print(subprocess.check_output(['objdump','-d','-Mintel','--start-address='+hex(addr),'--stop-address='+hex(end),str(p)],text=True),flush=True)
