#!/bin/sh
# K94 RAM prototype only. No raw MMIO, dock/PMU writes or ECU requests.
# Run on a verified local console, NOT from the USB gadget session being removed.
# status is read-only. host must be explicitly requested, as must device.
set -eu
fail() { printf 'REFUS: %s\n' "$*" >&2; exit 1; }
say() { printf '%s\n' "$*"; }
platform=/sys/bus/platform/devices
role=
dwc=
for d in "$platform"/*; do
    [ -r "$d/of_node/compatible" ] || continue
    c=$(tr '\000' '\n' < "$d/of_node/compatible")
    case "$c" in
        *apple,s5l8940x-otgphy*) [ -z "$role" ] || fail "PHY ambiguë"; role="$d/otg_role";;
        *apple,s5l8940x-dwc2*) [ -z "$dwc" ] || fail "DWC2 ambigu"; dwc="$d";;
    esac
done
[ -n "$role" ] && [ -r "$role" ] && [ -n "$dwc" ] || fail "PHY/DWC2 K94 non exposés"
dev=${dwc##*/}
case "${1:-status}" in
    status)
        say "Role: $(cat "$role")"
        if [ -L "$dwc/driver" ]; then say "DWC2: $(readlink "$dwc/driver")"; else say "DWC2: non lié"; fi
        exit 0 ;;
    host|device) requested=$1 ;;
    *) fail "usage: $0 [status|host|device]" ;;
esac
[ "$#" -eq 1 ] || fail "trop de paramètres"
[ "$(id -u)" -eq 0 ] || fail "root requis"
tr '\000' '\n' < /proc/device-tree/compatible | grep -Fxq apple,k94ap || fail "ce n'est pas le DT K94"
[ -w "$role" ] || fail "otg_role non modifiable"
# Deliberately refuse remote/pseudo-terminal sessions, USB console and noninteractivity.
terminal=$(tty 2>/dev/null) || fail "console locale requise"
case "$terminal" in /dev/tty[0-9]|/dev/tty[0-9][0-9]) ;; *) fail "console locale /dev/ttyN uniquement";; esac
[ -z "${SSH_CONNECTION:-}${SSH_TTY:-}" ] || fail "session SSH"
if grep -q '^ttyGS' /proc/consoles; then fail "console gadget active"; fi
for f in /sys/class/udc/*/function; do
    [ -r "$f" ] || continue
    [ -z "$(cat "$f")" ] || fail "gadget USB encore actif"
done
for fd in /proc/[0-9]*/fd/*; do
    link=$(readlink "$fd" 2>/dev/null || :)
    case "$link" in /dev/ttyGS*) fail "port gadget encore ouvert";; esac
done
# Only role switching supported by the pinned kernel; no PMU/connector overrides.
printf 'Débrancher le câble USB du PC avant de poursuivre.\n'
printf 'Aucun ECU connecté; alimentation dock non forcée. Taper OUI : '
IFS= read -r answer
[ "$answer" = OUI ] || fail "annulé"
driver=/sys/bus/platform/drivers/dwc2
if [ "$requested" = host ]; then
    if [ -L "$dwc/driver" ]; then
        [ "$(basename "$(readlink "$dwc/driver")")" = dwc2 ] || fail "pilote DWC2 inattendu"
        [ -w "$driver/unbind" ] || fail "unbind indisponible"
        printf '%s' "$dev" > "$driver/unbind"
    fi
    if ! printf host > "$role"; then
        say "Échec de bascule; rester sur la console locale, redémarrer en RAM si nécessaire."
        exit 1
    fi
    [ "$(cat "$role")" = host ] || fail "rôle hôte non confirmé"
    say "Rôle hôte demandé et relu. Cela ne prouve ni VBUS ni énumération."
    say "Brancher seulement l'adaptateur adapté et le câble USB de test; exécuter usb-inventory.sh."
else
    printf device > "$role"
    [ "$(cat "$role")" = device ] || fail "rôle périphérique non confirmé"
    if [ ! -L "$dwc/driver" ]; then
        [ -w "$driver/bind" ] || fail "bind indisponible"
        printf '%s' "$dev" > "$driver/bind"
    fi
    say "Rôle périphérique relu; vérifier ensuite le retour de la console gadget."
fi
