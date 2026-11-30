#!/usr/bin/env python3
"""Check both historical *binary* DLL contracts against our new DLL and Manager.

Works with the PE files themselves (not with promises or just header text).
Does not execute hardware commands or modify an ECU.
"""
import argparse
import hashlib
import re
import struct
from pathlib import Path

ORIGINAL_22_SHA256 = "a5ad466f8f1a198a6f8259a5ea5ab59775815c8cbc9637aa584db9e9c811d38f"
ORIGINAL_45_GIT_BLOB = "2b334adfd63d3eb606195ad2ac806ffe6fbd4748"
ORIGINAL_22 = {
    "mems_reset_ECU": 0xFA,
    "mems_reset_adjustments": 0x0F,
    "mems_clear_faults": 0xCC,
    "mems_heartbeat": 0xF4,
}
ORIGINAL_45 = {
    # All original one-byte named actuator/tuning commands, verified directly
    # in the published LeopoldG x86 machine-code entrypoints, not the header.
    "mems_Boost_Valve_Off": 0x0B,
    "mems_Boost_Valve_On": 0x1B,
    "mems_CloseIAC": 0xFE,
    "mems_Fan1_Off": 0x0D,
    "mems_Fan1_On": 0x1D,
    "mems_Fan2_Off": 0x0E,
    "mems_Fan2_On": 0x1E,
    "mems_O2Heater_Off": 0x09,
    "mems_O2Heater_On": 0x19,
    "mems_OpenIAC": 0xFD,
    "mems_Purge_Valve_Off": 0x08,
    "mems_Purge_Valve_On": 0x18,
    "mems_Save": 0x81,
    "mems_clear_faults": 0xCC,
    "mems_fuel_trim_minus": 0x7A,
    "mems_fuel_trim_plus": 0x79,
    "mems_heartbeat": 0xF4,
    "mems_idle_decay_minus": 0x8A,
    "mems_idle_decay_plus": 0x89,
    "mems_idle_speed_minus": 0x92,
    "mems_idle_speed_plus": 0x91,
    "mems_ignition_advance_minus": 0x94,
    "mems_ignition_advance_plus": 0x93,
    "mems_reset_ADJ": 0xFA,
    "mems_reset_ECU": 0xAF,
    "mems_reset_EMI": 0x0F,
    "mems_move_iac": 0xFB,
    "mems_read_iac_position": 0xFB,
    "mems_read": 0x80,
    "mems_read_raw": 0x80,
    "mems_init_link": 0xCA,
}


