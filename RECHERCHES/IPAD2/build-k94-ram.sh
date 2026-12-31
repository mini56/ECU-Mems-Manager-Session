#!/usr/bin/env bash
# Offline build from pinned, separately obtained source checkouts and static ARMv7 BusyBox.
# Produces a kernel + DTB, not a flashable/boot-ready bundle. No hardware commands.
set -euo pipefail
export LC_ALL=C
die() { echo "ERROR: $*" >&2; exit 1; }
[[ $# = 4 ]] || die "usage: $0 LINUX_CHECKOUT CASCADIA_CHECKOUT BUSYBOX_ARMV7 NEW_OUTPUT_DIR"
src=$(cd "$(dirname "$0")" && pwd)
kernel=$(realpath "$1")
cascadia=$(realpath "$2")
busybox=$(realpath "$3")
out=$(realpath -m "$4")
kernel_ref=2cb402570047acf3536cadc86d25cd5af167e783
cascadia_ref=b2f8658411c838b1bffae8cd6cda1a2609add269
export ARCH=arm
export CROSS_COMPILE=${CROSS_COMPILE:-arm-linux-gnueabihf-}
for cmd in git make cpp dtc fdtget sha256sum python3 "${CROSS_COMPILE}gcc" "${CROSS_COMPILE}readelf"; do
    command -v "$cmd" >/dev/null || die "missing tool: $cmd"
done
[[ $(git -C "$kernel" rev-parse HEAD) = "$kernel_ref" ]] || die "wrong Linux source commit"
[[ $(git -C "$cascadia" rev-parse HEAD) = "$cascadia_ref" ]] || die "wrong Cascadia source commit"
[[ -z $(git -C "$kernel" status --porcelain --untracked-files=no) ]] || die "dirty Linux checkout"
[[ -z $(git -C "$cascadia" status --porcelain --untracked-files=no) ]] || die "dirty Cascadia checkout"
[[ -f "$busybox" && -s "$busybox" ]] || die "missing BusyBox"
"${CROSS_COMPILE}readelf" -h "$busybox" | grep -Eq 'Class:[[:space:]]+ELF32' || die "BusyBox not 32 bit"
"${CROSS_COMPILE}readelf" -h "$busybox" | grep -Eq 'Machine:[[:space:]]+ARM' || die "BusyBox not ARM"
if "${CROSS_COMPILE}readelf" -l "$busybox" | grep -q INTERP; then die "BusyBox must be static"; fi
# Build in a completely new directory, without modifying either upstream checkout.
[[ ! -e "$out" ]] || die "output directory exists; choose a fresh path"
case "$out/" in "$kernel/"*|"$cascadia/"*) die "output must be outside source trees";; esac
[[ "$out" != *'"'* && "$out" != *$'\n'* && "$out" != *' '* ]] || die "use output path without spaces/quotes"
mkdir -p "$out"/{obj,rootfs,artifacts}
root="$out/rootfs"
obj="$out/obj"
art="$out/artifacts"
mkdir -p "$root"/{bin,sbin,usr/bin,dev,proc,sys,run,tmp,etc}
install -m 0755 "$busybox" "$root/bin/busybox"
for app in sh mount cat echo tr uname dmesg sleep ls grep readlink basename id tty tail head printf true false mkdir; do
    ln -s busybox "$root/bin/$app"
done
# Create kernel initramfs device nodes through gen_init_cpio, without requiring root.
# devtmpfs is mounted by /init; /dev/console is required before /init starts.
install -m 0755 "$src/k94-ram-init.sh" "$root/init"
install -m 0755 "$src/usb-inventory.sh" "$src/usb-host-trial.sh" "$root/usr/bin/"
"${CROSS_COMPILE}gcc" -std=c11 -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=hard -static -Os -Wall -Wextra -Werror \
    "$src/serial-probe.c" -o "$root/usr/bin/serial-probe"
"${CROSS_COMPILE}readelf" -h "$root/usr/bin/serial-probe" > "$art/serial-probe-elf.txt"
"${CROSS_COMPILE}readelf" -h "$root/usr/bin/serial-probe" | grep -Eq 'Machine:[[:space:]]+ARM' || die "serial probe not ARM"
cp "$root/usr/bin/serial-probe" "$art/"
# Kernel kbuild accepts an ordered initramfs list plus directory.
printf 'nod /dev/console 0600 0 0 c 5 1\nnod /dev/null 0666 0 0 c 1 3\n' > "$out/devices.list"
cat > "$out/embed.config" <<CFG
CONFIG_INITRAMFS_SOURCE="$root $out/devices.list"
CONFIG_INITRAMFS_COMPRESSION_GZIP=y
CONFIG_INITRAMFS_ROOT_UID=$(id -u)
CONFIG_INITRAMFS_ROOT_GID=$(id -g)
CFG
baseconfig="$cascadia/devices/a5/config/p105ap.config"
[[ -f "$baseconfig" ]] || die "missing A5 config"
make -C "$kernel" O="$obj" multi_v7_defconfig
"$kernel/scripts/kconfig/merge_config.sh" -m -O "$obj" "$obj/.config" \
    "$baseconfig" "$src/host-kernel.config" "$src/usb-kernel.config" "$src/k94-minimal.config" "$out/embed.config"
make -C "$kernel" O="$obj" olddefconfig
for sym in ARCH_APPLE_S5L APPLE_AIC1 PHY_APPLE_S5L_USB BLK_DEV_INITRD DEVTMPFS TMPFS TTY \
           USB_DWC2 USB_DWC2_PERIPHERAL USB_GADGET USB_CDC_COMPOSITE \
           USB_EHCI_HCD_PLATFORM USB_OHCI_HCD_PLATFORM USB_SERIAL USB_SERIAL_CH341 USB_SERIAL_FTDI_SIO; do
    grep -Fxq "CONFIG_$sym=y" "$obj/.config" || die "required built-in config lost: CONFIG_$sym"
done
for sym in WLAN BT MTD MMC USB_STORAGE DRM_APPLE_SGX BATTERY_APPLE_HDQ SND MEDIA_SUPPORT; do
    if grep -Eq "^CONFIG_$sym=[ym]$" "$obj/.config"; then die "forbidden configuration: CONFIG_$sym"; fi
done
grep -Fq "CONFIG_INITRAMFS_SOURCE=\"$root $out/devices.list\"" "$obj/.config" || die "initramfs embedding lost"
cp "$obj/.config" "$art/kernel.config"
# Preprocess DT sources exactly as kernel DTS build does, without touching kernel tree.
cpp -nostdinc -I "$kernel/arch/arm/boot/dts/apple" -I "$src" -I "$kernel/include" \
    -undef -D__DTS__ -x assembler-with-cpp "$src/s5l8940x-k94-usbtest.dts" > "$out/k94.pp.dts"
dtc -I dts -O dtb -o "$art/k94-usbtest.dtb" "$out/k94.pp.dts"
fdtget "$art/k94-usbtest.dtb" / compatible | grep -qw apple,k94ap || die "wrong DTB model"
for path in /soc@30000000/phy@6000000 /soc@30000000/usb@6100000 /soc@30000000/usb@6400000 /soc@30000000/usb@6500000; do
    [[ $(fdtget "$art/k94-usbtest.dtb" "$path" status) = okay ]] || die "disabled/missing USB node $path"
done
make -C "$kernel" O="$obj" -j"${JOBS:-$(nproc)}" zImage
cp "$obj/arch/arm/boot/zImage" "$art/zImage"
python3 - "$art" <<'PY'
from pathlib import Path
import struct,sys
out=Path(sys.argv[1])
z=(out/'zImage').read_bytes()
d=(out/'k94-usbtest.dtb').read_bytes()
if len(z)<48 or struct.unpack_from('<I',z,0x24)[0]!=0x016f2818:
    raise SystemExit('Bad ARM zImage')
if len(d)<40 or struct.unpack_from('>II',d)!=(0xd00dfeed,len(d)):
    raise SystemExit('Bad DTB')
# For later staging-loader assembly only; no direct iPad boot/flash instruction.
(out/'zImage-dtb').write_bytes(z+bytes((-len(z))%4)+d)
PY
printf 'linux=%s\ncascadia=%s\n' "$kernel_ref" "$cascadia_ref" > "$art/build-sources.txt"
sha256sum "$busybox" | awk '{print $1}' > "$art/busybox.sha256"
(cd "$art" && sha256sum zImage k94-usbtest.dtb zImage-dtb serial-probe kernel.config build-sources.txt busybox.sha256 > SHA256SUMS)
echo "Build complete: $art; staging loader and physical tests remain required."
