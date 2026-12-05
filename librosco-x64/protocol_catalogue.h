#ifndef MEMS_MANAGER_PROTOCOL_CATALOGUE_H
#define MEMS_MANAGER_PROTOCOL_CATALOGUE_H
/* Standalone, Qt-free protocol codecs. No COM access or ECU commands.
 * Wire contracts cross-checked against Manager SESSION196 and RoverMEMS
 * documentation; no RoverMEMS Go source has been copied here.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32) && defined(ROSCO_BUILD_DLL) && defined(ROSCO_EXPORTS_BY_DEF)
# define MEMS_CODEC_API
#elif defined(_WIN32) && defined(ROSCO_BUILD_DLL)
# define MEMS_CODEC_API __declspec(dllexport)
#elif defined(_WIN32) && defined(ROSCO_USE_DLL)
# define MEMS_CODEC_API __declspec(dllimport)
#else
# define MEMS_CODEC_API
#endif
#ifdef __cplusplus
extern "C" {
#endif

/* Unsigned one-byte length on both wire protocols; no arbitrary 96-byte cap. */
#define MEMS_CODEC_MAX_PAYLOAD 255u
#define MEMS_CODEC_MAX_METRICS 6u
typedef enum mems_codec_response {
    MEMS_RESPONSE_INVALID=0,
    MEMS_RESPONSE_POSITIVE=1,
    MEMS_RESPONSE_NEGATIVE=2,
    MEMS_RESPONSE_PENDING=3
} mems_codec_response;
typedef enum mems_codec_field {
    MEMS_FIELD_COOLANT_C=1, MEMS_FIELD_OIL_C=2, MEMS_FIELD_INTAKE_C=3,
    MEMS_FIELD_FUEL_RAW=4, MEMS_FIELD_MAP_KPA=5, MEMS_FIELD_THROTTLE_DEG=6,
    MEMS_FIELD_RPM=7, MEMS_FIELD_LAMBDA_FEEDBACK_PERCENT=8,
    MEMS_FIELD_LAMBDA_RAW=9, MEMS_FIELD_COIL_1_RAW=10, MEMS_FIELD_COIL_2_RAW=11,
    MEMS_FIELD_INJECTOR_1_RAW=12, MEMS_FIELD_INJECTOR_2_RAW=13,
    MEMS_FIELD_INJECTOR_3_RAW=14, MEMS_FIELD_INJECTOR_4_RAW=15,
    MEMS_FIELD_SPEED_RAW=16, MEMS_FIELD_THROTTLE_CLOSED=17,
    MEMS_FIELD_IGNITION_ON=18, MEMS_FIELD_AC_REQUESTED=19,
    MEMS_FIELD_BATTERY_V=20, MEMS_FIELD_PRIMARY_SYNC=21,
    MEMS_FIELD_SECONDARY_SYNC=22, MEMS_FIELD_IDLE_STEPS=23,
    MEMS_FIELD_CLOSED_LOOP=24, MEMS_FIELD_RPM_ERROR_SIGNED=25,
    MEMS_FIELD_CAM_RAW=26, MEMS_FIELD_IDLE_OFFSET_RAW10=27,
    MEMS_FIELD_IDLE_TARGET_RPM=28, MEMS_FIELD_THROTTLE_MV=29,
    MEMS_FIELD_COIL_1_US=30, MEMS_FIELD_COIL_2_US=31,
    MEMS_FIELD_RPM_DEVIATION_RAW=32,
    MEMS_FIELD_AMBIENT_C=33, MEMS_FIELD_FUEL_TEMP_C=34,
    MEMS_FIELD_MAP_ACQUIRED_KPA=35, MEMS_FIELD_COIL_3_RAW=36,
    MEMS_FIELD_INJECTOR_5_RAW=37, MEMS_FIELD_INJECTOR_6_RAW=38,
    MEMS_FIELD_BATTERY_ACQUIRED_V=39, MEMS_FIELD_SYNC_LOSS_LOGGED=40,
    MEMS_FIELD_CAM_POSITION=41, MEMS_FIELD_CRANK_POSITION_DEG=42,
    MEMS_FIELD_ENGINE_STATUS_RAW=43, MEMS_FIELD_DIAGNOSTIC_STATUS_RAW=44,
    MEMS_FIELD_SERVICE24_RAW=45, MEMS_FIELD_PURGE_REQUESTED_PERCENT=46,
    MEMS_FIELD_FEATURES_RAW=47, MEMS_FIELD_PURGE_DIAG_V=48,
    MEMS_FIELD_VIS1_DIAG_V=49, MEMS_FIELD_IGNITION_CORRECTION_DEG=50,
    MEMS_FIELD_IDLE_TARGET_CORRECTION_RPM=51, MEMS_FIELD_INJECTION_ADAPTATION_US=52,
    MEMS_FIELD_INJECTION_ADAPTATION2_US=53, MEMS_FIELD_OUTPUT_STATUS_RAW=54,
    MEMS_FIELD_LAMBDA_ACQUIRED_V=55, MEMS_FIELD_LAMBDA_OTHER_CORRECTION_PERCENT=56,
    MEMS_FIELD_LAMBDA2_ACQUIRED_V=57, MEMS_FIELD_OUTPUT_REQUEST_VIS2=58,
    MEMS_FIELD_OUTPUT_REQUEST_ENGINE_BAY_FAN=59, MEMS_FIELD_OUTPUT_REQUEST_CRUISE_DISABLE=60,
    MEMS_FIELD_COIL_3_US=61, MEMS_FIELD_INJECTION_INTERVAL_DEG=62,
    MEMS_FIELD_INJECTION_DEADTIME_MS=63,
    MEMS_FIELD_LAMBDA_FEEDBACK_BIT1=64,
    MEMS_FIELD_VVC_REQUESTED_PERIOD_DEG=65, MEMS_FIELD_VVC_MEASURED_PERIOD_DEG=66,
    MEMS_FIELD_VVC_START_ANGLE_DEG=67, MEMS_FIELD_VVC_END_ANGLE_DEG=68,
    MEMS_FIELD_VEHICLE_SPEED_KMH=69
} mems_codec_field;
typedef struct mems_codec_metric {
    uint16_t field;
    double value;
} mems_codec_metric;
typedef struct mems_codec_measurements {
    uint8_t id;
    uint8_t count;
    mems_codec_metric metrics[MEMS_CODEC_MAX_METRICS];
} mems_codec_measurements;

