#ifndef MEMS_MANAGER_TRANSIENT_INJECTION_H
#define MEMS_MANAGER_TRANSIENT_INJECTION_H

#include "rosco.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Read-only wire-format helpers. No firmware identity gate, memory
 * address interpretation, mode switching or serial I/O. A supported frame
 * shape is not evidence that every ECU implements the corresponding command. */
/* Exactly F0 14 (mode 3), F0 1E (mode 4), or F0 50 (normal);
 * one optional duplicated 0xF0 from a local-echo adapter is accepted. */
ROSCO_API bool mems_manager_transient_parse_mode_reply(
    const uint8_t* reply, uint16_t count, uint8_t* mode);

/* Extract 12 raw bytes from the observed D1 record format (1..3 identical
 * records, optional local echo). No fixed identity, character requirements,
 * live identity proof or claim that all firmware uses this frame format.
 * Output is unchanged on failure; at least 12 bytes of capacity required. */
ROSCO_API bool mems_manager_parse_d1_record(const uint8_t* reply, uint16_t count,
                                           uint8_t* record, uint16_t capacity);

/* Normal 0x80 reply: exactly 29 bytes or 30 with duplicated echo.
 * RPM and battery in decivolts are extracted without unit rounding. */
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
