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
/* Explicit caller-selected affine formula; not an inferred PETA formula. */
ROSCO_API bool mems_manager_scale_value(double raw,double scale,double offset,double* out);
typedef struct mems_hex_image {uint32_t first_address,last_address;uint64_t data_bytes;} mems_hex_image;
/* Strict Intel HEX text, types 00..05, mandatory EOF and checksums.
 * Output window starts at base, holes filled FF, present mask 0/1.
 * Reject overlapping data records, address overflow and data outside window.
 * Caller allocates both distinct buffers, capacity 1..64 MiB.
 * Outputs unchanged on failure. Raw binary .hex is NOT Intel HEX. */
ROSCO_API bool mems_manager_intel_hex_decode(const uint8_t* text,size_t length,uint32_t base,
    uint8_t* image,uint8_t* present,size_t capacity,mems_hex_image* out);
typedef struct mems_fw_range {uint32_t start;uint64_t end_exclusive;} mems_fw_range;
/* Documented PETA tune start/size only; no inferred physical ROM mapping. */
ROSCO_API bool mems_manager_firmware_tune_range(const mems_firmware_header* h,mems_fw_range* out);
/* Locate next contiguous run of unequal offsets; absent bytes differ.
 * Start at zero, then pass end_exclusive. */
typedef struct mems_fw_diff_run {uint64_t start,end_exclusive;} mems_fw_diff_run;
ROSCO_API bool mems_manager_firmware_next_difference(const uint8_t* a,size_t na,const uint8_t* b,size_t nb,
    size_t start,mems_fw_diff_run* out);
/* Compare supplied bytes to the immutable catalogue row (size and SHA256).
 * Not a manufacturer checksum or ECU identity confirmation. */
ROSCO_API bool mems_manager_firmware_verify_reference(size_t index,const uint8_t* bytes,size_t length);
/* Offline MEMS 2J full-ROM integrity calculation. Image must contain exactly
 * 0x20000 consecutive bytes from physical 0x100000 through 0x11FFFF.
 * Big-endian 16-bit words, sum modulo 65536, expected 0xAA55.
 * Caller independently establishes family and coverage; no padding or
 * address inference for partial files. True means calculated, not valid:
 * matches reports equality separately. Distinct outputs; unchanged on
 * invalid arguments. No ECU command, flash write or image modification. */
#define MEMS_FW_2J_ROM_BYTES 0x20000u
ROSCO_API bool mems_manager_mems2j_rom_checksum(const uint8_t* image,size_t length,
    uint16_t* checksum,bool* matches);
#ifdef __cplusplus
}
#endif
#endif
