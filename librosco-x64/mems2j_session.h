#ifndef MEMS_MANAGER_MEMS2J_SESSION_H
#define MEMS_MANAGER_MEMS2J_SESSION_H

/*
 * Native Windows MEMS 2J diagnostic transport/session.
 * Reference: immutable Session 205 mems2jprotocol.h (commit
 * b5cd9b61bbaed6251f17559885481b1bd03f4380).
 *
 * Completely separate from historical ROSCO mems_info and UI. No Qt.
 * This API is append-only; exports 1..105 and their ABI are unchanged.
 * ECU operation truth is based on real 2J frame replies, not USB detection.
 * The hardware/cable-specific timing remains to be confirmed on real ECU.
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
typedef struct mems_manager_mems2j_session mems_manager_mems2j_session;

typedef enum mems_manager_mems2j_result {
    MEMS_MANAGER_2J_OK = 0,
    MEMS_MANAGER_2J_INVALID_ARGUMENT = 1,
    MEMS_MANAGER_2J_PORT_FAILURE = 2,
    MEMS_MANAGER_2J_WAKE_FAILURE = 3,
    MEMS_MANAGER_2J_TIMEOUT = 4,
    MEMS_MANAGER_2J_NEGATIVE_RESPONSE = 5,
    MEMS_MANAGER_2J_CANCELLED = 6,
    MEMS_MANAGER_2J_WRITE_FAILURE = 7,
    MEMS_MANAGER_2J_PROTOCOL_FAILURE = 8,
    MEMS_MANAGER_2J_NOT_CONNECTED = 9
} mems_manager_mems2j_result;

typedef bool (*mems_manager_mems2j_cancel_fn)(void *user);

/* Fired SYNCHRONOUSLY when actual bytes pass the COM port. 'bytes' is only
 * valid for the duration of the call. Caller owns any persistent log.
 * A response callback does NOT imply a successful ECU command.
 * direction: 1=TX, 2=RX; tick_ms is monotonic GetTickCount64.
 */
typedef void (*mems_manager_mems2j_trace_fn)(
    void *user, int direction, uint64_t tick_ms,
    const uint8_t *bytes, size_t length);

/* Open 10400 8N1, 25ms BREAK, unframed 81 13 F7 81 0C, start 10 A0,
 * seed request 27 01, calculated key 27 02, and verify positive ECU
 * responses. 3E keepalive/21 09 optional after authenticated session.
 *
 * No mutation of ECU user settings, no DTC clear on Connect.
 * Returns session only after the actual seed/key diagnostic handshake.
 * All I/O and sleeps occur on the calling thread.
 */
ROSCO_API bool mems_manager_mems2j_connect(
    const char *device_path, mems_manager_mems2j_session **out_session,
    mems_manager_mems2j_cancel_fn cancelled,
    mems_manager_mems2j_trace_fn trace, void *user,
    mems_manager_mems2j_result *failure_reason);

/* Positive 61 ID reply stored losslessly; codec measurement is OPTIONAL.
 * 00 and 06 have documented compact measurements; unknown IDs and
 * short replies without a complete field remain raw-only.
 * Set 'metrics' to NULL if not wanted; count=0 means no projected field.
 */
ROSCO_API bool mems_manager_mems2j_read_measurement(
    mems_manager_mems2j_session *session, uint8_t id,
    uint8_t *raw_payload, size_t capacity, size_t *raw_size,
    mems_codec_measurements *metrics);

/* Read raw 61 19 fault response; Mini MPi bit decoding remains in
 * documentation/Manager, not hard-coded as universal 2J terminology.
 */
ROSCO_API bool mems_manager_mems2j_read_faults(
    mems_manager_mems2j_session *session, uint8_t *raw_payload,
    size_t capacity, size_t *raw_size);

/* Explicit diagnostic request ONLY: 31 CB + 15x00, positive 71 CB.
 * No clearing on connection, and a serial WriteFile success is not an
 * acknowledged ECU DTC clear.
 */
ROSCO_API bool mems_manager_mems2j_clear_faults(
    mems_manager_mems2j_session *session);

/* Optional 3E keepalive (7E positive response), explicit call. */
ROSCO_API bool mems_manager_mems2j_keepalive(
    mems_manager_mems2j_session *session);

