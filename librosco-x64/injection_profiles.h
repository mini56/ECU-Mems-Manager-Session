#ifndef MEMS_MANAGER_INJECTION_PROFILES_H
#define MEMS_MANAGER_INJECTION_PROFILES_H
#include "rosco.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
enum mems_injection_kind { MEMS_INJ_DIRECT=1, MEMS_INJ_ADDITIVE=2, MEMS_INJ_ASYNC=3, MEMS_INJ_CONDITIONAL=4, MEMS_INJ_SCHEDULED=5, MEMS_INJ_DOUBLED=6 };
/* Scales in nanoseconds/raw; no floating point ambiguity in the catalogue. */
typedef struct mems_injection_profile {
    uint16_t base_address, source_address, state_address;
    uint8_t kind, incremental;
    uint32_t base_ns, source_ns;
} mems_injection_profile;
typedef struct mems_injection_sample {
    uint64_t final_ns, base_ns;
    int64_t transient_ns;
    uint8_t state_known, transient_active;
} mems_injection_sample;
/* Exact eight-character identifier (ASCII case-insensitive) from an independently established ECU identity.
 * No effect on connection, raw reads or other diagnostic functions. Unknown
 * profiles return false without changing output. Caller may also supply a
 * separately qualified profile to the calculator. */
ROSCO_API bool mems_manager_injection_read_firmware_profile(const char* id,size_t length,mems_injection_profile* output);
/* Offline calculations only; no serial commands. All required raw words must
 * be genuine samples of the selected profile. No cross-sample coherence claim. */
ROSCO_API bool mems_manager_injection_calculate_sample(const mems_injection_profile* profile,
    uint16_t base,uint16_t source,uint16_t state,bool have_previous,uint8_t previous,mems_injection_sample* output);
#ifdef __cplusplus
}
#endif
#endif
