#!/usr/bin/env python3
"""Replace only the final PL310 routine in the exact pinned upstream source."""
import argparse
import hashlib
from pathlib import Path

PIN='df81ece2ad5d216a0d5d367d1cb300bbbdc711dd'
MARKER=b'\nl2x0_flush_all:\n'

def git_blob(data):
    return hashlib.sha1(f'blob {len(data)}\0'.encode()+data).hexdigest()

def replace(source, replacement):
    if git_blob(source)!=PIN or source.count(MARKER)!=1:
        raise ValueError('unexpected upstream source')
    old_prefix, old_tail=source.split(MARKER)
    if not old_tail.rstrip().endswith(b'pop\t{r0, r1, r2, pc}'):
        raise ValueError('unexpected tail boundary')
    if replacement.count(MARKER)!=1 or not replacement.rstrip().endswith(b'b .Lk94_l2_hold           /* no jump into Linux on a failed maintenance */'):
        raise ValueError('unexpected replacement')
    # The complete prefix, including all earlier functions and their callers,
    # stays byte-identical. The replacement ends the generated file.
    return old_prefix+b'\n'+replacement

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=Path);p.add_argument('output',type=Path)
    a=p.parse_args()
    r=replace(a.source.read_bytes(),Path(__file__).with_name('k94-pl310-flush.S').read_bytes())
    with a.output.open('xb') as f:f.write(r)
    print('Pinned upstream source; only PL310 tail replaced; SHA256',hashlib.sha256(r).hexdigest())

if __name__=='__main__':main()
