#pragma once
// Read-only decode of ordinary, coherent 80/7D frames. No serial I/O.
// Ordinary MEMS 1.9 wire fields: no identity/catalogue prerequisite.
// ROM/XF3 examples include KBHBG009, KLH4V010, TBP7F015, TAH7G018;
// some variants use four independent learned reference words.
#include "mems219_units.h"
namespace Mems220 {
inline bool profile19(const Mems16Na::SessionEvidence &s){
    return Mems217::ordinary19(s);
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
    // Four actual words, independently decoded. Repeated-source ROMs are
    // not a reason to reject independent reference words in other variants.
    for(auto &v:refs)if(has(v))v=available(v.raw,v.raw/256.0);
}
// 80/1B is the normalized inverted ignition mask (contact OFF);
// 7D/01 is the direct source mask (contact ON). Each is independent
// when its companion is absent; contradictory pairs retain both bytes.
inline void qualifyIgnition(Mems16Na::Value &off,Mems16Na::Value &on,unsigned sourceMask=0){
    using namespace Mems16Na;
    if(off.availability!=Availability::Missing)
        off=off.raw<=1?available(off.raw,off.raw!=0):unverified(off.raw);
    if(on.availability!=Availability::Missing){
        const unsigned r=on.raw;
        const bool valid=sourceMask?(r==0||r==sourceMask):
            r<=255u&&(r&(r-1u))==0u;
        on=valid?available(r,r!=0):unverified(r);
    }
    if(off.availability==Availability::Available&&on.availability==Availability::Available&&
       bool(off.calculated)==bool(on.calculated)){
        off=unverified(off.raw);on=unverified(on.raw);
    }
}
// Shared electrical mask state. Documentary circuit naming is separate;
// a received one-bit mask can be displayed without knowing the vehicle trim.
inline Mems16Na::Value ordinaryPnInput(Mems16Na::Value v){
    using namespace Mems16Na;
    if(v.availability==Availability::Missing)return v;
    return v.raw<=255u&&(v.raw&(v.raw-1u))==0u?available(v.raw,v.raw!=0):unverified(v.raw);
}
struct Measurements {
    bool profile=false, pair=false;
    Mems16Na::Value hotPosition=Mems16Na::missing(), learnVoltage=Mems16Na::missing(),
        idleCorrection=Mems16Na::missing(), idleError=Mems16Na::missing(),
        throttleReference=Mems16Na::missing(), learnCount=Mems16Na::missing(),
        dn=Mems16Na::missing(), ac=Mems16Na::missing(), ignition80=Mems16Na::missing(),
        ignition7d=Mems16Na::missing(), fanRequest=Mems16Na::missing();
    Mems16Na::Value references[4]={Mems16Na::missing(),Mems16Na::missing(),Mems16Na::missing(),Mems16Na::missing()};
};
inline bool hasReceivedFields(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    return Mems217::present(Mems217::frame80(s),11)||Mems217::present(Mems217::frame7d(s),1)||
        (complete&&!s.incompleteReceipt());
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
    if(s.incompleteReceipt())complete=nullptr;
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
    // Preserve each word even for a shorter/unknown ordinary frame.
    m.pair=Mems217::present(a,27)&&Mems217::present(b,31);
    auto has=[](const Value &v){return v.availability!=Availability::Missing;};
    Value (&refs)[4]=m.references;
    refs[0]=m.throttleReference;refs[1]=raw(b,25,true);refs[2]=raw(b,27,true);refs[3]=raw(b,29,true);
    if(complete){
        const unsigned fallback[]={unsigned(complete->uk13)*256u+complete->uk14,
            unsigned(complete->uk15)*256u+complete->uk16,unsigned(complete->uk1A)*256u+complete->uk1B};
        for(unsigned i=1;i<4;++i)if(!has(refs[i]))refs[i]=unverified(fallback[i-1]);
    }
    // The actual 1.9 protocol establishes the ordinary layout. Older
    // transports retain their historical/variant-specific decoders.
    const auto *naProfile=s.identifiedProfile();
    if(m.profile||naProfile){
        qualifyCommonFields(m.hotPosition,m.learnVoltage,m.idleError,m.learnCount,refs);
        // 80/0B and 7D/01 are masked bits; their masks vary by ROM.
        auto bit=[](unsigned n){return n<=255u&&(n&(n-1u))==0u;};
        const unsigned dn=m.dn.raw,ac=m.ac.raw,fan=m.fanRequest.raw;
        if(has(m.dn)&&bit(dn)){
            if(m.profile)m.dn=ordinaryPnInput(m.dn);
            else if(naProfile->pnSourceMask&&(dn==0||dn==naProfile->pnSourceMask))
                m.dn=available(dn,dn==0);
        }
        if(has(m.ac)&&ac<=1)m.ac=available(ac,ac==0);
        qualifyIgnition(m.ignition80,m.ignition7d,m.profile?0:naProfile->ignitionSourceMask);
        // Keep unknown extension bytes available as raw, regardless of length
        // or D1. Only a documented source gives them a fan-request meaning.
        if(m.profile&&has(m.fanRequest)&&(fan==0||fan==8)&&
           Mems19FieldFacts::fanRequestDocumented(s.firmwareName().c_str()))
            m.fanRequest=available(fan,fan!=0);
    }
    m.throttleReference=refs[0];
    return m;
}
}
