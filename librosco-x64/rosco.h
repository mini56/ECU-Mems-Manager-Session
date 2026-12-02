#ifndef LIBROSCO_X64_ROSCO_H
#define LIBROSCO_X64_ROSCO_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#if defined(_WIN32) || defined(WIN32)
  #include <windows.h>
#else
  #error "The x64 compatibility baseline currently targets Windows only."
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(WIN32)
  #if defined(ROSCO_BUILD_DLL) && defined(ROSCO_EXPORTS_BY_DEF)
    #define ROSCO_API
  #elif defined(ROSCO_BUILD_DLL)
    #define ROSCO_API __declspec(dllexport)
  #elif defined(ROSCO_USE_DLL)
    #define ROSCO_API __declspec(dllimport)
  #else
    #define ROSCO_API
  #endif
#else
  #define ROSCO_API
#endif

#define IAC_MAXIMUM 0xB4

/* Commands verified against the Haro-compatible header and/or the actual
 * 49,672-byte librosco.dll used by ECU MEMS Manager. */
enum mems_data_command
{
    MEMS_ReqData7D      = 0x7D,
    MEMS_ReqData80      = 0x80,
    MEMS_ClearFaults    = 0xCC,
    MEMS_Heartbeat      = 0xF4,
    MEMS_GetIACPosition = 0xFB,
    MEMS_ResetAdj       = 0x0F, /* Manager current public contract */
    MEMS_ResetECU       = 0xFA, /* Manager current public contract */
    MEMS_ResetECULeopold = 0xAF, /* distinct historical command */
    MEMS_ResetEMI       = 0x0F, /* LeopoldG original mems_reset_EMI */
    MEMS_Save           = 0x81  /* LeopoldG original mems_Save */
};

/* Command catalogue carried by the Haro/MEMS-Scan header.  The generic
 * mems_test_actuator() export is the verified transport primitive for these
 * one-byte commands.  A command being listed here does not imply that every
 * MEMS family supports it. */
enum mems_actuator_command
{
    MEMS_FuelPumpOn             = 0x11,
    MEMS_FuelPumpOff            = 0x01,
    MEMS_PTCRelayOn             = 0x12,
    MEMS_PTCRelayOff            = 0x02,
    MEMS_ACRelayOn              = 0x13,
    MEMS_ACRelayOff             = 0x03,
    MEMS_PurgeValveOn           = 0x18,
    MEMS_PurgeValveOff          = 0x08,
    MEMS_O2HeaterOn             = 0x19,
    MEMS_O2HeaterOff            = 0x09,
    MEMS_BoostValveOn           = 0x1B,
    MEMS_BoostValveOff          = 0x0B,
    MEMS_Fan1On                 = 0x1D,
    MEMS_Fan1Off                = 0x0D,
    MEMS_Fan2On                 = 0x1E,
    MEMS_Fan2Off                = 0x0E,
    MEMS_Fan3On                 = 0x6F,
    MEMS_Fan3Off                = 0x67,
    MEMS_WasteGateOn            = 0x1B,
    MEMS_WasteGateOff           = 0x0B,
    MEMS_TestInjectors          = 0xF7,
    MEMS_TestInjectorsMPi       = 0xEF,
    MEMS_FireCoil               = 0xF8,
    MEMS_OpenIAC                = 0xFD,
    MEMS_CloseIAC               = 0xFE,
    MEMS_AllActuatorsOff        = 0xF4,
    MEMS_FuelTrimPlus           = 0x79,
    MEMS_FuelTrimMinus          = 0x7A,
    MEMS_FuelTrim2Plus          = 0x7B,
    MEMS_FuelTrim2Minus         = 0x7C,
    MEMS_IdleDecayPlus          = 0x89,
    MEMS_IdleDecayMinus         = 0x8A,
    MEMS_IdleSpeedPlus          = 0x91,
    MEMS_IdleSpeedMinus         = 0x92,
    MEMS_IgnitionAdvancePlus    = 0x93,
    MEMS_IgnitionAdvanceMinus   = 0x94
};

typedef enum mems_actuator_command actuator_cmd;

