#ifndef MEMS_MANAGER_SESSION_TIMEOUTS_H
#define MEMS_MANAGER_SESSION_TIMEOUTS_H
#include <stdint.h>
/* Exact Win32 COMMTIMEOUTS fields, plus optional framed protocol deadline.
 * 0 response_ms retains each command's historical deadline.
 * Legacy MEMS has no independent framed deadline: response_ms must be 0.
 * All fields in ms; multiplier fields ms per byte. */
typedef struct mems_manager_session_timeouts {
    uint32_t read_interval_ms,read_multiplier_ms,read_constant_ms;
    uint32_t write_multiplier_ms,write_constant_ms,response_ms;
} mems_manager_session_timeouts;

/* Timing of an individual framed exchange on the host's monotonic clock.
 * TX means full successful synchronous WriteFile completion; matching
 * reply times are captured when a checksum-valid payload is recognized,
 * never from local echo, unrelated services or incomplete data.
 * Pending (7F service 78) is matching but nonterminal.
 * These timestamps include host/driver/USB/parser delays; they are not
 * electrical timestamps, proof of ECU processing time, or ECU identity.
 * Timestamp zero is valid; flags determine presence. */
enum {
    MEMS_EXCHANGE_TX_COMPLETE=1u,MEMS_EXCHANGE_FIRST_MATCH=2u,
    MEMS_EXCHANGE_TERMINAL=4u,MEMS_EXCHANGE_POSITIVE=8u,
    MEMS_EXCHANGE_NEGATIVE=16u
};
typedef struct mems_manager_exchange_timing {
    uint64_t sequence,start_ms,tx_complete_ms,first_match_ms,terminal_ms,finish_ms;
    uint32_t flags,pending_count,wire_result;
    uint8_t requested_service,negative_code,reserved[2];
} mems_manager_exchange_timing;
/* Last checksum-valid payload matching the actual exchange. Includes
 * positive, terminal negative and pending replies; no semantic inference.
 * sequence identifies the same exchange as mems_manager_exchange_timing.
 * wire_result and call_result distinguish wire success from later failure.
 * A new exchange with driver-reported transmitted bytes resets the record.
 * Pre-I/O rejected calls and attempts with zero reported TX bytes retain
 * the previous record and its original sequence, even if timing advances.
 * The native getter exposes this historical record; the auto-session
 * current-exchange getter additionally requires matching sequence.
 * No payload from unrelated traffic is attributed to the request. */
typedef struct mems_manager_framed_reply {
    uint64_t sequence;
    uint32_t wire_result,call_result;
    uint16_t length;
    uint8_t requested_service,terminal;
    uint8_t bytes[255];
} mems_manager_framed_reply;
/* Independent outcome of one ordinary framed read cycle. Attempted
 * counts read calls, including a local error before TX. Successful counts
 * calls completed normally; positive/negative count terminal evidence,
 * including late responses. Other = attempted - positive - negative.
 * Responded is not permission to send commands or proof of a measurement.
 * Stopped_reply indicates terminal evidence on a stopped/failed exchange;
 * the cycle still fails. Transport_open reflects the native session. */
typedef struct mems_manager_cycle_coverage {
    uint32_t attempted,successful,positive,negative,other;
    uint8_t responded,transport_open,cancelled,stopped_reply;
} mems_manager_cycle_coverage;
#endif
