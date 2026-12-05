from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parent
protocol = (root / "protocol.c").read_text(encoding="utf-8")
header = (root / "rosco.h").read_text(encoding="utf-8")
definition = (root / "mems_manager_x64.def").read_text(encoding="utf-8")

expected_exports = [
    "mems_cleanup",
    "mems_clear_faults",
    "mems_connect",
    "mems_disconnect",
    "mems_get_lib_version",
    "mems_heartbeat",
    "mems_init",
    "mems_init_link",
    "mems_is_connected",
    "mems_lock",
    "mems_move_iac",
    "mems_openserial",
    "mems_read",
    "mems_read_iac_position",
    "mems_read_raw",
    "mems_read_serial",
    "mems_reset_ECU",
    "mems_reset_adjustments",
    "mems_send_command",
    "mems_test_actuator",
    "mems_unlock",
    "mems_write_serial",
    "mems_init_link_kline19",
    "mems_read_kline19",
    "mems_command_kline19",
    "mems_move_iac_kline19",
    "mems_read_frames",
    "mems_Boost_Valve_Off",
    "mems_Boost_Valve_On",
    "mems_CloseIAC",
    "mems_Fan1_Off",
    "mems_Fan1_On",
    "mems_Fan2_Off",
    "mems_Fan2_On",
    "mems_O2Heater_Off",
    "mems_O2Heater_On",
    "mems_OpenIAC",
    "mems_Purge_Valve_Off",
    "mems_Purge_Valve_On",
    "mems_fuel_trim_minus",
    "mems_fuel_trim_plus",
    "mems_idle_decay_minus",
    "mems_idle_decay_plus",
    "mems_idle_speed_minus",
    "mems_idle_speed_plus",
    "mems_ignition_advance_minus",
    "mems_ignition_advance_plus",
    "mems_Save",
    "mems_reset_ADJ",
    "mems_reset_EMI",
    "temperature_value_to_degrees_f",
    "mems_save",
    "mems_reset_emi",
    "mems_reset_ECU_rosco45",
]
expected_extensions = [
    "mems_save_adjustments",
    "mems_fuel_trim_2_plus",
    "mems_fuel_trim_2_minus",
    "mems_reset_ECU_leopold",
]

expected_families = [
    "mems_manager_family_supported", "mems_manager_family_uses_kline19",
    "mems_manager_family_init_link", "mems_manager_family_read",
    "mems_manager_family_read_iac", "mems_manager_family_move_iac",
    "mems_manager_family_clear_faults",
    "mems_manager_family_reset_adjustments",
    "mems_manager_family_reset_ecu",
    "mems_manager_family_save_adjustments",
    "mems_manager_family_actuator"
]
expected_injection = [
    "mems_manager_transient_parse_mode_reply",
    "mems_manager_transient_parse_data80",
    "mems_manager_transient_parse_word_reply",
]

expected_protocol_catalogue = [
    "mems2j_frame_encode", "mems2j_frame_decode",
    "mems2j_make_read_request", "mems2j_make_clear_fault_request",
    "mems2j_make_key_request", "mems2j_seed_key",
    "mems2j_response_status", "mems2j_decode_measurement",
    "mems2j_fault_bit", "mems3_frame_encode", "mems3_frame_decode",
    "mems3_make_read_request", "mems3_response_status",
    "mems3_decode_measurement", "mems3_fault_count", "mems3_fault_at",
    "mems_rc5_make_request", "mems_rc5_validate_frame",
    "mems_rc5_fault_count", "mems_rc5_fault_at"
]

expected_lucas5as = [
    "mems_manager_lucas5as_slow_bit_high",
    "mems_manager_lucas5as_has_normal_wake",
    "mems_manager_lucas5as_decode_status",
    "mems_manager_lucas5as_extract_status",
    "mems_manager_lucas5as_output_test_commands",
    "mems_manager_lucas5as_open_normal",
    "mems_manager_lucas5as_initial_status",
    "mems_manager_lucas5as_read_status",
    "mems_manager_lucas5as_close",
]

