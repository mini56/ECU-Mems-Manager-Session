#!/usr/bin/env python3
"""Read-only inspection of user-supplied K94 12H321 boot images; no USB/flash."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess

VERSION = "iBoot-2261.30.37"
# Public firmware metadata, https://theapplewiki.com/wiki/Keys:Donner_12H321_(iPad2,2)
PINS = {
    "iBSS": ("32788550d02e3f0d164111be9e8ce8fc0df2b246a8275824aecdcb187a90ef4c",
             "9d30c291c0b8fca156f3ade63b4b22b78e5cbb866d3cb485cea4104ba7e1c1a8",
             "883c92ed915e4d2481570a062583495b",
             "ccfadf3732904885d38f963cce035d7e03b387b67212d526503c85773b58e52f"),
    "iBEC": ("b6925c08600e910963521347ee7b11c5d9105d5ded414b9b576bfc2bef881294",
             "89017d6b1489cf0cfa1b555021c7b36fcf30ced1d0c73c47c1137cf6f74abdb9",
             "57fba54b264b0911d3329de2231bd4b8",
             "e7677abd8b4cef14f9f75e02dec7fdbb0cc1ecc0707fb51367a783e4eeea731e"),
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def u32(data, off=0):
    return struct.unpack_from("<I", data, off)[0]


def parse_img3(data):
    require(len(data) >= 20, "IMG3 header truncated")
    magic, size, _, _, kind = struct.unpack_from("<4sIII4s", data)
    require(magic == b"3gmI" and size == len(data), "Invalid IMG3 size/header")
    tags = {}
    off = 20
    while off < len(data):
        require(off + 12 <= len(data), "Truncated tag header")
        tag, total, length = struct.unpack_from("<4sII", data, off)
        require(12 <= total <= len(data) - off and length <= total - 12,
                "Invalid IMG3 tag size")
        tags.setdefault(tag[::-1].decode("ascii"), []).append(data[off+12:off+12+length])
        off += total
    return kind[::-1].decode("ascii"), tags


def one(tags, tag):
    require(len(tags.get(tag, [])) == 1, f"Expected exactly one {tag}")
    return tags[tag][0]


def thumb_bw_target(data, offset, base):
    """Decode unconditional Thumb-2 B.W (T4) at its actual virtual address."""
    hi, lo = struct.unpack_from("<HH", data, offset)
    require(hi & 0xF800 == 0xF000 and lo & 0xD000 == 0x9000,
            "Expected unconditional Thumb-2 B.W")
    s = (hi >> 10) & 1
    i1 = 1 ^ (((lo >> 13) & 1) ^ s)
    i2 = 1 ^ (((lo >> 11) & 1) ^ s)
    imm = (s << 24) | (i1 << 23) | (i2 << 22) | ((hi & 0x3FF) << 12) | ((lo & 0x7FF) << 1)
    if s:
        imm -= 1 << 25
    return base + offset + 4 + imm


def section_layout(plain, base):
    end, text, start, data_end, bss, bss_end = struct.unpack_from("<6I", plain, 0x314)
    require(base < text <= start <= end == data_end == bss < bss_end and
            end <= base + len(plain) and start % 4096 == 0, "Inconsistent image layout")
    return dict(image_end=end, text_end=text, data_start=start, data_end=data_end,
                bss_start=bss, bss_end=bss_end)


def inspect_ibec(plain, base, layout):
    # K93 reference: Project-Cascadia devices/a5/tools/k93-build-bootchain.py.
    # This function independently checks the user's original K94 image; it does not patch it.
    hook, pad, pad_size, flag_offset = 0x2366C, 0x45C80, 128, 0x236D8
    tail = bytes.fromhex("1a480121017005f10800bde8b040fcf731bd")
    require(plain[hook:hook+len(tail)] == tail and plain.count(tail) == 1,
            "USB completion tail does not uniquely match K93")
    require(base == 0x9FF00000 and
            list(layout.values()) == [0x9FF46E80, 0x9FF45C74, 0x9FF46000,
                                       0x9FF46E80, 0x9FF46E80, 0x9FF4CD38],
            "K93 layout mismatch")
    flag = u32(plain, flag_offset)
    require(flag == 0x9FF4B2B0 and layout["bss_start"] <= flag < layout["bss_end"],
            "USB flag mismatch")
    continuation = thumb_bw_target(plain, hook + 14, base)
    require(continuation == 0x9FF200E0, "USB continuation mismatch")
    require(layout["text_end"] <= base+pad < base+pad+pad_size <= layout["data_start"],
            "Padding not in copied image")
    require(not any(plain[pad:pad+pad_size]), "Padding not empty")
    refs = [off for off in range(0, len(plain)-3, 4)
            if base+pad <= u32(plain, off) < base+pad+pad_size]
    require(not refs, "Direct aligned pointer to padding")
    # Simulate the documented copy + zero operations with a non-executable marker.
    marker = b"\xA5" * pad_size
    copied = bytearray(plain[:layout["image_end"]-base])
    copied[pad:pad+pad_size] = marker
    copied.extend(bytes(layout["bss_end"]-layout["bss_start"]))
    require(copied[pad:pad+pad_size] == marker, "Padding erased at startup")
    return {"k93_layout_matches": True, "usb_completion_tail_unique": True,
            "usb_continuation": hex(continuation), "done_flag_in_bss": True,
            "aligned_pointer_references_to_padding": len(refs),
            "padding_survives_copy_and_bss_clear_model": True,
            "cache_flush_semantics_independently_verified": False,
            "hardware_boot_verified": False}


def inspect(name, data):
    raw_pin, plain_pin, iv, key = PINS[name]
    require(digest(data) == raw_pin, f"{name}: unexpected source SHA-256")
    kind, tags = parse_img3(data)
    require(kind == name.lower(), "Wrong image type")
    require(one(tags, "TYPE")[::-1].decode("ascii") == kind, "TYPE mismatch")
    chip = u32(one(tags, "CHIP"))
    boards = [u32(b) for b in tags.get("BORD", [])]
    version = one(tags, "VERS")[4:].decode("ascii")
    require(chip == 0x8940 and 6 in boards and version == VERSION, "Wrong target")
    enc = one(tags, "DATA")
    require(len(enc) % 16 == 0 and len(tags.get("KBAG", [])) == 2, "Unexpected encrypted DATA")
    plain = subprocess.run(["openssl", "enc", "-d", "-aes-256-cbc", "-nopad",
                            "-iv", iv, "-K", key], input=enc, capture_output=True,
                           check=True).stdout
    require(digest(plain) == plain_pin, "Decrypted SHA-256 mismatch")
    require((name + " for k94,").encode() in plain and VERSION.encode() in plain,
            "Embedded K94/version missing")
    base = u32(plain, 0x20)-0x40
    require(base == {"iBSS": 0x34000000, "iBEC": 0x9FF00000}[name], "Unexpected image base")
    layout = section_layout(plain, base)
    result = {"source_sha256": raw_pin, "source_size": len(data),
              "plaintext_sha256": plain_pin, "plaintext_size": len(plain),
              "chip": hex(chip), "board_ids": [hex(x) for x in boards], "version": version,
              "embedded_target": "k94", "base": hex(base),
              "sections": {k: hex(v) for k,v in layout.items()}}
    if name == "iBEC":
        result["static_ram_boot_checks"] = inspect_ibec(plain, base, layout)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("firmware_dir", type=Path)
    args = parser.parse_args()
    evidence = {name: inspect(name, (args.firmware_dir / f"{name}.k94.RELEASE.dfu").read_bytes())
                for name in PINS}
    print(json.dumps({"build": "12H321", "model": "iPad2,2", "images": evidence}, indent=2))


if __name__ == "__main__":
    main()