/* MEMS 2J: [LEN][PAYLOAD][additive checksum]. */
MEMS_CODEC_API bool mems2j_frame_encode(const uint8_t* payload,size_t length,
                                       uint8_t* output,size_t capacity,size_t* written);
MEMS_CODEC_API bool mems2j_frame_decode(const uint8_t* frame,size_t length,
                                       uint8_t* output,size_t capacity,size_t* written);
MEMS_CODEC_API bool mems2j_make_read_request(uint8_t id,uint8_t* output,
                                           size_t capacity,size_t* written);
MEMS_CODEC_API bool mems2j_make_clear_fault_request(uint8_t* output,
                                                   size_t capacity,size_t* written);
MEMS_CODEC_API bool mems2j_make_key_request(uint16_t key,uint8_t* output,
                                          size_t capacity,size_t* written);
MEMS_CODEC_API uint16_t mems2j_seed_key(uint16_t seed);
MEMS_CODEC_API mems_codec_response mems2j_response_status(
    const uint8_t* payload,size_t length,uint8_t request_service,
    uint8_t positive_service,uint8_t expected_id);
/* Compact historical projection, with corrected common physical values
 * and raw charge/duration slot widths. IDs and struct layout unchanged.
 * For all current fields, exact source words, unknown IDs, additional
 * slots and complete per-field evidence, use the full decoder. The old
 * IDs IDLE_OFFSET_RAW10 and IDLE_TARGET_RPM remain reserved for compatibility;
 * 2J block 3A now returns its established correction fields, not target RPM.
 * Compact 00 includes five principal temperatures, 0B/0C include extra
 * raw slots only when their extended layout is demonstrated. 0A projects
 * six independent fields, preserving its historical raw voltage word.
 * 15 projects the complete request word when present and the three
 * high-byte request flags even when only that byte has been received.
 * All eleven individual flags are available in the full decoder.
 * 13 also projects the independent feedback bit without assigning a bank;
 * 25 preserves CAM_RAW and projects the four signed VVC angles only
 * for the established ten-byte layout.
 * 0B keeps raw charge words first, followed by physical durations only
 * for nonnegative words (2 us per count). 0C keeps raw slots first, then
 * the firing interval and, on the 22-byte layout, deadtime. Six raw
 * slots fill the compact ABI on the 30-byte layout; the full decoder
 * exposes both additional physical fields and all six signed durations.
 * No metric is fabricated from absent bytes. False leaves output unchanged. */
