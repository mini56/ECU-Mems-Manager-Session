#ifndef MEMS_MANAGER_FAULT_STATES_H
#define MEMS_MANAGER_FAULT_STATES_H
#include "rosco.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MEMS_ROSCO_DTC_GROUPS 7u
#define MEMS_2J_DTC_MAX_BYTES 255u
#define MEMS_2J_DTC_ENTRIES 44u
/* Availability describes interpretation, not whether a fault is currently active. */
enum mems_dtc_availability { MEMS_DTC_MISSING=0, MEMS_DTC_AVAILABLE=1,
    MEMS_DTC_NOT_USED=2, MEMS_DTC_UNVERIFIED=3 };
enum mems_dtc_circuit { MEMS_DTC_UNKNOWN=0, MEMS_DTC_COOLANT=1,
    MEMS_DTC_INTAKE=2, MEMS_DTC_FUEL_TEMP=3, MEMS_DTC_FUEL_PUMP=4,
    MEMS_DTC_PTC=5, MEMS_DTC_AC=6, MEMS_DTC_COOLING_FANS=7,
    MEMS_DTC_AUX_PTC=8, MEMS_DTC_CANISTER=9, MEMS_DTC_MAP=10,
    MEMS_DTC_THROTTLE=11, MEMS_DTC_LAMBDA_HEATER=12,
    MEMS_DTC_SYNC=13, MEMS_DTC_THROTTLE_SWITCH=14,
    MEMS_DTC_AMBIENT=15, MEMS_DTC_SUPPLY=16, MEMS_DTC_OIL=17,
    MEMS_DTC_SYSTEM=18, MEMS_DTC_BATTERY=19, MEMS_DTC_LAMBDA=20,
    MEMS_DTC_SPEED=21, MEMS_DTC_GEARBOX=22, MEMS_DTC_TRIM1=23,
    MEMS_DTC_TRIM2=24, MEMS_DTC_TRIM=25 };
/* Caller supplies the independently validated NA profile or selects it using
 * the catalogue below. NULL profile preserves raw bytes without decoding.
 * The exact 28/32-byte format is required for a qualified NA interpretation. */
typedef struct mems_rosco_dtc_profile {
    uint8_t dtc0_mask, dtc1_bit04, dtc1_bit08, dtc2_bit04;
} mems_rosco_dtc_profile;
/* Selection requires an independently confirmed NA family and exact 8-byte
 * firmware name. If provided, the 24-bit identity must also match. Failure
 * leaves output unchanged. No I/O and no effect on connection eligibility. */
ROSCO_API bool mems_manager_rosco_get_dtc_profile(bool confirmed_na,const char* firmware,size_t length,
    bool has_identity,uint32_t identity,mems_rosco_dtc_profile* output);
typedef struct mems_rosco_dtc_group {
    uint8_t availability, raw, fault_bits, state_bits, unknown_bits;
    uint8_t circuit[8]; /* indexed by bit position; zero = unidentified */
} mems_rosco_dtc_group;
/* Order: DTC0..DTC5, indirect 7D/10. Missing frame = NULL, length 0.
 * Frame starts with its length byte. Malformed input leaves output unchanged. */
ROSCO_API bool mems_manager_rosco_decode_variant_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,const mems_rosco_dtc_profile* profile,
    mems_rosco_dtc_group* output,size_t capacity);
enum mems_2j_dtc_kind { MEMS_2J_DTC_LOW=1, MEMS_2J_DTC_HIGH=2,
    MEMS_2J_DTC_PRESENT=3, MEMS_2J_DTC_HISTORIC=4, MEMS_2J_DTC_AMBIGUOUS=5 };
typedef struct mems_2j_dtc_entry {
    uint8_t offset, mask, circuit, kind, present, active;
} mems_2j_dtc_entry;
typedef struct mems_2j_dtc_snapshot {
    uint16_t length;
    uint8_t qualified, complete, count;
    uint8_t raw[MEMS_2J_DTC_MAX_BYTES], unknown[MEMS_2J_DTC_MAX_BYTES];
    mems_2j_dtc_entry entries[MEMS_2J_DTC_ENTRIES];
} mems_2j_dtc_snapshot;
/* Decoded 61 19 payload, not a complete wire frame. The documented Mini MPi
 * mapping is only used if the caller independently establishes it.
 * Otherwise raw/unknown bits are retained. Complete means >=29 bytes only;
 * it does not imply all fault bits are understood. No ECU I/O. */
ROSCO_API bool mems_manager_mems2j_decode_fault_states(const uint8_t* payload,size_t length,
    bool confirmed_mpi,mems_2j_dtc_snapshot* output);
/* Firmware-table based 2J response projection. Source: nine archived 68K
 * BIN/ASM pairs and seven XF3 descriptions, pinned archive revision.
 * Different from the older Mini-only decoder: 61 19 payload is exactly
 * 28 bytes in these nine binaries (26 data bytes, excluding wire checksum).
 * Firmware reference is independently established by caller; this API
 * does not identify a live ECU, send commands or grant access.
 * Unknown/absent firmware or conflicting payload length still returns raw.
 * A short reply projects only the available prefix, with presence flags.
 * Flag symbols and bit positions are documentary (XF3 row positions,
 * corroborated in part by code and existing descriptions), not a physical
 * validation of every circuit. Do not equate any set bit with a DTC.
 * Unlabelled bits remain in raw, including flags omitted by XF3.
 * Outputs unchanged on malformed framing or invalid arguments. */
#define MEMS_2J_TABLE_DATA_BYTES 26u
#define MEMS_2J_TABLE_PAYLOAD_BYTES 28u
#define MEMS_2J_TABLE_FLAG_COUNT 39u
typedef struct mems_2j_table_flag {
    uint16_t ram_address;
    uint8_t offset,mask,present,bit_set;
    char symbol[48];
} mems_2j_table_flag;
typedef struct mems_2j_firmware_dtc {
    uint32_t rom_table_row;
    uint16_t length;
    uint8_t layout_known,documented_flags,length_matches,flag_count;
    uint8_t raw[MEMS_2J_DTC_MAX_BYTES],described_mask[MEMS_2J_DTC_MAX_BYTES];
    uint16_t ram_address[MEMS_2J_TABLE_DATA_BYTES];
    uint8_t present[MEMS_2J_TABLE_DATA_BYTES];
    mems_2j_table_flag flags[MEMS_2J_TABLE_FLAG_COUNT];
} mems_2j_firmware_dtc;
ROSCO_API bool mems_manager_mems2j_decode_firmware_faults(const uint8_t* payload,size_t length,
    const char* reference,size_t reference_length,mems_2j_firmware_dtc* out);
#ifdef __cplusplus
}
#endif
#endif
