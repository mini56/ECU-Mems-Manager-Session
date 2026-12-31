#!/usr/bin/env python3
"""Regression against the exact user-provided DeviceTree; not included in Git."""
import hashlib
import json
import sys
import struct
from pathlib import Path
from inspect_adt import decode_img3, unpack_adt
from generate_k94_usb import generate

path, reference_dir = Path(sys.argv[1]), Path(sys.argv[2])
img = path.read_bytes()
assert hashlib.sha256(img).hexdigest() == "1501023f66d3404c4bf2b6a0c905cecb144b87629f6a449f0a0a41ceb42eb25d"
data, meta = decode_img3(img, {"img3":path.name})
assert len(data) == 82120 and meta["ciphertext_size"] == 82128
assert hashlib.sha256(data).hexdigest() == "c74ddca70214c0497439834f113e3ceded265ad9470812cc266db20fa1629540"
print("PASS identification IMG3, AES padding, SHA256 ADT")
ev, dtsi = generate(data, meta)
assert ev["parsed_size"] == 82120 and ev["node_count"] == 101
assert ev["identity"] == "K94AP / iPad2,2"
assert ev["phy"]["host_tuning"] == [0x34f,0xed3]
assert ev["phy"]["device_tuning"] == [0x349,0xf13]
print("PASS identité et PHY K94")
for name,addr,irq in [("usb-device",0x36100000,11),("usb-ehci",0x36400000,12),("usb-ohci0",0x36500000,13),("usb-ohci1",0x36600000,14)]:
    assert (ev["controllers"][name]["physical_address"], ev["controllers"][name]["interrupt"]) == (addr,irq)
assert ev["controllers"]["usb-ehci"]["companion_id"] == ev["controllers"]["usb-ohci0"]["companion_id"]
print("PASS traduction des ressources et appariement hôte")
assert ev["pmgr_gates"]["USB-EHCI"]["pmgr_offset"] == 0x1088
assert ev["pmgr_gates"]["USB-OHCI0"]["pmgr_offset"] == 0x1090
assert ev["pmgr_gates"]["USB-OTG"]["pmgr_offset"] == 0x1084
assert ev["dock"]["compatible"] == "dock,30pin"
print("PASS gates PMGR et dock")
assert ev == json.loads((reference_dir/"k94-usb-evidence.json").read_text())
assert dtsi == (reference_dir/"s5l8940x-k94-usb.dtsi").read_text()
print("PASS génération reproductible")
# Alter only the board identity tag; wrong board must not be decrypted.
bad = bytearray(img)
off = 20
while off < len(bad):
    tag,total,n = struct.unpack_from("<3I",bad,off)
    if tag == int.from_bytes(b"BORD","big"):
        struct.pack_into("<I",bad,off+12,4)
        break
    off += total
else:
    raise AssertionError("BORD absent")
try:
    decode_img3(bytes(bad),{})
except ValueError:
    print("PASS refus matériel incompatible")
else:
    raise AssertionError("BORD incorrect accepte")
