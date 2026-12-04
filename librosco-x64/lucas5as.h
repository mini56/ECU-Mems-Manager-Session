#ifndef MEMS_MANAGER_LUCAS5AS_H
#define MEMS_MANAGER_LUCAS5AS_H

/* Independent Lucas 5AS NORMAL-mode ECU API. No Qt, no UI and no
 * EEPROM, pairing or key-secret access. C ABI is additive to the 91
 * existing Session 205-compatible exports.
 * Source parity: Session 205 lucas5asprotocol.h / lucas5asreader.h.
 */
#include "rosco.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    MEMS_MANAGER_LUCAS5AS_MAX_PACKET = 255, /* full one-byte length domain */
    MEMS_MANAGER_LUCAS5AS_FIELD_BONNET = 1u << 0,
    MEMS_MANAGER_LUCAS5AS_FIELD_IGNITION = 1u << 1,
    MEMS_MANAGER_LUCAS5AS_FIELD_DOORS = 1u << 2,
    MEMS_MANAGER_LUCAS5AS_FIELD_POSSIBLE_BOOT = 1u << 3,
    MEMS_MANAGER_LUCAS5AS_FIELD_FOBS = 1u << 4,
    MEMS_MANAGER_LUCAS5AS_FIELD_SERIAL = 1u << 5,
    MEMS_MANAGER_LUCAS5AS_FIELD_DESCRIPTION = 1u << 6,
    MEMS_MANAGER_LUCAS5AS_FOB_PARTIAL_SHIFT = 8,
    MEMS_MANAGER_LUCAS5AS_FOB_PARTIAL_MASK = 15u << 8,
    MEMS_MANAGER_LUCAS5AS_SERIAL_PARTIAL_SHIFT = 12,
    MEMS_MANAGER_LUCAS5AS_SERIAL_PARTIAL_MASK = 7u << 12
};

/* All binary fields are raw, not guessed human-readable states:
 * "bit7 high" is not necessarily "door open" for every firmware.
 * No raw packet bytes are discarded by caller: decode takes an input
 * buffer and transport read functions return the exact received bytes.
 * Layout has fixed-width members for a stable x64 C ABI.
 */
typedef struct mems_manager_lucas5as_status {
    uint32_t available_fields;
    uint8_t packet_length;
    uint8_t switch_bit7[4];  /* bonnet, ignition, doors, possible boot */
    uint8_t fob_counters_raw[4]; /* full FOBS flag, or per-byte partial mask in available_fields */
    uint8_t serial_little_endian[3];
    char unit_description[15];  /* at most 14 printable ASCII + NUL */
    uint8_t description_length;
} mems_manager_lucas5as_status;

typedef struct mems_manager_lucas5as_session mems_manager_lucas5as_session;

/* 0x1C address, ten async bits, 200ms per bit; no serial I/O. */
ROSCO_API bool mems_manager_lucas5as_slow_bit_high(int bit_index,
                                                   bool *high);
ROSCO_API bool mems_manager_lucas5as_has_normal_wake(
    const uint8_t *bytes, size_t length);

/* Normal 0x83 status with first byte = full packet length, 1..255.
 * A length-only frame has no available fields. No checksum is invented.
 * Acceptance is framing evidence, not proof of a documented ECU layout.
 */
ROSCO_API bool mems_manager_lucas5as_decode_status(
    const uint8_t *frame, size_t length,
    mems_manager_lucas5as_status *status);
/* Only 0x00 or local echo 0x83 are legitimate prefix bytes. 0x83 can
 * also be length 131. For a settled input prefer a unique candidate ending
 * exactly at the input boundary; otherwise accept only a unique complete
 * candidate. Ambiguous framing is not decoded. Input remains with caller. */
ROSCO_API bool mems_manager_lucas5as_extract_status(
    const uint8_t *received, size_t received_length,
    uint8_t *frame, size_t frame_capacity, size_t *frame_length,
    size_t *frame_offset, mems_manager_lucas5as_status *status);
/* Known NORMAL diagnostics: horn 8, LED 9, hazards 13. No transmission. */
ROSCO_API bool mems_manager_lucas5as_output_test_commands(
    int output, uint8_t *start, uint8_t *stop);

/* Real independent Win32 read-only session, not connected to legacy
 * mems_info. It opens a serial port, does the 0x1C five-baud wake,
 * verifies 55 83 76, sends 0x83, and requires a complete status frame
 * before returning success. No EEPROM, PLIP or actuator command sent.
 * Not yet verified with physical 5AS; no extra steps on Manager Connect.
 */
ROSCO_API bool mems_manager_lucas5as_open_normal(
    const char *device_path, mems_manager_lucas5as_session **session);
