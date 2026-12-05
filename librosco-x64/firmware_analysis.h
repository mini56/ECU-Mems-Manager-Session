#ifndef MEMS_FIRMWARE_ANALYSIS_H
#define MEMS_FIRMWARE_ANALYSIS_H
#include "firmware_io.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Offline, caller-supplied byte order; no ECU addressing inferred.
 * Width 1..8; endian 1 little, 2 big. Outputs unchanged on failure.
 * Input and output buffers must not overlap. */
ROSCO_API bool mems_manager_decode_unsigned(const uint8_t* bytes,size_t width,uint8_t endian,uint64_t* out);
ROSCO_API bool mems_manager_decode_signed(const uint8_t* bytes,size_t width,uint8_t endian,int64_t* out);
/* Explicit caller-selected affine formula; not an inferred PETA formula.
 * Preserve the ordinary finite result. If intermediate arithmetic
 * overflows, attempt the fused expression before rejecting the result.
 * Nonfinite inputs and nonfinite final results fail without writing. */
ROSCO_API bool mems_manager_scale_value(double raw,double scale,double offset,double* out);
typedef struct mems_hex_image {uint32_t first_address,last_address;uint64_t data_bytes;} mems_hex_image;
/* Strict Intel HEX text, types 00..05, mandatory EOF and checksums.
 * Optional single UTF-8 BOM at the beginning is encoding metadata only.
 * Output window starts at base, holes filled FF, present mask 0/1.
 * Reject overlapping nonempty data records, address overflow and data outside
 * window. A checksum-valid empty data record has no data address to reject.
 * Caller allocates both distinct buffers; capacity bounded by the 32-bit
 * address space, size_t and available memory.
 * Input text remains unchanged for the synchronous call. Temporary
 * storage is limited to the affected address span, not the full window.
 * Outputs unchanged on failure. Raw binary .hex is NOT Intel HEX. */
ROSCO_API bool mems_manager_intel_hex_decode(const uint8_t* text,size_t length,uint32_t base,
    uint8_t* image,uint8_t* present,size_t capacity,mems_hex_image* out);
/* Extract a selected address window from a valid Intel HEX file.
 * Data outside the window do not invalidate data inside it. Identical
 * overlaps count once; conflicting addresses are marked absent (FF/0)
 * and counted separately, never resolved by choosing one version.
 * The original file retains every conflicting value. Output metadata
 * describe only qualified bytes inside the window; zero is a valid count
 * (first_address=UINT32_MAX,last_address=0). Mandatory checksum, EOF and
 * address integrity remain; malformed file leaves all outputs unchanged.
 * All output storage must be distinct; input remains unchanged during
 * the call. A window with no data needs no temporary image allocation.
 * No ECU I/O or image programming. */
ROSCO_API bool mems_manager_intel_hex_decode_window(const uint8_t* text,size_t length,uint32_t base,
    uint8_t* image,uint8_t* present,size_t capacity,mems_hex_image* out,uint64_t* conflicts);
typedef struct mems_fw_range {uint32_t start;uint64_t end_exclusive;} mems_fw_range;
/* Documented PETA tune start/size only; no inferred physical ROM mapping. */
ROSCO_API bool mems_manager_firmware_tune_range(const mems_firmware_header* h,mems_fw_range* out);
/* Locate next contiguous run of unequal offsets; absent bytes differ.
 * Only shared offsets are compared; a nonshared suffix belongs to the
 * difference run without scanning it. Start at zero, then pass end_exclusive.
 * False leaves output unchanged. */
typedef struct mems_fw_diff_run {uint64_t start,end_exclusive;} mems_fw_diff_run;
ROSCO_API bool mems_manager_firmware_next_difference(const uint8_t* a,size_t na,const uint8_t* b,size_t nb,
    size_t start,mems_fw_diff_run* out);
/* Compare supplied bytes to the immutable catalogue row (size and SHA256).
 * Not a manufacturer checksum or ECU identity confirmation. */
ROSCO_API bool mems_manager_firmware_verify_reference(size_t index,const uint8_t* bytes,size_t length);