MEMS_CODEC_API bool mems2j_decode_measurement(uint8_t id,const uint8_t* payload,
                                             size_t length,mems_codec_measurements* output);
MEMS_CODEC_API bool mems2j_fault_bit(const uint8_t* payload,size_t length,
                                   size_t index,uint8_t mask,bool* active);

/* Additive 2J decoder matching the current application, rather than the
 * historical six-metric ABI. Valid 61/id replies of 2..255 bytes always
 * retain the raw packet, including unknown IDs and incomplete fields.
 * Only complete fields are listed; count=0 is valid raw evidence.
 * Keys and units are stable ASCII; raw is the unsigned original wire
 * value (or whole source byte for a bit). Offset/width/mask locate it.
 * Signed conversions and exact-length layout distinctions follow the
 * pinned application source. No identity gate, transport or ECU command.
 * A negative charge word retains raw evidence, not a physical duration.
 * No inferred suffix, and no fabricated absent values. */
#define MEMS_2J_FULL_METRICS 16u
typedef struct mems_2j_full_metric {
    double value;
    uint32_t raw;
    uint8_t offset,width,mask,reserved;
    char key[48],unit[12];
} mems_2j_full_metric;
typedef struct mems_2j_full_measurements {
    uint16_t length;
    uint8_t id,count;
    uint8_t raw[MEMS_CODEC_MAX_PAYLOAD],reserved[5];
    mems_2j_full_metric metrics[MEMS_2J_FULL_METRICS];
} mems_2j_full_measurements;
MEMS_CODEC_API bool mems2j_decode_measurement_full(uint8_t id,const uint8_t* payload,
    size_t length,mems_2j_full_measurements* output);
/* Independently established lambda descriptor layout, not a firmware
 * allowlist. The caller qualifies the meaning of the source words using
 * actual descriptor evidence. Unknown or unsupported values are neutral:
 * they never prevent reception, common decoding or raw preservation.
 * TWO_BANK adds bank 2 correction, feedback voltage and closed-loop bit;
 * BANK1_AVERAGE adds the bank 1 average correction. These supplement the
 * neutral fields and are not inferred from length or the raw bit alone.
 * Same output ABI and validation as the existing full decoder. No I/O. */
enum mems_2j_lambda_layout {
    MEMS_2J_LAMBDA_LAYOUT_UNKNOWN=0,
    MEMS_2J_LAMBDA_LAYOUT_TWO_BANK=1,
    MEMS_2J_LAMBDA_LAYOUT_BANK1_AVERAGE=2
};
MEMS_CODEC_API bool mems2j_decode_measurement_full_layout(uint8_t id,const uint8_t* payload,
    size_t length,uint32_t lambda_layout,mems_2j_full_measurements* output);
/* Independently qualified field layout for variable-shape 2J measurements.
 * qualified_layout is the nominal payload length of the established
 * field descriptor, INCLUDING 61/id: 0B=15/21, 0C=22/30, 25=10 (VVC),
 * 3A=10 (second adaptation word). It is NOT a required received length.
 * Caller must establish that these exact field offsets apply to this
 * payload, including any extension; a firmware-name hit alone is not
 * sufficient. Only actually complete fields are projected. Longer packets
 * retain every raw byte, but their undocumented suffix is not interpreted.
 * Unsupported layout/id combinations (including zero) use the existing
 * length-based decoder. Explicit shape resolves the variable offsets
 * independently of the received length; it must not be guessed from a
 * truncated packet. No new field meanings, I/O or command permissions.
 * lambda_layout retains its independent existing meaning.
 * Existing output ABI and error/atomicity contracts are unchanged. */
MEMS_CODEC_API bool mems2j_decode_measurement_full_context(uint8_t id,const uint8_t* payload,
    size_t length,uint32_t lambda_layout,uint32_t qualified_layout,
    mems_2j_full_measurements* output);

