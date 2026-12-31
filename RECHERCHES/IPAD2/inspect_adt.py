#!/usr/bin/env python3
"""Offline, read-only extraction of USB evidence from an Apple A5 device tree."""
import argparse
import hashlib
import json
import plistlib
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

LIMIT = 16 * 1024 * 1024
BUILD = "12H321"
PRODUCT = "iPad2,2"
BOARD = "k94ap"
# Public firmware metadata (Donner 12H321, iPad2,2, DeviceTree only).
DT_IV = "31eafb5f2872333f49c391407533b913"
DT_KEY = "2340ba7b12093ebe1c4f9ad6adefb78b8aa5df718f63f4671dbc882cc657abfe"
USB_WORDS = ("usb", "ohci", "ehci", "otg", "dock", "vbus", "pmgr", "accessory")
PROP_NAMES = {"name", "model", "compatible", "device_type", "reg", "ranges",
              "interrupts", "interrupt-parent", "interrupts-extended",
              "clock-gates", "clock-ids", "device-clocks", "power-domains",
              "phandle", "AAPL,phandle", "gpio", "gpios", "status",
              "#address-cells", "#size-cells", "#interrupt-cells",
              "port", "port-type", "port-current-limit", "port-count", "bus-number",
              "companion-id", "location", "ref-clock-sel", "phy-tuning-val",
              "function-read_acc", "function-acc_pwr", "function-acc_sw_en",
              "function-acc_detect", "function-acc_sleep_pwr", "function-dmon_voltage",
              "primary-port-id", "usb_ctl",
              "uotgtune1-host", "uotgtune2-host", "uotgtune1-device", "uotgtune2-device"}

def sha(data):
    return hashlib.sha256(data).hexdigest()

def unpack_adt(data):
    if not 8 <= len(data) <= LIMIT:
        raise ValueError("taille ADT hors limites")
    nodes = []
    pos = 0

    def take(n):
        nonlocal pos
        if n < 0 or pos + n > len(data):
            raise ValueError(f"ADT tronque a {pos}")
        out = data[pos:pos+n]
        pos += n
        return out

    def walk(parent, depth):
        if depth > 64 or len(nodes) > 20000:
            raise ValueError("limite de structure ADT")
        offset = pos
        count, children = struct.unpack("<II", take(8))
        if count > 8192 or children > 8192 or not count:
            raise ValueError(f"entete ADT invalide a {offset}")
        props = {}
        for _ in range(count):
            key = take(32).split(b"\0", 1)[0].decode("ascii")
            if not key or key in props:
                raise ValueError(f"propriete ADT invalide a {pos}")
            raw_length, = struct.unpack("<I", take(4))
            length = raw_length & 0x7fffffff
            val = take(length)
            take((-length) % 4)
            props[key] = (val, bool(raw_length & 0x80000000))
        name = props.get("name", (b"", False))[0].split(b"\0", 1)[0].decode("ascii")
        if not name or ("/" in name and not (depth == 0 and name == "/")):
            raise ValueError(f"nom ADT invalide a {offset}")
        path = "/" if depth == 0 else parent.rstrip("/") + "/" + name
        nodes.append((path, offset, props))
        for _ in range(children):
            walk(path, depth + 1)

    walk("", 0)
    # AES block padding can leave at most 15 trailing bytes.
    if len(data) - pos > 15:
        raise ValueError(f"donnees inattendues apres ADT : {len(data)-pos} octets")
    return nodes, pos

