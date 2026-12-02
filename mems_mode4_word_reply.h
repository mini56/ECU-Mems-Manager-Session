#pragma once
#include <cstdint>
#include <cstddef>
namespace MemsMode4Reply {
inline std::size_t wireSize(bool localEcho){return localEcho?4u:3u;}
// An exact F0 reply distinguishes adapter echo from ECU data without
// guessing from the first byte of a RAM word. Lock the observed shape.
inline bool confirmModeEcho(const std::uint8_t *bytes,std::size_t size,std::uint8_t mode,bool &known,bool &localEcho)
{
    if(!bytes||(size!=2u&&size!=3u)||bytes[0]!=0xf0||
       bytes[size-1]!=mode||(size==3u&&bytes[1]!=0xf0))return false;
    const bool observed=size==3u;
    if(known&&observed!=localEcho)return false;
    known=true;localEcho=observed;return true;
}
inline bool decode(const std::uint8_t *bytes,std::size_t size,std::uint8_t command,bool localEcho,std::uint16_t *value)
{
    const std::size_t payload=localEcho?2u:1u;
    if(!bytes||!value||size!=wireSize(localEcho)||bytes[0]!=command||
       (localEcho&&bytes[1]!=command))return false;
    *value=std::uint16_t(bytes[payload])|(std::uint16_t(bytes[payload+1])<<8);
    return true;
}
}
