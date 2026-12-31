#!/bin/sh
# PID 1: short RAM-only bring-up; no network configuration, no storage mounts,
# no automatic host role switch, no ECU commands.
export PATH=/bin:/sbin:/usr/bin
mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev
mount -t tmpfs -o mode=0755 tmpfs /run
mount -t tmpfs -o mode=1777 tmpfs /tmp
echo "K94 RAM init reached" > /dev/kmsg
uname -a > /run/boot.log
tr '\000' '\n' < /proc/device-tree/model >> /run/boot.log
dmesg >> /run/boot.log
# Physical USB gadget console only. No shell is exposed via an IP service.
# The separate USB host test must wait for a verified independent console.
while :; do
    if [ -c /dev/ttyGS0 ]; then
        (
            cat /run/boot.log
            echo "K94 RAM: diagnostic shell via USB gadget; no ECU connected"
            exec /bin/sh -i
        ) < /dev/ttyGS0 > /dev/ttyGS0 2>&1 || :
    fi
    sleep 2
done