/* Independently qualified serial EEPROM formats, not program ROM.
 * The caller supplies complete 16-bit words in host numeric order,
 * decoded from the EEPROM capture with independently established layout.
 * No family/reference allowlist, ECU access, EEPROM write or ROM
 * checksum inference. A computed match is only arithmetic integrity.
 * PAGE_AAAA: first word excluded, second word is the observed status;
 * canonical checksum covers logical AAAA, following words, and final
 * stored word. Raw residue instead uses the observed second word.
 * RECORD12: twelve words including the first marker and last checksum.
 * The arithmetic does not establish whether a record is active, whether
 * a marker is appropriate, or whether the supplied region is authentic.
 * PAGE_AAAA length is independently qualified by the caller; >=3 words
 * are needed to distinguish the two header words and stored checksum.
 * True means calculated, not verified by the ECU. Invalid arguments
 * leave the output unchanged. */
enum {
    MEMS_EEPROM_PAGE_AAAA=1,
    MEMS_EEPROM_RECORD12=2
};
typedef struct mems_legacy_eeprom_checksum_report {
    uint16_t sum_without_stored,calculated,stored,raw_residue;
    uint8_t matches,reserved[3];
} mems_legacy_eeprom_checksum_report;
ROSCO_API bool mems_manager_legacy_eeprom_checksum(uint8_t layout,
    const uint16_t* words,size_t count,mems_legacy_eeprom_checksum_report* out);

/* Offline MEMS 2J full-ROM integrity calculation. Image must begin with
 * 0x20000 consecutive bytes from physical 0x100000 through 0x11FFFF.
 * Trailing captured bytes are ignored, never included in the ROM sum.
 * Big-endian 16-bit words, sum modulo 65536, expected 0xAA55.
 * Caller independently establishes family and coverage; no padding or
 * address inference for partial files. True means calculated, not valid:
 * matches reports equality separately. Distinct outputs; unchanged on
 * invalid arguments. No ECU command, flash write or image modification. */
#define MEMS_FW_2J_ROM_BYTES 0x20000u
ROSCO_API bool mems_manager_mems2j_rom_checksum(const uint8_t* image,size_t length,
    uint16_t* checksum,bool* matches);
/* Stock petrol MEMS3 region layout; no full-flash/coding checksum implied.
 * Caller selects independently established generation and supplies a buffer
 * beginning at the complete region in natural byte order. Trailing bytes
 * beyond the fixed region are ignored. No guessed padding, no writes,
 * no extended/custom layout inference. Return true = calculation completed.
 * matches requires a supported verification marker and the expected sum.
 * marked_verified reports only the stored marker, not actual integrity.
 * The normalized sum treats the marker as FFFF without changing the image.
 * Output unchanged on invalid arguments. */
typedef enum mems_mems3_checksum_region {
    MEMS_FW_MEMS3_EU3_FIRMWARE=1, MEMS_FW_MEMS3_EU4_FIRMWARE=2,
    MEMS_FW_MEMS3_EU3_MAP=3, MEMS_FW_MEMS3_EU4_MAP=4
} mems_mems3_checksum_region;
typedef struct mems_mems3_checksum_report {
    uint16_t raw_sum,normalized_sum,expected_sum,verification_word;
    bool marker_valid,matches,marked_verified;
} mems_mems3_checksum_report;
ROSCO_API bool mems_manager_mems3_region_checksum(uint8_t region,const uint8_t* image,size_t length,
    mems_mems3_checksum_report* out);
/* MEMS 1.9 stock layout, independently qualified CRC seed and address
 * interval: image at 0x2000, CRC over 0x2000..0x9FFD inclusive.
 * Reflected polynomial A001, seed varies by firmware family; no inference
 * from a filename or restriction to a reference list. Caller must establish
 * seed and layout. 32766 or 32767 bytes = calculation only, no complete
 * stored checksum; at least 32768 bytes = comparison against little-endian
 * word at 0x9FFE. Trailing bytes beyond that word are ignored. If the image
 * begins at another address or has holes, use the covered-region interface.
 * True means calculated, not verified; matches requires stored_present.
 * No writes or padding. Output unchanged on invalid arguments. */
typedef struct mems_mems19_checksum_report {
    uint16_t calculated,stored;
    bool stored_present,matches;
} mems_mems19_checksum_report;
ROSCO_API bool mems_manager_mems19_rom_checksum(const uint8_t* image,size_t length,
    uint16_t qualified_seed,mems_mems19_checksum_report* out);
