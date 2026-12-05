#ifndef MEMS_MANAGER_MEMS3_SESSION_H
#define MEMS_MANAGER_MEMS3_SESSION_H

/* Native Windows MEMS 3 diagnostic session. Reference: immutable Session 205
 * mems3protocol.h, commit b5cd9b61bbaed6251f17559885481b1bd03f4380.
 * Independent of Manager, MEMS 2J and historical ROSCO sessions.
 * Exports 115..123, no change to existing ABI. Hardware validation pending.
 */
#include "rosco.h"
#include "protocol_catalogue.h"
#include "session_timeouts.h"
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Owner-thread-only sessions. During synchronous callbacks, I/O and close
 * are rejected on the same session; close must be retried after return.
 * The caller must not use a pointer after a successful close. */
typedef struct mems_manager_mems3_session mems_manager_mems3_session;

typedef enum mems_manager_mems3_result {
    MEMS_MANAGER_3_OK = 0,
    MEMS_MANAGER_3_INVALID_ARGUMENT = 1,
    MEMS_MANAGER_3_PORT_FAILURE = 2,
    MEMS_MANAGER_3_WAKE_FAILURE = 3,
    MEMS_MANAGER_3_TIMEOUT = 4,
    MEMS_MANAGER_3_NEGATIVE_RESPONSE = 5,
    MEMS_MANAGER_3_CANCELLED = 6,
    MEMS_MANAGER_3_WRITE_FAILURE = 7,
    MEMS_MANAGER_3_PROTOCOL_FAILURE = 8,
    MEMS_MANAGER_3_NOT_CONNECTED = 9
} mems_manager_mems3_result;

typedef bool (*mems_manager_mems3_cancel_fn)(void *user);

/* Fired SYNCHRONOUSLY when actual bytes pass the COM port. 'bytes' is only
 * valid for the duration of the call. Caller owns any persistent log.
 * A response callback does NOT imply a successful ECU command.
 * direction: 1=TX, 2=RX; tick_ms is monotonic GetTickCount64.
 */
typedef void (*mems_manager_mems3_trace_fn)(
    void *user, int direction, uint64_t tick_ms,
    const uint8_t *bytes, size_t length);

/* Open 9600 8E1, framed wake 1A 9A, start 10 A0, seed/key (zero seed
 * means no key required), optional ping. No automatic DTC clear. */
ROSCO_API bool mems_manager_mems3_connect(
    const char *device_path, mems_manager_mems3_session **out_session,
    mems_manager_mems3_cancel_fn cancelled,
    mems_manager_mems3_trace_fn trace, void *user,
    mems_manager_mems3_result *failure_reason);

/* Positive 61 ID reply preserved raw; optional MEMS 3-specific metrics. */
ROSCO_API bool mems_manager_mems3_read_measurement(
    mems_manager_mems3_session *session, uint8_t id,
    uint8_t *raw_payload, size_t capacity, size_t *raw_size,
    mems_codec_measurements *metrics);

/* Read 18 00 00 00 / 58. Preserve the entire positive raw payload,
 * including a bare 58 or incomplete trailing record. True means a raw
 * response, NOT that the DTC list is complete. Complete triples start at
 * offset 2; require raw_size >= 2 AND (raw_size-2)%3 == 0 for completeness.
 * A one-byte response must never be reported as a fault-free ECU. */
ROSCO_API bool mems_manager_mems3_read_faults(
    mems_manager_mems3_session *session, uint8_t *raw_payload,
    size_t capacity, size_t *raw_size);

/* Explicit 14 00 00, positive 54 00 00; never called during connect. */
ROSCO_API bool mems_manager_mems3_clear_faults(
    mems_manager_mems3_session *session);

/* Optional 3E keepalive (7E positive response), explicit call. */
ROSCO_API bool mems_manager_mems3_keepalive(
    mems_manager_mems3_session *session);

/* Fixed cycle: DTC (callback ID FF), measurements 00,06,0A,0B,21.
 * Callback success and success_count describe valid positive raw replies,
 * including terminal replies retained on cancellation/deadline. Conversion
 * is separate. The cycle bool still requires at least one successful read
 * call, an open session and no cancellation. No extra I/O for evidence. */
typedef void (*mems_manager_mems3_cycle_fn)(
    void *user, uint8_t id, bool success,
    const uint8_t *payload, size_t payload_length);
ROSCO_API bool mems_manager_mems3_read_cycle(
    mems_manager_mems3_session *session,
    mems_manager_mems3_cycle_fn on_result, void *result_user,
    unsigned int *success_count);
/* Same ordinary schedule and callback, with independent communication
 * coverage. A matching terminal refusal proves communication, not a
 * successful measurement or DTC read. Return true for a completed
 * responsive cycle with usable transport, even if all reads are refused.
 * Stop on cancellation or a terminal reply received after the exchange
 * stopped, retaining its evidence and actual error. Silence and pending
 * alone do not prove a terminal response. The historical cycle contract
 * is unchanged. Required report, initialized on a disconnected call;
 * missing report or reentrant calls cause no I/O and no output mutation. */
ROSCO_API bool mems_manager_mems3_read_cycle_coverage(
    mems_manager_mems3_session* session,mems_manager_mems3_cycle_fn on_result,void* result_user,
    mems_manager_cycle_coverage* coverage);

/* Returns last ECU transaction result; for a real ECU negative response,
 * response_code is the third byte of a terminal 7F service code, even
 * when the host timed out or cancelled after receiving it. Pending 78
 * does not supply a terminal code. 0 if unavailable. Cycle cancellation
 * after a completed exchange preserves its code and measured duration.
 * The monotonic response time in milliseconds is retained for diagnostics.
 * Every parameter except 'session' may be NULL.
 */
ROSCO_API bool mems_manager_mems3_last_transaction(
    const mems_manager_mems3_session *session,
    mems_manager_mems3_result *result,
    uint8_t *negative_response_code, uint32_t *duration_ms);

/* Last actual exchange attempt, not the last API call. No exchange means
 * no replacement of the prior sample. Wire result precedes any later
 * caller-capacity or application-specific contract check. Owner thread.
 * Also available from the cycle-result callback for its current completed
 * exchange only (including failed exchanges); never from trace/cancel
 * callbacks. No current exchange means false inside the result callback. */
ROSCO_API bool mems_manager_mems3_get_exchange_timing(const mems_manager_mems3_session* s,mems_manager_exchange_timing* out);
ROSCO_API bool mems_manager_mems3_is_open(
    const mems_manager_mems3_session *session);
ROSCO_API void mems_manager_mems3_close(
    mems_manager_mems3_session *session);

/* Passive access to the matching payload of the latest exchange with
 * reported transmitted bytes, even after a caller-buffer/contract error
 * or a negative response. Includes a pending response if no later matching
 * reply was received. A pre-transmission failure or a write reporting zero
 * bytes preserves the previous payload and its own sequence/status.
 * Compare its sequence with exchange timing to identify current vs prior
 * evidence. A reported nonzero transfer replaces the previous record even
 * on write failure; no previous reply is attributed to the new request.
 * Does not require an open transport; owner thread. The cycle-result
 * callback may copy the current exchange's retained payload, including
 * negative or pending replies, before the next request replaces it.
 * No stale reply from an earlier exchange is exposed inside that callback.
 * Trace/cancel callbacks remain excluded. I/O and close remain blocked.
 * False means no accessible matching payload, not ECU no-fault. */
ROSCO_API bool mems_manager_mems3_get_last_reply(const mems_manager_mems3_session* s,
    mems_manager_framed_reply* out);
#ifdef __cplusplus
}
#endif
#endif
