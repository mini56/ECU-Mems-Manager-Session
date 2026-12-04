#ifndef MEMS_MANAGER_INJECTION_BURST_H
#define MEMS_MANAGER_INJECTION_BURST_H
#include "injection_acquisition.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Historical recommended buffer size; not a limit on capacity. */
#define MEMS_INJECTION_MAX_BURST 64u
/* One Mode 4 window following a fresh RPM measurement (zero is valid).
 * At standstill, raw/calculated values are not proof of injector actuation.
 * The documented source address is read even when the source is inactive;
 * source_used indicates its actual contribution. Capacity is caller supplied;
 * stop starting samples after 2000 ms in Mode 4. A sample already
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
/* Evidence variant: short coherent RPM packet accepted. Ignore rpm_before
 * when rpm_present=false. Publishes completed samples even on later errors,
 * with written=0 if none. The result remains the transport/restore status.
 * RESTORE_FAILED requires discarding the session, not the acquired evidence.
 * rpm_present also reports a coherent RPM preflight if acquisition stops
 * before Mode 4 and written is zero; the evidence-tail API exposes its value.
 * Same bounded Mode 4 window and qualified addresses. Outputs nonoverlap.
 * Completed samples may be stored directly in the caller's buffer; inspect
 * outputs only after return, not from callbacks or another thread.
 * The evidence paths require no private result allocation. */
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_burst_ex(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    mems_injection_burst_sample* samples,size_t capacity,size_t* written,bool* rpm_present,
    mems_diagnostic_cancel_fn cancel,void* user);
/* Same burst engine, with separate evidence for the last incomplete
 * sample (or RPM preflight alone). Complete samples retain their order.
 * tail is initialized even on error; present=0 means no extra evidence.
 * A word already requested may settle within its original deadline on
 * cancellation; inter-byte pauses before the full word do not terminate
 * its reception. Qualified bytes survive, but the operation remains failed.
 * Ignore fields without a presence bit. rpm_present describes all
 * completed samples. Outputs must not overlap. */
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_burst_evidence(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    mems_injection_burst_sample* samples,size_t capacity,size_t* written,bool* rpm_present,
    mems_injection_evidence* tail,mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