expected_mems19_wakeup = [
    "mems_manager_mems19_slow_bit_high",
    "mems_manager_mems19_key_complement",
    "mems_manager_mems19_has_address_confirmation",
    "mems_manager_mems19_wakeup",
    "mems_manager_mems19_connect_identify",
]

expected_mems2j_session = [
    "mems_manager_mems2j_connect",
    "mems_manager_mems2j_read_measurement",
    "mems_manager_mems2j_read_faults",
    "mems_manager_mems2j_clear_faults",
    "mems_manager_mems2j_keepalive",
    "mems_manager_mems2j_read_cycle",
    "mems_manager_mems2j_last_transaction",
    "mems_manager_mems2j_is_open",
    "mems_manager_mems2j_close",
]

expected_mems3_session = [
    "mems_manager_mems3_connect",
    "mems_manager_mems3_read_measurement",
    "mems_manager_mems3_read_faults",
    "mems_manager_mems3_clear_faults",
    "mems_manager_mems3_keepalive",
    "mems_manager_mems3_read_cycle",
    "mems_manager_mems3_last_transaction",
    "mems_manager_mems3_is_open",
    "mems_manager_mems3_close",
]

expected_rc5_session = [
    "mems_manager_rc5_open_transport",
    "mems_manager_rc5_wakeup",
    "mems_manager_rc5_ping",
    "mems_manager_rc5_read_faults",
    "mems_manager_rc5_decode_fault_detail",
    "mems_manager_rc5_clear_faults",
    "mems_manager_rc5_close_session",
]

expected_adapters = [
    "mems_manager_list_serial_adapters",
    "mems_manager_get_adapter_details",
    "mems_manager_detect_adapter_family",
]

expected_auto_session = [
    "mems_manager_auto_connect",
    "mems_manager_get_session_identity",
    "mems_manager_get_session_family",
    "mems_manager_get_session_capabilities",
    "mems_manager_disconnect_auto",
]

expected_auto_io = [
    "mems_manager_cancel_current",
    "mems_manager_get_transport_error",
    "mems_manager_get_next_trace_event",
    "mems_manager_clear_trace",
    "mems_manager_get_response_timing",
    "mems_manager_auto_read_legacy",
    "mems_manager_auto_read_measurement",
    "mems_manager_auto_read_faults",
    "mems_manager_auto_keepalive",
]

expected_timeouts = [
    "mems_manager_set_session_timeouts",
    "mems_manager_get_session_timeouts",
]

exports = []
in_exports = False
for raw in definition.splitlines():
    line = raw.strip()
    if not line or line.startswith(";"):
        continue
    if line.upper() == "EXPORTS":
        in_exports = True
        continue
    if in_exports:
        exports.append(line.split()[0])

