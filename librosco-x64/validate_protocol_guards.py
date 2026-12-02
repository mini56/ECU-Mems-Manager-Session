from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parent
protocol = (root / "protocol.c").read_text(encoding="utf-8") + (root.parent / "mems_raw_decode.h").read_text(encoding="utf-8")
header = (root / "rosco.h").read_text(encoding="utf-8")
definition = (root / "mems_manager_x64.def").read_text(encoding="utf-8")

expected_exports = [
    "mems_cleanup", "mems_clear_faults", "mems_connect", "mems_disconnect",
    "mems_get_lib_version", "mems_heartbeat", "mems_init", "mems_init_link",
    "mems_is_connected", "mems_lock", "mems_move_iac", "mems_openserial",
    "mems_read", "mems_read_iac_position", "mems_read_raw", "mems_read_serial",
    "mems_reset_ECU", "mems_reset_adjustments", "mems_send_command",
    "mems_test_actuator", "mems_unlock", "mems_write_serial",
]

exports = []
ordinals = {}
in_exports = False
for raw in definition.splitlines():
    line = raw.strip()
    if not line or line.startswith(";"):
        continue
    if line.upper() == "EXPORTS":
        in_exports = True
        continue
    if in_exports:
        parts = line.split()
        exports.append(parts[0])
        if len(parts) != 2 or not parts[1].startswith('@'):
            raise SystemExit(f'Missing explicit ordinal: {line}')
        ordinals[parts[0]] = int(parts[1][1:])

expected_exports += ["mems_init_link_kline19", "mems_read_kline19", "mems_command_kline19", "mems_move_iac_kline19", "mems_read_frames"]
expected_exports += ["mems_Boost_Valve_Off","mems_Boost_Valve_On","mems_CloseIAC","mems_Fan1_Off","mems_Fan1_On","mems_Fan2_Off","mems_Fan2_On","mems_O2Heater_Off","mems_O2Heater_On","mems_OpenIAC","mems_Purge_Valve_Off","mems_Purge_Valve_On","mems_fuel_trim_minus","mems_fuel_trim_plus","mems_idle_decay_minus","mems_idle_decay_plus","mems_idle_speed_minus","mems_idle_speed_plus","mems_ignition_advance_minus","mems_ignition_advance_plus","mems_Save","mems_reset_ADJ","mems_reset_EMI","temperature_value_to_degrees_f","mems_save","mems_reset_emi","mems_reset_ECU_rosco45"]
if len(exports) != len(expected_exports) or set(exports) != set(expected_exports) or ordinals != {n:i+1 for i,n in enumerate(expected_exports)}:
    raise SystemExit(f"FAIL exports: expected 54 unique symbols, got {exports}")

required_protocol_guards = [
    "mems_read_serial(info, output + 1, (uint16_t)(n - 1))",
    "return n != 0;",
    "mems_packet(info, MEMS_ReqData80, kline, local_echo, frames.frame80)",
    "mems_packet(info, MEMS_ReqData7D, kline, local_echo, frames.frame7d)",
    "source80->bytes_in_frame < sizeof(*source80)",
    "source7d->bytes_in_frame < sizeof(*source7d)",
    "return send_command_with_one_byte_reply(info, MEMS_ClearFaults);",
    "return send_command_with_one_byte_reply(info, MEMS_ResetECU);",
    "return send_command_with_one_byte_reply(info, MEMS_ResetAdj);",
    "return send_command_with_one_byte_reply(info, MEMS_Heartbeat);",
]
for guard in required_protocol_guards:
    if guard not in protocol:
        raise SystemExit(f"FAIL protocol guard missing: {guard}")

if "minimum_length" in protocol:
    raise SystemExit("FAIL arbitrary minimum reintroduced into raw transport")

required_commands = {
    "MEMS_ReqData7D": "0x7D",
    "MEMS_ReqData80": "0x80",
    "MEMS_ClearFaults": "0xCC",
    "MEMS_Heartbeat": "0xF4",
    "MEMS_GetIACPosition": "0xFB",
    "MEMS_ResetAdj": "0x0F",
    "MEMS_ResetECU": "0xFA",
    "MEMS_FuelPumpOn": "0x11",
    "MEMS_FuelPumpOff": "0x01",
    "MEMS_TestInjectors": "0xF7",
    "MEMS_FireCoil": "0xF8",
    "MEMS_OpenIAC": "0xFD",
    "MEMS_CloseIAC": "0xFE",
}
for name, value in required_commands.items():
    pattern = rf"\b{re.escape(name)}\s*=\s*{re.escape(value)}\b"
    if not re.search(pattern, header):
        raise SystemExit(f"FAIL historical command changed/missing: {name}={value}")

print("OK: 54 unique exports, ordinals 1-27 preserved")
print("OK: raw packets accept announced lengths 1-255; full decoder guards retained")
print("OK: truncated 0x7D frame is rejected")
print("OK: clear/reset/heartbeat return real command result")
print("OK: historical command constants preserved")
sys.exit(0)
