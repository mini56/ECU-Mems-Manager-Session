#!/usr/bin/env python3
"""Read-only inventory of user-supplied K94 12H321 kernelcache; no device access."""
import argparse
import hashlib
import json
from pathlib import Path
import base64
import xml.etree.ElementTree as ET
import re
import struct
import subprocess
import zlib

SOURCE_SHA = "87ab21db743c7e8256429ee9f6bd2f80fa8a48e4b84e563cba1cb18f1092813a"
# Public metadata: The Apple Wiki, Keys:Donner 12H321 (iPad2,2).
IV = "fde7339da181e1197410abf1fa9f7f1b"
KEY = "c5740043d184baa4d933cc376d0cf2c0c3bcdf1efee4b76c996a829e70c2767c"


def need(condition, message):
    if not condition:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def decrypt_img3(blob):
    need(len(blob) >= 20, "Short IMG3")
    magic, size, _, _, kind = struct.unpack_from("<4sIII4s", blob)
    need(magic == b"3gmI" and size == len(blob) and kind == b"lnrk", "Not kernel IMG3")
    pos = 20
    cipher = None
    data_len = None
    while pos < len(blob):
        need(pos+12 <= len(blob), "Short tag")
        tag, total, length = struct.unpack_from("<4sII", blob, pos)
        need(12 <= total <= len(blob)-pos and length <= total-12, "Invalid tag bounds")
        if tag == b"ATAD":
            need(cipher is None, "Duplicate DATA")
            padded = (length+15)//16*16
            need(padded <= total-12, "Missing encrypted block padding")
            cipher = blob[pos+12:pos+12+padded]
            data_len = length
        pos += total
    need(cipher is not None, "Missing DATA")
    plain = subprocess.run(["openssl", "enc", "-d", "-aes-256-cbc", "-nopad", "-iv", IV,
                            "-K", KEY], input=cipher, capture_output=True, check=True).stdout
    return plain[:data_len]


def decode_lzss(src, expected):
    """4 KiB ring, 18-byte lookahead, low-bit-first flag groups."""
    need(0 <= expected <= 64*1024*1024, "Unexpected output size")
    ring = bytearray(b" "*4096)
    write = 4096-18
    pos = 0
    out = bytearray()
    while pos < len(src) and len(out) < expected:
        flags = src[pos]
        pos += 1
        for bit in range(8):
            if len(out) == expected:
                break
            if flags & (1<<bit):
                need(pos < len(src), "Truncated literal")
                v = src[pos]
                pos += 1
                out.append(v)
                ring[write] = v
                write = (write+1)&4095
            else:
                need(pos+2 <= len(src), "Truncated reference")
                lo, hi = src[pos], src[pos+1]
                pos += 2
                ref = lo | ((hi & 0xF0)<<4)
                count = (hi & 15)+3
                need(len(out)+count <= expected, "Reference exceeds output")
                for i in range(count):
                    v = ring[(ref+i)&4095]
                    out.append(v)
                    ring[write] = v
                    write = (write+1)&4095
    need(len(out) == expected and pos == len(src), "LZSS length mismatch")
    return bytes(out)


def decompress(plain):
    need(len(plain) >= 0x180 and plain[:8] == b"complzss", "Unsupported compression")
    adler, raw_len, comp_len = struct.unpack_from(">III", plain, 8)
    need(len(plain) == 0x180+comp_len, "Compressed length mismatch")
    raw = decode_lzss(plain[0x180:], raw_len)
    need(zlib.adler32(raw) == adler, "Adler-32 mismatch")
    return raw, {"algorithm": "lzss", "compressed_size": comp_len,
                 "uncompressed_size": raw_len, "adler32": f"{adler:08x}"}


def name16(value):
    return value.split(b"\0", 1)[0].decode("ascii")


