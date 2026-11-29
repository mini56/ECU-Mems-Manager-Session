#!/usr/bin/env python3
"""PE compatibility check for a separately built, provenance-verified Session 264 executable.
Does not compile or launch anything; not a hardware test.
"""
import argparse
import re
from pathlib import Path
from audit_historical_dll_compat import PE
ROOT=Path(__file__).resolve().parent
def definition(path):
    return dict((n,int(o)) for n,o in re.findall(r"^\s*(\w+)\s+@(\d+)\s*$",Path(path).read_text(encoding="utf-8"),re.M))
def require(condition, message):
    if not condition:
        raise AssertionError(message)

def check(dll_path,manager_path):
    reference=definition(ROOT/"reference-session264/mems_manager_x64.def")
    expected=definition(ROOT/"mems_manager_x64.def")
    require(len(reference)==54 and len(expected)==153, 'Unexpected reference or DLL export count')
    require(all(expected.get(n)==o for n,o in reference.items()), 'Manager export mapping differs')
    dll,app=PE(dll_path),PE(manager_path)
    require(dll.machine==app.machine==0x8664 and dll.is64 and app.is64, 'Both binaries must be AMD64 PE32+')
    require(dll.characteristics & 0x2000 and not app.characteristics & 0x2000, 'Expected DLL and executable, not two arbitrary PE files')
    found={n:o for n,(o,_) in dll.exports.items()}
    require(found==expected, 'DLL export mapping differs')
    require(set(dll.export_slots)==set(expected.values()), 'Missing or additional ordinal slots (including unnamed exports)')
    export_rva=dll.u32(dll.directory)
    export_size=dll.u32(dll.directory+4)
    for name, (_, rva) in dll.exports.items():
        require(rva!=0 and not export_rva<=rva<export_rva+export_size, f'Null or forwarded export: {name}')
        dll.offset(rva)
        require(dll.executable_rva(rva), f'Export does not point to executable code: {name}')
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
    p.add_argument("--manager",required=True)
    a=p.parse_args()
    check(a.dll,a.manager)
