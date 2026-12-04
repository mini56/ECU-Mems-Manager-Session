#ifndef MEMS_MANAGER_FIRMWARE_LIBRARY_H
#define MEMS_MANAGER_FIRMWARE_LIBRARY_H
#include "injection_profiles.h"
#include "fault_states.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Immutable offline catalogue. No ECU I/O, no file access, no authorization
 * of commands. All returned strings are NUL-terminated. Ordinal indexes are
 * zero-based and belong to this catalogue revision only. Failed queries leave
 * outputs unchanged. Input strings are explicitly sized. */
enum mems_firmware_family { MEMS_FW_13=13, MEMS_FW_16_NA=16,
    MEMS_FW_16_TURBO=17, MEMS_FW_19=19, MEMS_FW_2J=20,
    MEMS_FW_3_EU3=33, MEMS_FW_3_EU4=34 };
enum mems_firmware_format { MEMS_FW_XF1=1, MEMS_FW_XF3=2,
    MEMS_FW_ROM=3, MEMS_FW_BIN=4, MEMS_FW_HEX=5, MEMS_FW_ASM=6 };
typedef struct mems_firmware_file {
    uint64_t bytes;
    uint32_t family, format;
    char reference[9], relative_path[96], sha256[65];
} mems_firmware_file;
typedef struct mems_injection_catalogue_row {
    char reference[9];
    mems_injection_profile profile;
} mems_injection_catalogue_row;
typedef struct mems_dtc_catalogue_row {
    char reference[9];
    uint32_t identity;
    mems_rosco_dtc_profile profile;
} mems_dtc_catalogue_row;
ROSCO_API size_t mems_manager_injection_profile_count(void);
ROSCO_API bool mems_manager_injection_profile_at(size_t index,mems_injection_catalogue_row* out);
ROSCO_API size_t mems_manager_dtc_profile_count(void);
ROSCO_API bool mems_manager_dtc_profile_at(size_t index,mems_dtc_catalogue_row* out);
/* Return each matching NA row, not a guessed unique identity. Start at zero,
 * then pass found+1 until false. Identity is exactly the documented 24 bits. */
ROSCO_API bool mems_manager_dtc_find_identity(uint32_t identity,size_t start,
    size_t* found,mems_dtc_catalogue_row* out);
enum mems_firmware_evidence { MEMS_FW_EVIDENCE_ARCHIVE=1u,
    MEMS_FW_EVIDENCE_INJECTION_NAME=2u, MEMS_FW_EVIDENCE_DTC_NA_ID=4u,
    MEMS_FW_EVIDENCE_DTC_NA_NAME=8u, MEMS_FW_EVIDENCE_DTC_ID_MISMATCH=16u,
    MEMS_FW_EVIDENCE_DTC_ID_CANDIDATE=32u };
/* Evidence flags, never permission flags. An injection-name match alone
 * does not establish live ECU identity or family. DTC identity match requires
 * explicit NA family and caller-established 24-bit identity. Name matches
 * are independent documentary evidence, even with no archive match or
 * conflicting/absent/unrecognized family or identity. Archive matches
 * still honor the requested family. DTC_ID_CANDIDATE means at least one
 * NA catalogue row has the supplied 24-bit identity, independently of
 * reference validity or family. This is a documentary hit only: it does
 * not select a profile, establish NA or authorize a command. Enumerate
 * all candidates using dtc_find_identity. It may coexist with a name
 * mismatch. DTC_NA_ID retains its stricter name/family/identity contract.
 * Zero = no evidence. */
ROSCO_API uint32_t mems_manager_firmware_documented_capabilities(uint32_t family,
    const char* reference,size_t length,bool has_identity,uint32_t identity);
ROSCO_API size_t mems_manager_firmware_file_count(void);
ROSCO_API bool mems_manager_firmware_file_at(size_t index,mems_firmware_file* out);
/* Exact ASCII case-insensitive reference/hash, no prefixes. family=0 and
 * format=0 mean all. Iterate matches by passing found+1; no silent selection
 * between multiple files or variants. SHA-256 describes archived file bytes,
 * not decoded ROM contents or an ECU manufacturer's checksum. */
ROSCO_API bool mems_manager_firmware_find_reference(const char* reference,size_t length,
    uint32_t family,uint32_t format,size_t start,size_t* found,mems_firmware_file* out);
ROSCO_API bool mems_manager_firmware_find_sha256(const char* sha256,size_t length,
    size_t start,size_t* found,mems_firmware_file* out);
#ifdef __cplusplus
}
#endif
#endif
