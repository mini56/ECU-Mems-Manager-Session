#pragma once
#include <cstdint>
#include <cstddef>
namespace MemsMode4Reply {
inline std::size_t wireSize(bool localEcho){return localEcho?4u:3u;}
inline bool decode(const std::uint8_t *bytes,std::size_t size,std::uint8_t command,bool localEcho,std::uint16_t *value)
{
    const std::size_t payload=localEcho?2u:1u;
    if(!bytes||!value||size!=wireSize(localEcho)||bytes[0]!=command||
       (localEcho&&bytes[1]!=command))return false;
    *value=std::uint16_t(bytes[payload])|(std::uint16_t(bytes[payload+1])<<8);
    return true;
}
}
