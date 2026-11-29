#pragma once
#include <cstdint>
#include <vector>
#include "mems16na_session_evidence.h"
namespace MemsPartial {
enum class Lamp { Unknown, Off, On };
inline Lamp lamp(const std::vector<std::uint8_t>& packet,unsigned index,unsigned threshold,bool inverse=false){
    if(packet.empty()||packet[0]!=packet.size()||index>=packet.size())return Lamp::Unknown;
    return ((packet[index]>=threshold)!=inverse)?Lamp::On:Lamp::Off;
}
inline Lamp zeroLamp(const std::vector<std::uint8_t>& packet,unsigned index){
    return lamp(packet,index,1,true);
}
struct FaultGroup {
    bool received=false;
    unsigned raw=0, confirmed=0;
};
inline FaultGroup faultGroup(const Mems16Na::SessionEvidence &s,unsigned group){
    if(!s.partialPair()||group>5)return {};
    const auto &a=s.extended80(), &b=s.extended7d();
    const auto &p=group<2?a:b;
    const unsigned off=group<2?13+group:MemsExtendedDtc::offset(int(group));
    if(p.empty()||p[0]!=p.size()||off>=p.size())return {};
    FaultGroup out{true,p[off],0};
    if(const auto *profile=s.identifiedProfile()){
        const auto r=Mems16Na::decodeDtc(profile,static_cast<Mems16Na::Group>(group),
            {a.data(),a.size()},{b.data(),b.size()});
        if(r.availability==Mems16Na::Availability::Available)out.confirmed=r.faultBits;
    }else if(group>=2){
        out.confirmed=s.extendedDtc(int(group)).faults;
    }
    return out;
}
inline Lamp systemLamp(const Mems16Na::SessionEvidence &s){
    for(unsigned g=0;g<6;++g)if(faultGroup(s,g).confirmed)return Lamp::On;
    return Lamp::Unknown;
}
}