/* Offline recognition of the known 80196 MEMS1.9 CRC routine shape:
 * loop, comparison at 9FFE, seed reset, all 256 table words and one
 * consistent parameter-base/range candidate. Caller independently knows
 * the image is MEMS1.9 mapped at 0x2000. No filename or ECU allowlist.
 * False for unsupported/ambiguous code; not evidence of absent CRC.
 * Neither recognition nor a matching CRC proves execution or authenticity.
 * A contiguous partial capture at 0x2000 suffices when it contains all
 * required routine/table/parameter evidence and exactly one qualifying
 * candidate is observed. Uniqueness is limited to the captured bytes;
 * an unseen candidate cannot be excluded. Any supplied bytes beyond the
 * 32766-byte code region are ignored, including the stored CRC.
 * This is not a complete checksum calculation. Calculation APIs keep
 * their separate coverage contracts; the stronger addressed inspector
 * additionally requires independent initialization evidence. */
typedef struct mems_mems19_checksum_contract {
    uint16_t routine_address,table_address,parameter_base,seed;
    uint16_t first_address,stored_address;
} mems_mems19_checksum_contract;
ROSCO_API bool mems_manager_mems19_find_checksum_contract(const uint8_t* image,size_t length,
    mems_mems19_checksum_contract* out);
/* Automatic offline inspection of an addressed legacy 80196 ROM image.
 * No assumed checksum for MEMS1.2/1.3/1.6 (NA or Turbo) or older 1.9.
 * Recognition is driven by observed bytes, never by firmware name,
 * generation alone, file length alone or a seed inferred from a filename.
 * Current qualified contract is the 1.9 A001 algorithm: in addition to
 * the loop, table and range, initialization and RAM destinations must
 * match. The independent initialization may occur before or after the
 * routine, without overlap; multiple matching placements are ambiguous.
 * This is structural evidence, not proof of control-flow execution.
 * A known layout can be recognized even with holes elsewhere.
 * base is the independently established address of image[0]; a mask
 * byte is 0 for absent or 1 for observed; NULL asserts all bytes present.
 * Any other mask value is unqualified evidence, treated as unavailable
 * at that address only. It never supplies code, checksum or table bytes.
 * Unrelated image bytes cannot invalidate this inspection.
 * Unknown/ambiguous does not mean no checksum, nor mismatch. Missing
 * code or table evidence can prevent recognition. The remaining fields
 * are meaningful only after a unique contract is established. A stored
 * word can be available independently of data coverage. first_missing_data
 * is UINT32_MAX when all required CRC data bytes are present. No changes
 * to ROM/ECU, no inferred bank mapping. True means inspection completed;
 * invalid inputs leave output unchanged. */
enum {
    MEMS_LEGACY_CSUM_UNQUALIFIED=0,MEMS_LEGACY_CSUM_AMBIGUOUS=1,
    MEMS_LEGACY_CSUM_DATA_MISSING=2,MEMS_LEGACY_CSUM_STORED_MISSING=3,
    MEMS_LEGACY_CSUM_MATCH=4,MEMS_LEGACY_CSUM_MISMATCH=5
};
typedef struct mems_legacy_checksum_inspection {
    uint32_t status,data_bytes_present,first_missing_data;
    mems_mems19_checksum_contract contract;
    uint16_t initialization_address,calculated,stored;
    uint8_t calculated_present,stored_present;
} mems_legacy_checksum_inspection;
ROSCO_API bool mems_manager_legacy_rom_checksum_inspect(uint32_t base,const uint8_t* image,const uint8_t* present,
    size_t length,mems_legacy_checksum_inspection* out);
/* Verify known stock petrol regions against actual byte coverage.
 * image starts at base, mask is one byte per image byte (0 absent, 1
 * present), NULL asserts all supplied bytes are present. No invented
 * filling of sparse HEX/dumps. A valid request with missing required
 * bytes returns true with calculated=false, not a bad checksum.
 * For 1.9 the 32766 CRC data bytes suffice for calculation; the final
 * stored word must have both bytes present for matches. Explicit seed
 * must be independently qualified (e.g. by the routine recognizer).
 * Other regions require the complete image including marker for calculation.
 * expected_or_stored preserves an observed 1.9 stored word or the known
 * expected 2J/3 sum even without calculation. verification_word and
 * marker_valid preserve the observed MEMS3 marker when both bytes exist.
 * Zero alone does not establish presence of a stored word or marker;
 * consult the supplied coverage mask. comparison_available still means
 * the complete checksum comparison can be performed. Caller
 * independently establishes the stock family/layout. Only mask value 1
 * establishes a supplied byte as present; other values mark that byte
 * unavailable, without erasing independently valid coverage or markers.
 * Output unchanged on invalid arguments or address overflow.
 * Mask values outside the region are irrelevant. */
