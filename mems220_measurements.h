#pragma once
// Read-only decode of ordinary, coherent 80/7D frames. No serial I/O.
// KBHBG009: XF3 ID 90 00 09; ROM table 3C54/58, 3CFE, 3D02,
// 3D0A/0E/12/16 and 3D1A. KBHBV002: identical code/data except ID/checksum.
 // No extrapolation to other 1.9 variants.
#include "mems219_units.h"
namespace Mems220 {
inline bool profile19(const Mems16Na::SessionEvidence &s){
    return Mems217::equivalent19(s);
}
// The same already documented physical conversions are used by the
// ordinary display, enriched journal, replay and expert observation.
inline void qualifyCommonFields(Mems16Na::Value &hot,Mems16Na::Value &learn,
                                Mems16Na::Value &idle,Mems16Na::Value &count,
                                Mems16Na::Value (&refs)[4]){
    using namespace Mems16Na;
    auto has=[](const Value &v){return v.availability!=Availability::Missing;};
    if(has(hot))hot=available(hot.raw,hot.raw);
    if(has(learn))learn=available(learn.raw,learn.raw*0.1);
    if(has(idle))idle=available(idle.raw,int(idle.raw)-32768);
    if(has(count))count=available(count.raw,count.raw);
    // The documented ROM reads the same RAM word for each of the four
    // references (table 3D0A/0E/12/16). Compare every complete received
    // copy, but do not require bytes that were never transmitted.
    const Value *first=nullptr;
    bool consistent=true;
    for(const auto &v:refs)if(has(v)){
        if(!first)first=&v;
        else if(v.raw!=first->raw)consistent=false;
    }
    if(consistent)for(auto &v:refs)if(has(v))v=available(v.raw,v.raw/256.0);
}
struct Measurements {
    bool profile=false, pair=false;
    Mems16Na::Value hotPosition=Mems16Na::missing(), learnVoltage=Mems16Na::missing(),
        idleCorrection=Mems16Na::missing(), idleError=Mems16Na::missing(),
        throttleReference=Mems16Na::missing(), learnCount=Mems16Na::missing(),
        dn=Mems16Na::missing(), ac=Mems16Na::missing(), ignition80=Mems16Na::missing(),
        ignition7d=Mems16Na::missing(), fanRequest=Mems16Na::missing();
};
inline bool hasReceivedFields(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    return Mems217::present(Mems217::frame80(s),11)||Mems217::present(Mems217::frame7d(s),1)||
        (complete&&!s.partialPair());
}
inline Measurements decode(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    using namespace Mems16Na;
    Measurements m;
    m.profile=profile19(s);
    const auto a=Mems217::frame80(s),b=Mems217::frame7d(s);
    // Retain every available raw field even if the physical mapping is unknown.
    auto raw=[](Frame f,unsigned i,bool wide)->Value{
        if(!Mems217::present(f,i)||(wide&&!Mems217::present(f,i+1)))return missing();
        return unverified(wide?word(f,i):f.bytes[i]);
    };
    m.hotPosition=raw(a,16,false);m.learnVoltage=raw(a,17,false);
    m.idleCorrection=raw(b,19,false);m.idleError=raw(b,20,true);
    m.throttleReference=raw(b,23,true);m.learnCount=raw(b,31,false);
    m.dn=raw(a,11,false);m.ac=raw(a,12,false);m.ignition80=raw(a,27,false);
    m.ignition7d=raw(b,1,false);m.fanRequest=raw(b,32,false);
    if(s.partialPair())complete=nullptr;
    if(complete){
        // Use the received legacy fields; never synthesize the extra 7D/20
        // byte, which is not part of the complete legacy structure.
        auto retain=[](Value &v,unsigned n){if(v.availability==Availability::Missing)v=unverified(n);};
        retain(m.hotPosition,complete->idle_hot);
        retain(m.learnVoltage,complete->uk2);
        retain(m.idleCorrection,complete->idle_speed_offset);
        retain(m.idleError,unsigned(complete->idle_error2)*256u+complete->uk10);
        retain(m.throttleReference,unsigned(complete->uk11)*256u+complete->uk12);
        retain(m.learnCount,complete->uk1C);
        retain(m.dn,complete->uk1);
        retain(m.ac,complete->park_neutral_switch);
        retain(m.ignition80,complete->uk5);
        retain(m.ignition7d,complete->ignition_switch);
    }
    // The signed idle adjustment uses the same legacy scale on ordinary
    // frames; it is independent of the two-ROM equivalence catalogue.
    if(m.idleCorrection.availability!=Availability::Missing)
        m.idleCorrection=ordinaryIdleSigned(m.idleCorrection.raw);
    // Qualify the remaining profile-specific fields only with their evidence.
    if(!m.profile)return m;
    m.pair=Mems217::present(a,27)&&Mems217::present(b,32);
    auto has=[](const Value &v){return v.availability!=Availability::Missing;};
    Value refs[]={m.throttleReference,raw(b,25,true),raw(b,27,true),raw(b,29,true)};
    if(complete){
        const unsigned fallback[]={unsigned(complete->uk13)*256u+complete->uk14,
            unsigned(complete->uk15)*256u+complete->uk16,unsigned(complete->uk1A)*256u+complete->uk1B};
        for(unsigned i=1;i<4;++i)if(!has(refs[i]))refs[i]=unverified(fallback[i-1]);
    }
    qualifyCommonFields(m.hotPosition,m.learnVoltage,m.idleError,m.learnCount,refs);
    m.throttleReference=refs[0];
    // V1.43 ch137: internal bit states, not physical switch polarity.
    const unsigned dn=m.dn.raw,ac=m.ac.raw,i80=m.ignition80.raw,i7=m.ignition7d.raw,fan=m.fanRequest.raw;
    if(has(m.dn)&&(dn==0||dn==128))m.dn=available(dn,dn!=0);
    if(has(m.ac)&&ac<=1)m.ac=available(ac,ac==0);
    if(has(m.ignition80)&&has(m.ignition7d)&&((i80==1&&i7==0)||(i80==0&&i7==64))){
        m.ignition80=available(i80,i7!=0);
        m.ignition7d=available(i7,i7!=0);
    }
    if(has(m.fanRequest)&&(fan==0||fan==8))m.fanRequest=available(fan,fan!=0);
    return m;
}
}
