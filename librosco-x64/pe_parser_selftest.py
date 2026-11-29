"""Offline checks using two minimal AMD64 PE fixtures (not Manager).
Build with clang --target=x86_64-pc-windows-msvc and lld-link:
DLL exports alpha and beta, EXE imports both from fixture.dll.
Usage: python pe_parser_selftest.py fixture.dll fixture.exe
"""
import struct
import sys
import tempfile
from pathlib import Path
from audit_historical_dll_compat import PE

def run(dll_path, exe_path):
    dll, app = PE(dll_path), PE(exe_path)
    if not (dll.machine == app.machine == 0x8664 and dll.is64 and app.is64):
        raise AssertionError("fixture architecture")
    if set(dll.exports) != {'alpha', 'beta'} or not all(dll.executable_rva(rva) for _, rva in dll.exports.values()):
        raise AssertionError("fixture exports")
    if set(app.imports['fixture.dll']) != {('name', 'alpha'), ('name', 'beta')}:
        raise AssertionError("fixture imports")
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / 'bad.pe'
        def reject(label, source, pos, value, fmt='<I'):
            data = bytearray(source.data)
            struct.pack_into(fmt, data, pos, value)
            path.write_bytes(data)
            try:
                PE(path)
            except (AssertionError, struct.error, UnicodeError):
                print('PASS:', label)
                return
            raise AssertionError('Unexpected acceptance: ' + label)
        reject('directory count too small', dll, dll.directory-4, 1)
        reject('export size zero', dll, dll.directory+4, 0)
        reject('export directory too short', dll, dll.directory+4, 39)
        reject('export directory outside physical section', dll, dll.directory+4, 0xffffffff)
        e = dll.offset(dll.u32(dll.directory))
        reject('invalid ordinal index', dll, dll.offset(dll.u32(e+36)), 2, '<H')
        i = app.offset(app.u32(app.directory+8))
        reject('invalid IAT RVA', app, i+16, 0xffffffff)
        reject('missing import table terminator', app, app.directory+12, 20)
    print('PASS: 2 valid PE fixtures and 7 malformed cases')

if __name__ == '__main__':
    run(sys.argv[1], sys.argv[2])