/* Passive 2J ROM identification from three independently received
 * positive 61/0E, 61/32 and 61/33 payloads, in this fixed order.
 * Each valid packet (2..255 bytes) survives independently, regardless
 * of the presence, agreement or catalogue membership of its name.
 * Candidate bytes: 0E paired ROM characters, 32 offset 2, 33 offset 10.
 * Display name: one candidate or a majority; consistent name: all
 * available candidates agree. Neither is permission to access RAM.
 * Calibration name is the independent 32/10 field, not a readback of
 * calibration contents or proof of its validity. Empty string means
 * no printable nonblank eight-byte candidate. Raw packets are untouched.
 * Bits 0..2 identify source packets in order; conflict means at least
 * two different normalized candidates. Caller supplies same-session
 * evidence and manages freshness. No I/O or firmware allowlist.
 * False (no valid packet or NULL output) leaves output unchanged. */
typedef struct mems_2j_identity_evidence {
    uint8_t length[3],packet_mask,candidate_mask,candidate_count,conflict,calibration_present;
    char candidates[3][9],display_name[9],consistent_name[9],calibration_name[9];
    uint8_t raw[3][MEMS_CODEC_MAX_PAYLOAD];
} mems_2j_identity_evidence;
MEMS_CODEC_API bool mems2j_decode_identity_evidence(
    const uint8_t* p0e,size_t n0e,const uint8_t* p32,size_t n32,
    const uint8_t* p33,size_t n33,mems_2j_identity_evidence* output);

/* Passive RAM projection, based on the independently qualified request
 * context for a 63 reply (which contains no echoed address). No I/O.
 * Preserve every valid positive payload of 1..255 bytes, even if the
 * request context is absent/invalid or its expected length disagrees.
 * Only an attributed exact-length response may supply field values;
 * caller establishes attribution, address safety and descriptor meaning.
 * Each descriptor is independent: an invalid/absent field cannot erase
 * another. Width is 1, 2 or 4, big endian. Mask !=0 is a Boolean byte.
 * Unmasked fields are signed unless unsigned_value=1; factor multiplies
 * the value. Raw remains available even if scaling/mask is invalid.
 * Results correspond to the first min(field_count,capacity) descriptors.
 * With either optional array NULL only raw evidence is returned.
 * Arrays and outputs must not overlap. No fixed field-count limit.
 * False leaves outputs unchanged (invalid payload or NULL evidence). */
typedef struct mems_2j_ram_field {
    double factor;
    uint32_t address;
    uint8_t width,mask,unsigned_value,reserved;
    char key[48];
} mems_2j_ram_field;
enum mems_2j_ram_field_flags {
    MEMS_2J_RAM_RAW=1u,MEMS_2J_RAM_VALUE=2u,MEMS_2J_RAM_INVALID=4u
};
typedef struct mems_2j_ram_value {
    double value;
    uint32_t raw;
    uint8_t flags,reserved[3];
} mems_2j_ram_value;
typedef struct mems_2j_ram_evidence {
    uint32_t address;
    uint16_t requested_count,length;
    uint8_t length_matches,reserved[3];
    uint8_t raw[MEMS_CODEC_MAX_PAYLOAD],reserved2;
} mems_2j_ram_evidence;
MEMS_CODEC_API bool mems2j_decode_ram_fields(
    const uint8_t* payload,size_t length,bool attributed,uint32_t address,uint16_t requested_count,
    const mems_2j_ram_field* fields,size_t field_count,mems_2j_ram_value* values,size_t capacity,
    mems_2j_ram_evidence* evidence);
/* Documentary diagnostic and state-bit descriptors from the nine examined 2J ROM
 * layouts, matching the pinned application. Exact 8-byte reference,
 * ASCII case insensitive. Return total descriptors; NULL output queries
 * count, short capacity receives prefix. Zero means no documentary map,
 * not ECU incompatibility or absence of faults. Generic decoder above
 * accepts independently qualified descriptors for ANY firmware.
 * A descriptor is not permission to read the address or a physical
 * validation of the circuit. Distinguish fault, historical flag, sensor
 * fallback, input/state, actuator request and system warning; no new DTC
 * assignment. A request/state is not proof of actual actuator movement. */