/* Optional synchronous raw observer for the opening attempt. Direction
 * 1 = TX, 2 = RX; bytes are caller-borrowed until callback returns.
 * Includes wake noise, echoes and bounded driver-reported failed transfers.
 * Observer must not interpret this stream as a confirmed session.
 * The callback is not retained after return, even on failure. Failed
 * openings still close the port and return NULL; no additional ECU I/O. */
typedef void (*mems_manager_lucas5as_open_trace_fn)(void* user,int direction,
    uint64_t tick_ms,const uint8_t* bytes,size_t length);
ROSCO_API bool mems_manager_lucas5as_open_normal_observed(
    const char* device_path,mems_manager_lucas5as_session** session,
    mems_manager_lucas5as_open_trace_fn trace,void* user);
/* Cached initial packet remains readable after subsequent transport failure,
 * until the owner closes the session. No new I/O. */
ROSCO_API bool mems_manager_lucas5as_initial_status(
    const mems_manager_lucas5as_session *session,
    uint8_t *frame, size_t capacity, size_t *written);
ROSCO_API bool mems_manager_lucas5as_read_status(
    mems_manager_lucas5as_session *session,
    uint8_t *frame, size_t capacity, size_t *written);
ROSCO_API void mems_manager_lucas5as_close(
    mems_manager_lucas5as_session *session);

/* Explicit stationary-vehicle output test, 900 ms nominal hold.
 * Only horn 8, LED 9 and hazards 13. Owner-thread-only session.
 * Callback is synchronous; read, pulse and close on this session are
 * refused during the callback (retry close after return).
 * True means both bytes transmitted and not cancelled, NOT ECU acceptance
 * or physical motion. Any failed write invalidates the session.
 * Report unchanged on invalid arguments. */
typedef bool (*mems_manager_lucas5as_cancel_fn)(void*);
typedef struct mems_manager_lucas5as_pulse_result {
    uint8_t start_attempted,start_sent,stop_attempted,stop_sent,cancelled;
} mems_manager_lucas5as_pulse_result;
ROSCO_API bool mems_manager_lucas5as_pulse_output(mems_manager_lucas5as_session* s,int output,
    mems_manager_lucas5as_cancel_fn cancel,void* user,mems_manager_lucas5as_pulse_result* report);

/* Local host state only, not confirmation of learned keys. Explicit
 * authorized service operation on an established normal session only.
 * While possibly active, status reads and output tests are refused.
 * STOP remains available after uncertain START or STOP; close retries STOP.
 * Close cannot report restoration because its historical ABI returns void. */
enum { MEMS_5AS_LEARNING_IDLE=0, MEMS_5AS_LEARNING_START_SENT=1, MEMS_5AS_LEARNING_UNCERTAIN=2 };
ROSCO_API bool mems_manager_lucas5as_start_fob_learning(mems_manager_lucas5as_session* s);
ROSCO_API bool mems_manager_lucas5as_stop_fob_learning(mems_manager_lucas5as_session* s);
ROSCO_API bool mems_manager_lucas5as_get_learning_state(const mems_manager_lucas5as_session* s,uint8_t* phase);

/* Passive 0x83 fob-counter observation. Four documented slots are at
 * byte offsets 16..19 (length byte included). They are multiplexed:
 * interpret as press counts ONLY when the caller independently confirms
 * that this packet was acquired immediately after a physical fob press.
 * This API does not determine the time window, key identity, learned
 * status, authentication, synchronization, or count rollover.
 * Short complete packets preserve each available raw byte independently.
 * Malformed input leaves output unchanged. No I/O. */
typedef struct mems_manager_lucas5as_fob_state {
    uint8_t raw[4];
    uint8_t present_mask;
    uint8_t press_count_valid_mask;
} mems_manager_lucas5as_fob_state;
ROSCO_API bool mems_manager_lucas5as_get_fob_state(const uint8_t* frame,size_t length,
    bool confirmed_immediate_post_press,mems_manager_lucas5as_fob_state* out);

/* Retrieve all bytes actually received during the latest status request,
 * including echo, ambiguous framing, truncated replies and the byte
 * received at a full buffer boundary even if allocation fails. No I/O.
 * out=NULL/capacity=0 queries size; short buffer leaves outputs unchanged.
 * frame_valid says whether the request yielded an unambiguous complete
 * frame, independently of the caller's original buffer capacity.
 * Failed purge or a status write reporting zero bytes preserves the
 * previous record; it remains historical evidence, not a new successful
 * response. A write reporting bytes starts a new record.
 * Owner thread only; no requirement for a still-connected session. */
ROSCO_API bool mems_manager_lucas5as_last_wire_status(
    const mems_manager_lucas5as_session* s,uint8_t* out,size_t capacity,
    size_t* written,bool* frame_valid);
#ifdef __cplusplus
}
#endif
#endif
