#pragma once
#include <string>
#include <cstdint>
#include "mems16na_session_evidence.h"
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
// 010 has the same injection row and XF3 scaling, but other fields differ.
inline bool injectionConversionProfile(const Mems16Na::SessionEvidence &s){
    return injectionProfile(s)||s.fieldCompatible010();
}
inline Mems16Na::Frame frame80(const Mems16Na::SessionEvidence &s) {
    if(s.ready())return s.frame80();
    const auto &b=s.extended80(); return {b.data(),b.size()};
}
inline Mems16Na::Frame frame7d(const Mems16Na::SessionEvidence &s) {
    if(s.ready())return s.frame7d();
    const auto &b=s.extended7d(); return {b.data(),b.size()};
}
inline bool present(Mems16Na::Frame f,unsigned i) {
    return f.bytes && f.size>i && f.bytes[0]==f.size;
}
inline int injectionUs(unsigned raw){return (int(raw)-128)*8;}
inline int idleRpm(unsigned raw){return (int(raw)-128)*25;}
inline bool passiveProfile(const Mems16Na::SessionEvidence &s){return s.identifiedProfile()!=nullptr || equivalent19(s);}
struct Observation {
    bool valid=false, lambdaValid=false, coolantValid=false, lambdaFault=false, lambdaObserved=false, coolantFault=false, coolantObserved=false, closedLoop=false;
    bool coolantFaultQualified=false, lambdaStateQualified=false;
    unsigned mv=0, crossings=0, coolantRaw=0, low=0, high=0;
    int side=0;
    void reset(){*this=Observation();}
    void sample(const Mems16Na::SessionEvidence &s) {
        auto a=frame80(s), b=frame7d(s);
        if(!present(a,3)||Mems16Na::word(a,1)==0){reset();return;}
        coolantFaultQualified=s.coolantFaultMappingQualified()&&present(a,13);
        lambdaStateQualified=passiveProfile(s)&&present(b,10);
        const unsigned t=a.bytes[3];
        const bool first=!coolantValid;
        coolantValid=t>0&&t<250;
        if(coolantValid){
            coolantRaw=t;
            coolantFault=coolantFaultQualified&&(a.bytes[13]&1)!=0;
            if(first||coolantFault){low=high=t;coolantObserved=false;}
            else {if(t<low)low=t;if(t>high)high=t;coolantObserved=high-low>=3;}
        } else {coolantFault=false;coolantObserved=false;low=high=0;}
        lambdaStateQualified=lambdaStateQualified&&b.bytes[9]<=1&&(s.identifiedProfile()||b.bytes[10]<=1);
        lambdaValid=present(b,6);
        valid=coolantValid&&lambdaValid;
        if(!lambdaValid){mv=0;crossings=0;side=0;lambdaObserved=false;lambdaFault=false;closedLoop=false;return;}
        mv=unsigned(b.bytes[6])*5;
        closedLoop=lambdaStateQualified&&b.bytes[10]!=0;
        lambdaFault=lambdaStateQualified&&b.bytes[9]==0;
        // Count actual voltage transitions for every received ordinary sample.
        // Qualification controls only the diagnostic conclusion, not observation.
        if(lambdaStateQualified&&(lambdaFault||!closedLoop)){crossings=0;side=0;lambdaObserved=false;return;}
        // Deliberately conservative observation bands, not a Rover pass/fail spec.
        const int next=mv<=300?-1:mv>=600?1:0;
        if(next){if(side&&side!=next&&crossings<1000000)++crossings;side=next;}
        lambdaObserved=crossings>=2;
    }
};
}
