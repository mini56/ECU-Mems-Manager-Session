#include "rosco.h"
#include "family.h"
#include "transient_injection.h"
#include "fault_states.h"
#include "protocol_catalogue.h"
#include "session_timeouts.h"

#include <stddef.h>
#include <stdio.h>

#define CHECK_EQ(label, got, expected) \
    do { \
        size_t _g = (size_t)(got); \
        size_t _e = (size_t)(expected); \
        if (_g != _e) { \
            fprintf(stderr, "FAIL: %s = %zu, expected %zu\n", (label), _g, _e); \
            ++failures; \
        } else { \
            printf("OK: %s = %zu\n", (label), _g); \
        } \
    } while (0)

int main(void)
{
    int failures = 0;
    librosco_version version = mems_get_lib_version();

    CHECK_EQ("sizeof(mems_data_frame_80)", sizeof(mems_data_frame_80), 28);
    CHECK_EQ("sizeof(mems_data_frame_7d)", sizeof(mems_data_frame_7d), 32);
    CHECK_EQ("sizeof(mems_data)", sizeof(mems_data), 60);
    CHECK_EQ("offsetof(mems_data, engine_rpm)", offsetof(mems_data, engine_rpm), 0);
    CHECK_EQ("offsetof(mems_data, fault_codes)", offsetof(mems_data, fault_codes), 12);
    CHECK_EQ("offsetof(mems_data, iac_position)", offsetof(mems_data, iac_position), 16);
    CHECK_EQ("offsetof(mems_data, idle_error)", offsetof(mems_data, idle_error), 18);
    CHECK_EQ("offsetof(mems_data, coil_time)", offsetof(mems_data, coil_time), 22);
    CHECK_EQ("offsetof(mems_data, ignition_switch)", offsetof(mems_data, ignition_switch), 27);
    CHECK_EQ("offsetof(mems_data, dtc0)", offsetof(mems_data, dtc0), 58);
    CHECK_EQ("offsetof(mems_data, dtc1)", offsetof(mems_data, dtc1), 59);

#if defined(_WIN64)
    CHECK_EQ("sizeof(mems_info) on Win64", sizeof(mems_info), 16);
#elif defined(_M_IX86) || defined(__i386__)
    CHECK_EQ("sizeof(mems_info) on Win32", sizeof(mems_info), 8);
#else
    fprintf(stderr, "FAIL: unsupported processor architecture\n");
    ++failures;
#endif
    CHECK_EQ("offset of session mutex", offsetof(mems_info, mutex), sizeof(HANDLE));

    CHECK_EQ("librosco major", version.major, 3);
    CHECK_EQ("librosco minor", version.minor, 0);
    CHECK_EQ("librosco patch", version.patch, 0);

    CHECK_EQ("MEMS_ResetECU", MEMS_ResetECU, 0xFA);
    CHECK_EQ("MEMS_ResetECULeopold", MEMS_ResetECULeopold, 0xAF);
    CHECK_EQ("MEMS_ResetAdj", MEMS_ResetAdj, 0x0F);
    CHECK_EQ("MEMS_ResetEMI", MEMS_ResetEMI, 0x0F);
    CHECK_EQ("MEMS_Save", MEMS_Save, 0x81);
    CHECK_EQ("MEMS_FuelTrim2Plus", MEMS_FuelTrim2Plus, 0x7B);
    CHECK_EQ("MEMS_FuelTrim2Minus", MEMS_FuelTrim2Minus, 0x7C);
    CHECK_EQ("temperature value=55", temperature_value_to_degrees_f(55), 32);
    CHECK_EQ("temperature value=65", temperature_value_to_degrees_f(65), 50);
    CHECK_EQ("temperature signed below zero",temperature_value_to_degrees_f(0), -67);
    CHECK_EQ("temperature above 255 F",temperature_value_to_degrees_f(255),392);
    CHECK_EQ("MEMS_ReqData80", MEMS_ReqData80, 0x80);
    CHECK_EQ("MEMS_ReqData7D", MEMS_ReqData7D, 0x7D);

    /* Runtime test: all 267 active names must resolve to their declared ordinal.
     * Current Manager 264 is the ordinal authority for the first 54.
     */
    {
        static const char* exports[]={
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
            "mems_manager_family_supported",
            "mems_manager_family_uses_kline19",
            "mems_manager_family_init_link",
            "mems_manager_family_read",
            "mems_manager_family_read_iac",
            "mems_manager_family_move_iac",
            "mems_manager_family_clear_faults",
            "mems_manager_family_reset_adjustments",
            "mems_manager_family_reset_ecu",
            "mems_manager_family_save_adjustments",
            "mems_manager_family_actuator",
            "mems_manager_transient_parse_mode_reply",
            NULL, /* retired ordinal */
            "mems_manager_transient_parse_data80",
            "mems_manager_transient_parse_word_reply",
            NULL, /* retired ordinal */
            NULL, /* retired ordinal */
            "mems2j_frame_encode",
            "mems2j_frame_decode",
            "mems2j_make_read_request",
            "mems2j_make_clear_fault_request",
            "mems2j_make_key_request",
            "mems2j_seed_key",
            "mems2j_response_status",
            "mems2j_decode_measurement",
            "mems2j_fault_bit",
            "mems3_frame_encode",
            "mems3_frame_decode",
            "mems3_make_read_request",
            "mems3_response_status",
            "mems3_decode_measurement",
            "mems3_fault_count",
            "mems3_fault_at",
            "mems_rc5_make_request",
            "mems_rc5_validate_frame",
            "mems_rc5_fault_count",
            "mems_rc5_fault_at",
            "mems_manager_lucas5as_slow_bit_high",
            "mems_manager_lucas5as_has_normal_wake",
            "mems_manager_lucas5as_decode_status",
            "mems_manager_lucas5as_extract_status",
            "mems_manager_lucas5as_output_test_commands",
            "mems_manager_lucas5as_open_normal",
            "mems_manager_lucas5as_initial_status",
            "mems_manager_lucas5as_read_status",
            "mems_manager_lucas5as_close",
            "mems_manager_mems19_slow_bit_high",
            "mems_manager_mems19_key_complement",
            "mems_manager_mems19_has_address_confirmation",
            "mems_manager_mems19_wakeup",
            "mems_manager_mems19_connect_identify",
            "mems_manager_mems2j_connect",
            "mems_manager_mems2j_read_measurement",
            "mems_manager_mems2j_read_faults",
            "mems_manager_mems2j_clear_faults",
            "mems_manager_mems2j_keepalive",
            "mems_manager_mems2j_read_cycle",
            "mems_manager_mems2j_last_transaction",
            "mems_manager_mems2j_is_open",
            "mems_manager_mems2j_close",
            "mems_manager_mems3_connect",
            "mems_manager_mems3_read_measurement",
            "mems_manager_mems3_read_faults",
            "mems_manager_mems3_clear_faults",
            "mems_manager_mems3_keepalive",
            "mems_manager_mems3_read_cycle",
            "mems_manager_mems3_last_transaction",
            "mems_manager_mems3_is_open",
            "mems_manager_mems3_close",
            "mems_manager_rc5_open_transport",
            "mems_manager_rc5_wakeup",
            "mems_manager_rc5_ping",
            "mems_manager_rc5_read_faults",
            "mems_manager_rc5_decode_fault_detail",
            "mems_manager_rc5_clear_faults",
            "mems_manager_rc5_close_session",
            "mems_manager_list_serial_adapters",
            "mems_manager_get_adapter_details",
            "mems_manager_detect_adapter_family",
            "mems_manager_auto_connect",
            "mems_manager_get_session_identity",
            "mems_manager_get_session_family",
            "mems_manager_get_session_capabilities",
            "mems_manager_disconnect_auto",
            "mems_manager_cancel_current",
            "mems_manager_get_transport_error",
            "mems_manager_get_next_trace_event",
            "mems_manager_clear_trace",
            "mems_manager_get_response_timing",
            "mems_manager_auto_read_legacy",
            "mems_manager_auto_read_measurement",
            "mems_manager_auto_read_faults",
            "mems_manager_auto_keepalive",
            "mems_manager_set_session_timeouts",
            "mems_manager_get_session_timeouts",
            "mems_save_adjustments",
            "mems_fuel_trim_2_plus",
            "mems_fuel_trim_2_minus",
            "mems_reset_ECU_leopold",
            "mems_manager_parse_d1_record",
            "mems_manager_rosco_read_f0",
            "mems_manager_rosco_read_d1",
            "mems_manager_rosco_read_d2",
            "mems_manager_mode4_read_ram",
            "mems_manager_rosco_decode_adjustments",
            "mems_manager_rosco_read_adjustments",
            "mems_manager_rosco_decode_variant_dtc",
            "mems_manager_mems2j_decode_fault_states",
            "mems_manager_rosco_timed_actuator",
            "mems_manager_injection_read_firmware_profile",
            "mems_manager_injection_calculate_sample",
            "mems_manager_injection_acquire_sample",
            "mems_manager_injection_acquire_series",
            "mems_manager_lucas5as_pulse_output",
            "mems_manager_lucas5as_start_fob_learning",
            "mems_manager_lucas5as_stop_fob_learning",
            "mems_manager_lucas5as_get_learning_state",
            "mems_manager_rosco_test_rpm_gauge",
            "mems_manager_mems2j_transaction",
            "mems_manager_injection_acquire_burst",
            "mems_manager_rosco_get_dtc_profile",
            "mems_manager_injection_profile_count",
            "mems_manager_injection_profile_at",
            "mems_manager_dtc_profile_count",
            "mems_manager_dtc_profile_at",
            "mems_manager_dtc_find_identity",
            "mems_manager_firmware_documented_capabilities",
            "mems_manager_firmware_file_count",
            "mems_manager_firmware_file_at",
            "mems_manager_firmware_find_reference",
            "mems_manager_firmware_find_sha256",
            "mems_manager_firmware_read_file",
            "mems_manager_firmware_sha256",
            "mems_manager_firmware_identify_bytes",
            "mems_manager_firmware_compare_bytes",
            "mems_manager_firmware_parse_xf1",
            "mems_manager_firmware_parse_xf3",
            "mems_manager_peta_next_record",
            "mems_manager_peta_find_symbol",
            "mems_manager_peta_scalar_fields",
            "mems_manager_peta_map_fields",
            "mems_manager_peta_flag_fields",
            "mems_manager_decode_unsigned",
            "mems_manager_decode_signed",
            "mems_manager_scale_value",
            "mems_manager_intel_hex_decode",
            "mems_manager_firmware_tune_range",
            "mems_manager_firmware_next_difference",
            "mems_manager_firmware_verify_reference",
            "mems_manager_get_session_observations",
            "mems_manager_get_wire_timing",
            "mems_manager_mems2j_transaction_checked",
            "mems_manager_mems2j_decode_firmware_faults",
            "mems_manager_mems2j_read_rom_range",
            "mems_manager_mems2j_rom_checksum",
            "mems_manager_mems3_region_checksum",
            "mems_manager_mems19_rom_checksum",
            "mems_manager_mode4_read_rom_range",
            "mems_manager_lucas5as_get_fob_state",
            "mems_manager_rosco_decode_qualified_dtc",
            "mems_manager_rosco_decode_catalogued_dtc",
            "mems_manager_rosco_read_frame",
            "mems_manager_auto_read_legacy_frame",
            "mems_manager_mems2j_get_exchange_timing",
            "mems_manager_mems3_get_exchange_timing",
            "mems_manager_auto_get_exchange_timing",
            "mems_manager_mems19_find_checksum_contract",
            "mems_manager_firmware_check_covered_region",
            "mems_manager_auto_connect_on_port",
            "mems_manager_auto_get_read_observation",
            "mems_manager_mode4_find_word_read_contract",
            "mems_manager_legacy_rom_checksum_inspect",
            "mems_manager_legacy_startup_inspect",
            "mems_manager_rosco_read_adjustments_ex",
            "mems_manager_mode4_read_ram_partial",
            "mems_manager_mode4_read_rom_partial",
            "mems_manager_injection_acquire_sample_ex",
            "mems_manager_injection_acquire_burst_ex",
            "mems_manager_firmware_parse_header_partial",
            "mems_manager_injection_acquire_series_ex",
            "mems_manager_mems2j_read_rom_partial",
            "mems_manager_auto_get_last_raw_reply",
            "mems_manager_lucas5as_last_wire_status",
            "mems_manager_rosco_read_diagnostic_wire",
            "mems_manager_mems2j_get_last_reply",
            "mems_manager_mems3_get_last_reply",
            "mems_manager_injection_acquire_evidence",
            "mems_manager_injection_acquire_burst_evidence",
            "mems_manager_injection_acquire_series_evidence",
            "mems_manager_rc5_get_last_fault_packet",
            "mems_manager_rosco_decode_partial",
            "mems_manager_rosco_read_partial",
            "mems_manager_peta_next_record_view",
            "mems_manager_peta_find_symbol_view",
            "mems_manager_peta_next_token",
            "mems_manager_auto_read_legacy_partial",
            "mems_manager_auto_get_trace_counts",
            "mems_manager_auto_get_framed_reply",
            "mems_manager_lucas5as_open_normal_observed",
            "mems_manager_intel_hex_decode_window",
            "mems_manager_legacy_eeprom_checksum",
            "mems_manager_mems2j_decode_common_faults",
            "mems2j_decode_measurement_full",
            "mems_manager_rosco_decode_extended_dtc",
            "mems_manager_mems3_decode_fault_evidence",
            "mems_manager_auto_get_last_legacy_pair",
            "mems_manager_mems2j_read_cycle_coverage",
            "mems_manager_mems3_read_cycle_coverage",
            "mems3_decode_measurement_full",
            "mems_manager_auto_read_measurement_full",
            "mems2j_decode_measurement_full_layout",
            "mems2j_decode_identity_evidence",
            "mems2j_decode_ram_fields",
            "mems2j_documented_ram_diagnostics",
            "mems2j_documented_ram_scalars",
            "mems2j_decode_measurement_full_context",
        };
#if defined(_WIN64)
        const char* dll_name="mems_manager_x64.dll";
#else
        const char* dll_name="mems_manager_x86.dll";
#endif
        HMODULE module=GetModuleHandleA(dll_name);
        size_t i=0;
        if(!module){
            fprintf(stderr,"FAIL: native %s not loaded\n",dll_name);
            ++failures;
        }else{
            CHECK_EQ("historical and additive export total",
                     sizeof(exports)/sizeof(exports[0]),270);
            for(i=0;i<sizeof(exports)/sizeof(exports[0]);++i){
                if(!exports[i])continue; /* PE checker verifies zero RVA slots. */
                if(!GetProcAddress(module,exports[i]) ||
                   GetProcAddress(module,exports[i]) != GetProcAddress(module,MAKEINTRESOURCEA((WORD)(i+1)))){
                    fprintf(stderr,"FAIL: missing original/additive export %s\n",exports[i]);
                    ++failures;
                }
            }
        }
    }
    CHECK_EQ("cycle coverage ABI",sizeof(mems_manager_cycle_coverage),24);
    CHECK_EQ("cycle coverage flags offset",offsetof(mems_manager_cycle_coverage,responded),20);
    CHECK_EQ("old DTC snapshot ABI",sizeof(mems_2j_dtc_snapshot),780);
    CHECK_EQ("common DTC label ABI",sizeof(mems_2j_common_label),101);
    CHECK_EQ("common DTC snapshot ABI",sizeof(mems_2j_common_faults),8696);
    CHECK_EQ("MEMS3 DTC entry ABI",sizeof(mems_3_dtc_entry),88);
    CHECK_EQ("MEMS3 DTC evidence ABI",sizeof(mems_3_dtc_evidence),7744);
    CHECK_EQ("full 2J metric value offset",offsetof(mems_2j_full_metric,value),0);
    CHECK_EQ("full 2J metric key offset",offsetof(mems_2j_full_metric,key),16);
    CHECK_EQ("full 2J measurements metric offset",offsetof(mems_2j_full_measurements,metrics),264);
    CHECK_EQ("full MEMS3 evidence ABI",sizeof(mems_3_full_measurements),sizeof(mems_2j_full_measurements));
    CHECK_EQ("2J identity evidence ABI",sizeof(mems_2j_identity_evidence),827);
    CHECK_EQ("2J identity raw offset",offsetof(mems_2j_identity_evidence,raw),62);
    CHECK_EQ("2J RAM descriptor ABI",sizeof(mems_2j_ram_field),64);
    CHECK_EQ("2J RAM value ABI",sizeof(mems_2j_ram_value),16);
    CHECK_EQ("2J RAM evidence ABI",sizeof(mems_2j_ram_evidence),268);
    CHECK_EQ("2J RAM raw offset",offsetof(mems_2j_ram_evidence,raw),12);
    CHECK_EQ("full MEMS3 metrics offset",offsetof(mems_3_full_measurements,metrics),264);
    /* New export: must link and reject a missing transport. */
    if (mems_Save(NULL) || mems_reset_ADJ(NULL) ||
        mems_reset_EMI(NULL) || mems_fuel_trim_2_plus(NULL,NULL) ||
        mems_fuel_trim_2_minus(NULL,NULL) || mems_save_adjustments(NULL) ||
        mems_reset_ECU_leopold(NULL)) {
        fprintf(stderr,"FAIL: save accepted invalid session\n");
        ++failures;
    }
    /* Additive MEMS 1.9 K-Line exports: no hardware needed, and the two
     * original init/read exports remain independently linked unchanged. */
    if (mems_init_link_kline19(NULL, NULL, false) ||
        mems_read_kline19(NULL, NULL, false) ||
        mems_command_kline19(NULL, 0xCC, false, NULL) ||
        mems_move_iac_kline19(NULL, 0, false))
    {
        fprintf(stderr, "FAIL: K-Line functions accepted invalid session\n");
        ++failures;
    }


    if (failures)
    {
        fprintf(stderr, "ABI SELFTEST FAILED: %d check(s) failed\n", failures);
        return 1;
    }

    printf("ABI SELFTEST OK\n");
    return 0;
}
