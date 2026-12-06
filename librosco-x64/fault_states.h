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
    MEMS_DTC_TRIM2=24, MEMS_DTC_TRIM=25,
    MEMS_DTC_PRESSURE_PIPE=26, MEMS_DTC_THROTTLE_SUPPLY=27,
    MEMS_DTC_ANALOG_RANGE=28, MEMS_DTC_OUTPUT_BD=29, MEMS_DTC_OUTPUT_AD=30,
    MEMS_DTC_CRANK_TOOTH_STATE=31, MEMS_DTC_INTERNAL_34=32, MEMS_DTC_INTERNAL_29=33,
    MEMS_DTC_INJECTION_AA=34, MEMS_DTC_INJECTION_AB=35,
    MEMS_DTC_ENGINE_BAY_TEMP_LAMP=36, MEMS_DTC_ENGINE_BAY_FAN=37,
    MEMS_DTC_HDC_SIGNAL=38, MEMS_DTC_CRUISE_OUTPUT=39 };
/* Caller supplies the independently validated NA profile or selects it using
 * the catalogue below. NULL profile retains raw bytes and the common
 * DTC0/1 fault masks (03/A2); these groups are AVAILABLE only if
 * no unclassified bit is set. DTC0..2 are qualified independently when
 * the relevant byte exists in a coherent frame. With the independently
 * established NA layout, FF in groups 3..6 is documented NOT_USED;
 * contradictory bytes remain UNVERIFIED. FF alone does not establish NA. */
typedef struct mems_rosco_dtc_profile {
    uint8_t dtc0_mask, dtc1_bit04, dtc1_bit08, dtc2_bit04;
} mems_rosco_dtc_profile;
/* Selection requires an independently confirmed NA family and exact 8-byte
 * firmware name (ASCII case-insensitive). If provided, the 24-bit identity must also match. Failure
 * leaves output unchanged. No I/O and no effect on connection eligibility. */
ROSCO_API bool mems_manager_rosco_get_dtc_profile(bool confirmed_na,const char* firmware,size_t length,
    bool has_identity,uint32_t identity,mems_rosco_dtc_profile* output);
typedef struct mems_rosco_dtc_group {
    uint8_t availability, raw, fault_bits, state_bits, unknown_bits;
    uint8_t circuit[8]; /* indexed by bit position; zero = unidentified */
} mems_rosco_dtc_group;
/* Order: DTC0..DTC5, indirect 7D/10. Missing frame = NULL, length 0.
 * Frame starts with its length byte. Each malformed side is treated as absent;
 * if neither frame is valid, output remains unchanged.
 * Invalid optional profile fields (including MEMS_DTC_UNKNOWN circuit IDs)
 * do not erase other independently valid groups or bit mappings. A non-NULL
 * profile is the caller's independent assertion of the NA layout: DTC1/10,
 * DTC2/10 (fault) and DTC2/40 (state) remain decoded even when a variable
 * circuit label is invalid. With NULL only the ordinary common masks apply.
 * A partially qualified group remains UNVERIFIED; unclassified bits survive.
 * NA constant groups 3..6 are NOT_USED only for a received FF. */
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
/* Decoded 61 19 payload, not a complete wire frame. The historical 44-slot
 * order is retained for all valid replies, without a profile gate.
 * qualified records only the caller's independent MPI confirmation;
 * it does not determine common field presence or interpretation.
 * Five unconfirmed historical positions are AMBIGUOUS with UNKNOWN circuit;
 * their set bits remain in unknown and active records only the raw bit.
 * Complete means >=28 bytes (nine documented ROM layouts), not proof of
 * every mapping or presence of optional byte 28. No ECU I/O.
 * For all 81 labels and explicit evidence levels use the common decoder. */
ROSCO_API bool mems_manager_mems2j_decode_fault_states(const uint8_t* payload,size_t length,
    bool confirmed_mpi,mems_2j_dtc_snapshot* output);