if exports != expected_exports + expected_families + expected_injection + expected_protocol_catalogue + expected_lucas5as + expected_mems19_wakeup + expected_mems2j_session + expected_mems3_session + expected_rc5_session + expected_adapters + expected_auto_session + expected_auto_io + expected_timeouts + expected_extensions + ["mems_manager_parse_d1_record", "mems_manager_rosco_read_f0", "mems_manager_rosco_read_d1", "mems_manager_rosco_read_d2", "mems_manager_mode4_read_ram", "mems_manager_rosco_decode_adjustments", "mems_manager_rosco_read_adjustments", "mems_manager_rosco_decode_variant_dtc", "mems_manager_mems2j_decode_fault_states", "mems_manager_rosco_timed_actuator", "mems_manager_injection_read_firmware_profile", "mems_manager_injection_calculate_sample", "mems_manager_injection_acquire_sample", "mems_manager_injection_acquire_series", "mems_manager_lucas5as_pulse_output", "mems_manager_lucas5as_start_fob_learning", "mems_manager_lucas5as_stop_fob_learning", "mems_manager_lucas5as_get_learning_state", "mems_manager_rosco_test_rpm_gauge", "mems_manager_mems2j_transaction", "mems_manager_injection_acquire_burst", "mems_manager_rosco_get_dtc_profile", "mems_manager_injection_profile_count", "mems_manager_injection_profile_at", "mems_manager_dtc_profile_count", "mems_manager_dtc_profile_at", "mems_manager_dtc_find_identity", "mems_manager_firmware_documented_capabilities", "mems_manager_firmware_file_count", "mems_manager_firmware_file_at", "mems_manager_firmware_find_reference", "mems_manager_firmware_find_sha256", "mems_manager_firmware_read_file", "mems_manager_firmware_sha256", "mems_manager_firmware_identify_bytes", "mems_manager_firmware_compare_bytes", "mems_manager_firmware_parse_xf1", "mems_manager_firmware_parse_xf3", "mems_manager_peta_next_record", "mems_manager_peta_find_symbol", "mems_manager_peta_scalar_fields", "mems_manager_peta_map_fields", "mems_manager_peta_flag_fields", "mems_manager_decode_unsigned", "mems_manager_decode_signed", "mems_manager_scale_value", "mems_manager_intel_hex_decode", "mems_manager_firmware_tune_range", "mems_manager_firmware_next_difference", "mems_manager_firmware_verify_reference", "mems_manager_get_session_observations", "mems_manager_get_wire_timing", "mems_manager_mems2j_transaction_checked", "mems_manager_mems2j_decode_firmware_faults", "mems_manager_mems2j_read_rom_range", "mems_manager_mems2j_rom_checksum", "mems_manager_mems3_region_checksum", "mems_manager_mems19_rom_checksum", "mems_manager_mode4_read_rom_range", "mems_manager_lucas5as_get_fob_state", "mems_manager_rosco_decode_qualified_dtc", "mems_manager_rosco_decode_catalogued_dtc", "mems_manager_rosco_read_frame", "mems_manager_auto_read_legacy_frame", "mems_manager_mems2j_get_exchange_timing", "mems_manager_mems3_get_exchange_timing", "mems_manager_auto_get_exchange_timing", "mems_manager_mems19_find_checksum_contract", "mems_manager_firmware_check_covered_region", "mems_manager_auto_connect_on_port", "mems_manager_auto_get_read_observation", "mems_manager_mode4_find_word_read_contract", "mems_manager_legacy_rom_checksum_inspect", "mems_manager_legacy_startup_inspect", "mems_manager_rosco_read_adjustments_ex", "mems_manager_mode4_read_ram_partial", "mems_manager_mode4_read_rom_partial", "mems_manager_injection_acquire_sample_ex", "mems_manager_injection_acquire_burst_ex", "mems_manager_firmware_parse_header_partial", "mems_manager_injection_acquire_series_ex", "mems_manager_mems2j_read_rom_partial", "mems_manager_auto_get_last_raw_reply", "mems_manager_lucas5as_last_wire_status", "mems_manager_rosco_read_diagnostic_wire", "mems_manager_mems2j_get_last_reply", "mems_manager_mems3_get_last_reply", "mems_manager_injection_acquire_evidence", "mems_manager_injection_acquire_burst_evidence", "mems_manager_injection_acquire_series_evidence", "mems_manager_rc5_get_last_fault_packet", "mems_manager_rosco_decode_partial", "mems_manager_rosco_read_partial", "mems_manager_peta_next_record_view", "mems_manager_peta_find_symbol_view", "mems_manager_peta_next_token", "mems_manager_auto_read_legacy_partial", "mems_manager_auto_get_trace_counts", "mems_manager_auto_get_framed_reply", "mems_manager_lucas5as_open_normal_observed", "mems_manager_intel_hex_decode_window", "mems_manager_legacy_eeprom_checksum", "mems_manager_mems2j_decode_common_faults", "mems2j_decode_measurement_full", "mems_manager_rosco_decode_extended_dtc", "mems_manager_mems3_decode_fault_evidence", "mems_manager_auto_get_last_legacy_pair", "mems_manager_mems2j_read_cycle_coverage", "mems_manager_mems3_read_cycle_coverage", "mems3_decode_measurement_full", "mems_manager_auto_read_measurement_full", "mems2j_decode_measurement_full_layout", "mems2j_decode_identity_evidence", "mems2j_decode_ram_fields", "mems2j_documented_ram_diagnostics", "mems2j_documented_ram_scalars", "mems2j_decode_measurement_full_context"]:
    raise SystemExit(f"FAIL: changed ABI or missing family/injection/codec exports: {exports}")