def img3_payload(img, include_cipher_padding=False):
    if len(img) < 20 or len(img) > LIMIT:
        raise ValueError("taille IMG3 invalide")
    magic, full, payload_size, signed_size, ident = struct.unpack_from("<5I", img)
    if magic not in (0x496d6733, 0x696d6733) or full > len(img):
        raise ValueError("entete IMG3 invalide")
    end = 20 + payload_size
    if end > full or signed_size > payload_size:
        raise ValueError("taille des tags IMG3 invalide")
    # 'dtre' identifies DeviceTree; verify before decrypting.
    if ident != int.from_bytes(b"dtre", "big"):
        raise ValueError("IMG3 n'est pas un DeviceTree")
    found = None
    padded = None
    encrypted = False
    chip = board = None
    p = 20
    while p < end:
        if p + 12 > end:
            raise ValueError("entete de tag IMG3 tronquee")
        tag, total, size = struct.unpack_from("<3I", img, p)
        if total < 12 or size > total - 12 or p + total > end:
            raise ValueError(f"tag IMG3 invalide a {p}")
        if tag == int.from_bytes(b"DATA", "big"):
            if found is not None:
                raise ValueError("plusieurs sections DATA")
            found = img[p+12:p+12+size]
            # In encrypted IMG3 DATA the declared plaintext size can be shorter
            # than its AES ciphertext. Tag alignment supplies the final block.
            aligned_size = (size + 15) & ~15
            if aligned_size <= total - 12:
                padded = img[p+12:p+12+aligned_size]
        elif tag == int.from_bytes(b"KBAG", "big"):
            encrypted = True
        elif tag in (int.from_bytes(b"CHIP", "big"), int.from_bytes(b"BORD", "big")):
            if size != 4:
                raise ValueError("taille du tag CHIP/BORD invalide")
            v, = struct.unpack_from("<I", img, p + 12)
            if tag == int.from_bytes(b"CHIP", "big"):
                if chip is not None:
                    raise ValueError("tag CHIP duplique")
                chip = v
            else:
                if board is not None:
                    raise ValueError("tag BORD duplique")
                board = v
        p += total
    if found is None:
        raise ValueError("section DATA absente")
    if (chip is not None and chip != 0x8940) or (board is not None and board != 0x06):
        raise ValueError("CHIP/BORD IMG3 incompatibles avec K94")
    if include_cipher_padding and encrypted:
        if padded is None:
            raise ValueError("dernier bloc AES absent du tag DATA")
        return padded, encrypted, len(found)
    if include_cipher_padding:
        return found, encrypted, len(found)
    return found, encrypted

def extract_ipsw(path):
    with zipfile.ZipFile(path) as z:
        mi = z.getinfo("BuildManifest.plist")
        if mi.file_size > LIMIT:
            raise ValueError("manifest trop volumineux")
        manifest = plistlib.loads(z.read(mi))
        if manifest.get("ProductBuildVersion") != BUILD or PRODUCT not in manifest.get("SupportedProductTypes", []):
            raise ValueError("IPSW attendu : iPad2,2 / 12H321 (8.4.1)")
        names = [entry for entry in z.infolist()
                 if entry.filename.rsplit("/", 1)[-1].lower() == "devicetree.k94ap.img3"]
        if len(names) != 1 or names[0].file_size > LIMIT:
            raise ValueError("DeviceTree.k94ap.img3 absent, ambigu ou trop volumineux")
        img = z.read(names[0])
    return decode_img3(img, {"ipsw": path.name, "product": PRODUCT})

def decode_img3(img, meta):
    payload, encrypted, declared_size = img3_payload(img, include_cipher_padding=True)
    ciphertext_size = len(payload) if encrypted else 0
    if encrypted:
        payload = subprocess.run(
            ["openssl", "enc", "-d", "-aes-256-cbc", "-K", DT_KEY,
             "-iv", DT_IV, "-nopad"], input=payload, capture_output=True,
            check=True, timeout=30).stdout
        if len(payload) < declared_size:
            raise ValueError("DATA dechiffree tronquee")
        # Apple declares the unpadded ADT length. Discard only cipher padding.
        payload = payload[:declared_size]
    return payload, {**meta, "expected_build": BUILD,
                     "img3_sha256": sha(img), "img3_encrypted": encrypted,
                     "declared_data_size": declared_size,
                     "ciphertext_size": ciphertext_size}