/* Firmware-table based 2J response projection. Source: nine archived 68K
 * BIN/ASM pairs and seven XF3 descriptions, pinned archive revision.
 * Different from the older Mini-only decoder: 61 19 payload is exactly
 * 28 bytes in these nine binaries (26 data bytes, excluding wire checksum).
 * Firmware reference is independently established by caller; this API
 * does not identify a live ECU, send commands or grant access.
 * Unknown/absent firmware or conflicting payload length still returns every
 * raw byte (2..255) and all 39 documented common wire-symbol positions.
 * Each offset/mask is also documented in the independent 81-label decoder.
 * The canonical XF3 symbol is a documentary wire label, not a claim that
 * an unidentified ECU uses that internal variable or has that equipment.
 * layout_known/length_matches/rom_table_row retain their exact-table
 * meaning; documented_flags indicates the matching reference has an XF3
 * description, not whether common wire bits can be read.
 * An oversized packet is not proof of the same RAM block addresses.
 * A flag ram_address of zero means no specific symbol-to-RAM attribution.
 * Nonzero flag RAM addresses require an exact described table and a
 * non-oversized response. flag_count/described_mask describe wire labels
 * independently of these optional provenance fields.
 * present[] records the received payload positions 2..27 independently
 * of reference, address mapping or total payload length. For longer replies
 * the complete raw payload remains available. RAM addresses and symbols
 * are only attributed for a qualified table; presence is not attribution.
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
/* Independently qualified passive layouts, for all legacy families and
 * variants. Each rule describes one group, not a firmware identity.
 * frame=0 selects the ordinary common interpretation at the historical
 * raw group location; all other fields must then be zero. Otherwise frame=80h/7Dh,
 * exact_length includes the length byte, offset is nonzero and within it.
 * Each classified bit must belong to exactly one of fault_mask/state_mask;
 * active_low_mask applies only to fault bits. Circuit IDs for classified
 * bits must be nonzero. A conflict excludes that bit from interpretation.
 * Unclassified bits always remain raw. A length mismatch never decodes.
 * not_used is an explicit qualified statement about a group, not inferred
 * from FF or any other value; cannot coexist with classified bits.
 * No I/O, automatic profile selection or ECU command permissions. */
typedef struct mems_rosco_dtc_layout {
    uint8_t frame,exact_length,offset,fault_mask,state_mask,active_low_mask,not_used;
    uint8_t circuit[8];
} mems_rosco_dtc_layout;
typedef struct mems_rosco_dtc_evidence {
    uint8_t length80,length7d;
    uint8_t raw80[255],raw7d[255];
    mems_rosco_dtc_group groups[MEMS_ROSCO_DTC_GROUPS];
} mems_rosco_dtc_evidence;
/* layouts=NULL/count=0 preserves raw frames and historical candidate group
 * bytes with the established ordinary DTC0/1 masks 03/A2, without any
 * firmware or subtype confirmation. Otherwise supply rules in
 * DTC0..5, indirect-group order. A shorter array describes its prefix
 * only; later groups retain the same ordinary fallback. Additional rules
 * after the first seven are not read and do not invalidate that prefix.
 * The caller supplies at least min(layout_count,7) readable rules when
 * layouts is non-NULL. Structurally invalid rules leave their own group
 * unverified. For a structurally valid exact layout, an invalid
 * circuit mapping, conflicting fault/state masks or polarity on a non-fault
 * bit leaves only the affected bit unclassified; independent valid bit
 * mappings survive, and the group stays UNVERIFIED. Contradictory NOT_USED
 * rules never qualify a group. Invalid/missing frame is excluded
 * (length zero); at least one valid frame is required.
 * Inputs may overlap output. No invalid mapping qualifies data. */
ROSCO_API bool mems_manager_rosco_decode_qualified_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,const mems_rosco_dtc_layout* layouts,
    size_t layout_count,mems_rosco_dtc_evidence* out);
/* Decode using the existing NA catalogue when family and firmware are
 * independently established. D0 identity, if supplied, must agree.
 * Unknown/absent name, identity mismatch or unconfirmed NA family is not
 * an error: all complete raw frames and available candidate bytes survive.
 * DTC0..2 receive catalogue semantics independently of total frame length.
 * With confirmed_na but no matching profile, also retain the common
 * NA DTC1/10 canister fault, DTC2/10 sync fault and DTC2/40 throttle
 * switch state when present. These are common across the documented NA
 * layouts, not proof of an unknown ECU's complete variant map. Do not
 * infer variable circuit mappings or constant groups from family alone.
 * confirmed_na is optional caller-established subtype/layout evidence,
 * not a result of a ROSCO 1.x link or a prerequisite for ordinary decoding.
 * Without it, the established ordinary common masks apply unconditionally.
 * The three extra NA meanings are not established across all 1.x variants.
 * The established NA constant groups 3..6 are NOT_USED only for received
 * FF. Unknown profiles do not establish this meaning. Contradictory bytes
 * remain unclassified and every raw byte is retained.
 * Other independently proven layouts may use the qualified API above.
 * No I/O or command permissions. Invalid arguments leave output intact. */