enum {
    MEMS_FW_CHECK_19=1,MEMS_FW_CHECK_2J=2,
    MEMS_FW_CHECK_3_EU3_FIRMWARE=3,MEMS_FW_CHECK_3_EU4_FIRMWARE=4,
    MEMS_FW_CHECK_3_EU3_MAP=5,MEMS_FW_CHECK_3_EU4_MAP=6
};
typedef struct mems_fw_covered_checksum {
    uint32_t region_start,region_bytes,required_bytes,present_bytes;
    uint32_t first_missing; /* UINT32_MAX if no missing bytes in whole region */
    uint16_t calculated_value,raw_sum,expected_or_stored,verification_word;
    uint8_t calculated,comparison_available,matches,marker_valid;
} mems_fw_covered_checksum;
ROSCO_API bool mems_manager_firmware_check_covered_region(uint8_t kind,uint32_t base,
    const uint8_t* image,const uint8_t* present,size_t length,
    uint16_t qualified_seed,mems_fw_covered_checksum* out);
/* Offline structural recognition of the direct Mode 4 word-read
 * implementation in the supplied legacy 80196 image mapped at 0x2000.
 * Style 1: MEMS1.3 conditional dispatch; style 2: 1.6NA/1.9 table
 * dispatch. Requires the DC selector path and word-read path to use the
 * same block storage. No reference allowlist. Length may represent a
 * partial contiguous raw image; no padding or inferred ROM extent.
 * Bytes beyond the 16-bit mapped address space (0x2000..0xFFFF) are
 * ignored, never wrapped into a candidate address.
 * Returned addresses are evidence in the image, NOT a command permit,
 * proof of ECU identity, physical bank mapping or live mode transitions.
 * The reported minimum is the handler's lower guard, NOT a safe RAM range.
 * False for unsupported or ambiguous layouts; output unchanged. */
typedef struct mems_mode4_word_read_contract {
    uint16_t word_handler,selector_handler,selector_store,block_storage;
    uint16_t command_row,state_row,minimum_word_address,block_bytes;
    uint8_t style,selector_command,last_word_command,reserved;
} mems_mode4_word_read_contract;
ROSCO_API bool mems_manager_mode4_find_word_read_contract(const uint8_t* image,size_t length,mems_mode4_word_read_contract* out);
/* Observed legacy startup checks, independent of checksum recognition.
 * Addressed byte view; no firmware-name allowlist. Raw signature is reported
 * whenever all four bytes are present, even if its checking code is missing.
 * Flags describe observed instructions/data, not executed tests, ECU identity,
 * bank permissions, or a manufacturer checksum. Zero flags = no evidence.
 * Missing bytes do not imply failure; no padding or inferred mapping.
 * For this independent observation API only, a non-1 coverage byte is
 * unobserved, never valid instruction/data evidence. Unrelated mask entries
 * cannot suppress the independently observed signature or reset code.
 * Invalid structural arguments leave output unchanged. */
enum {
    MEMS_START_RESET_VECTOR=1u,MEMS_START_SIGNATURE_PRESENT=2u,
    MEMS_START_SIGNATURE_MATCH=4u,MEMS_START_SIGNATURE_CHECK_CODE=8u,
    MEMS_START_REGISTER_TEST_CODE=16u,MEMS_START_RAM_TEST_CODE=32u
};
typedef struct mems_legacy_startup_observation {
    uint32_t flags;
    uint16_t reset_target,signature_check_address,register_test_address,ram_test_address;
    uint16_t ram_first,ram_end_exclusive;
    uint8_t signature[4];
} mems_legacy_startup_observation;
ROSCO_API bool mems_manager_legacy_startup_inspect(uint32_t base,const uint8_t* image,const uint8_t* present,
    size_t length,mems_legacy_startup_observation* out);
#ifdef __cplusplus
}
#endif
#endif
