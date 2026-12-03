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
    return !qualifiedNa&&present(a,25)&&(a[1]!=0||a[2]!=0)&&a[18]==0&&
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
    if(group>static_cast<unsigned>(Mems16Na::Group::Indirect7D10))return {};
    const auto &a=s.extended80(), &b=s.extended7d();
    const auto &p=group<2?a:b;
    const unsigned off=group<2?13+group:MemsExtendedDtc::offset(int(group));
    if(p.empty()||p[0]!=p.size()||off>=p.size())return {};
    FaultGroup out{true,p[off],0};
    if(s.readingProfile().documented||group<2){
        const auto r=s.dtc(static_cast<Mems16Na::Group>(group));
        out.confirmed=r.faultBits;
    }else if(group>=2){
        out.confirmed=s.extendedDtc(int(group)).faults;
    }
    return out;
}
// Existing common DTC lamps correspond to these documented circuit bits.
// Other bits must keep their actual meaning, not inherit a default label.
// A complete group byte is sufficient for its own independently known bit.
inline Lamp commonFaultLamp(const Mems16Na::SessionEvidence &s,unsigned group,unsigned bit){
    if(group>1||!bit||(bit&(bit-1u))||bit>128u)return Lamp::Unknown;
    const auto g=static_cast<Mems16Na::Group>(group);
    if(!(Mems16Na::ordinaryFaultMask(g)&bit))return Lamp::Unknown;
    const auto *profile=s.readingProfile().documented;
    if(profile&&!(Mems16Na::definition(profile,g).faultMask&bit))return Lamp::Unknown;
    const auto d=s.dtc(g);
    if(d.availability==Mems16Na::Availability::Missing||d.availability==Mems16Na::Availability::NotUsed)
        return Lamp::Unknown;
    return (d.faultBits&bit)?Lamp::On:Lamp::Off;
}
inline Lamp systemLamp(const Mems16Na::SessionEvidence &s){
    for(unsigned g=0;g<6;++g)if(faultGroup(s,g).confirmed)return Lamp::On;
    return Lamp::Unknown;
}
}