if len(set(exports)) != 267:
    raise SystemExit("FAIL: duplicate or missing symbols in ROSCO DLL")

required_protocol_guards = [
    "mems_read_serial(info, output + 1, (uint16_t)(n - 1))",
    "source80->bytes_in_frame<sizeof(*source80)",
    "source7d->bytes_in_frame<sizeof(*source7d)",
    "return send_command_with_one_byte_reply(info, MEMS_ClearFaults);",
    "return send_command_with_one_byte_reply(info, MEMS_ResetECU);",
    "return send_command_with_one_byte_reply(info, MEMS_ResetECULeopold);",
    "return send_command_with_one_byte_reply(info, MEMS_ResetEMI);",
    "return send_command_with_one_byte_reply(info, MEMS_Save);",
    "return mems_reset_ADJ(info); /* Manager legacy reset ECU: 0xFA */",
    "return mems_reset_EMI(info); /* Manager legacy adjustments: 0x0F */",
    "ROSCO_LEGACY_WRAPPER(mems_fuel_trim_plus, MEMS_FuelTrimPlus)",
    "ROSCO_LEGACY_WRAPPER(mems_OpenIAC, MEMS_OpenIAC)",
    "ROSCO_LEGACY_WRAPPER(mems_Fan2_Off, MEMS_Fan2Off)",
    "return send_command_with_one_byte_reply(info, MEMS_Heartbeat);",
]
for guard in required_protocol_guards:
    if guard not in protocol:
        raise SystemExit(f"FAIL protocol guard missing: {guard}")

