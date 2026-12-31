#!/usr/bin/env python3
import json
import os
from pathlib import Path
import struct
import unittest
import zlib
from inspect_k94_kernel import decode_lzss, decompress, parse_iokit_xml, macho, decrypt_img3, summarize, plist_from_prelink, sha, SOURCE_SHA


class KernelTests(unittest.TestCase):
    def test_literals(self):
        self.assertEqual(decode_lzss(b"\x07ABC", 3), b"ABC")

    def test_overlap_reference(self):
        # Initial ring write = 4078 (0xFEE), then literal 'A' and length=5 backreference.
        self.assertEqual(decode_lzss(b"\x01A\xee\xf2", 6), b"AAAAAA")

    def test_truncated_reference(self):
        with self.assertRaises(ValueError):
            decode_lzss(b"\x00\xee", 3)

    def test_excess_output(self):
        with self.assertRaises(ValueError):
            decode_lzss(b"\x00\xee\xff", 2)

    def test_header_adler(self):
        comp = b"\x07ABC"
        plain = b"complzss"+struct.pack(">III", zlib.adler32(b"ABC"), 3, len(comp))
        plain = plain.ljust(0x180, b"\0")+comp
        self.assertEqual(decompress(plain)[0], b"ABC")
        with self.assertRaises(ValueError):
            decompress(plain[:8]+bytes(4)+plain[12:])

    def test_iokit_idref(self):
        x = b'<dict><key>a</key><integer ID="0">0x2a</integer><key>b</key><integer IDREF="0"/></dict>'
        self.assertEqual(parse_iokit_xml(x), {"a":42, "b":42})

    def test_iokit_cycle(self):
        with self.assertRaises(ValueError):
            parse_iokit_xml(b'<array ID="0"><array IDREF="0"/></array>')

    def test_bad_macho(self):
        with self.assertRaises(ValueError):
            macho(bytes(28))

    @unittest.skipUnless(os.environ.get("K94_KERNELCACHE"), "User file unavailable")
    def test_real_kernel(self):
        data = Path(os.environ["K94_KERNELCACHE"]).read_bytes()
        expected = json.loads(Path(__file__).with_name("k94-kernel-usb-evidence.json").read_text())
        self.assertEqual(sha(data), SOURCE_SHA)
        plain = decrypt_img3(data)
        raw, comp = decompress(plain)
        m = macho(raw)
        self.assertEqual(comp, expected["compression"])
        self.assertEqual(sha(plain), expected["plaintext_sha256"])
        self.assertEqual(sha(raw), expected["kernel_sha256"])
        result = summarize(raw, m, plist_from_prelink(raw, m))
        for key in result:
            self.assertEqual(result[key], expected[key])


if __name__ == "__main__":
    unittest.main()
