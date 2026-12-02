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
#endif
