#!/usr/bin/env python3
"""Offline tests, including the actual user firmware when supplied."""
import json
import os
from pathlib import Path
import struct
import unittest

from inspect_k94_boot import inspect, parse_img3, thumb_bw_target, PINS


def img3(*tags):
    body = b"".join(struct.pack("<4sII", tag[::-1], 12+len(payload), len(payload))+payload
                    for tag, payload in tags)
    return struct.pack("<4sIII4s", b"3gmI", 20+len(body), len(body), len(body), b"cebi")+body


class BootTests(unittest.TestCase):
    def test_multiple_board_ids(self):
        kind, tags = parse_img3(img3((b"BORD", struct.pack("<I", 6)),
                                    (b"BORD", struct.pack("<I", 7))))
        self.assertEqual(kind, "ibec")
        self.assertEqual(tags["BORD"], [b"\x06\0\0\0", b"\x07\0\0\0"])

    def test_truncate(self):
        with self.assertRaises(ValueError):
            parse_img3(img3((b"DATA", b"test"))[:-1])

    def test_bad_tag_size(self):
        b = bytearray(img3((b"DATA", b"test")))
        struct.pack_into("<I", b, 24, 0)
        with self.assertRaises(ValueError):
            parse_img3(b)

    def test_wrong_sha(self):
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            inspect("iBEC", b"not original")

    def test_thumb_negative_branch(self):
        self.assertEqual(thumb_bw_target(bytes.fromhex("fcf731bd"), 0, 0x9FF2367A), 0x9FF200E0)

    def test_thumb_bad_opcode(self):
        with self.assertRaises(ValueError):
            thumb_bw_target(bytes(4), 0, 0)

    @unittest.skipUnless(os.environ.get("K94_FIRMWARE_DIR"), "User firmware unavailable")
    def test_real_firmware(self):
        root = Path(os.environ["K94_FIRMWARE_DIR"])
        evidence = json.loads(Path(__file__).with_name("k94-boot-evidence.json").read_text())
        for name in PINS:
            with self.subTest(name=name):
                self.assertEqual(inspect(name, (root / f"{name}.k94.RELEASE.dfu").read_bytes()),
                                 evidence["images"][name])


if __name__ == "__main__":
    unittest.main()
