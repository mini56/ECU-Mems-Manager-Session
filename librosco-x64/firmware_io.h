#ifndef MEMS_MANAGER_FIRMWARE_IO_H
#define MEMS_MANAGER_FIRMWARE_IO_H
#include "firmware_library.h"
#include <wchar.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Offline operations only: no ECU connection, no programming or write access.
 * Output structures/buffers are unchanged on failure. Buffers/outputs must
 * not overlap unless explicitly permitted. All sizes are byte counts. */
/* Historical recommended workspace size, not a file-size limit. */
#define MEMS_FW_MAX_FILE_BYTES (64u * 1024u * 1024u)
/* Open the supplied local path in binary read-only mode. With out=NULL and
 * capacity=0 query size only. Otherwise copy the entire file or fail.
 * File size is bounded by size_t, actual buffer capacity and resources. The
 * caller must keep the file unchanged between query and read. No extension
 * assumptions (a number of archive HEX files are actually raw binaries). */
ROSCO_API bool mems_manager_firmware_read_file(const wchar_t* path,uint8_t* out,
    size_t capacity,size_t* length);
/* SHA-256 of exact file bytes, lowercase ASCII plus NUL; not an ECU checksum.
 * NULL data is permitted only for length=0. */
ROSCO_API bool mems_manager_firmware_sha256(const uint8_t* data,size_t length,char out[65]);
/* Match exact contents against the archive by size and SHA-256. Iterate using
 * found+1. No inference about ECU identity or compatibility. */
ROSCO_API bool mems_manager_firmware_identify_bytes(const uint8_t* data,size_t length,
    size_t start,size_t* found,mems_firmware_file* out);
typedef struct mems_firmware_difference {
    uint64_t size_a,size_b,common_prefix,common_suffix,different_bytes;
    uint64_t first_difference,last_difference;
    uint8_t identical;
} mems_firmware_difference;
/* Offset-by-offset comparison; absent bytes count as differences. Suffix
 * counts equal bytes at matching offsets, without overlapping the prefix.
 * Both difference offsets are UINT64_MAX when identical. No address mapping. */
ROSCO_API bool mems_manager_firmware_compare_bytes(const uint8_t* a,size_t na,
    const uint8_t* b,size_t nb,mems_firmware_difference* out);
enum mems_fw_header_field { MEMS_FW_HDR_REFERENCE=1u,MEMS_FW_HDR_ID=2u,
    MEMS_FW_HDR_CODE_SIZE=4u,MEMS_FW_HDR_TUNE_START=8u,MEMS_FW_HDR_TUNE_SIZE=16u,
    MEMS_FW_HDR_DOWNLOAD=32u,MEMS_FW_HDR_ENDIAN=64u,MEMS_FW_HDR_PHYSICAL=128u,
    MEMS_FW_HDR_ECU_TYPE=256u };
typedef struct mems_firmware_header {
    uint32_t format,present,identity,code_size,tune_start,tune_size,download_address;
    uint8_t endian; /* 1 little, 2 big; 0 absent */
    char reference[9],physical_layer[32],ecu_type[32];
} mems_firmware_header;
/* Parse the PETA/PETA3 description HEADER up to TUNE CONSTANT INDEX.
 * Values are the numbers written in the description, not verified ROM
 * addresses/lengths. XF1 tune size is decimal, other size/start values hex;
 * XF3 numeric header values are hex. Placeholder/missing fields remain absent.
 * No parameter-table or firmware-image decoding is implied.
 * XF1 reference, when available, is the source .rcp filename.
 * Three identity components are complete hexadecimal numeric tokens,
 * each in 0..FF, separated by whitespace (XF1) or commas (XF3).
 * Leading zeros, one-digit values and surrounding horizontal whitespace
 * do not change the numeric identity. No inference from a missing token,
 * no truncation of an out-of-range value. */
ROSCO_API bool mems_manager_firmware_parse_xf1(const uint8_t* data,size_t length,mems_firmware_header* out);
ROSCO_API bool mems_manager_firmware_parse_xf3(const uint8_t* data,size_t length,mems_firmware_header* out);
/* Parse recognized XF1/XF3 header even with malformed/unsupported fields
 * or missing terminator. Nonempty preamble lines before the explicit
 * format marker are skipped and counted as issues; no pre-marker field
 * is interpreted. On recognized format, present marks individually parsed
 * fields, issues counts errors, section_found indicates terminator.
 * Non-ASCII documentary bytes are retained in representable textual fields
 * without assuming their encoding; such lines still count as issues.
 * Control bytes are rejected inside textual fields. Strict parsers retain
 * their ASCII-only contract.
 * A missing XF1 numeric value does not consume the next IDENT record.
 * Duplicate/conflicting fields report an issue; earlier parsed value is
 * documentary only. No fixed header scan limit; existing field capacity
 * still enforced, original input bytes remain with caller. Unrecognized
 * format leaves outputs unchanged. No address or identity qualification. */
ROSCO_API bool mems_manager_firmware_parse_header_partial(const uint8_t* data,size_t length,
    uint32_t format,mems_firmware_header* out,size_t* issues,bool* section_found);
#ifdef __cplusplus
}
#endif
#endif
