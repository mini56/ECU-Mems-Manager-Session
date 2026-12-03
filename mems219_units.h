#pragma once
#include "mems218_tests.h"
namespace Mems219 {
inline double celsiusToFahrenheit(double c){return c*1.8+32.0;}
inline double deltaFahrenheit(double c){return c*1.8;}
inline int temperatureC(unsigned raw){return int(raw)-55;}
inline double batteryV(unsigned raw){return raw/10.0;}
inline unsigned lambdaMv(unsigned raw){return raw*5u;}
inline double coilMs(unsigned raw){return raw*0.002;}
inline double ignitionAdjustmentDeg(unsigned raw){return (int(raw)-48)*0.5;}
// MEMS 1.9, 80/15 descriptor 80 12: floor(abs(RAM-128)*204/256).
// XF3 ign_offs_rosco = 64 - 0.5*RAM degrees. The wire loses sign and
// quantizes magnitude: return the exact possible half-degree interval,
// not a falsely precise signed value. Keep other transports/raw encodings.
struct IgnitionOffsetMagnitude {
    Mems16Na::Availability availability;
    unsigned raw, minHalfDegrees, maxHalfDegrees;
};
inline IgnitionOffsetMagnitude ignitionMagnitudeFromRaw19(unsigned raw){
    using Mems16Na::Availability;
    if(raw>102)return {Availability::Unverified,raw,0,0};
    const unsigned low=(raw*256u+203u)/204u;
    const unsigned high=((raw+1u)*256u+203u)/204u-1u;
    return {Availability::Available,raw,low,high>128u?128u:high};
}
inline IgnitionOffsetMagnitude ignitionOffsetMagnitude(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    using Mems16Na::Availability;
    const auto a=Mems217::frame80(s);
    const bool present=Mems217::present(a,0x15);
    if(!present&&(!complete||s.incompleteReceipt()))return {Availability::Missing,0,0,0};
    const unsigned raw=present?a.bytes[0x15]:complete->ignition_advance_offset;
    return Mems217::ordinary19(s)?ignitionMagnitudeFromRaw19(raw):IgnitionOffsetMagnitude{Availability::Unverified,raw,0,0};
}
// A received constant is only classified as unused with ROM evidence.
// Unknown variants and contradictory nonzero receipts remain available as raw.
inline Mems16Na::Value ordinary80x1A(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    using namespace Mems16Na;
    const auto a=Mems217::frame80(s);
    const bool present=Mems217::present(a,0x1a);
    if(!present&&(!complete||s.incompleteReceipt()))return missing();
    const unsigned raw=present?a.bytes[0x1a]:complete->uk4;
    return raw==0&&Mems19FieldFacts::constantZero(s.firmwareName().c_str(),0x80,0x1a)
        ?Value{Availability::NotUsed,raw,0}:unverified(raw);
}
// 80/0F descriptor 88 10: low octet of 4*abs(RAM-128).
// 7D/13 transmits that RAM byte unchanged, with 25 RPM per count.
inline Mems16Na::Value ordinaryIdleAmplitude(unsigned raw,const Mems16Na::Value &signedReading){
    using namespace Mems16Na;
    if(raw>255)return missing();
    if(signedReading.availability==Availability::Available&&signedReading.raw<=255){
        const int n=int(signedReading.raw)-128;
        const unsigned magnitude=unsigned(n<0?-n:n);
        if((magnitude*4u&255u)==raw)return available(raw,magnitude*25.0);
    }
    // With no matching companion, the byte alone cannot exclude wraparound.
    return unverified(raw);
}
// 7D/12 descriptor 04 14: negative product, coefficient BF/256,
// additive offset -113. Invert the exact wire quantizer, not a linear guess.
struct IgnitionAdjustmentRange {
    Mems16Na::Availability availability;
    unsigned raw;
    int minHalfDegrees,maxHalfDegrees;
};
inline unsigned ignitionAdjustmentWire19(unsigned ram){
    return unsigned(-int(ram*191u/256u)-113)&255u;
}
// Shared inversion for live data, CSV recording and replay from raw fields.
inline IgnitionAdjustmentRange ignitionAdjustmentFromRaw19(unsigned raw,const IgnitionOffsetMagnitude &magnitude){
    using Mems16Na::Availability;
    if(raw>255)return {Availability::Missing,0,0,0};
    int low=129,high=-129;
    for(unsigned ram=0;ram<=255;++ram){
        if(ignitionAdjustmentWire19(ram)!=raw)continue;
        const int n=128-int(ram);
        const unsigned absn=unsigned(n<0?-n:n);
        if(magnitude.availability==Availability::Available&&
           (absn<magnitude.minHalfDegrees||absn>magnitude.maxHalfDegrees))continue;
        if(n<low)low=n;
        if(n>high)high=n;
    }
    if(low>high)return {Availability::Unverified,raw,0,0};
    return {Availability::Available,raw,low,high};
}
inline IgnitionAdjustmentRange ordinaryIgnitionAdjustment(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    using Mems16Na::Availability;
    const auto b=Mems217::frame7d(s);
    const bool present=Mems217::present(b,18);
    if(!present&&(!complete||s.incompleteReceipt()))return {Availability::Missing,0,0,0};
    const unsigned raw=present?b.bytes[18]:complete->ignition_advance2;
    if(!Mems217::ordinary19(s)){
        const int n=int(raw)-48;
        return {Availability::Available,raw,n,n};
    }
    return ignitionAdjustmentFromRaw19(raw,ignitionOffsetMagnitude(s,complete));
}
inline double legacyThrottleDeg(unsigned raw){return raw*0.6;}
inline double ordinaryThrottleDeg(const Mems16Na::SessionEvidence &s,unsigned raw){
    return raw*((s.identifiedProfile()||Mems217::ordinary19(s))?0.5:0.6);
}
inline double throttleVoltage(unsigned raw,bool na){return na?raw*5.0/255.0:raw*0.02;}
inline double throttleVoltagePercent(unsigned raw,bool na){const double v=throttleVoltage(raw,na);return v>=5.0?100.0:v*20.0;}
inline bool temperatureAvailable(unsigned raw){return raw>0&&raw<250;}
// Retain the actual byte separately; a placeholder or an out-of-range
// reading must never become a fabricated physical temperature.
inline Mems16Na::Value optionalTemperature(const Mems16Na::SessionEvidence &s,unsigned raw,unsigned offset){
    using namespace Mems16Na;
    if(raw>255)return missing();
    if(Mems19FieldFacts::constantFF(s.firmwareName().c_str(),0x80,offset))
        return raw==255?constantFF(raw):unverified(raw);
    return temperatureAvailable(raw)?available(raw,temperatureC(raw)):unverified(raw);
}
inline bool lambdaQualified(const Mems16Na::SessionEvidence &s){
    return Mems217::lambdaConversionProfile(s)&&Mems217::present(Mems217::frame7d(s),12);
}
inline bool injectionAvailable(const Mems16Na::SessionEvidence &s){
    return Mems217::injectionConversionProfile(s)&&Mems217::present(Mems217::frame7d(s),11);
}
// Historic offsets are information only: do not use as physical units or diagnostic thresholds.
enum class CorrectionKind { Missing, Unqualified, Historical, Qualified };
struct CorrectionReading {
    CorrectionKind kind;
    int value;
};
inline CorrectionReading correctionReading(const Mems16Na::SessionEvidence &s,bool lambda,int received=-1){
    auto b=Mems217::frame7d(s);
    const unsigned offset=lambda?12u:11u;
    if(!Mems217::present(b,offset)){
        const auto &packet=s.extended7d();
        b={packet.data(),packet.size()};
        if(!Mems217::present(b,offset)&&
           (received<0||received>255||s.incompleteReceipt()))
            return {CorrectionKind::Missing,0};
    }
    const unsigned raw=Mems217::present(b,offset)?b.bytes[offset]:unsigned(received);
    const auto *reading=s.readingProfile().documented;
    if(lambda&&!Mems217::ordinary19(s)&&reading&&reading->alternateTransmission)
        return {CorrectionKind::Unqualified,int(raw)};
    // The existing conversion applies to the received octet, regardless
    // of whether the optional wire trace is available.
    if(lambda?Mems217::lambdaConversionProfile(s):Mems217::injectionConversionProfile(s))
        return {CorrectionKind::Qualified,lambda?int(raw)-100:Mems217::injectionUs(raw)};
    return {CorrectionKind::Historical,int(raw)-(lambda?100:128)};
}
inline bool correctionDisplayable(const CorrectionReading &r){
    return r.kind!=CorrectionKind::Missing;
}
// Offline test plan only: no serial transport or physical qualification.
enum class GaugeIntent { Minimum, Maximum, Stop, MotorStarted, LostLink };
enum class GaugePhase { Idle, Forcing, RestorePending, ReturnUnconfirmed };
struct GaugeSimulation {
    GaugePhase phase=GaugePhase::Idle;
    int request(GaugeIntent action,bool qualifiedStationary){
        if(action==GaugeIntent::LostLink){
            if(phase!=GaugePhase::Idle)phase=GaugePhase::ReturnUnconfirmed;
            return -1;
        }
        if(action==GaugeIntent::Stop||action==GaugeIntent::MotorStarted){
            if(phase!=GaugePhase::Forcing)return -1;
            phase=GaugePhase::RestorePending;return 0xf4;
        }
        if(!qualifiedStationary||phase!=GaugePhase::Idle)return -1;
        phase=GaugePhase::Forcing;
        return action==GaugeIntent::Minimum?0x00:0x10;
    }
    void restorationObserved(bool physicalReturn){
        if(phase==GaugePhase::RestorePending)
            phase=physicalReturn?GaugePhase::Idle:GaugePhase::ReturnUnconfirmed;
    }
};
}