/* Current Manager ordinary read schedule: 09 + 19 + 4 rotating from the
 * 9 primary IDs + 2 rotating from 23 extra IDs (including the twelve
 * added from the archived diagnostic tables). If no positive or terminal
 * refusal has been received in the eight scheduled slots, try remaining
 * documented IDs once each, until a response, cancellation or transport
 * failure. This does not restrict direct reads of any ID. Calls are
 * explicit; a refusal never blacklists the ECU or a future read. The caller
 * supplies per-response callback for raw bytes (or NULL to skip results).
 * 'success_count' counts valid positive replies, including raw-only
 * terminal replies received before cancellation/deadline processing.
 * Callback success describes the raw reply, not the call status. The
 * cycle's bool still requires at least one successful read call, an open
 * session and no cancellation. No additional read is made to recover evidence.
 * Rotation advances only after actual complete request transmission;
 * skipped slots remain pending for the next cycle.
 */
typedef void (*mems_manager_mems2j_cycle_fn)(
    void *user, uint8_t id, bool success,
    const uint8_t *payload, size_t payload_length);
ROSCO_API bool mems_manager_mems2j_read_cycle(
    mems_manager_mems2j_session *session,
    mems_manager_mems2j_cycle_fn on_result, void *result_user,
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
ROSCO_API bool mems_manager_mems2j_read_cycle_coverage(
    mems_manager_mems2j_session* session,mems_manager_mems2j_cycle_fn on_result,void* result_user,
    mems_manager_cycle_coverage* coverage);

/* Returns last ECU transaction result; for a real ECU negative response,
 * response_code is the third byte of a terminal 7F service code, even
 * when the host timed out or cancelled after receiving it. Pending 78
 * does not supply a terminal code. 0 if unavailable. Cycle cancellation
 * after a completed exchange preserves its code and measured duration.
 * The monotonic response time in milliseconds is retained for diagnostics.
 * Every parameter except 'session' may be NULL.
 */
ROSCO_API bool mems_manager_mems2j_last_transaction(
    const mems_manager_mems2j_session *session,
    mems_manager_mems2j_result *result,
    uint8_t *negative_response_code, uint32_t *duration_ms);

/* Last actual exchange attempt, not the last API call. No exchange means
 * no replacement of the prior sample. Wire result precedes any later
 * caller-capacity or application-specific contract check. Owner thread.
 * Also available from the cycle-result callback for its current completed
 * exchange only (including failed exchanges); never from trace/cancel
 * callbacks. No current exchange means false inside the result callback. */
ROSCO_API bool mems_manager_mems2j_get_exchange_timing(const mems_manager_mems2j_session* s,mems_manager_exchange_timing* out);
ROSCO_API bool mems_manager_mems2j_is_open(
    const mems_manager_mems2j_session *session);
ROSCO_API void mems_manager_mems2j_close(
    mems_manager_mems2j_session *session);

/* Contextual raw read exchange. Only 21 xx, 3E and explicitly qualified
 * 23 address/count requests. The latter is documentary, not a validated
 * ROM reader; the caller establishes address safety and expected reply.
 * A matching positive prefix is NOT proof of semantic completeness.
 * The wire receiver matches 61/id, 7E or 63. Additional caller prefix
 * bytes qualify the content after reception; a mismatch is a protocol
 * failure, not silence. The base-matching payload remains accessible
 * via get_last_reply, with independent wire and call results.
 * Caller owns non-overlapping outputs, as for the other session APIs.
 * Any nonzero uint32_t timeout_ms is accepted; no 50..3000 ms quota.
 * Session response timeout override, if set, takes precedence.
 * Report is returned on failure; response and written only on success.
 * Service 23 replies do not echo the address. If a transmitted 23 has no
 * definitive reply (timeout, cancellation or invalid reply contract),
 * subsequent 23 requests on that session fail with PROTOCOL_FAILURE
 * without I/O. Close/re-establish the session before reading by address
 * again. A complete terminal positive of the exact requested length and
 * prefix, or terminal negative for the current exchange, settles the wire
 * even if the call stopped on timeout/cancellation. The call still fails.
 * Other diagnostic services are not blocked by this condition. */
typedef struct mems_2j_transaction_report {
    uint32_t result;
    uint8_t negative_response_code;
    uint32_t duration_ms;
} mems_2j_transaction_report;
ROSCO_API bool mems_manager_mems2j_transaction(mems_manager_mems2j_session* s,
    const uint8_t* request,size_t request_length,const uint8_t* prefix,size_t prefix_length,
    uint32_t timeout_ms,uint8_t* response,size_t capacity,size_t* written,
    mems_2j_transaction_report* report);

/* Same read-only request policy and transport as the raw transaction.
 * Explicit inclusive payload length bounds, including the positive prefix.
 * Exact length: minimum_reply == maximum_reply. The caller establishes the
 * bounds from independent protocol evidence; no ROM layout is inferred.
 * An invalid range is rejected before I/O. A base-matching response
 * with an out-of-range length or a mismatching extended prefix is a
 * protocol failure; output remains unchanged. Its complete payload
 * remains accessible through get_last_reply, as well as the wire trace.
 * The address-less 23 uncertainty protections above remain unchanged.
 * No additional ECU command is sent. */
ROSCO_API bool mems_manager_mems2j_transaction_checked(mems_manager_mems2j_session* s,
    const uint8_t* request,size_t request_length,const uint8_t* prefix,size_t prefix_length,
    uint32_t timeout_ms,size_t minimum_reply,size_t maximum_reply,
    uint8_t* response,size_t capacity,size_t* written,mems_2j_transaction_report* report);

/* Documented read-only 2J service 23 (nine independently examined firmware
 * implementations): 23 address[3] count, positive 63 followed by exactly
 * count bytes. Each call uses 1..32 data bytes, within the common ROM
 * address interval [0x100000,0x120000). No writes, mode changes, implicit
 * probing, programming or RAM addresses.
 *
 * The caller must independently qualify the actual ECU ROM interval
 * [qualified_start,qualified_end) before calling. This interval is NOT
 * selected from a firmware allowlist; no reference string required.
 * Archive BIN length is not necessarily the physical ROM extent.
 * The requested interval must be contained in that qualified interval.
 * A single byte, arbitrary block or whole qualified interval uses this
 * same operation. Failure/cancellation discards all staged output.
 * Report counts successfully validated bytes even if discarded, and the
 * number of attempted transactions (not guaranteed transmissions).
 * failed_address=UINT32_MAX when no particular block failed.
 * Buffers, report and session must not overlap. Owner thread only.
 * An uncertain transmitted 23 reply requires closing/re-establishing the
 * session before any subsequent 23 read, as described above; no retry
 * can safely associate an address with a delayed 63 reply.
 * A successful software result is not manufacturer checksum validation.
 * Resource failure (10) is specific to this report, not the old enum. */
#define MEMS_2J_ROM_FIRST UINT32_C(0x100000)
#define MEMS_2J_ROM_END UINT32_C(0x120000)
#define MEMS_2J_ROM_RESOURCE_FAILURE 10u
typedef struct mems_2j_rom_read_report {
    uint32_t result,completed,transactions,failed_address,last_duration_ms;
    uint8_t negative_response_code;
    uint8_t reserved[3];
} mems_2j_rom_read_report;
ROSCO_API bool mems_manager_mems2j_read_rom_range(mems_manager_mems2j_session* s,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint32_t timeout_ms,uint8_t* output,size_t capacity,mems_2j_rom_read_report* report);
/* Same qualified interval and settled-response rules. On failure, publish
 * exactly report.completed validated bytes, including an exact complete
 * terminal block retained by the native receiver on timeout/cancellation.
 * Leave remaining output untouched. False still denotes failure; the
 * report retains the actual error and failed_address identifies the stopped
 * transaction, even if its data was received. An uncertain reply never
 * becomes valid evidence. The partial API stores validated blocks in the
 * caller's destination without a second full-size allocation. Inspect the
 * outputs only after return, not from a callback or another thread.
 * The atomic range API still discards all output on failure. */
ROSCO_API bool mems_manager_mems2j_read_rom_partial(mems_manager_mems2j_session* s,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint32_t timeout_ms,uint8_t* output,size_t capacity,mems_2j_rom_read_report* report);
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
ROSCO_API bool mems_manager_mems2j_get_last_reply(const mems_manager_mems2j_session* s,
    mems_manager_framed_reply* out);
#ifdef __cplusplus
}
#endif
#endif