def macho(data):
    need(len(data) >= 28, "Short Mach-O")
    magic, cpu, subtype, filetype, count, size, flags = struct.unpack_from("<7I", data)
    need(magic == 0xFEEDFACE and cpu == 12, "Not 32-bit ARM Mach-O")
    need(28+size <= len(data) and count <= size//8, "Invalid load command region")
    pos = 28
    sections = []
    segments = []
    symbols = None
    for _ in range(count):
        need(pos+8 <= 28+size, "Truncated load command")
        cmd, length = struct.unpack_from("<II", data, pos)
        need(length >= 8 and pos+length <= 28+size, "Invalid command length")
        if cmd == 1: # LC_SEGMENT (32-bit)
            need(length >= 56, "Short segment")
            seg, va, vs, off, fs, maximum, initial, nsects, seg_flags = struct.unpack_from("<16s8I", data, pos+8)
            need(nsects <= (length-56)//68 and off+fs <= len(data), "Invalid segment bounds")
            segments.append({"name": name16(seg), "vmaddr": va, "vmsize": vs,
                             "fileoff": off, "filesize": fs})
            for i in range(nsects):
                sn, sg, addr, sz, fo, align, reloff, nreloc, fl, r1, r2 = struct.unpack_from("<16s16s9I", data, pos+56+i*68)
                # Virtual zero-fill sections do not occupy file data.
                if fl&255 not in (1, 0xC, 0x12):
                    need(fo+sz <= len(data), "Invalid section bounds")
                sections.append({"name": name16(sn), "segment": name16(sg),
                                 "addr": addr, "size": sz, "offset": fo, "flags": fl})
        elif cmd == 2: # LC_SYMTAB
            need(length >= 24, "Short symbol command")
            symoff,nsyms,stroff,strsize = struct.unpack_from("<4I", data, pos+8)
            need(symoff+nsyms*12 <= len(data) and stroff+strsize <= len(data), "Invalid symbols")
            symbols = (symoff,nsyms,stroff,strsize)
        pos += length
    need(pos == 28+size, "Load command size mismatch")
    return {"cpu": cpu, "subtype": subtype, "filetype": filetype, "segments": segments,
            "sections": sections, "symbols": symbols}


def parse_iokit_xml(xml):
    # IOKit serializes a naked dict and shares objects using ID/IDREF.
    root = ET.fromstring(xml)
    ids = {e.attrib["ID"]: e for e in root.iter() if "ID" in e.attrib}
    active = set()

    def value(e):
        ref = e.get("IDREF")
        if ref is not None:
            need(ref in ids and ref not in active, "Invalid/cyclic IDREF")
            active.add(ref)
            try:
                return value(ids[ref])
            finally:
                active.remove(ref)
        tag = e.tag
        if tag == "dict":
            children = list(e)
            need(len(children)%2==0 and all(c.tag=="key" for c in children[::2]), "Malformed dict")
            return {k.text: value(v) for k,v in zip(children[::2], children[1::2])}
        if tag in ("array", "set"):
            return [value(c) for c in e]
        if tag in ("string", "key"):
            return e.text or ""
        if tag == "integer":
            return int(e.text, 0)
        if tag in ("true", "false"):
            return tag == "true"
        if tag == "data":
            return base64.b64decode(e.text or "")
        raise ValueError(f"Unknown IOKit tag: {tag}")

    return value(root)


def plist_from_prelink(data, layout):
    candidates = [s for s in layout["sections"] if s["segment"] == "__PRELINK_INFO" and s["name"] == "__info"]
    need(len(candidates)==1, "Missing/ambiguous prelink info")
    s = candidates[0]
    xml = data[s["offset"]:s["offset"]+s["size"]].rstrip(b"\0")
    return parse_iokit_xml(xml)


USB_BUNDLES = {
    "AppleEmbeddedUSB", "AppleS5L8930XUSB", "AppleS5L8930XUSBPhy",
    "AppleUSBEHCI", "AppleUSBOHCI", "AppleUSBOHCIARM", "AppleUSBEHCIARM",
    "AppleS5L8930XUSBEHCI", "AppleEmbeddedUSBHost", "IOUSBFamily",
    "IOUSBDeviceFamily", "IOAccessoryManager", "AppleD1946PMU", "AppleDialogPMU",
}
PROPERTY_CHECKS = {
    "IOAccessoryManager": ["function-read_acc", "function-acc_pwr", "function-acc_sw_en",
                           "function-acc_detect", "function-usb_dock_control"],
    "AppleS5L8930XUSBPhy": ["uotgtune1-host", "uotgtune2-host", "uotgtune1-device",
                           "uotgtune2-device", "usbhostset-en-incrx"],
    "AppleD1946PMU": ["vbus", "vbus_b"],
}


def summarize(raw, layout, prelink):
    entries = prelink["_PrelinkInfoDictionary"]
    seg = next(s for s in layout["segments"] if s["name"]=="__PRELINK_TEXT")
    result = {}
    for entry in entries:
        identifier = entry.get("CFBundleIdentifier", "")
        name = identifier.rsplit(".", 1)[-1]
        if name not in USB_BUNDLES:
            continue
        va = entry["_PrelinkExecutableLoadAddr"]
        size = entry["_PrelinkExecutableSize"]
        off = seg["fileoff"]+va-seg["vmaddr"]
        need(seg["fileoff"] <= off and off+size <= seg["fileoff"]+seg["filesize"],
             f"Bundle outside prelink text: {name}")
        code = raw[off:off+size]
        need(code[:4] == b"\xce\xfa\xed\xfe", f"Not ARM Mach-O: {name}")
        strings = set(re.findall(rb"[ -~]{4,}", code))
        result[name] = {
            "id": identifier, "version": entry["CFBundleVersion"],
            "load_address": hex(va), "size": size,
            "dependencies": sorted(entry.get("OSBundleLibraries", {}).keys()),
            "device_tree_matches": sorted(
                [{"class": p.get("IOClass"), "provider": p.get("IOProviderClass"),
                  "match": p["IONameMatch"]}
                 for p in entry.get("IOKitPersonalities", {}).values()
                 if "IONameMatch" in p], key=lambda p: str(p["class"])),
            "literal_properties": {k: k.encode("ascii") in strings
                                   for k in PROPERTY_CHECKS.get(name, [])},
        }
    need(set(result)==USB_BUNDLES, "Required USB bundles missing")
    need(all(all(r["literal_properties"].values()) for r in result.values()),
         "Expected dock/PHY property references missing")
    version = re.search(rb"Darwin Kernel Version [ -~]+", raw)
    need(version and b"RELEASE_ARM_S5L8940X" in version.group(), "Not A5 release")
    return {"darwin_version": version.group().decode("ascii"),
            "prelinked_bundle_count": len(entries),
            "usb_bundles": result,
            "interpretation": {
                "host_controller_and_companion_drivers_present": True,
                "dock_accessory_manager_references_adt_functions": True,
                "phy_driver_references_adt_tuning": True,
                "pmu_driver_references_vbus": True,
                "dock_power_sequence_verified": False,
                "physical_host_mode_verified": False,
            }}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kernelcache", type=Path)
    parser.add_argument("--private-output", type=Path, help="Local output directory for user's own decompressed binary")
    args = parser.parse_args()
    blob = args.kernelcache.read_bytes()
    need(sha(blob)==SOURCE_SHA, "Unexpected kernelcache SHA-256")
    plain = decrypt_img3(blob)
    raw, compression = decompress(plain)
    layout = macho(raw)
    if args.private_output:
        args.private_output.mkdir(parents=True, exist_ok=True)
        (args.private_output/"kernel.macho").write_bytes(raw)
    prelink = plist_from_prelink(raw, layout)
    print(json.dumps({"source_sha256": sha(blob), "source_size": len(blob),
                      "plaintext_sha256": sha(plain), "kernel_sha256": sha(raw),
                      "compression": compression, "mach_o_cpu": layout["cpu"],
                      "mach_o_subtype": layout["subtype"], **summarize(raw, layout, prelink)}, indent=2))


if __name__ == "__main__":
    main()
