#!/usr/bin/env python3
"""Read-only research: reconstruct archived 1.6 NA images from raw HEX and IDA data.

This verifies file identity against the SHA-256 printed by IDA, not the
checksum algorithm implemented by an ECU. No generated ROM is written.
Run with the NA archive directory as the sole positional argument.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

BASE, END = 0x2000, 0xA000
SIZE = END - BASE
RECORD = re.compile(r"^ROM:([0-9A-Fa-f]{4})\s+(?:(?:\S+):\s+)?(db|dw|dd)\s+([^;]+)", re.I)
SHA = re.compile(r"Input SHA256\s*:\s*([0-9a-f]{64})\b", re.I)


def number(token):
    token = token.strip()
    if re.fullmatch(r"[0-9a-f]+h", token, re.I):
        return int(token[:-1], 16)
    if re.fullmatch(r"[0-9]+", token):
        return int(token, 10)
    raise ValueError("non-numeric operand")


def recover(raw, asm):
    """Reject missing/conflicting bytes or an unverified reconstructed image."""
    if len(raw) > SIZE:
        raise ValueError("raw file exceeds the documented 32 KiB ROM")
    digests = {x.lower() for x in SHA.findall(asm)}
    if len(digests) != 1:
        raise ValueError("missing or ambiguous IDA source SHA-256")
    values = dict(enumerate(raw, BASE))
    previous, cursor = None, None
    overlap = set()
    for line in asm.splitlines():
        match = RECORD.match(line)
        if not match:
            continue
        address = int(match[1], 16)
        width = {"db": 1, "dw": 2, "dd": 4}[match[2].lower()]
        try:
            data = b"".join(number(x).to_bytes(width, "little")
                            for x in match[3].strip().split(","))
        except (ValueError, OverflowError):
            previous, cursor = None, None
            continue
        # IDA repeats the label address on continuation lines.
        start = cursor if address == previous else address
        for offset, value in enumerate(data):
            pos = start + offset
            if not BASE <= pos < END:
                continue
            if pos in values and values[pos] != value:
                raise ValueError(f"conflicting byte at {pos:04X}")
            values[pos] = value
            if pos < BASE + len(raw):
                overlap.add(pos)
        previous, cursor = address, start + len(data)
    if len(values) != SIZE:
        raise ValueError(f"{SIZE - len(values)} bytes not established by sources")
    image = bytes(values[pos] for pos in range(BASE, END))
    digest = hashlib.sha256(image).hexdigest()
    if digest not in digests:
        raise ValueError("reconstructed image differs from the original IDA input")
    return {
        "raw_bytes": len(raw), "rom_bytes": len(image),
        "recovered_bytes": len(image) - len(raw),
        "overlap_verified_bytes": len(overlap),
        "sha256": digest,
        "sum_bytes_mod65536": f"{sum(image) & 0xFFFF:04X}",
        "sum_words_le_mod65536": f"{sum(int.from_bytes(image[i:i+2], 'little') for i in range(0, len(image), 2)) & 0xFFFF:04X}",
        "manufacturer_checksum": "not established",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    pairs = sorted(args.archive.glob("*.hex"))
    if not pairs:
        parser.error("no raw HEX files found")
    results = []
    for path in pairs:
        try:
            item = recover(path.read_bytes(), path.with_suffix(".asm").read_text(
                encoding="utf-8-sig", errors="replace"))
            results.append({"reference": path.stem, "verified": True, **item})
        except (OSError, ValueError) as exc:
            results.append({"reference": path.stem, "verified": False, "reason": str(exc)})
    print(json.dumps(results, indent=2))
    return int(any(not row["verified"] for row in results))


if __name__ == "__main__":
    raise SystemExit(main())
