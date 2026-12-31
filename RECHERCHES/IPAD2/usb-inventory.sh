#!/bin/sh
# Inventaire local en lecture seule. Pas de changement de role, pas d'ecriture ECU.
# Executer: sh usb-inventory.sh
# Code de retour: 0 = pilote USB serie lie et noeud de caractere trouve;
# 2 = detection non confirmee; ne prouve jamais un echange de donnees.
set -u
printf 'ECU MEMS | inventaire USB | %s\n' "$(uname -a)"
printf '\n=== Model ===\n'
for f in /proc/device-tree/model /proc/device-tree/compatible; do
    if [ -r "$f" ]; then tr '\000' '\n' < "$f"; printf '\n'; fi
done
printf '\n=== Roles USB exposes ===\n'
for f in /sys/class/usb_role/*/role /sys/bus/platform/devices/*/otg_role /sys/class/phy/*/otg_role /sys/class/phy/*/device/otg_role; do
    [ -r "$f" ] || continue
    printf '%s: ' "$f"; cat "$f"
done
printf '\n=== Controleurs USB platform ===\n'
for d in /sys/bus/platform/devices/*; do
    [ -r "$d/of_node/compatible" ] || continue
    compat="$(tr '\000' ' ' < "$d/of_node/compatible")"
    case "$compat" in
      *dwc2*|*ohci*|*ehci*|*otgphy*)
        driver='non lie'
        if [ -L "$d/driver" ]; then driver="$(readlink "$d/driver")"; driver="${driver##*/}"; fi
        printf '%s: %s driver=%s\n' "${d##*/}" "$compat" "$driver"
        ;;
    esac
done
printf '\n=== Peripheriques USB ===\n'
if command -v lsusb >/dev/null 2>&1; then lsusb; fi
if command -v lsusb >/dev/null 2>&1; then lsusb -t 2>/dev/null || true; fi
for d in /sys/bus/usb/devices/*; do
    [ -r "$d/idVendor" ] && [ -r "$d/idProduct" ] || continue
    printf '%s %s:%s' "${d##*/}" "$(cat "$d/idVendor")" "$(cat "$d/idProduct")"
    if [ -r "$d/product" ]; then printf ' %s' "$(cat "$d/product")"; fi
    printf '\n'
done
printf '\n=== Ports serie USB ===\n'
found=0
for t in /sys/class/tty/ttyUSB*; do
    [ -e "$t/device" ] || continue
    n="${t##*/}"
    p="$(readlink -f "$t/device" 2>/dev/null)" || continue
    drv=''
    vid=''
    pid=''
    while [ "$p" != / ] && [ -n "$p" ]; do
        if [ -L "$p/driver" ] && [ -z "$drv" ]; then
            drv="$(readlink "$p/driver")"; drv="${drv##*/}"
        fi
        if [ -r "$p/idVendor" ] && [ -r "$p/idProduct" ]; then
            vid="$(cat "$p/idVendor")"; pid="$(cat "$p/idProduct")"; break
        fi
        p="${p%/*}"; [ -n "$p" ] || p=/
    done
    printf '%s %s:%s driver=%s ' "/dev/$n" "$vid" "$pid" "$drv"
    if [ -c "/dev/$n" ]; then
        printf 'node=OK\n'
        case "$drv" in ch341|ftdi_sio) found=1;; esac
    else
        printf 'node=ABSENT\n'
    fi
done
printf '\n=== Derniers messages noyau ===\n'
dmesg 2>/dev/null | tail -n 100
if [ "$found" -eq 1 ]; then
    printf '\nDETECTION SERIE OK (pas un test de communication).\n'; exit 0
fi
printf '\nDETECTION CH340/FTDI NON CONFIRMEE.\n'; exit 2

