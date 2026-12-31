#!/usr/bin/env python3
"""Exercise the actual A32 PL310 routine with a deliberately small MMIO/CPU model.
Not a CPU emulator for general use or a model of timing/errata. Unsupported
instructions abort instead of being silently ignored. Only this routine runs.
"""
import argparse
import struct
import unittest
from pathlib import Path

BASE=0x80000000
PL310=0x3e000000
WAY=0x7fc
SYNC=0x730
DUMMY=0x740

def require(ok,message):
    if not ok: raise AssertionError(message)

def ror(v,n):
    return ((v>>n)|(v<<(32-n)))&0xffffffff if n else v

def read_word(data,off):
    require(0<=off<=len(data)-4 and off%4==0,'bad instruction/literal address')
    return struct.unpack_from('<I',data,off)[0]

class MockPL310:
    def __init__(self,ways=8,revision=8,part=3,enabled=True,pre=(0,),busy=(0,),sync=(0,)):
        self.mask=(1<<ways)-1
        self.reg={0:(part<<6)|revision,0x100:int(enabled),0x104:int(ways==16)<<16}
        self.pre=list(pre);self.busy=list(busy);self.sync=list(sync)
        self.events=[];self.writes=[];self.started=False
    def read(self,off):
        if off==WAY:
            seq=self.busy if self.started else self.pre
            value=seq.pop(0) if len(seq)>1 else seq[0]
        elif off==SYNC:
            value=self.sync.pop(0) if len(self.sync)>1 else self.sync[0]
        else:
            require(off in self.reg,f'unexpected MMIO read {off:#x}')
            value=self.reg[off]
        self.events.append(('read',off,value));return value
    def write(self,off,val):
        require(off in (WAY,SYNC,DUMMY),f'unexpected MMIO write {off:#x}')
        self.writes.append((off,val));self.events.append(('write',off,val))
        if off==WAY:
            require(val==self.mask,'wrong active-way write mask');self.started=True
        else: require(val==0,'cache sync value should be zero')

# Only ARM instructions in the audited function are supported; push/pop and
# barriers are explicit. Literal loads read the actual compiled image.
def execute(raw,entry,mmio,short_budget=False):
    r=[0]*16; r[14]=0x12345678; r[15]=entry
    stack=None; z=False
    for _ in range(2500):
        pc=r[15]; ins=read_word(raw,pc-BASE);r[15]=pc+4
        # Architectural barrier and WFI encodings, the latter means fail-stop.
        if ins==0xf57ff04f: mmio.events.append(('dsb',));continue
        cond=ins>>28
        if cond==0 and not z or cond==1 and z:continue
        require(cond in (0,1,14),f'unsupported condition at {pc:#x}')
        if ins==0xe320f003:return 'hold'
        if ins in (0xe92d400f,0xe92d4007):
            require(stack is None,'nested push');stack={i:r[i] for i in range(15) if ins&(1<<i)};continue
        if ins in (0xe8bd800f,0xe8bd8007):
            require(stack is not None,'pop without push')
            for i,v in stack.items():r[i]=v
            return 'return'
        # B, not BL. Sign-extended displacement from PC+8.
        if ins&0x0f000000==0x0a000000:
            imm=ins&0xffffff
            if imm&0x800000:imm-=1<<24
            r[15]=(pc+8+imm*4)&0xffffffff;continue
        # LDR/STR immediate, preindexed, no writeback.
        if ins&0x0f200000==0x05000000:
            rn=(ins>>16)&15;rd=(ins>>12)&15;off=ins&0xfff
            start=pc+8 if rn==15 else r[rn]
            addr=start+(off if ins&(1<<23) else -off)
            if ins&(1<<20):
                r[rd]=read_word(raw,addr-BASE) if BASE<=addr<BASE+len(raw) else mmio.read(addr-PL310)
            else: mmio.write(addr-PL310,r[rd])
            continue
        # Immediate data operations and unshifted register test.
        if ins&0x0c000000==0:
            op=(ins>>21)&15;rn=(ins>>16)&15;rd=(ins>>12)&15
            if ins&(1<<25): val=ror(ins&255,2*((ins>>8)&15))
            else:
                val=r[ins&15]
                if ins&0xff0:
                    require(ins&0x70==0x20,'unsupported shifted operand')
                    shift=(ins>>7)&31
                    val=val>>(shift or 32)
            if op==0: result=r[rn]&val
            elif op==2: result=(r[rn]-val)&0xffffffff
            elif op==8: result=r[rn]&val
            elif op==10: result=(r[rn]-val)&0xffffffff
            elif op==12: result=r[rn]|val
            elif op==13:
                result=val
                # Fault injection shortens compiled timeout during the model
                # only. Check actual immediate before substituting it.
                if short_budget and rd==2 and val==0x01000000:result=3
            else:raise AssertionError(f'unsupported data operation {op} at {pc:#x}')
            if op not in (8,10):r[rd]=result
            if ins&(1<<20):z=(result==0)
            continue
        raise AssertionError(f'unsupported instruction {ins:08x} at {pc:#x}')
    raise AssertionError('model exceeded instruction budget')

