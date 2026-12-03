#ifndef INJECTION_MODE4_RPM_PROFILE_H
#define INJECTION_MODE4_RPM_PROFILE_H

#include "protocolcontext.h"
#include <cstring>

namespace InjectionMode4Rpm
{
// Read-only m_engine_speed, unsigned 16-bit, 1 rpm per count.
// Source: Andrew Revill MapFirmwareLibrary/Firmware Archive,
// individual Rover MEMS 1.6/NA or Rover MEMS 1.9 XF1/XF3 definitions.
// Each exact firmware below was checked separately; no prefix matching.
struct Entry { MemsEcuFamily family; const char *firmware; std::uint16_t address; };
inline std::uint16_t address(MemsEcuFamily family, const char *requested,
                             const char *sessionFirmware)
{
    if (!requested || !sessionFirmware || std::strcmp(requested, sessionFirmware)!=0)
        return 0;
    static const Entry entries[] = {
        {MemsEcuFamily::Rosco13_16, "ACNMP001", 0x005E}, // XF3
        {MemsEcuFamily::Rosco13_16, "ACNMP003", 0x005C}, // XF3
        {MemsEcuFamily::Rosco13_16, "KBP8F066", 0x005C}, // XF1
        {MemsEcuFamily::Mems19, "KBHBG009", 0x0046}, // XF3
        {MemsEcuFamily::Mems19, "KBHBG010", 0x0046}, // XF3
        {MemsEcuFamily::Mems19, "KBHBV002", 0x0046}, // XF3
        {MemsEcuFamily::Mems19, "KJH6V004", 0x0046}, // XF3
        {MemsEcuFamily::Mems19, "KLH3G020", 0x0046}, // XF3
        {MemsEcuFamily::Mems19, "KLH4G018", 0x0046}, // XF3
        {MemsEcuFamily::Mems19, "KLH4V010", 0x0046}, // XF3
        {MemsEcuFamily::Mems19, "KLQ4V006", 0x0046}  // XF3
    };
    for (const Entry &entry : entries)
        if (entry.family==family && std::strcmp(entry.firmware,sessionFirmware)==0)
            return entry.address;
    return 0;
}

enum class Refresh { None, CheckMode4, ReturnToDiagnostic };
// An RPM address is needed only for a physical calculation requiring
// current engine speed. Raw acquisition must not depend on the catalogue.
inline Refresh refreshAction(std::uint16_t rpmAddress, std::int64_t elapsedMs,
                             bool needsCurrentRpm=true)
{
    if (elapsedMs<2000) return Refresh::None;
    return (rpmAddress || !needsCurrentRpm) ? Refresh::CheckMode4 : Refresh::ReturnToDiagnostic;
}
}
#endif
