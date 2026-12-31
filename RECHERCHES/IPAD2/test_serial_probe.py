#!/usr/bin/env python3
"""Host Linux PTY tests, after explicit permission to build serial-probe."""
import os
import pty
import select
import subprocess
import sys
import time
import tty

def check(binary, scenario, baud):
    master, slave = pty.openpty()
    tty.setraw(slave)
    command = [binary, os.ttyname(slave), str(baud)]
    if scenario != "configure":
        command.append("--loopback")
    proc = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    payload = bytearray()
    deadline = time.monotonic() + 16
    corrupt = scenario == "mismatch"
    try:
        while proc.poll() is None:
            if time.monotonic() > deadline:
                raise RuntimeError("test process timeout")
            ready, _, _ = select.select([master], [], [], 0.05)
            if not ready:
                continue
            data = os.read(master, 4096)
            payload.extend(data)
            if scenario in ("echo", "mismatch") and data:
                if corrupt:
                    data = bytes([data[0] ^ 1]) + data[1:]
                    corrupt = False
                os.write(master, data)
        out, err = proc.communicate(timeout=1)
        if scenario == "configure":
            assert proc.returncode == 0 and not payload and b"TX_RX_NON_TESTE" in out, (out, err, payload)
        elif scenario == "echo":
            assert proc.returncode == 0 and len(payload) == 768 and b"BOUCLE_SERIE_OK" in out, (out, err)
        elif scenario == "mismatch":
            assert proc.returncode != 0 and b"divergence" in err, (out, err)
        else:
            assert proc.returncode != 0 and b"RX" in err, (out, err)
        print(f"PASS {scenario} {baud}")
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        os.close(slave)
        os.close(master)

if __name__ == "__main__":
    path = sys.argv[1]
    for b in (9600, 10400):
        for s in ("configure", "echo", "mismatch", "timeout"):
            check(path, s, b)
