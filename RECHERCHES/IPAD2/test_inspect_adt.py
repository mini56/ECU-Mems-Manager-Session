#!/usr/bin/env python3
"""Synthetic fixture tests; no Apple firmware or hardware required."""
import struct
import unittest
from inspect_adt import unpack_adt, report, img3_payload

def prop(name, data, flag=0):
    return name.encode("ascii").ljust(32, b"\0") + struct.pack("<I", len(data)|flag) + data + b"\0"*((-len(data))%4)

def node(props, children=()):
    return struct.pack("<II", len(props), len(children)) + b"".join(props) + b"".join(children)

def golden(model=b"iPad2,2\0"):
    usb = node([
        prop("name", b"otgphyctrl\0"),
        prop("compatible", b"otgphyctrl,s5l8940x\0"),
        prop("reg", struct.pack("<II", 0x11223344, 0x55667788)),
        prop("uotgtune1-host", struct.pack("<I", 0x1234), 0x80000000),
        prop("serial-number", b"NOT_FOR_REPORT\0")])
    arm = node([prop("name", b"arm-io\0")], [usb])
    return node([prop("name", b"device-tree\0"), prop("model", model),
                 prop("compatible", b"K94AP\0" if model == b"iPad2,2\0" else b"K93AP\0")], [arm])

def img3(data, include_kbag=True, ident=b"dtre"):
    def tag(t, payload):
        return struct.pack("<III", int.from_bytes(t, "big"), 12+len(payload), len(payload)) + payload
    tags = tag(b"DATA", data)
    if include_kbag:
        tags += tag(b"KBAG", b"fake")
    return struct.pack("<5I", 0x496d6733, 20+len(tags), len(tags), 0,
                       int.from_bytes(ident, "big")) + tags

class TestADT(unittest.TestCase):
    def test_nodes(self):
        r = report(golden(), {"test":True})
        self.assertEqual(r["nodes_total"], 3)
        usb = next(n for n in r["usb_nodes"] if n["path"].endswith("otgphyctrl"))
        self.assertEqual(usb["properties"]["reg"]["u32le"], ["0x11223344","0x55667788"])
        self.assertEqual(usb["properties"]["uotgtune1-host"]["flag"], True)
        self.assertNotIn("serial-number", usb["properties"])

    def test_wrong_board(self):
        with self.assertRaises(ValueError):
            report(golden(b"iPad2,1\0"), {})

    def test_truncated(self):
        with self.assertRaises(ValueError):
            unpack_adt(golden()[:-2])

    def test_duplicate(self):
        with self.assertRaises(ValueError):
            unpack_adt(node([prop("name", b"root\0"), prop("name", b"root\0")]))

    def test_padding(self):
        self.assertEqual(unpack_adt(golden()+b"\x00"*15)[1], len(golden()))
        with self.assertRaises(ValueError):
            unpack_adt(golden()+b"\x00"*16)

    def test_bad_count(self):
        with self.assertRaises(ValueError):
            unpack_adt(struct.pack("<II", 0xffffffff, 0))

    def test_img3(self):
        self.assertEqual(img3_payload(img3(b"abc")), (b"abc", True))
        self.assertEqual(img3_payload(img3(b"abc", False)), (b"abc", False))

    def test_img3_bounds(self):
        b = bytearray(img3(b"abc"))
        struct.pack_into("<I", b, 24, 0xFFFFFFFF)
        with self.assertRaises(ValueError):
            img3_payload(bytes(b))

    def test_img3_cipher_padding(self):
        # Synthetic 8 plaintext bytes, 16 stored ciphertext bytes.
        data_tag = struct.pack("<III", int.from_bytes(b"DATA","big"), 28, 8) + b"0123456789abcdef"
        kbag_tag = struct.pack("<III", int.from_bytes(b"KBAG","big"), 16, 4)+b"fake"
        tags = data_tag + kbag_tag
        blob = struct.pack("<5I", 0x496d6733, 20+len(tags), len(tags), 0,
                           int.from_bytes(b"dtre","big")) + tags
        self.assertEqual(img3_payload(blob, True), (b"0123456789abcdef", True, 8))

    def test_img3_cipher_padding_missing(self):
        with self.assertRaises(ValueError):
            img3_payload(img3(b"abc"), True)

    def test_img3_wrong_board_tag(self):
        blob = img3(b"abc", False)
        tag = struct.pack("<IIII", int.from_bytes(b"BORD","big"), 16, 4, 4)
        blob = bytearray(blob + tag)
        struct.pack_into("<II", blob, 4, len(blob), len(blob)-20)
        with self.assertRaises(ValueError):
            img3_payload(bytes(blob))

    def test_img3_wrong_type(self):
        with self.assertRaises(ValueError):
            img3_payload(img3(b"abc", ident=b"ibss"))

if __name__ == "__main__":
    unittest.main(verbosity=2)
