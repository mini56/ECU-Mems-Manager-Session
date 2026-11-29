#pragma once
#include <cstdint>
#include <vector>
#include "mems16na_session_evidence.h"
namespace MemsPartial {
enum class Lamp { Unknown, Off, On };
// Only an actual complete fault reply can establish the absence of faults.
inline Lamp structuredFaultLamp(bool received,bool complete,bool hasFaults){
    if(!received)return Lamp::Unknown;
    if(hasFaults)return Lamp::On;
    return complete?Lamp::Off:Lamp::Unknown;
}
inline Lamp lamp(const std::vector<std::uint8_t>& packet,unsigned index,unsigned threshold,bool inverse=false){
    if(packet.empty()||packet[0]!=packet.size()||index>=packet.size())return Lamp::Unknown;
    return ((packet[index]>=threshold)!=inverse)?Lamp::On:Lamp::Off;
}
inline Lamp zeroLamp(const std::vector<std::uint8_t>& packet,unsigned index){
    return lamp(packet,index,1,true);
}
// Ordinary frame conversions already used by the complete legacy decoder.
// Presence is independent of the numerical value, including a legitimate zero.
inline bool present(const std::vector<std::uint8_t>& p,unsigned i){
    return !p.empty()&&p[0]==p.size()&&i<p.size();
}
inline Lamp lambdaFault(const std::vector<std::uint8_t>& b,bool qualifiedNa){
    if(!present(b,9)||(qualifiedNa&&b[9]>1))return Lamp::Unknown;
    return b[9]==1?Lamp::Off:Lamp::On;
}
inline bool recordedIacMinimum(const std::vector<std::uint8_t>& a,bool qualifiedNa){
    return !qualifiedNa&&present(a,25)&&a[18]==0&&
        (unsigned(a[19])*256u+a[20])>=50&&a[10]==0&&a[25]!=0;
}
inline double ignitionDegrees(unsigned raw){return double(raw)*0.5-24.0;}
// Use the already documented family-specific scale, not a new conversion.
inline double throttleDegrees(unsigned raw,bool qualifiedNa){return raw*(qualifiedNa?0.5:0.6);}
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
    }else if(group==0&&s.coolantFaultMappingQualified()){
        // Preserve the existing field-level proof for the coolant DTC bit.
        // Never promote the other raw bits to confirmed faults.
        out.confirmed=out.raw&1u;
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
