#ifndef MEMS_MANAGER_INJECTION_SERIES_H
#define MEMS_MANAGER_INJECTION_SERIES_H
#include "injection_acquisition.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Historical recommendation, not an acquisition cap. */
#define MEMS_INJECTION_MAX_SERIES 4096u
/* Synchronous repeated samples. Each sample reads fresh RPM (zero valid) and restores
 * normal mode before invoking on_sample. Not a fixed-rate or uninterrupted
 * Mode 4 stream. Caller owns the session exclusively for the whole series.
 * Callbacks must not reenter, close or modify the session. A false callback
 * requests cancellation after delivering that sample. sample is temporary.
 * pause_ms is an inter-sample pause, excluding acquisition time. The full
 * uint32_t range is accepted; waits remain cancellable.
 * delivered counts completed callbacks, even on failure/cancellation.
 * A completed, successfully restored sample is delivered even if cancelled
 * after acquisition; no further sample is requested. Invalid structural
 * arguments leave delivered unchanged. Stop immediately
 * on any failed acquisition; do not retry an uncertain serial session. */
typedef bool (*mems_injection_series_fn)(void* user,uint32_t index,uint64_t tick_ms,
    const mems_injection_acquired* sample);
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_series(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_fn on_sample,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered);
/* Evidence variant: each callback includes RPM presence, even for short
 * coherent 80 packets. No artificial sample-count or pause cap beyond the
 * parameter types. Cancellation remains responsive; completed samples
 * are delivered before reporting cancellation. Same restoration contract. */
typedef bool (*mems_injection_series_ex_fn)(void* user,uint32_t index,uint64_t tick_ms,
    const mems_injection_acquired* sample,bool rpm_present);
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_series_ex(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_ex_fn on_sample,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered);
/* Deliver each acquired evidence record, including an incomplete final
 * record, before stopping on error. status is the acquisition result;
 * delivered counts actual callbacks (including a partial final record).
 * Empty failed records are not delivered. No retry on uncertain session. */
typedef bool (*mems_injection_series_evidence_fn)(void* user,uint32_t index,uint64_t tick_ms,
    const mems_injection_evidence* evidence,mems_diagnostic_result status);
ROSCO_API mems_diagnostic_result mems_manager_injection_acquire_series_evidence(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_evidence_fn on_evidence,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered);
#ifdef __cplusplus
}
#endif
#endif
