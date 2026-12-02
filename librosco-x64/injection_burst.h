#ifndef MEMS_MANAGER_INJECTION_BURST_H
#define MEMS_MANAGER_INJECTION_BURST_H
#include "injection_acquisition.h"
#ifdef __cplusplus
extern "C" {
#endif
#define MEMS_INJECTION_MAX_BURST 64u
/* One Mode 4 window following a fresh RPM measurement (zero is valid).
 * At standstill, raw/calculated values are not proof of injector actuation.
 * The documented source address is read even when the source is inactive;
 * source_used indicates its actual contribution. Up to 64
 * samples; stop starting samples after 2000 ms in Mode 4. A sample already
 * started and the mandatory restoration can extend the overall duration.
 * If the window ends normally, fewer samples than requested may be returned.
 * Outputs are published only after verified mode/timeout restoration.
 * No partial output on cancellation/failure; RESTORE_FAILED requires discarding
 * the session. Counter baseline is reset at the start of each window.
 * Caller establishes address/profile support and exclusive session ownership.
 * Callback must not reenter the session. No mutation of calibration or ROM. */
typedef struct mems_injection_burst_sample {
    uint64_t tick_ms;
    mems_injection_acquired sample;
} mems_injection_burst_sample;
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_burst(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    mems_injection_burst_sample* samples,size_t capacity,size_t* written,
    mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
