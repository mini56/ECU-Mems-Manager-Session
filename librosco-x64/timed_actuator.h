#ifndef MEMS_MANAGER_TIMED_ACTUATOR_H
#define MEMS_MANAGER_TIMED_ACTUATOR_H
#include "diagnostic_reads.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Normal-mode legacy ROSCO/MEMS 1.9; caller owns the connection exclusively
 * and establishes that the requested actuator pair is supported and that the
 * vehicle is in a safe test condition. No firmware identity requirement.
 * duration_ms: 1..1000; the wait is bounded, excluding serial I/O latency.
 * A successful exchange is not proof of mechanical movement. If OFF is not
 * confirmed by a completed exchange, discard the session (RESTORE_FAILED).
 * Cancellation is retained once observed during the timed wait, even if
 * the callback later returns false. It never suppresses OFF after a start
 * attempt; restoration failure takes precedence. Callback must not
 * reenter the session. Reply bytes are returned only when received. */
typedef struct mems_timed_actuator_result {
    uint8_t start_attempted, start_received, stop_attempted, stop_received;
    uint8_t start_reply, stop_reply;
} mems_timed_actuator_result;
ROSCO_API mems_diagnostic_result mems_manager_rosco_timed_actuator(
    mems_info* info,bool kline,bool local_echo,uint8_t on_command,
    uint32_t duration_ms,mems_timed_actuator_result* output,
    mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
