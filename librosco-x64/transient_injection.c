#include "transient_injection.h"

#include <string.h>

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
    uint16_t start, i;
    if (!reply || !record || capacity < 12u || count < 13u || reply[0] != 0xD1u)
        return false;
    /* Determine the optional echo from the complete length, not the first
     * data byte. An arbitrary record may itself begin with D1. */
    if (count == 13u || count == 25u || count == 37u)
        start = 1u;
    else if ((count == 14u || count == 26u || count == 38u) && reply[1] == 0xD1u)
        start = 2u;
    else
        return false;
    for (i = (uint16_t)(start + 12u); i < count; i = (uint16_t)(i + 12u))
        if (memcmp(reply + start, reply + i, 12u) != 0)
            return false;
    memmove(record, reply + start, 12u);
    return true;
}

bool mems_manager_transient_parse_data80(
    const uint8_t* reply, uint16_t count,
    uint16_t* rpm, uint8_t* battery_decivolts)
{
    uint8_t start = 0;
    if (!reply || !rpm)
        return false;
    if (count == 29 && reply[0] == 0x80 && reply[1] == 0x1C)
        start = 0;
    else if (count == 30 && reply[0] == 0x80 &&
             reply[1] == 0x80 && reply[2] == 0x1C)
        start = 1;
    else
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