def values(prop):
    raw, flag = prop
    v = {"size": len(raw), "flag": flag, "hex": raw.hex()}
    if len(raw) and len(raw) % 4 == 0 and len(raw) <= 64:
        v["u32le"] = [f"0x{x:08x}" for x in struct.unpack("<" + "I"*(len(raw)//4), raw)]
    if raw and len(raw) <= 512 and all(c == 0 or 32 <= c < 127 for c in raw):
        v["text"] = raw.rstrip(b"\0").replace(b"\0", b"|").decode("ascii")
    return v

def report(data, meta):
    nodes, parsed = unpack_adt(data)
    root = nodes[0][2]
    identity_fields = {k: values(root[k]) for k in ("name", "model", "compatible") if k in root}
    identity_blob = b"\0".join(root.get(k, (b"", False))[0].lower() for k in ("model", "compatible", "name"))
    # IPSW input has already been checked against the exact product/build and DT filename.
    # A raw tree must identify itself as the expected product/board.
    if not (BOARD.encode() in identity_blob or PRODUCT.lower().encode() in identity_blob):
        raise ValueError("identite K94/iPad2,2 non confirmee dans la racine ADT")
    matches = []
    for path, offset, props in nodes:
        compat = props.get("compatible", (b"", False))[0].decode("ascii", "ignore").lower()
        if path in ("/", "/arm-io", "/charger", "/arm-io/i2c0/pmu") or any(word in path.lower() or word in compat for word in USB_WORDS):
            selected = {k: values(v) for k, v in props.items()
                        if k in PROP_NAMES or any(term in k.lower() for term in ("tune", "vbus", "usb", "ohci", "ehci", "otg", "power", "gpio", "clock", "interrupt"))}
            # No unrelated serial numbers, ECID or user data.
            # A large binary clock table is not needed in a report; only its
            # relevant entries are decoded in the K94 USB generator.
            for k, v in tuple(selected.items()):
                if v["size"] > 512:
                    selected[k] = {"size": v["size"], "sha256": sha(props[k][0]), "flag": v["flag"]}
            matches.append({"path": path, "offset": offset, "properties": selected})
    return {"source": meta, "adt_sha256": sha(data), "parsed_size": parsed,
            "nodes_total": len(nodes), "identity": identity_fields,
            "usb_nodes": matches,
            "status": "extraction statique uniquement; aucun port USB valide"}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--ipsw", type=Path, help="IPSW local iPad2,2 12H321")
    source.add_argument("--raw-adt", type=Path, help="ADT K94 deja dechiffre")
    source.add_argument("--img3", type=Path, help="DeviceTree.k94ap.img3 extrait du firmware 12H321")
    parser.add_argument("--output", type=Path, help="rapport JSON (sinon stdout)")
    args = parser.parse_args()
    try:
        if args.ipsw:
            data, meta = extract_ipsw(args.ipsw)
        elif args.img3:
            if args.img3.stat().st_size > LIMIT:
                raise ValueError("IMG3 trop volumineux")
            data, meta = decode_img3(args.img3.read_bytes(), {"img3": args.img3.name,
                                                              "build_not_manifest_verified": True})
        else:
            if args.raw_adt.stat().st_size > LIMIT:
                raise ValueError("ADT trop volumineux")
            data, meta = args.raw_adt.read_bytes(), {"raw": args.raw_adt.name}
        result = json.dumps(report(data, meta), ensure_ascii=False, indent=2) + "\n"
        if args.output:
            # Exclusively create a new report; never overwrite source or another report.
            with args.output.open("x", encoding="utf-8") as f:
                f.write(result)
        else:
            print(result, end="")
        return 0
    except (ValueError, OSError, UnicodeError, KeyError, zipfile.BadZipFile,
            subprocess.SubprocessError, struct.error, plistlib.InvalidFileException) as e:
        print(f"ERREUR: {e}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    sys.exit(main())