required_commands = {
    "MEMS_ReqData7D": "0x7D",
    "MEMS_ReqData80": "0x80",
    "MEMS_ClearFaults": "0xCC",
    "MEMS_Heartbeat": "0xF4",
    "MEMS_GetIACPosition": "0xFB",
    "MEMS_ResetAdj": "0x0F",
    "MEMS_ResetECU": "0xFA",
    "MEMS_ResetECULeopold": "0xAF",
    "MEMS_ResetEMI": "0x0F",
    "MEMS_Save": "0x81",
    "MEMS_FuelTrim2Plus": "0x7B",
    "MEMS_FuelTrim2Minus": "0x7C",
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

print(f"OK: {len(exports)} exports, three retired experimental ordinal slots, native diagnostic reads")
assert "mems_reset_ECU_leopold @153" in definition
print("OK: Manager reset ECU=FA and adjustments=0F, explicit LeopoldG ECU=AF")
assert exports[54:65] == expected_families
assert exports[65:68] == expected_injection
assert exports[68:88] == expected_protocol_catalogue
assert exports[88:97] == expected_lucas5as
assert exports[97:102] == expected_mems19_wakeup
assert exports[102:111] == expected_mems2j_session
assert exports[111:120] == expected_mems3_session
assert exports[120:127] == expected_rc5_session
assert exports[127:130] == expected_adapters
assert exports[130:135] == expected_auto_session
assert exports[135:144] == expected_auto_io
assert exports[144:146] == expected_timeouts
catalogue_header = (root / "protocol_catalogue.h").read_text(encoding="utf-8")
catalogue_source = (root / "protocol_catalogue.c").read_text(encoding="utf-8")
for name in expected_protocol_catalogue:
    if not re.search(rf"\b{re.escape(name)}\s*\(", catalogue_header) or \
       not re.search(rf"\b{re.escape(name)}\s*\(", catalogue_source):
        raise SystemExit(f"FAIL: missing protocol function {name}")
family_header = (root / "family.h").read_text(encoding="utf-8")
family_source = (root / "family.c").read_text(encoding="utf-8")
injection_header = (root / "transient_injection.h").read_text(encoding="utf-8")
injection_source = (root / "transient_injection.c").read_text(encoding="utf-8")
for name in expected_families:
    if not re.search(rf"\b{re.escape(name)}\s*\(", family_header) or \
       not re.search(rf"\b{re.escape(name)}\s*\(", family_source):
        raise SystemExit(f"FAIL: missing family function: {name}")
for name in expected_injection + ["mems_manager_parse_d1_record"]:
    if not re.search(rf"\b{re.escape(name)}\s*\(", injection_header) or \
       not re.search(rf"\b{re.escape(name)}\s*\(", injection_source):
        raise SystemExit(f"FAIL: missing transient function: {name}")
cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
assert "family.c" in cmake and "transient_injection.c" in cmake
assert "protocol_catalogue.c" in cmake
assert "protocol_catalogue_selftest.c" in cmake
lucas_header = (root / "lucas5as.h").read_text(encoding="utf-8")
lucas_codec = (root / "lucas5as_codec.c").read_text(encoding="utf-8")
lucas_session = (root / "lucas5as_session.c").read_text(encoding="utf-8")
for name in expected_lucas5as:
    if not re.search(rf"\b{re.escape(name)}\s*\(", lucas_header):
        raise SystemExit(f"FAIL: Lucas5AS header missing {name}")
    source = lucas_session if name.endswith(("_open_normal", "_initial_status", "_read_status", "_close")) else lucas_codec
    if not re.search(rf"\b{re.escape(name)}\s*\(", source):
        raise SystemExit(f"FAIL: Lucas5AS implementation missing {name}")
for required in ("lucas5as_codec.c", "lucas5as_session.c",
                 "lucas5as_protocol_selftest", "lucas5as_session_selftest"):
    if required not in cmake:
        raise SystemExit(f"FAIL: Lucas5AS CMake missing {required}")
print("OK: 9 Lucas5AS read-only API exports and two offline CTests")

mems19_header = (root / "mems19_wakeup.h").read_text(encoding="utf-8")
mems19_codec = (root / "mems19_wakeup_codec.c").read_text(encoding="utf-8")
mems19_source = (root / "mems19_wakeup.c").read_text(encoding="utf-8")
for name in expected_mems19_wakeup:
    if not re.search(rf"\b{re.escape(name)}\s*\(", mems19_header):
        raise SystemExit(f"FAIL: missing MEMS1.9 ABI declaration: {name}")
    source = mems19_codec if name.endswith((
        "_slow_bit_high", "_key_complement",
        "_has_address_confirmation")) else mems19_source
    if not re.search(rf"\b{re.escape(name)}\s*\(", source):
        raise SystemExit(f"FAIL: MEMS1.9 implementation missing: {name}")
for required in ("mems19_wakeup_codec.c", "mems19_wakeup.c",
                 "dll_mems19_wakeup_codec_selftest",
                 "dll_mems19_wakeup_selftest"):
    if required not in cmake:
        raise SystemExit(f"FAIL: MEMS1.9 CMake not integrated: {required}")
for forbidden in ("#include <Qt", "#include <QSerialPort"):
    if forbidden in mems19_source or forbidden in mems19_codec:
        raise SystemExit("FAIL: DLL MEMS1.9 module must not depend on Qt")
print("OK: 5 new native MEMS 1.9 ABI functions; same-handle wakeup with offline tests")

mems2j_header=(root / "mems2j_session.h").read_text(encoding="utf-8")
mems2j_source=(root / "mems2j_session.c").read_text(encoding="utf-8")
mems2j_test=(root / "mems2j_session_selftest.c").read_text(encoding="utf-8")
for name in expected_mems2j_session:
    if not re.search(rf"\b{re.escape(name)}\s*\(",mems2j_header):
        raise SystemExit(f"FAIL MEMS2J C ABI declaration missing: {name}")
    if not re.search(rf"\b{re.escape(name)}\s*\(",mems2j_source):
        raise SystemExit(f"FAIL MEMS2J compiled implementation missing: {name}")
for required in ("mems2j_session.c", "dll_mems2j_session_selftest",
                 "mems2j_session_selftest.c"):
    if required not in cmake:
        raise SystemExit(f"FAIL MEMS2J CMake missing: {required}")
for forbidden in ("#include <Qt", "#include <QSerialPort"):
    if forbidden in mems2j_header or forbidden in mems2j_source:
        raise SystemExit("FAIL MEMS2J DLL layer depends on Qt")
if '31 CB + 15x00' not in mems2j_source or '0x81,0x13,0xF7,0x81,0x0C' not in mems2j_source:
    raise SystemExit("FAIL MEMS2J wake/clear provenance missing")
print("OK: nine native MEMS2J session APIs, offline serial test and zero Qt dependency")

mems3_header=(root / "mems3_session.h").read_text(encoding="utf-8")
mems3_source=(root / "mems3_session.c").read_text(encoding="utf-8")
mems3_test=(root / "mems3_session_selftest.c").read_text(encoding="utf-8")
for name in expected_mems3_session:
    if not re.search(rf"\b{re.escape(name)}\s*\(",mems3_header):
        raise SystemExit(f"FAIL MEMS3 C ABI declaration missing: {name}")
    if not re.search(rf"\b{re.escape(name)}\s*\(",mems3_source):
        raise SystemExit(f"FAIL MEMS3 compiled implementation missing: {name}")
for required in ("mems3_session.c", "dll_mems3_session_selftest", "mems3_session_selftest.c"):
    if required not in cmake:
        raise SystemExit(f"FAIL MEMS3 CMake missing: {required}")
for forbidden in ("#include <Qt", "#include <QSerialPort", "mems2j_frame_encode(", "mems2j_frame_decode("):
    if forbidden in mems3_header or forbidden in mems3_source:
        raise SystemExit(f"FAIL MEMS3 unexpected dependency: {forbidden}")
for required in ("dcb.BaudRate = 9600", "dcb.Parity = EVENPARITY", "mems3_frame_encode(", "mems3_frame_decode(", "0x1A,0x9A", "0x14,0,0", "0x54,0,0"):
    if required not in mems3_source:
        raise SystemExit(f"FAIL MEMS3 protocol guard missing: {required}")
if '#include "mems3_session.c"' not in mems3_test:
    raise SystemExit("FAIL MEMS3 offline test must exercise production source")
print("OK: nine native MEMS3 session APIs, offline serial test and zero Qt dependency")

rc5_header=(root / "rc5_session.h").read_text(encoding="utf-8")
rc5_source=(root / "rc5_session.c").read_text(encoding="utf-8")
rc5_test=(root / "rc5_session_selftest.c").read_text(encoding="utf-8")
for name in expected_rc5_session:
    if not re.search(rf"\b{re.escape(name)}\s*\(",rc5_header) or not re.search(rf"\b{re.escape(name)}\s*\(",rc5_source):
        raise SystemExit(f"FAIL RC5 ABI missing: {name}")
for required in ("rc5_session.c","dll_rc5_session_selftest","rc5_session_selftest.c"):
    if required not in cmake:
        raise SystemExit(f"FAIL RC5 CMake missing: {required}")
for required in ("dcb.BaudRate = 2400","dcb.Parity = NOPARITY","0x55,0x06,0x3B","mems_rc5_validate_frame(","!explicitly_confirmed"):
    if required not in rc5_source:
        raise SystemExit(f"FAIL RC5 protocol guard missing: {required}")
for forbidden in ("#include <Qt","#include <QSerialPort","mems3_frame_encode(","mems2j_frame_encode("):
    if forbidden in rc5_header or forbidden in rc5_source:
        raise SystemExit(f"FAIL RC5 unexpected dependency: {forbidden}")
if '#include "rc5_session.c"' not in rc5_test:
    raise SystemExit("FAIL RC5 offline test must exercise production source")
print("OK: seven native RC5 session APIs, explicit diagnostic DTC clear, offline serial test")

adapter_header=(root / "serial_adapters.h").read_text(encoding="utf-8")
adapter_source=(root / "serial_adapters.c").read_text(encoding="utf-8")
adapter_test=(root / "serial_adapters_selftest.c").read_text(encoding="utf-8")
for name in expected_adapters:
    if not re.search(rf"\b{re.escape(name)}\s*\(",adapter_header) or not re.search(rf"\b{re.escape(name)}\s*\(",adapter_source):
        raise SystemExit(f"FAIL adapter ABI missing: {name}")
for required in ("serial_adapters.c","dll_serial_adapters_selftest","setupapi","cfgmgr32","advapi32"):
    if required not in cmake:
        raise SystemExit(f"FAIL adapter CMake missing: {required}")
for required in ("SetupDiGetClassDevsW(","QueryDosDeviceW(","KEY_QUERY_VALUE","0x7523u"):
    if required not in adapter_source:
        raise SystemExit(f"FAIL adapter discovery guard missing: {required}")
for forbidden in ("CreateFileA(","CreateFileW(","WriteFile(","#include <Qt","RegSetValue"):
    if forbidden in adapter_source:
        raise SystemExit(f"FAIL adapter discovery must remain read-only: {forbidden}")
if '#include "serial_adapters.c"' not in adapter_test:
    raise SystemExit("FAIL adapter regression must exercise production source")
print("OK: native read-only adapter enumeration, classification and details")

auto_header=(root / "auto_connect.h").read_text(encoding="utf-8")
auto_source=(root / "auto_connect.c").read_text(encoding="utf-8")
auto_test=(root / "auto_connect_selftest.c").read_text(encoding="utf-8")
for name in expected_auto_session + expected_auto_io:
    if not re.search(rf"\b{re.escape(name)}\s*\(",auto_header) or not re.search(rf"\b{re.escape(name)}\s*\(",auto_source):
        raise SystemExit(f"FAIL auto session ABI missing: {name}")
for required in ("auto_connect.c","dll_auto_connect_selftest"):
    if required not in cmake:
        raise SystemExit(f"FAIL auto session CMake missing: {required}")
for required in ("mems_init_link(","mems_manager_mems19_connect_identify(","mems_manager_mems2j_connect(","mems_manager_mems3_connect(","release_transport("):
    if required not in auto_source:
        raise SystemExit(f"FAIL auto dispatch guard missing: {required}")
for forbidden in ("mems_manager_rc5_","mems_manager_lucas5as_","clear_faults(","#include <Qt"):
    if forbidden in auto_source:
        raise SystemExit(f"FAIL engine auto-connect unexpected operation: {forbidden}")
if '#include "auto_connect.c"' not in auto_test:
    raise SystemExit("FAIL auto dispatcher regression must exercise production source")
if "legacy_trace.c" not in cmake or "mems_internal_trace_bytes(" not in protocol or "mems_internal_trace_bytes(" not in mems19_source:
    raise SystemExit("FAIL legacy trace hooks missing")
if "response_override_ms" not in mems2j_source or "response_override_ms" not in mems3_source:
    raise SystemExit("FAIL native response override missing")
print("OK: native automatic engine dispatch, legacy wire trace and per-session timeouts")






print("OK: family and firmware-neutral wire-format modules compiled within DLL only")
print("OK: full 0x80 and 0x7D frame-length guards present")
print("OK: truncated 0x7D is not published as valid; complete 80 remains accessible")
print("OK: clear/reset/heartbeat return real command result")
print("OK: original AF/FA/0F/81 reset/save constants and second fuel trim")
# Exact build 322 reference from the active program branch.
reference_definition = (root / "reference-session322" / "mems_manager_x64.def").read_text(encoding="utf-8")
reference_header = (root / "reference-session322" / "rosco.h").read_text(encoding="utf-8")
historical_definition = (root / "reference-session264" / "mems_manager_x64.def").read_text(encoding="utf-8")
def entries(s):
    return [(m.group(1), int(m.group(2))) for m in re.finditer(r"^\s*(\w+)\s+@(\d+)\s*$", s, re.M)]
actual = entries(definition)
if actual[:54] != entries(reference_definition) or actual[:54] != entries(historical_definition) or [o for _,o in actual] != [o for o in range(1, len(exports)+4) if o not in (67,70,71)]:
    raise SystemExit("Manager ordinal contract changed")
def public_signatures(s):
    def param(p):
        p = p.strip()
        return re.sub(r"\s+", "", p if p == "void" else re.sub(r"\b\w+\s*$", "", p))
    return {m.group(2): (m.group(1), tuple(param(p) for p in m.group(3).split(",")))
            for m in re.finditer(r"ROSCO_API\s+(\w+)\s+(\w+)\s*\(([^)]*)\)\s*;",s)}
actual_sigs=public_signatures(header)
reference_sigs=public_signatures(reference_header)
if len(reference_sigs)!=54 or any(actual_sigs.get(n)!=v for n,v in reference_sigs.items()):
    raise SystemExit("Manager public signatures differ")
def normalized_public_text(s):
    return re.sub(r"/\*[\s\S]*?\*/|//[^\n]*", "", s)
def public_structs(s):
    return {m.group(2): re.sub(r"\s+", "", m.group(1)) for m in
            re.finditer(r"typedef struct\s*\{([\s\S]*?)\}\s*(\w+)\s*;", normalized_public_text(s))}
def command_values(s):
    return {m.group(1): int(m.group(2),0) for m in
            re.finditer(r"\b(MEMS_\w+)\s*=\s*(0x[0-9A-Fa-f]+|\d+)\b", normalized_public_text(s))}
ref_structs=public_structs(reference_header)
own_structs=public_structs(header)
if len(ref_structs)!=6 or any(own_structs.get(n)!=v for n,v in ref_structs.items()):
    raise SystemExit("Manager public structure definitions differ")
ref_commands=command_values(reference_header)
own_commands=command_values(header)
if len(ref_commands)!=41 or any(own_commands.get(n)!=v for n,v in ref_commands.items()):
    raise SystemExit("Manager command constants differ")
print("OK: 6 shared structure definitions and 41 common command constants")
# Every export must have one public declaration and one implementation
# among the C sources actually listed in the shared target.
def without_comments(s):
    return re.sub(r"/\*[\s\S]*?\*/|//[^\n]*", "", s)
target = re.search(r"add_library\(rosco SHARED\s+([\s\S]*?)\)", cmake)
if not target:
    raise SystemExit("Shared target missing")
sources = [without_comments((root / p).read_text(encoding="utf-8"))
           for p in re.findall(r"\b\w+\.c\b", target.group(1))]
if '#include "mems2j_transaction.inc"' not in mems2j_source:
    raise SystemExit("MEMS2J transaction not compiled by session module")
sources.append(without_comments((root / "mems2j_transaction.inc").read_text(encoding="utf-8")))
headers = [without_comments((root / p).read_text(encoding="utf-8")) for p in (
    "rosco.h","family.h","transient_injection.h","protocol_catalogue.h",
    "lucas5as.h","mems19_wakeup.h","mems2j_session.h","mems3_session.h",
    "rc5_session.h","serial_adapters.h","auto_connect.h","diagnostic_reads.h","mode4_memory.h","adjustment_snapshot.h","fault_states.h","timed_actuator.h","injection_profiles.h","injection_acquisition.h","injection_series.h","instrument_test.h","injection_burst.h","firmware_library.h","firmware_io.h","peta_tables.h","firmware_analysis.h")]
for name, ordinal in actual:
    n = re.escape(name)
    decl = sum(len(re.findall(rf"\b(?:ROSCO_API|\w+_API)\s+\w+\s+{n}\s*\([^;{{}}]*\)\s*;", h)) for h in headers)
    impl = sum(len(re.findall(rf"^\s*(?:bool|void|int16_t|uint16_t|size_t|uint32_t|librosco_version|mems_codec_response|mems_manager_auto_family|mems_manager_adapter_family|mems_diagnostic_result)\s+{n}\s*\([^;{{}}]*\)\s*\{{", s, re.M))
               + len(re.findall(rf"^ROSCO_LEGACY_WRAPPER\({n}\s*,", s, re.M)) for s in sources)
    if decl != 1 or impl != 1:
        raise SystemExit(f"Export {ordinal} {name}: {decl} declarations, {impl} implementations")
print(f"OK: all {len(actual)} exports have a unique declaration and implementation in the shared target")
assert "return n != 0;" in protocol and "minimum_length" not in protocol
assert "#define MEMS_CODEC_MAX_PAYLOAD 255u" in catalogue_header
assert "manager_program_header_selftest" in cmake
print("OK: build 322 and historical 264 names/ordinals; current signatures; raw lengths 1..255; source inspection only")
