#!/usr/bin/env python3
"""PE compatibility check for a separately built, provenance-verified Session 264 executable.
Does not compile or launch anything; not a hardware test.
"""
import argparse
import re
from pathlib import Path
from audit_historical_dll_compat import PE
ROOT=Path(__file__).resolve().parent
RETIRED_ORDINALS = frozenset((67,70,71))
def definition(path, retired=()):
    entries = {}
    ordinals = set()
    in_exports = False
    for number, raw in enumerate(Path(path).read_text(encoding="utf-8").splitlines(), 1):
        line = raw.split(";", 1)[0].strip()
        if not line:
            continue
        if not in_exports and re.fullmatch(r"LIBRARY\s+mems_manager_x64", line, re.I):
            continue
        if not in_exports and line.upper() == "EXPORTS":
            in_exports = True
            continue
        match = re.fullmatch(r"(\w+)\s+@(\d+)", line, re.ASCII)
        if not in_exports or not match:
            raise AssertionError(f"{path}:{number}: unexpected definition line")
        name, ordinal = match.group(1), int(match.group(2))
        if name in entries or ordinal in ordinals or not 1 <= ordinal <= 65535:
            raise AssertionError(f"{path}:{number}: duplicate name/ordinal or invalid ordinal")
        entries[name] = ordinal
        ordinals.add(ordinal)
    if not entries or ordinals != set(range(1, max(ordinals) + 1)) - set(retired) or ordinals & set(retired):
        raise AssertionError(f"{path}: missing or non-contiguous export ordinals")
    return entries
def require(condition, message):
    if not condition:
        raise AssertionError(message)

def check_dll(dll_path, arch="x64"):
    require(arch in ("x64", "x86"), "Unsupported DLL architecture")
    reference=definition(ROOT/"reference-session264/mems_manager_x64.def")
    expected=definition(ROOT/"mems_manager_x64.def", RETIRED_ORDINALS)
    require(len(reference)==54 and len(expected)==266, 'Unexpected reference or DLL export count')
    require(all(expected.get(n)==o for n,o in reference.items()), 'Manager export mapping differs')
    dll=PE(dll_path)
    machine, is64, label = (0x8664, True, "AMD64 PE32+") if arch == "x64" else (0x14C, False, "I386 PE32")
    require(dll.machine==machine and dll.is64==is64, "DLL must be "+label)
    require(dll.characteristics & 0x2000, 'Expected a DLL')
    found={n:o for n,(o,_) in dll.exports.items()}
    require(found==expected, 'DLL export mapping differs')
    require(set(dll.export_slots)==set(range(1,max(expected.values())+1)), 'Unexpected ordinal span')
    require({o for o,rva in dll.export_slots.items() if rva}==set(expected.values()),
            'Missing or additional callable slots (including unnamed exports)')
    require(all(dll.export_slots[o]==0 for o in RETIRED_ORDINALS), 'Retired ordinal is callable')
    export_rva=dll.u32(dll.directory)
    export_size=dll.u32(dll.directory+4)
    for name, (_, rva) in dll.exports.items():
        require(rva!=0 and not export_rva<=rva<export_rva+export_size, f'Null or forwarded export: {name}')
        dll.offset(rva)
        require(dll.executable_rva(rva), f'Export does not point to executable code: {name}')
    print('PE_DLL_EXPORTS_PASS:', len(found), 'exact names and ordinals; '+label)
    return reference, found

def check(dll_path,manager_path):
    reference, found = check_dll(dll_path)
    app=PE(manager_path)
    require(app.machine==0x8664 and app.is64, 'Executable must be AMD64 PE32+')
    require(not app.characteristics & 0x2000, 'Expected an executable, not a DLL')
    require("librosco.dll" not in app.imports, "Obsolete DLL import")
    imports=app.imports.get("mems_manager_x64.dll")
    require(imports, "No imports from native DLL: cannot claim binary substitution")
    by_ordinal={o:n for n,o in reference.items()}
    resolved=[]
    for kind,value in imports:
        if kind=="name":
            require(value in reference and value in found, f'Unresolved import: {value}')
            resolved.append(value)
        elif kind=="ordinal":
            require(value in by_ordinal and found.get(by_ordinal[value])==value, f'Unresolved ordinal: {value}')
            resolved.append(by_ordinal[value])
        else:
            raise AssertionError((kind,value))
    print("PE imports resolved:",len(resolved),"Reference exports:",len(reference),"DLL exports:",len(found))
    print("PE only; executable provenance must be checked independently; no ECU or UI qualification.")
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--dll",required=True)
    p.add_argument("--manager")
    p.add_argument("--arch", choices=("x64","x86"), default="x64")
    a=p.parse_args()
    if a.manager:
        if a.arch != "x64":
            p.error("Session 264 executable import check is x64 only")
        check(a.dll,a.manager)
    else:
        check_dll(a.dll,a.arch)
