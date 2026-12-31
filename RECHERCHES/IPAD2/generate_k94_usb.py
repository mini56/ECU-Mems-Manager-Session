#!/usr/bin/env python3
"""Generate K94 USB DT fragment and compact evidence from a user-supplied IMG3."""
import argparse
import json
import struct
import sys
from pathlib import Path
from inspect_adt import decode_img3, unpack_adt, sha, LIMIT, report

PHY = "/arm-io/otgphyctrl"
COMPLEX = "/arm-io/usb-complex"
PMGR = "/arm-io/pmgr"
SOC = "/arm-io"
GATE_EXPECTED = {"UPERF": 0x20, "USBREG": 0x26, "USB-OTG": 0x21,
                 "USB-EHCI": 0x22, "USB-OHCI0": 0x24, "USB-OHCI1": 0x25}
UPSTREAM = "2cb402570047acf3536cadc86d25cd5af167e783"

def fields(nodes, path):
    return nodes[path][1]

def words(nodes, path, key, count=None):
    raw, flag = fields(nodes, path)[key]
    if flag or len(raw) % 4:
        raise ValueError(f"{path}/{key}: format de cellules inattendu")
    vals = list(struct.unpack("<" + "I" * (len(raw)//4), raw))
    if count is not None and len(vals) != count:
        raise ValueError(f"{path}/{key}: nombre de cellules inattendu")
    return vals

def one(nodes, path, key):
    return words(nodes, path, key, 1)[0]

def translate(addr, size, ranges):
    child, parent, length = ranges
    if not size or addr < child or addr + size > child + length:
        raise ValueError("ressource hors plage")
    return parent + addr - child

def gate_table(nodes):
    raw, flag = fields(nodes, PMGR)["device-clocks"]
    if flag or not raw or len(raw) % 44:
        raise ValueError("table PMGR non conforme a la structure A5 44 octets")
    gates = {}
    for off in range(0, len(raw), 44):
        entry = raw[off:off+44]
        name = entry[28:44].split(b"\0", 1)[0].decode("ascii")
        if name in GATE_EXPECTED or name == "USB-PHY":
            index, = struct.unpack_from("<I", entry, 12)
            if name in gates:
                raise ValueError("nom de gate duplique")
            gates[name] = {"entry_offset": off, "entry_index": off//44,
                           "id": entry[3], "register_index": index,
                           "pmgr_offset": 0x1000 + 4*index if index else None,
                           "parent_ids": [v for v in entry[8:12] if v]}
    if {k:gates.get(k,{}).get("register_index") for k in GATE_EXPECTED} != GATE_EXPECTED:
        raise ValueError("PMGR K94 ne correspond pas au pilote S5L8940X inspecte")
    return gates

def generate(data, meta):
    listed, consumed = unpack_adt(data)
    # Strict root identity, separate from firmware filename.
    report(data, meta)
    nodes = {p:(offset, props) for p,offset,props in listed}
    if len(nodes) != len(listed):
        raise ValueError("chemins ADT dupliques")
    root = fields(nodes, "/")
    model = root["model"][0].rstrip(b"\0")
    compat = root["compatible"][0].rstrip(b"\0").split(b"\0")
    if model != b"iPad2,2" or b"K94AP" not in compat or b"iPad2,2" not in compat:
        raise ValueError("identite stricte K94AP / iPad2,2 non confirmee")
    sr = words(nodes, SOC, "ranges", 3)
    ur = words(nodes, COMPLEX, "ranges", 3)
    phy = words(nodes, PHY, "reg", 2)
    cplx = words(nodes, COMPLEX, "reg", 2)
    # K93 reference base uses this address translation and same SoC.
    if sr != [0, 0x30000000, 0x10000000]:
        raise ValueError("plage arm-io incompatible avec le DTS de reference")
    translate(phy[0], phy[1], sr)
    translate(cplx[0], cplx[1], sr)
    controller = {}
    for name in ("usb-device", "usb-ehci", "usb-ohci0", "usb-ohci1"):
        path = COMPLEX+"/"+name
        reg = words(nodes, path, "reg")
        if len(reg) < 2 or len(reg)%2:
            raise ValueError("reg invalide "+path)
        relative = translate(reg[0], reg[1], ur)
        controller[name] = {"adt_offset":nodes[path][0], "reg":reg, "soc_address":relative,
                            "physical_address":translate(relative, reg[1], sr), "size":reg[1],
                            "interrupt":one(nodes,path,"interrupts"),
                            "clock_mask":one(nodes,path,"clock-mask")}
    for name in ("usb-ehci", "usb-ohci0"):
        p = COMPLEX+"/"+name+"/"+name+"-port1"
        port = {k:one(nodes,p,k) for k in ("port","port-type","port-current-limit","clock-mask")}
        if port["port"] != 1 or port["port-type"] != 2:
            raise ValueError("port dock non confirme")
        controller[name]["port1"] = port
        controller[name]["companion_id"] = one(nodes,COMPLEX+"/"+name,"companion-id")
    if controller["usb-ehci"]["companion_id"] != controller["usb-ohci0"]["companion_id"]:
        raise ValueError("appariement EHCI/OHCI divergent")
    host = [one(nodes, PHY, f"uotgtune{i}-host") for i in (1,2)]
    device = [one(nodes, PHY, f"uotgtune{i}-device") for i in (1,2)]
    dock = fields(nodes,"/dock")
    if dock["compatible"][0].rstrip(b"\0") != b"dock,30pin":
        raise ValueError("dock 30 broches non confirme")
    dock_details = {k:dock[k][0].hex() for k in (
        "function-read_acc","function-acc_pwr","function-acc_sw_en",
        "function-acc_detect","function-acc_sleep_pwr","function-usb_dock_control")}
    # Retain exact source properties for limited static hardware evidence.
    gates = gate_table(nodes)
    listed_gates = words(nodes, COMPLEX, "clock-gates")
    if set(listed_gates) != {gates[n]["id"] for n in ("USB-OTG","USB-EHCI","USB-OHCI0","USB-OHCI1","USB-PHY")}:
        raise ValueError("les gates USB du complexe ne concordent pas avec PMGR")
    ev = {"source": meta, "adt_sha256":sha(data), "adt_size":len(data),
          "parsed_size":consumed,"node_count":len(listed),"identity":"K94AP / iPad2,2",
          "upstream_commit":UPSTREAM,"arm_io_ranges":sr,"usb_complex_ranges":ur,
          "phy":{"adt_offset":nodes[PHY][0],"reg":phy,"host_tuning":host,
                 "device_tuning":device,"ref_clock_sel":one(nodes,PHY,"ref-clock-sel"),
                 "usbhostset_en_incrx":one(nodes,PHY,"usbhostset-en-incrx")},
          "usb_complex":{"adt_offset":nodes[COMPLEX][0],"reg":cplx,
                         "usb_ctl_initial_adt":one(nodes,COMPLEX,"usb_ctl"),
                         "clock_gates":words(nodes,COMPLEX,"clock-gates")},
          "controllers":controller,"pmgr_gates":gates,
          "dock":{"adt_offset":nodes["/dock"][0],"compatible":"dock,30pin",
                  "functions_raw":dock_details},
          "limits":["static ADT extraction; not a USB host test",
                    "dock power/accessory detection and live boot remain unverified",
                    "EHCI second ADT resource recorded, not consumed by generic EHCI driver"],
          }
    # The existing K93 DTS provides soc, otgphy, dwc2 and ehci labels. The
    # fragment assumes that topology, but all USB-specific values are K94.
    h, d, o = (controller[x] for x in ("usb-ehci","usb-device","usb-ohci0"))
    dtsi = f'''// SPDX-License-Identifier: GPL-2.0 OR MIT
// ECU MEMS / A1396 K94AP: USB-only fragment generated from actual ADT.
// Source IMG3 SHA256: {meta["img3_sha256"]}
// Upstream reference: OrchardLinux/linux {UPSTREAM}
// Include after a compatible S5L8940X base DTS. Hardware test pending.
// No dock/PMU power-control property is invented and no VBUS is forced.

&otgphy {{
    reg = <0x{phy[0]:x} 0x{phy[1]:x}>, <0x{cplx[0]:x} 0x{cplx[1]:x}>;
    apple,tune-host = <0x{host[0]:x} 0x{host[1]:x}>;
    apple,tune-device = <0x{device[0]:x} 0x{device[1]:x}>;
    status = "okay";
}};

&dwc2 {{
    reg = <0x{d["soc_address"]:x} 0x{d["size"]:x}>;
    interrupts = <{d["interrupt"]}>;
    dr_mode = "peripheral";
    status = "okay";
}};

&ehci {{
    reg = <0x{h["soc_address"]:x} 0x{h["size"]:x}>;
    interrupts = <{h["interrupt"]}>;
    phys = <&otgphy 1>;
    phy-names = "usb";
    status = "okay";
}};

&soc {{
    ohci0: usb@{o["soc_address"]:x} {{
        compatible = "apple,s5l8940x-ohci", "generic-ohci";
        reg = <0x{o["soc_address"]:x} 0x{o["size"]:x}>;
        interrupts = <{o["interrupt"]}>;
        phys = <&otgphy 2>;
        phy-names = "usb";
        status = "okay";
    }};
}};
'''
    return ev, dtsi

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("img3",type=Path)
    parser.add_argument("output_dir",type=Path,help="new output directory")
    args = parser.parse_args()
    try:
        if args.img3.stat().st_size > LIMIT: raise ValueError("IMG3 trop volumineux")
        data, meta = decode_img3(args.img3.read_bytes(),{"img3":args.img3.name})
        ev, dtsi = generate(data, meta)
        args.output_dir.mkdir(exist_ok=False, parents=True)
        (args.output_dir/"k94-usb-evidence.json").write_text(json.dumps(ev,indent=2,ensure_ascii=False)+"\n")
        (args.output_dir/"s5l8940x-k94-usb.dtsi").write_text(dtsi)
        print(f"K94AP: {ev['node_count']} noeuds; PHY + DWC2 + EHCI + OHCI0 verifies statiquement.")
        print("Fragment DTS et preuves generes. Aucun essai materiel.")
        return 0
    except (ValueError, KeyError, OSError, struct.error) as e:
        print(f"ERREUR: {e}",file=sys.stderr)
        return 2

if __name__ == "__main__":
    sys.exit(main())