class PE:
    def __init__(self, path):
        self.path = Path(path)
        self.data = self.path.read_bytes()
        self.check(self.data[:2] == b"MZ", "MZ marker")
        pe = self.u32(0x3C)
        self.check(self.data[pe:pe + 4] == b"PE\x00\x00", "PE marker")
        self.machine = self.u16(pe + 4)
        nsections = self.u16(pe + 6)
        sizeopt = self.u16(pe + 20)
        opt = pe + 24
        magic = self.u16(opt)
        self.check(magic in (0x10B, 0x20B), "PE32/PE32+")
        self.is64 = magic == 0x20B
        self.directory = opt + (112 if self.is64 else 96)
        self.characteristics = self.u16(pe + 22)
        self.check(self.directory + 16 <= opt + sizeopt, "optional header data directories")
        self.check(self.directory + 16 <= len(self.data), "truncated optional header")
        self.check(self.u32(self.directory-4) >= 2, "missing export/import directory entries")
        self.sections = []
        self.export_slots = {}
        self.export_sections = {}
        for i in range(nsections):
            x = opt + sizeopt + 40 * i
            virtual_size = self.u32(x + 8)
            virtual_address = self.u32(x + 12)
            raw_size = self.u32(x + 16)
            raw_offset = self.u32(x + 20)
            self.check(raw_size == 0 or raw_offset + raw_size <= len(self.data), "section raw data outside file")
            self.sections.append((virtual_address, raw_size, raw_offset))
            self.export_sections[virtual_address] = self.u32(x + 36)
        self.exports = self.read_exports()
        self.imports = self.read_imports()

    def check(self, condition, message):
        if not condition:
            raise AssertionError(f"{self.path}: {message}")

    def u16(self, offset):
        return struct.unpack_from("<H", self.data, offset)[0]

    def u32(self, offset):
        return struct.unpack_from("<I", self.data, offset)[0]

    def u64(self, offset):
        return struct.unpack_from("<Q", self.data, offset)[0]

    def offset(self, rva, length=1):
        self.check(length > 0, "invalid RVA range size")
        for base, size, raw_offset in self.sections:
            if base <= rva and rva + length <= base + size:
                result = raw_offset + rva - base
                self.check(result + length <= len(self.data), f"RVA {rva:x} out of file")
                return result
        raise AssertionError(f"{self.path}: RVA {rva:x} not backed by section raw data")

    def executable_rva(self, rva):
        return any(base <= rva < base + size and
                   self.export_sections[base] & 0x20000000
                   for base, size, _ in self.sections)

    def string_rva(self, rva, prefix=0):
        start = self.offset(rva, prefix+1)
        for base, size, raw_offset in self.sections:
            if base <= rva < base+size:
                end = self.data.find(b"\x00", start+prefix, raw_offset+size)
                self.check(end >= 0, "unterminated PE string")
                return self.data[start+prefix:end].decode("ascii")
        raise AssertionError("missing PE string section")

    def read_exports(self):
        rva = self.u32(self.directory)
        size = self.u32(self.directory + 4)
        if not rva:
            self.check(size == 0, "export size without directory")
            return {}
        self.check(size >= 40, "short export directory")
        self.offset(rva, size)
        x = self.offset(rva, 40)
        base = self.u32(x + 16)
        function_count = self.u32(x + 20)
        count = self.u32(x + 24)
        self.check(function_count <= 65536 and count <= 65536, "unreasonable export table size")
        if not function_count:
            self.check(count == 0, "names without export slots")
            return {}
        functions = self.offset(self.u32(x + 28), function_count * 4)
        self.export_slots = {base+i:self.u32(functions+4*i) for i in range(function_count)}
        if not count:
            return {}
        names = self.offset(self.u32(x + 32), count * 4)
        ordinals = self.offset(self.u32(x + 36), count * 2)
        values = {}
        for i in range(count):
            name = self.string_rva(self.u32(names + 4 * i))
            ordinal_index = self.u16(ordinals + 2 * i)
            self.check(ordinal_index < function_count, "export ordinal index outside table")
            self.check(name not in values, "duplicate export name")
            values[name] = (base + ordinal_index, self.export_slots[base+ordinal_index])
        return values

    def read_imports(self):
        directory_rva = self.u32(self.directory + 8)
        directory_size = self.u32(self.directory + 12)
        if not directory_rva:
            self.check(directory_size == 0, "import size without directory")
            return {}
        self.check(directory_size >= 20, "short import directory")
        self.offset(directory_rva, directory_size)
        imports = {}
        for i in range(directory_size // 20):
            pos = self.offset(directory_rva+i*20, 20)
            original_thunk, stamp, chain, name_rva, first_thunk = struct.unpack_from("<IIIII", self.data, pos)
            if not (original_thunk or stamp or chain or name_rva or first_thunk):
                return imports
            self.check(name_rva and first_thunk, "incomplete import descriptor")
            library = self.string_rva(name_rva).lower()
            self.check(bool(library), "empty import library")
            thunk_rva = original_thunk or first_thunk
            width = 8 if self.is64 else 4
            mask = 1 << (width * 8 - 1)
            records = []
            # Read each entry through the RVA bounds checker. Never silently
            # accept an unterminated list or truncate at an arbitrary count.
            for j in range(len(self.data)//width+1):
                thunk = self.offset(thunk_rva+j*width, width)
                value = self.u64(thunk) if self.is64 else self.u32(thunk)
                if not value:
                    break
                if value & mask:
                    self.check(not (value & ~(mask|0xffff)), "invalid import ordinal bits")
                    records.append(("ordinal", value & 0xffff))
                else:
                    self.check(value <= 0xffffffff, "invalid import name RVA")
                    records.append(("name", self.string_rva(value, 2)))
            else:
                raise AssertionError("unterminated import thunk table")
            self.offset(first_thunk, (len(records)+1)*width)
            imports.setdefault(library, []).extend(records)
        raise AssertionError("unterminated import descriptor table")

    def command(self, symbol):
        ordinal, rva = self.exports[symbol]
        start = self.offset(rva)
        # Both originals used the x86 instruction:
        # C7 44 24 04 xx 00 00 00 (mov dword [esp+4], command).
        first = self.data[start:start + 120]
        # LeopoldG's link initializer loads its first byte CA with MOV byte
        # (C6 44 24 3A CA), unlike its one-byte command wrappers (C7).
        if symbol == "mems_init_link":
            self.check(b"\xc6\x44\x24\x3a\xca" in first,
                       "LeopoldG init must begin with 0xCA")
            return 0xCA
        candidates = re.findall(rb"\xc7\x44\x24\x04(.)\x00\x00\x00", first)
        candidates = [v[0] for v in candidates if v[0] != 0xff]
        self.check(len(candidates) >= 1, f"{symbol} lacks x86 command immediate")
        return candidates[0]


def assert_equal(actual, expected, label):
    if actual != expected:
        raise AssertionError(f"{label}: got {actual!r}, expected {expected!r}")


def check_historical_names(old22, old45, rebuilt):
    # Names are portable across these historical ABIs; x86 ordinals are not.
    missing22 = set(old22.exports) - set(rebuilt.exports)
    missing45 = set(old45.exports) - set(rebuilt.exports)
    assert_equal(missing22, set(), "Manager original export names preserved")
    assert_equal(missing45, set(), "LeopoldG original export names preserved")
    # Manager's FA reset and the distinct historical AF reset coexist.
    assert_equal(rebuilt.exports["mems_reset_ECU"][0], 17, "Manager ECU reset ordinal")
    assert_equal(rebuilt.exports["mems_reset_ECU_rosco45"][0], 54, "Manager historical reset alias ordinal")
    assert_equal(rebuilt.exports["mems_reset_ECU_leopold"][0], 153, "explicit LeopoldG ECU reset ordinal")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--old22", required=True)
    parser.add_argument("--old45", required=True)
    parser.add_argument("--new", required=True)
    parser.add_argument("--manager", required=True)
    args = parser.parse_args()

    old22 = PE(args.old22)
    old45 = PE(args.old45)
    rebuilt = PE(args.new)

    assert_equal(hashlib.sha256(old22.data).hexdigest(),
                 ORIGINAL_22_SHA256, "Manager original DLL provenance")
    blob = b"blob " + str(len(old45.data)).encode() + b"\x00" + old45.data
    assert_equal(hashlib.sha1(blob).hexdigest(), ORIGINAL_45_GIT_BLOB,
                 "LeopoldG original DLL provenance")
    assert_equal(len(old22.data), 49672, "original Manager size")
    assert_equal(len(old45.data), 63161, "original LeopoldG size")
    assert_equal(old22.machine, 0x14C, "Manager original is x86")
    assert_equal(old45.machine, 0x14C, "LeopoldG original is x86")
    assert_equal(len(old22.exports), 22, "Manager original export count")
    assert_equal(len(old45.exports), 45, "LeopoldG export count")

    for name, code in ORIGINAL_22.items():
        assert_equal(old22.command(name), code, f"real Manager DLL {name}")
    for name, code in ORIGINAL_45.items():
        assert_equal(old45.command(name), code, f"real LeopoldG DLL {name}")

    # Use the single authoritative x64 PE check, never obsolete x86 ordinals.
    from validate_session264_binaries import check
    check(args.new, args.manager)
    check_historical_names(old22, old45, rebuilt)
    print("HISTORICAL_DLL_BINARY_COMPARE_PASS: original 22/45 names preserved; current x64 159 export mapping validated")
    print("HISTORICAL_COMMANDS_PASS: original x86 Manager ECU=FA, adjustments=0F; LeopoldG ECU=AF, ADJ=FA, EMI=0F, Save=81")
    print("SCOPE: historical command immediates and current import/export mapping only; no proof of new machine-code command semantics or ECU behavior")


if __name__ == "__main__":
    main()
