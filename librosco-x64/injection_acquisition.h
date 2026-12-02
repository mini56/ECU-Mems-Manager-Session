#ifndef MEMS_MANAGER_INJECTION_ACQUISITION_H
#define MEMS_MANAGER_INJECTION_ACQUISITION_H
#include "mode4_memory.h"
#include "injection_profiles.h"
#ifdef __cplusplus
extern "C" {
#endif
/* One bounded sample, not a continuous acquisition. Caller establishes the
 * identity/profile, support for Mode 4 and exclusive ownership of the session.
 * No settings writes. A fresh normal-mode RPM sample is metadata; zero
 * is a valid stopped-engine reading, never an access restriction.
 * Raw RAM values at standstill are not proof of actual injector actuation.
 * Raw source is read even when inactive, but source_used distinguishes whether
 * it contributes to the calculation. Readings are sequential, not atomic.
 * No output on failure. RESTORE_FAILED requires discarding the session. */
typedef struct mems_injection_acquired {
    mems_injection_sample calculated;
    uint16_t rpm_before, base_raw, source_raw, state_raw;
    uint8_t source_received, state_received, source_used;
} mems_injection_acquired;
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_sample(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    bool have_previous,uint8_t previous,mems_injection_acquired* output,
    mems_diagnostic_cancel_fn cancel,void* user);
/* Independent RPM presence; a short but coherent 80 is not a gate.
 * If rpm_present is false, ignore rpm_before. All other fields retain the
 * historical contract. Both outputs unchanged on failure. */
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_sample_ex(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    bool have_previous,uint8_t previous,mems_injection_acquired* output,bool* rpm_present,
    mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