class TestCompiled(unittest.TestCase):
    def exercise(self,**kwargs):
        short=kwargs.pop('short_budget',False);m=MockPL310(**kwargs)
        return execute(self.raw,self.entry,m,short),m
    def test_8_way_bit_zero_clear_is_not_complete(self):
        result,m=self.exercise(pre=(0x80,0),busy=(0xff,0x80,0),sync=(1,0))
        self.assertEqual(result,'return');self.assertEqual(m.writes,[(WAY,0xff),(SYNC,0)])
        self.assertLess(m.events.index(('read',WAY,0x80)),m.events.index(('write',WAY,0xff)))
        i=m.events.index(('write',WAY,0xff));j=m.events.index(('write',SYNC,0))
        self.assertIn(('read',WAY,0x80),m.events[i:j]);self.assertIn(('read',WAY,0),m.events[i:j])
        self.assertIn(('read',SYNC,1),m.events[j:]);self.assertIn(('read',SYNC,0),m.events[j:])
    def test_16_way_high_bit(self):
        result,m=self.exercise(ways=16,busy=(0xffff,0x8000,0))
        self.assertEqual(result,'return');self.assertEqual(m.writes,[(WAY,0xffff),(SYNC,0)])
        i=m.events.index(('write',WAY,0xffff));j=m.events.index(('write',SYNC,0))
        self.assertIn(('read',WAY,0x8000),m.events[i:j]);self.assertIn(('read',WAY,0),m.events[i:j])
    def test_disabled_no_writes(self):
        result,m=self.exercise(enabled=False);self.assertEqual(result,'return');self.assertEqual(m.writes,[])
    def test_wrong_controller_no_writes(self):
        result,m=self.exercise(part=2);self.assertEqual(result,'hold');self.assertEqual(m.writes,[])
    def test_r3p0_dummy_sync(self):
        result,m=self.exercise(revision=5);self.assertEqual(result,'return');self.assertEqual(m.writes,[(WAY,0xff),(DUMMY,0)])
        self.assertFalse(any(e[:2]==('read',SYNC) for e in m.events))
    def test_preexisting_operation_timeout(self):
        result,m=self.exercise(pre=(0x80,),short_budget=True);self.assertEqual(result,'hold');self.assertEqual(m.writes,[])
    def test_high_way_timeout(self):
        result,m=self.exercise(ways=16,busy=(0x8000,),short_budget=True);self.assertEqual(result,'hold');self.assertEqual(m.writes,[(WAY,0xffff)])
    def test_sync_timeout(self):
        result,m=self.exercise(sync=(1,),short_budget=True);self.assertEqual(result,'hold');self.assertEqual(m.writes,[(WAY,0xff),(SYNC,0)])

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('loader',type=Path);p.add_argument('entry',type=lambda x:int(x,0));a=p.parse_args()
    TestCompiled.raw=a.loader.read_bytes();TestCompiled.entry=a.entry
    suite=unittest.defaultTestLoader.loadTestsFromTestCase(TestCompiled)
    result=unittest.TextTestRunner(verbosity=2).run(suite)
    raise SystemExit(0 if result.wasSuccessful() else 1)
