#ifndef MEMS_MANAGER_TRANSIENT_INJECTION_H
#define MEMS_MANAGER_TRANSIENT_INJECTION_H

#include "rosco.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Read-only wire-format helpers. No firmware identity gate, memory
 * address interpretation, mode switching or serial I/O. A supported frame
 * shape is not evidence that every ECU implements the corresponding command. */
/* Exactly F0 plus any returned mode byte; one optional duplicated F0
 * from a local-echo adapter is accepted. Unknown modes remain raw evidence.
 * Active operations must independently require their established mode. */
ROSCO_API bool mems_manager_transient_parse_mode_reply(
    const uint8_t* reply, uint16_t count, uint8_t* mode);

/* Extract 12 raw bytes from the observed D1 record format (one or more identical
 * records, optional local echo). No fixed identity, character requirements,
 * live identity proof or claim that all firmware uses this frame format.
 * Output is unchanged on failure; at least 12 bytes of capacity required. */
ROSCO_API bool mems_manager_parse_d1_record(const uint8_t* reply, uint16_t count,
                                           uint8_t* record, uint16_t capacity);

/* Coherent normal 0x80 reply with optional unambiguous local echo.
 * RPM and optional battery require only their actual bytes. No exact total
 * length restriction. An ambiguous echo shape leaves outputs unchanged. */
ROSCO_API bool mems_manager_transient_parse_data80(
    const uint8_t* reply, uint16_t count,
    uint16_t* rpm, uint8_t* battery_decivolts);

/* Strict Mode-4 word reply: [command, low, high] or
 * [command, command, low, high] for a local echo. */
ROSCO_API bool mems_manager_transient_parse_word_reply(
    const uint8_t* reply, uint16_t count,
    uint8_t command, uint16_t* word);

#ifdef __cplusplus
}
#endif
#endif
