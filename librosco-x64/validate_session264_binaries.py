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
def check(dll_path,manager_path):
    reference=definition(ROOT/"reference-session264/mems_manager_x64.def")
    expected=definition(ROOT/"mems_manager_x64.def")
    assert len(reference)==54 and len(expected)==153
    assert all(expected.get(n)==o for n,o in reference.items())
    dll,app=PE(dll_path),PE(manager_path)
    assert dll.machine==app.machine==0x8664
    found={n:o for n,(o,_) in dll.exports.items()}
    assert found==expected
    assert "librosco.dll" not in app.imports
    imports=app.imports.get("mems_manager_x64.dll")
    assert imports, "No imports from native DLL: cannot claim binary substitution"
    by_ordinal={o:n for n,o in reference.items()}
    resolved=[]
    for kind,value in imports:
        if kind=="name":
            assert value in reference and value in found, value
            resolved.append(value)
        elif kind=="ordinal":
            assert value in by_ordinal and found.get(by_ordinal[value])==value, value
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