MEMS_CODEC_API size_t mems2j_documented_ram_diagnostics(const char* reference,size_t length,
    mems_2j_ram_field* fields,size_t capacity);

/* Optional documentary numeric RAM fields, including raw enum/stack values.
 * Same reference/count/prefix semantics as the separate bit catalogue.
 * Mask is always zero; width, signedness and factor follow the pinned
 * program or documented firmware evidence. C1 stored result is a signed
 * microsecond word only for six independently documented XF3 layouts;
 * for the other three it is an unsigned raw word, with no physical unit.
 * A negative signed result is not a valid physical duration. The key
 * describes stored data, not a fresh test, successful actuation, spark
 * or energy measurement. The actuator timer fields are raw signed counter
 * units and raw command/state bytes, not a physical time or stopped-state
 * confirmation. The two adjacent unsigned 32-bit force words are the
 * logical mask/value, not actual output levels. Read them together in an
 * attributed eight-byte response when evaluating a qualified discrete
 * output: mask clear = released, mask set + value clear/set = forced OFF/ON.
 * Do not apply this rule to proportional commands, IAC or other commands
 * without their own independent semantics. No automatic I/O, address
 * authorization or firmware gate.
 * Use mems2j_decode_ram_fields with independently attributed reply evidence. */
MEMS_CODEC_API size_t mems2j_documented_ram_scalars(const char* reference,size_t length,
    mems_2j_ram_field* fields,size_t capacity);

/* MEMS3: 9600 8E1, B8 13 F7 LEN PAYLOAD XOR.
 * Reply header may differ; framing validates length and XOR.
 */
MEMS_CODEC_API bool mems3_frame_encode(const uint8_t* payload,size_t length,
                                      uint8_t* output,size_t capacity,size_t* written);
MEMS_CODEC_API bool mems3_frame_decode(const uint8_t* frame,size_t length,
                                      uint8_t* output,size_t capacity,size_t* written);
MEMS_CODEC_API bool mems3_make_read_request(uint8_t id,uint8_t* output,
                                           size_t capacity,size_t* written);
MEMS_CODEC_API mems_codec_response mems3_response_status(
    const uint8_t* payload,size_t length,uint8_t request_service,
    uint8_t positive_service,uint8_t expected_id);
/* Same per-field availability contract as the 2J decoder. */
MEMS_CODEC_API bool mems3_decode_measurement(uint8_t id,const uint8_t* payload,
                                            size_t length,mems_codec_measurements* output);
/* Full passive projection of MEMS3, using the same fixed-size evidence
 * container as 2J, not its protocol or signed conversions. Every valid
 * 61/id reply of 2..255 bytes retains its original payload, even unknown
 * IDs or incomplete words. Only established complete fields are projected.
 * No transport, firmware identity or active command is required. */
typedef mems_2j_full_measurements mems_3_full_measurements;
MEMS_CODEC_API bool mems3_decode_measurement_full(uint8_t id,const uint8_t* payload,
    size_t length,mems_3_full_measurements* output);
/* Number of complete DTC triples in a positive 58 response.
 * A partial trailing record is not counted; earlier complete records remain
 * available. Zero alone does not prove a fault-free ECU: the caller must
 * verify the raw response header, length and (length-2)%3==0 separately. */
MEMS_CODEC_API size_t mems3_fault_count(const uint8_t* payload,size_t length);
MEMS_CODEC_API bool mems3_fault_at(const uint8_t* payload,size_t length,
                                 size_t index,uint16_t* code,uint8_t* state);

/* RC5 is an SRS/airbag module, never an engine ECU. */
MEMS_CODEC_API bool mems_rc5_make_request(uint8_t command,
                                        uint8_t* output,size_t capacity);
MEMS_CODEC_API bool mems_rc5_validate_frame(const uint8_t* packet,size_t length);
/* Count complete DTC records only; retain a checksum-valid partial tail in raw. */
MEMS_CODEC_API size_t mems_rc5_fault_count(const uint8_t* packet,size_t length);
MEMS_CODEC_API bool mems_rc5_fault_at(const uint8_t* packet,size_t length,
                                    size_t index,uint16_t* code,bool* historical);
#ifdef __cplusplus
}
#endif
#endif
