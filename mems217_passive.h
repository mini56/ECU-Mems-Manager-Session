#pragma once
#include <string>
#include <cstdint>
#include "mems16na_session_evidence.h"
#include "rosco.h"
namespace Mems217 {
// SESSION 234: ROM/XF3 equivalence KBHBG009 / KBHBV002.
// No inference from an identifier alone, nor from a similar firmware name.
inline bool equivalent19(const Mems16Na::SessionEvidence &s) {
    return s.equivalentOrdinary19();
}
inline bool injectionProfile(const Mems16Na::SessionEvidence &s) {
    // NA decoder already establishes the wire mapping; 1.9 only proven wire profiles.
    const auto &id=s.identity();
    // KBHBV001 has a distinct table but its injection mapping is documented.
    const bool v001=s.firmwareName()=="KBHBV001"&&id[0]==0xc2&&id[1]==0&&id[2]==1;
    return s.identifiedProfile() || equivalent19(s) || v001;
}
// Passive protocol decoding must not use the historical ROM equivalence
// catalogue as an authorization list. The live handshake establishes 1.9;
// documentary matches remain useful for older offline captures.
inline bool ordinary19(const Mems16Na::SessionEvidence &s){
    // A real transport observation wins in both directions. The ROM
    // equivalence is only an offline fallback when no transport was recorded.
    return s.ordinaryTransportKnown()?s.ordinary19Transport():equivalent19(s);
}
inline bool injectionConversionProfile(const Mems16Na::SessionEvidence &s){
    return ordinary19(s)||injectionProfile(s)||s.fieldCompatible010();
}
inline bool lambdaConversionProfile(const Mems16Na::SessionEvidence &s){
    // A documented alternate NA transmission is not an override of a
    // negotiated ordinary MEMS 1.9 connection.
    const auto *reading=s.readingProfile().documented;
    return ordinary19(s)||(injectionProfile(s)&&(!reading||!reading->alternateTransmission));
}
inline Mems16Na::Frame frame80(const Mems16Na::SessionEvidence &s) { return s.frame80(); }
inline Mems16Na::Frame frame7d(const Mems16Na::SessionEvidence &s) { return s.frame7d(); }
inline bool present(Mems16Na::Frame f,unsigned i) {
    return f.bytes && f.size>i && f.bytes[0]==f.size;
}
inline int injectionUs(unsigned raw){return (int(raw)-128)*8;}
inline int idleRpm(unsigned raw){return (int(raw)-128)*25;}
// Documentary equivalence only; never use as a prerequisite to observe an
// ordinary binary input or a received voltage.
inline bool passiveProfile(const Mems16Na::SessionEvidence &s){return s.identifiedProfile()!=nullptr || equivalent19(s);}
inline bool ordinaryLoopKnown(const Mems16Na::SessionEvidence &,unsigned raw){
    return Mems16Na::ordinaryClosedLoop(raw).availability==Mems16Na::Availability::Available;
}
// The existing NA observer accepts a single masked bit as well as a
// normalized ordinary 0/1 input. Share that rule with partial-frame consumers.
inline bool ordinaryIdleSwitchKnown(const Mems16Na::SessionEvidence &s,unsigned raw){
    return raw<=1u||((s.identifiedProfile()||ordinary19(s))&&raw<=255u&&(raw&(raw-1u))==0);
}
struct Observation {
    bool valid=false, lambdaValid=false, coolantValid=false, lambdaFault=false, lambdaObserved=false, coolantFault=false, coolantObserved=false, closedLoop=false;
    bool coolantFaultQualified=false, lambdaStateQualified=false;
    unsigned mv=0, crossings=0, coolantRaw=0, low=0, high=0;
    int side=0;
    void reset(){*this=Observation();}
    void sample(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr) {
        const auto a=frame80(s),b=frame7d(s);
        // The successful ordinary read already contains these octets.
        // Never use a padded legacy sample for a short frame.
        if(s.incompleteReceipt())complete=nullptr;
        const bool rpmPresent=present(a,2)||complete;
        const unsigned rpm=present(a,2)?Mems16Na::word(a,1):complete?complete->engine_rpm:0;
        // Running RPM is required for a dynamic warming/crossing test,
        // not to retain an independently received fault status.
        const bool running=rpmPresent&&rpm>0;
        if(!running)reset();
        const bool temperaturePresent=present(a,3)||complete;
        coolantFaultQualified=present(a,13)||complete;
        const unsigned fault0=present(a,13)?a.bytes[13]:complete?complete->dtc0:0;
        const bool haveLambdaStatus=present(b,9)||complete;
        const bool haveLoop=present(b,10)||complete;
        const unsigned lambdaStatus=present(b,9)?b.bytes[9]:complete?complete->lambda_sensor_status:0;
        const unsigned loop=present(b,10)?b.bytes[10]:complete?complete->closed_loop:0;
        // Fault status and closed-loop state are independent received fields.
        // Missing loop state must not hide a positively received lambda fault.
        const bool lambdaStatusKnown=haveLambdaStatus&&lambdaStatus<=1;
        const bool loopKnown=haveLoop&&ordinaryLoopKnown(s,loop);
        lambdaFault=lambdaStatusKnown&&lambdaStatus==0;
        coolantFault=coolantFaultQualified&&(fault0&1)!=0;
        if(!running)return; // no dynamic conclusion while stopped or RPM absent
        lambdaStateQualified=lambdaStatusKnown&&loopKnown;
        const unsigned t=present(a,3)?a.bytes[3]:complete?complete->coolant_temp:0;
        const bool first=!coolantValid;
        coolantValid=temperaturePresent&&t>0&&t<250;
        if(coolantValid){
            coolantRaw=t;
            if(first||coolantFault){low=high=t;coolantObserved=false;}
            else {if(t<low)low=t;if(t>high)high=t;coolantObserved=high-low>=3;}
        } else {coolantObserved=false;low=high=0;}
        lambdaValid=present(b,6)||complete;
        valid=coolantValid&&lambdaValid;
        if(!lambdaValid){mv=0;crossings=0;side=0;lambdaObserved=false;closedLoop=false;return;}
        mv=unsigned(present(b,6)?b.bytes[6]:complete->lambda_voltage)*5;
        closedLoop=loopKnown&&loop!=0;
        // Count actual voltage transitions for every received ordinary sample.
        // Qualification controls only the diagnostic conclusion, not observation.
        if(lambdaFault||(lambdaStateQualified&&!closedLoop)){crossings=0;side=0;lambdaObserved=false;return;}
        // Deliberately conservative observation bands, not a Rover pass/fail spec.
        const int next=mv<=300?-1:mv>=600?1:0;
        if(next){if(side&&side!=next&&crossings<1000000)++crossings;side=next;}
        lambdaObserved=crossings>=2;
    }
};
}