typedef struct
{
    uint8_t bytes_in_frame;
    uint8_t ignition_switch;
    uint8_t throttle_angle;
    uint8_t uk6;
    uint8_t air_fuel_ratio;
    uint8_t fault_code0;
    uint8_t lambda_voltage;
    uint8_t lambda_sensor_frequency;
    uint8_t lambda_sensor_dutycycle;
    uint8_t lambda_sensor_status;
    uint8_t closed_loop;
    uint8_t long_term_fuel_trim;
    uint8_t short_term_fuel_trim;
    uint8_t carbon_canister_dutycycle;
    uint8_t fault_code1;
    uint8_t idle_base_pos;
    uint8_t uk7;
    uint8_t uk8;
    uint8_t ignition_advance2;
    uint8_t uk9;
    uint8_t idle_error2;
    uint8_t uk10;
    uint8_t fault_code4;
    uint8_t uk11;
    uint8_t uk12;
    uint8_t uk13;
    uint8_t uk14;
    uint8_t uk15;
    uint8_t uk16;
    uint8_t uk1A;
    uint8_t uk1B;
    uint8_t uk1C;
} mems_data_frame_7d;

typedef struct
{
    uint8_t bytes_in_frame;
    uint8_t engine_rpm_hi;
    uint8_t engine_rpm_lo;
    uint8_t coolant_temp;
    uint8_t ambient_temp;
    uint8_t intake_air_temp;
    uint8_t fuel_temp;
    uint8_t map_kpa;
    uint8_t battery_voltage;
    uint8_t throttle_pot;
    uint8_t idle_switch;
    uint8_t uk1;
    uint8_t park_neutral_switch;
    uint8_t dtc0;
    uint8_t dtc1;
    uint8_t idle_set_point;
    uint8_t idle_hot;
    uint8_t uk2;
    uint8_t iac_position;
    uint8_t idle_error_hi;
    uint8_t idle_error_lo;
    uint8_t ignition_advance_offset;
    uint8_t ignition_advance;
    uint8_t coil_time_hi;
    uint8_t coil_time_lo;
    uint8_t uk3;
    uint8_t uk4;
    uint8_t uk5;
} mems_data_frame_80;

typedef struct
{
    uint16_t engine_rpm;
    uint8_t coolant_temp;
    uint8_t ambient_temp;
    uint8_t intake_air_temp;
    uint8_t fuel_temp;
    uint8_t map_kpa;
    uint8_t battery_voltage;
    uint8_t throttle_pot;
    uint8_t idle_switch;
    uint8_t uk1;
    uint8_t park_neutral_switch;
    uint8_t fault_codes;
    uint8_t idle_set_point;
    uint8_t idle_hot;
    uint8_t uk2;
    uint8_t iac_position;
    uint16_t idle_error;
    uint8_t ignition_advance_offset;
    uint8_t ignition_advance;
    uint16_t coil_time;
    uint8_t uk3;
    uint8_t uk4;
    uint8_t uk5;
    uint8_t ignition_switch;
    uint8_t throttle_angle;
    uint8_t uk6;
    uint8_t air_fuel_ratio;
    uint8_t dtc2;
    uint8_t lambda_voltage;
    uint8_t lambda_sensor_frequency;
    uint8_t lambda_sensor_dutycycle;
    uint8_t lambda_sensor_status;
    uint8_t closed_loop;
    uint8_t long_term_fuel_trim;
    uint8_t short_term_fuel_trim;
    uint8_t carbon_canister_dutycycle;
    uint8_t dtc3;
    uint8_t idle_base_pos;
    uint8_t uk7;
    uint8_t dtc4;
    uint8_t ignition_advance2;
    uint8_t idle_speed_offset;
    uint8_t idle_error2;
    uint8_t uk10;
    uint8_t dtc5;
    uint8_t uk11;
    uint8_t uk12;
    uint8_t uk13;
    uint8_t uk14;
    uint8_t uk15;
    uint8_t uk16;
    uint8_t uk1A;
    uint8_t uk1B;
    uint8_t uk1C;
    uint8_t dtc0;
    uint8_t dtc1;
} mems_data;

typedef struct
{
    uint8_t major;
    uint8_t minor;
    uint8_t patch;
} librosco_version;

