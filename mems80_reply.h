#pragma once
#include <cstddef>
#include <cstdint>
namespace Mems80Reply {
// The echo mode must come from the established transport or a prior
// unambiguous exchange. A 128-byte packet with one echo and a 127-byte
// packet with two echoes can have identical wire bytes.
inline bool decode(const std::uint8_t *bytes,std::size_t size,bool localEcho,
                   std::uint16_t *rpm,std::uint8_t *battery=nullptr) {
    const std::size_t prefix=localEcho?2u:1u;
    const std::size_t minimum=battery?9u:3u;
    if(!bytes||!rpm||size<prefix+minimum||size>prefix+255u||
       bytes[0]!=0x80||(localEcho&&bytes[1]!=0x80)||
       bytes[prefix]!=size-prefix)return false;
    const auto *frame=bytes+prefix;
    *rpm=static_cast<std::uint16_t>((unsigned(frame[1])<<8)|frame[2]);
    if(battery)*battery=frame[8];
    return true;
}
}
