#pragma once
#include <cstdint>
#include <vector>
namespace MemsPartial {
enum class Lamp { Unknown, Off, On };
inline Lamp lamp(const std::vector<std::uint8_t>& packet,unsigned index,unsigned threshold,bool inverse=false){
    if(packet.empty()||packet[0]!=packet.size()||index>=packet.size())return Lamp::Unknown;
    return ((packet[index]>=threshold)!=inverse)?Lamp::On:Lamp::Off;
}
inline Lamp zeroLamp(const std::vector<std::uint8_t>& packet,unsigned index){
    return lamp(packet,index,1,true);
}
}