typedef struct
{
    HANDLE sd;
    HANDLE mutex;
} mems_info;

/* Complete 45-symbol LeopoldG ROSCO contract, plus the distinct modern
 * MEMS Manager and MEMS 1.9 extensions. The legacy x86 DLL declared its
 * reset/Save functions without info in its third-party header, but their
 * machine code dereferences the mems_info* argument. In native x64 all these
 * calls receive the owning serial session pointer explicitly.
 */
ROSCO_API void mems_init(mems_info* info);
ROSCO_API bool mems_init_link(mems_info* info, uint8_t* d0_response_buffer);
ROSCO_API void mems_cleanup(mems_info* info);
ROSCO_API bool mems_connect(mems_info* info, const char* devPath);
ROSCO_API void mems_disconnect(mems_info* info);
ROSCO_API bool mems_is_connected(mems_info* info);
/* Raw packets include the length byte; only bytes below frame[0] exist.
 * mems_read_frames returns true only for a complete pair. If 80 succeeds
 * but 7D fails, returns false and publishes valid 80 plus zero-length 7D.
 * If 80 fails, outputs stay unchanged. Initialize output to zero if using
 * partial evidence; recover an uncertain transport before new requests. */
typedef struct { uint8_t frame80[255]; uint8_t frame7d[255]; } mems_raw_frames;
ROSCO_API bool mems_read_frames(mems_info* info, bool kline, bool local_echo, mems_raw_frames* output);
/* Independently qualified normal-mode legacy session only. Command 80/7D.
 * Returns the complete announced packet (1..255 bytes including its length
 * byte), without firmware or minimum measurement-layout assumptions.
 * A short destination still consumes the entire packet; on failure both
 * outputs remain unchanged. No second request or automatic mode transition.
 * A transport/framing failure may require session recovery before retry. */
ROSCO_API bool mems_manager_rosco_read_frame(mems_info* info,bool kline,bool local_echo,uint8_t command,
    uint8_t* output,size_t capacity,size_t* length);
/* Legacy raw-oriented projection, with independent presence for each
 * complete field. present[offsetof(mems_data,field)] == 1 means that the
 * historical mapping has all required bytes. Multi-byte fields mark all
 * their bytes; padding is never marked. Unqualified fields are storage
 * only, never measurements. Unknown tail bytes remain in raw frames.
 * A coherent length-only packet is valid even with no projected fields. */
typedef struct mems_legacy_measurements {
    mems_data data;
    uint8_t present[sizeof(mems_data)];
} mems_legacy_measurements;
/* Independently validate each input; ignore an invalid side, return false
 * only when neither side is valid or output is NULL. No ECU I/O. */
ROSCO_API bool mems_manager_rosco_decode_partial(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,mems_legacy_measurements* out);
/* Receive the normal 80/7D pair and retain each valid raw packet plus
 * its partial projection. Return true only for the full valid pair.
 * Both outputs initialized on failure; nonoverlapping output storage.
 * Never send 7D after a failed 80. No extra request, no firmware gate. */
ROSCO_API bool mems_manager_rosco_read_partial(mems_info* info,bool kline,bool local_echo,
    mems_raw_frames* raw,mems_legacy_measurements* out);
ROSCO_API bool mems_read_raw(mems_info* info, mems_data_frame_80* frame80, mems_data_frame_7d* frame7d);
ROSCO_API bool mems_read(mems_info* info, mems_data* data);
/* MEMS 1.9 K-Line only. Never invoked on legacy MEMS 1.2/1.3/1.6.
 * SAVE 81 uses a minimum 700 ms one-byte read window under the session
 * lock, preserving longer configured waits and restoring original settings.
 * A false SAVE result does not prove that the ECU did not save: recover
 * the uncertain session before further requests; never retry implicitly. */