ROSCO_API bool mems_manager_rosco_decode_catalogued_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,bool confirmed_na,
    const char* firmware,size_t firmware_length,bool has_identity,uint32_t identity,
    mems_rosco_dtc_evidence* out);
/* Extended ordinary-frame DTC evidence for 1.3, 1.6 Turbo and 1.9.
 * Reference is independently established by the caller, optional, eight
 * ASCII bytes. Unknown names still return raw frames and ordinary common
 * masks. Reference only qualifies variant-specific meanings and constants.
 * BD/AD identify outputs, not proven physical fan assignments.
 * Unattributed technical indicators remain in unknown_bits. No I/O.
 * Short/long coherent frames are independent; absent groups stay missing.
 * An inconsistent constant or FF outside a known dynamic mask stays raw.
 * Existing NA catalogue and caller-qualified layout APIs remain distinct. */
ROSCO_API bool mems_manager_rosco_decode_extended_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,const char* reference,size_t reference_length,
    mems_rosco_dtc_evidence* out);
/* Additive passive decoder of the current application's 81 offset/mask
 * labels, independent of ECU identity. Every raw byte is retained. Count
 * describes the table, not a number of active faults. Complete means
 * >=28 bytes as in nine documented ROMs, not universal layout proof.
 * DOCUMENTED = corroborated common documentary mapping; VARIANT = VIS/VVT
 * path established on seven ROMs; UNCONFIRMED = historical candidate with
 * insufficient attribution or outside known layout. No physical validation
 * implied. bit_set is raw state, not permission or proof of a live fault.
 * Only DOCUMENTED masks are removed from unassigned. Absent fields have
 * present=0, not a verified clear condition. Short and long valid payloads
 * accepted. UTF-8 labels mirror the pinned application. No ECU I/O.
 * Existing 44-entry and firmware-specific structures remain unchanged. */
#define MEMS_2J_COMMON_LABEL_COUNT 81u
enum mems_2j_label_evidence {MEMS_2J_LABEL_UNCONFIRMED=0,
    MEMS_2J_LABEL_DOCUMENTED=1,MEMS_2J_LABEL_VARIANT=2};
typedef struct mems_2j_common_label {
    uint8_t offset,mask,evidence,present,bit_set;
    char label[96];
} mems_2j_common_label;
typedef struct mems_2j_common_faults {
    uint16_t length;
    uint8_t complete,count;
    uint8_t raw[MEMS_2J_DTC_MAX_BYTES],unassigned[MEMS_2J_DTC_MAX_BYTES];
    mems_2j_common_label entries[MEMS_2J_COMMON_LABEL_COUNT];
} mems_2j_common_faults;
ROSCO_API bool mems_manager_mems2j_decode_common_faults(const uint8_t* payload,size_t length,
    mems_2j_common_faults* out);
/* MEMS3 positive 58 payload, independent of ECU identity. Complete is
 * structural completeness of the received list, not proof of no fault
 * outside this observation. A bare 58 and trailing 1/2 bytes are retained.
 * entry_count includes an incomplete trailing record; complete_count does
 * not. code_bytes is 1 or 2; code is meaningful only for 2. State remains
 * raw even if unknown. Unknown code has an empty label, not a guessed DTC.
 * No I/O. Invalid arguments leave output unchanged. */
#define MEMS_3_DTC_MAX_ENTRIES 85u
enum mems_3_dtc_state_kind { MEMS_3_DTC_STATE_UNKNOWN=0,
    MEMS_3_DTC_STATE_HISTORIC=1, MEMS_3_DTC_STATE_PRESENT=2,
    MEMS_3_DTC_STATE_HISTORIC_INCOMPLETE=3, MEMS_3_DTC_STATE_PRESENT_INCOMPLETE=4 };
typedef struct mems_3_dtc_entry {
    uint16_t code;
    uint8_t offset,code_bytes,state_present,state,state_kind,label_known;
    char label[80];
} mems_3_dtc_entry;
typedef struct mems_3_dtc_evidence {
    uint16_t length;
    uint8_t header_present,header,complete,entry_count,complete_count,reserved;
    uint8_t raw[255],reserved2;
    mems_3_dtc_entry entries[MEMS_3_DTC_MAX_ENTRIES];
} mems_3_dtc_evidence;
ROSCO_API bool mems_manager_mems3_decode_fault_evidence(const uint8_t* payload,size_t length,
    mems_3_dtc_evidence* out);
#ifdef __cplusplus
}
#endif
#endif
