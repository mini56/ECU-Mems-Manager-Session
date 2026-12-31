#!/usr/bin/env bash
# Run003: assemble the RAM payload with the narrowly scoped PL310 correction.
set -euo pipefail
export LC_ALL=C
die() { echo "ERROR: $*" >&2; exit 1; }
[[ $# = 3 ]] || die "usage: $0 RUN001_ZIP_OR_DIR CASCADIA_CHECKOUT NEW_OUTPUT_DIR"
src=$(cd "$(dirname "$0")" && pwd)
artifact=$(realpath "$1")
cascadia=$(realpath "$2")
out=$(realpath -m "$3")
cc=${CROSS_COMPILE:-arm-linux-gnueabihf-}
for cmd in git python3 sha256sum "${cc}gcc" "${cc}ld" "${cc}readelf" "${cc}objcopy"; do
    command -v "$cmd" >/dev/null || die "missing tool: $cmd"
done
[[ $(git -C "$cascadia" rev-parse HEAD) = b2f8658411c838b1bffae8cd6cda1a2609add269 ]] || die "wrong upstream revision"
start="$cascadia/devices/a5/pongo/linux_boot_start.S"
linker="$src/k94-staging.ld"
[[ $(git hash-object "$start") = df81ece2ad5d216a0d5d367d1cb300bbbdc711dd ]] || die "unexpected trampoline source"
[[ ! -e "$out" ]] || die "output directory already exists"
case "$out/" in "$cascadia/"*|"$artifact/"*) die "output must not be in input tree";; esac
mkdir -p "$out"
python3 "$src/prepare-k94-pl310.py" "$start" "$out/linux_boot_start_k94_003.S"
start="$out/linux_boot_start_k94_003.S"
python3 "$src/prepare-k94-staging.py" "$artifact" --header "$out/k94-staging-generated.h" > "$out/input-layout.json"
# ADT confirms K94 WDT at 0x3f103020 and PL310 at 0x3e000000. No framebuffer trace or overlay.
# Limit the stack to the loader/kernel gap, not the upstream default 0x8000f000.
flags=(-march=armv7-a -marm -mfpu=vfpv3-d16 -mfloat-abi=hard -ffreestanding -fno-pie)
"${cc}gcc" "${flags[@]}" -DBOOT_WDT_BASE=0x3f103020 -DBOOT_STACK_TOP=0x80007f00 -c "$start" -o "$out/start.o"
"${cc}gcc" "${flags[@]}" -I "$out" -c "$src/k94-loader-main.S" -o "$out/main.o"
"${cc}ld" -T "$linker" --build-id=none -o "$out/loader.elf" "$out/start.o" "$out/main.o"
"${cc}readelf" -h -l -S "$out/loader.elf" > "$out/loader-elf.txt"
# Validate the linked ELF independently of text formatting in readelf.
python3 - "$out/loader.elf" <<'PY'
import struct,sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
assert b[:7]==b'\x7fELF\x01\x01\x01', 'ELF32 little-endian required'
_,t,m,v,entry,phoff,_,_,_,phentsz,phnum,*_=struct.unpack_from('<16sHHIIIIIHHHHHH',b)
assert (t,m,v,entry,phentsz)==(2,40,1,0x80000000,32), 'wrong ELF type, architecture or entry'
assert 0 < phnum <= 16 and phoff+phentsz*phnum <= len(b), 'invalid PH table'
loads=[]
for i in range(phnum):
    p,off,va,pa,fs,ms,flags,align=struct.unpack_from('<8I',b,phoff+i*phentsz)
    assert p not in (2,3), 'dynamic loader not allowed'
    if p==1:
        loads.append((va,pa,fs,ms,flags,off))
assert len(loads)==1, 'unexpected load segments'
va,pa,fs,ms,flags,off=loads[0]
assert va==pa==entry and 0<fs==ms<=0x6000 and off+fs<=len(b) and flags&1, 'loader outside RAM staging bounds'
PY
"${cc}objcopy" -O binary "$out/loader.elf" "$out/loader.bin"
python3 "$src/prepare-k94-staging.py" "$artifact" --loader "$out/loader.bin" --output "$out/k94-staging-EXPERIMENTAL.bin" > "$out/bundle-layout.json"
(cd "$out" && sha256sum loader.elf loader.bin k94-staging-EXPERIMENTAL.bin input-layout.json bundle-layout.json > SHA256SUMS && sha256sum -c SHA256SUMS)
echo "RAM bundle built. Not boot-ready: iBSS/iBEC adaptation, transport and hardware checks remain."