ROSCO_API bool mems_command_kline19(mems_info* info, uint8_t command, bool local_echo, uint8_t* reply);
ROSCO_API bool mems_move_iac_kline19(mems_info* info, uint8_t desired_pos, bool local_echo);
ROSCO_API bool mems_init_link_kline19(mems_info* info, uint8_t* ecu_id, bool local_echo);
ROSCO_API bool mems_read_kline19(mems_info* info, mems_data* data, bool local_echo);
ROSCO_API bool mems_read_iac_position(mems_info* info, uint8_t* position);
ROSCO_API bool mems_move_iac(mems_info* info, uint8_t desired_pos);
ROSCO_API bool mems_test_actuator(mems_info* info, actuator_cmd cmd, uint8_t* data);
ROSCO_API bool mems_clear_faults(mems_info* info);
/* DECIDED Session contract: 0x0F resets user-adjustable settings,
 * 0xFA clears computed/learned parameters (UI calls it "Reset ECU").
 * These are distinct operations, not interchangeable. The separately
 * named LeopoldG 0xAF action must never be used as a substitute.
 * Keep all existing DLL names, signatures and ordinals unchanged.
 */
ROSCO_API bool mems_reset_ECU(mems_info* info); /* Manager: 0xFA */
ROSCO_API bool mems_reset_ADJ(mems_info* info); /* LeopoldG: 0xFA */
ROSCO_API bool mems_reset_EMI(mems_info* info); /* LeopoldG: 0x0F */
ROSCO_API bool mems_reset_adjustments(mems_info* info); /* Manager: 0x0F */
ROSCO_API bool mems_reset_ECU_leopold(mems_info* info); /* LeopoldG: 0xAF */
/* Verified original LeopoldG DLL: 0x81 followed by one reply byte.
 * The same SAVE-specific timeout and recovery contract as K-Line applies
 * to these and to the generic mems_test_actuator entrypoint. */
ROSCO_API bool mems_Save(mems_info* info);             /* legacy name */
ROSCO_API bool mems_save_adjustments(mems_info* info); /* modern alias */
/* Legacy named one-byte tuning and actuator routines. Each is a real,
 * callable function and uses the same echo/reply protocol as the original DLL.
 * Do not send to an unidentified ECU, or during MODE4 programming.
 */
ROSCO_API bool mems_fuel_trim_plus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_fuel_trim_minus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_idle_decay_plus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_idle_decay_minus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_idle_speed_plus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_idle_speed_minus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_ignition_advance_plus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_ignition_advance_minus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_OpenIAC(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_CloseIAC(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Purge_Valve_On(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Purge_Valve_Off(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_O2Heater_On(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_O2Heater_Off(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Boost_Valve_On(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Boost_Valve_Off(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Fan1_On(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Fan1_Off(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Fan2_On(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_Fan2_Off(mems_info* info,uint8_t* reply);

/* Historical utility: documented x86 implementation is unsigned
 * ((uint8_t)(raw - 55)) * 1.8 + 32, rounded toward zero, modulo 256. */
ROSCO_API int16_t temperature_value_to_degrees_f(uint8_t value);
ROSCO_API bool mems_save(mems_info* info);
ROSCO_API bool mems_reset_emi(mems_info* info);
ROSCO_API bool mems_reset_ECU_rosco45(mems_info* info);

/* Explicitly ADDITIVE fuel correction channel 2, command 7B/7C.
 * Not equivalent to injector firing/programming. 7C also participates
 * in MEMS 1.9 wake-up; callers must use the verified normal ROSCO mode.
 */
ROSCO_API bool mems_fuel_trim_2_plus(mems_info* info,uint8_t* reply);
ROSCO_API bool mems_fuel_trim_2_minus(mems_info* info,uint8_t* reply);

ROSCO_API bool mems_heartbeat(mems_info* info);
ROSCO_API librosco_version mems_get_lib_version(void);

ROSCO_API bool mems_lock(mems_info* info);
ROSCO_API void mems_unlock(mems_info* info);
ROSCO_API bool mems_openserial(mems_info* info, const char* devPath);
/* Individual raw calls acquire the recursive mutex. Hold mems_lock across
 * a full multi-call request/reply. Cleanup requires all users stopped. */
ROSCO_API int16_t mems_read_serial(mems_info* info, uint8_t* buffer, uint16_t quantity);
ROSCO_API int16_t mems_write_serial(mems_info* info, uint8_t* buffer, uint16_t quantity);
ROSCO_API bool mems_send_command(mems_info* info, uint8_t cmd);

#ifdef __cplusplus
}
#endif

#endif
