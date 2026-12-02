#pragma once
#include <cstddef>
#include <cstdint>
namespace Mems80Reply {
// Decode independently available RPM and battery fields from the actual
// announced length. Accept both the normal command echo and adapter echo.
inline bool decode(const std::uint8_t *bytes,std::size_t size,std::uint16_t *rpm,
                   std::uint8_t *battery=nullptr) {
    if(!bytes||!rpm||size<2||bytes[0]!=0x80)return false;
    for(std::size_t prefix=1;prefix<=2;++prefix){
        if(prefix==2&&(size<3||bytes[1]!=0x80))continue;
        // Only the requested independent fields are necessary: RPM 01/02,
        // plus battery 08 when the caller asks for it.
        const std::size_t minimum=battery?9u:3u;
        if(size<prefix+minimum||size>prefix+255||bytes[prefix]!=size-prefix)continue;
        const auto *frame=bytes+prefix;
        *rpm=static_cast<std::uint16_t>((unsigned(frame[1])<<8)|frame[2]);
        if(battery)*battery=frame[8];
        return true;
    }
    return false;
}
}
