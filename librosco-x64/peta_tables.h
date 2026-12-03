#ifndef MEMS_MANAGER_PETA_TABLES_H
#define MEMS_MANAGER_PETA_TABLES_H
#include "firmware_library.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Offline, read-only views into caller-owned immutable XF1/XF3 bytes.
 * A cursor must start at zero and then use next_offset; no arbitrary
 * seek is implied. Records retain the original line verbatim via offsets.
 * Offsets/addresses are description fields, not validated ECU addresses.
 * No bit-order, permissions, raw signedness or conversion formula inferred. */
enum mems_peta_section { MEMS_PETA_CONSTANT=1,MEMS_PETA_MAP=2,
    MEMS_PETA_VOLATILE=3,MEMS_PETA_FLAG_GROUP=4,MEMS_PETA_FLAG=5 };
typedef struct mems_peta_record {
    size_t offset,length,next_offset;
    uint32_t section;
    uint32_t slot; /* zero-based row position in group, NOT a bit number */
    char symbol[64],group[64];
} mems_peta_record;
/* Enumerate recognized rows in file order. Replays preceding lines to
 * recover section/group context. Preamble lines before the explicit
 * format marker are ignored and never interpreted as records.
 * NULL/% flag rows advance slot; blank lines are ignored.
 * XF3 flag group addresses may contain leading zeroes; the original
 * spelling is retained and at most eight significant hex digits qualify.
 * Returns false at end or invalid input, leaving output unchanged.
 * format must be MEMS_FW_XF1 or MEMS_FW_XF3. */
ROSCO_API bool mems_manager_peta_next_record(const uint8_t* data,size_t length,
    uint32_t format,size_t start,mems_peta_record* out);
ROSCO_API bool mems_manager_peta_find_symbol(const uint8_t* data,size_t length,
    uint32_t format,size_t start,uint32_t section,const char* symbol,size_t symbol_length,
    mems_peta_record* out);
/* Lossless recognized-record views: no fixed string or slot quota.
 * Names and groups are slices of the caller's immutable file, including
 * non-ASCII bytes without guessing their encoding.
 * Unrecognized lines remain in that original file, not guessed as rows.
 * slot=SIZE_MAX for non-flag records. Historical fixed structures remain
 * available; an oversized symbol is accessible via the view interface. */
typedef struct mems_peta_span {size_t offset,length;} mems_peta_span;
typedef struct mems_peta_record_view {
    size_t offset,length,next_offset,slot;
    uint32_t section;
    mems_peta_span symbol,group;
} mems_peta_record_view;
ROSCO_API bool mems_manager_peta_next_record_view(const uint8_t* data,size_t length,
    uint32_t format,size_t start,mems_peta_record_view* out);
ROSCO_API bool mems_manager_peta_find_symbol_view(const uint8_t* data,size_t length,
    uint32_t format,size_t start,uint32_t section,const char* symbol,size_t symbol_length,mems_peta_record_view* out);
/* Start cursor=0 for any caller-supplied slice (e.g. original row).
 * SIZE_MAX denotes end. Empty tokens retained, including trailing empty.
 * Only outer spaces/tabs trimmed. When parentheses=true, delimiters
 * inside parentheses stay in the token; invalid nesting fails without
 * modifying outputs. Cursor and out must not overlap. */
ROSCO_API bool mems_manager_peta_next_token(const uint8_t* data,size_t length,
    mems_peta_span range,size_t* cursor,uint8_t delimiter,bool parentheses,mems_peta_span* out);
typedef struct mems_peta_scalar {
    char symbol[64],location[32],type[16],offset[48],scale[48],minimum[48],maximum[48],
        unit[512],visibility[16],auxiliary[48];
} mems_peta_scalar;
/* Extract textual tokens exactly (outer spaces trimmed). XF1 volatile
 * location retains both semicolon-separated address components; auxiliary
 * retains the next token, e.g. DEAD. XF1 units retain the entire suffix
 * after the required leading fields, regardless of comma count, subject
 * to the output's byte capacity and balanced parentheses. XF3 units may
 * contain parenthesized comma-separated enumerations. No numeric conversions
 * or guesses. */
ROSCO_API bool mems_manager_peta_scalar_fields(const uint8_t* data,size_t length,
    uint32_t format,const mems_peta_record* row,mems_peta_scalar* out);
#define MEMS_PETA_MAP_MAX_FIELDS 24u
typedef struct mems_peta_map {
    char symbol[64],index[32];
    uint32_t count;
    char fields[MEMS_PETA_MAP_MAX_FIELDS][128];
} mems_peta_map;
/* Map tokens in documented original order; no assumed axis count/layout.
 * XF1 index is the text before ';'; XF3 index is second CSV token. */
ROSCO_API bool mems_manager_peta_map_fields(const uint8_t* data,size_t length,
    uint32_t format,const mems_peta_record* row,mems_peta_map* out);
typedef struct mems_peta_flag {
    char symbol[64],group[64],first_state[256],second_state[256],trailing[256];
    uint32_t slot;
} mems_peta_flag;
/* First/second description as written; slot includes placeholders. No
 * assumption about which bit, polarity, or physical address is implied. */
ROSCO_API bool mems_manager_peta_flag_fields(const uint8_t* data,size_t length,
    const mems_peta_record* row,mems_peta_flag* out);
#ifdef __cplusplus
}
#endif
#endif
