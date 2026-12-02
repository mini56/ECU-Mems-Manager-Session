#include "transient_injection.h"

#include <string.h>
#include <stddef.h>

bool mems_manager_transient_parse_mode_reply(
    const uint8_t* reply, uint16_t count, uint8_t* mode)
{
    uint8_t candidate;
    if (!reply || !mode)
        return false;
    if (count == 2 && reply[0] == 0xF0)
        candidate = reply[1];
    else if (count == 3 && reply[0] == 0xF0 && reply[1] == 0xF0)
        candidate = reply[2];
    else
        return false;
    if (candidate != 0x14 && candidate != 0x1E && candidate != 0x50)
        return false;
    *mode = candidate;
    return true;
}

bool mems_manager_parse_d1_record(const uint8_t* reply, uint16_t count,
                                 uint8_t* record, uint16_t capacity)
{
    size_t start, i;
    if (!reply || !record || capacity < 12u || count < 13u || reply[0] != 0xD1u)
        return false;
    /* Determine the optional echo from the complete length, not the first
     * data byte. An arbitrary record may itself begin with D1. */
    if ((count - 1u) % 12u == 0u)
        start = 1u;
    else if (count >= 14u && (count - 2u) % 12u == 0u && reply[1] == 0xD1u)
        start = 2u;
    else
        return false;
    for (i = start + 12u; i < count; i += 12u)
        if (memcmp(reply + start, reply + i, 12u) != 0)
            return false;
    memmove(record, reply + start, 12u);
    return true;
}

bool mems_manager_transient_parse_data80(
    const uint8_t* reply, uint16_t count,
    uint16_t* rpm, uint8_t* battery_decivolts)
{
    size_t start;
    if (!reply || !rpm || count < 4u || reply[0] != 0x80u)
        return false;
    const bool direct = count == (size_t)reply[1] + 1u;
    const bool echoed = count >= 5u && reply[1] == 0x80u &&
                        count == (size_t)reply[2] + 2u;
    /* Do not guess the local-echo shape if both interpretations fit. */
    if (direct == echoed) return false;
    start = echoed ? 1u : 0u;
    /* RPM occupies two bytes; battery is required only when requested. */
    if (reply[start + 1u] < (battery_decivolts ? 9u : 3u))
        return false;

    *rpm = (uint16_t)(((uint16_t)reply[start + 2] << 8) |
                      (uint16_t)reply[start + 3]);
    if (battery_decivolts)
        *battery_decivolts = reply[start + 9];
    return true;
}

bool mems_manager_transient_parse_word_reply(
    const uint8_t* reply, uint16_t count,
    uint8_t command, uint16_t* word)
{
    uint8_t payload;
    if (!reply || !word)
        return false;
    if (count == 3 && reply[0] == command)
        payload = 1;
    else if (count == 4 && reply[0] == command && reply[1] == command)
        payload = 2;
    else
        return false;
    *word = (uint16_t)((uint16_t)reply[payload] |
                       ((uint16_t)reply[payload + 1] << 8));
    return true;
}
