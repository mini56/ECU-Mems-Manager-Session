#pragma once
// Manager-only interpretation of validated MEMS 1.6 NA frames.
// No I/O, DLL calls, ECU commands, Qt or translated strings.
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Mems16Na {
enum class Circuit {
    None, CoolantSensor, IntakeSensor, FuelTemperatureSensor, FuelPump,
    PtcHeater, AirConditioning, CoolingFans, AuxiliaryPtc, Canister,
    MapSensor, ThrottlePot, LambdaHeater, EngineSync, ThrottleSwitch,
    UnidentifiedFault, UnidentifiedIndicator
};
struct Profile {
    const char *firmware;
    std::uint32_t petaId; // three bytes, never a universal unique ID
    bool fuelTemperature;
    bool repeatedThrottleReference;
    std::uint8_t dtc0Mask;
    std::uint8_t pnSourceMask;
    std::uint8_t ignitionSourceMask;
    Circuit dtc1Bit04;
    Circuit dtc1Bit08;
    bool alternateTransmission;
    Circuit dtc2Bit04;
};
inline const Profile *catalog(std::size_t &size) {
    static const Profile rows[] = {
#include "mems16na_profiles.inc"
    };
    size = sizeof(rows) / sizeof(rows[0]);
    return rows;
}
inline const Profile *byFirmware(const char *name) {
    if (!name || !*name) return nullptr;
    std::size_t n = 0;
    const Profile *rows = catalog(n);
    for (std::size_t i=0;i<n;++i)
        if (std::strcmp(rows[i].firmware,name)==0) return rows+i;
    return nullptr;
}
inline std::size_t candidateCount(std::uint32_t id) {
    std::size_t n=0, count=0;
    const Profile *rows=catalog(n);
    for (std::size_t i=0;i<n;++i) if (rows[i].petaId==id) ++count;
    return count;
}
// Caller must independently establish NA and supply the full firmware name.
// A three-byte identifier (even unique in this catalog) is insufficient.
// When a PETA identifier is available, disagreement invalidates selection.
inline const Profile *select(bool confirmedNa, const char *name,
                             bool hasPetaId=false, std::uint32_t id=0) {
    if (!confirmedNa) return nullptr;
    const Profile *p=byFirmware(name);
    return p && (!hasPetaId || p->petaId==id) ? p : nullptr;
}
// Reading is never authorized by catalogue membership. A generic reading
// profile has no specialised mapping; it retains all present raw fields and
// the shared conversions, without masquerading as a documented NA firmware.
struct ReadingProfile {
    const Profile *documented;
    bool generic() const { return documented==nullptr; }
};
inline ReadingProfile selectReadingProfile(bool confirmedNa,const char *name,
                                           bool hasPetaId=false,std::uint32_t id=0) {
    return {select(confirmedNa,name,hasPetaId,id)};
}
struct Frame {
    const std::uint8_t *bytes;
    std::size_t size;
};
inline bool valid(Frame f, std::size_t expected) {
    return f.bytes && f.size==expected && f.bytes[0]==expected;
}
inline unsigned word(Frame f, unsigned offset) {
    return (unsigned(f.bytes[offset])<<8) | unsigned(f.bytes[offset+1]);
}
enum class Availability { Missing, Available, NotUsed, Unverified };
struct Value {
    Availability availability;
    unsigned raw;
    double calculated;
};
inline Value missing() { return {Availability::Missing,0,0}; }
inline Value available(unsigned r,double v) { return {Availability::Available,r,v}; }
inline Value unverified(unsigned r) { return {Availability::Unverified,r,0}; }
// These two scales are also used by the ordinary legacy decoder and do
// not depend on the NA catalogue, D0/D1 identity, or total frame length.
inline Value ordinaryLambdaMv(unsigned r) { return r<=255?available(r,r*5.0):missing(); }
inline Value ordinaryIdleSigned(unsigned r) { return r<=255?available(r,(int(r)-128)*25.0):missing(); }
inline Value constantFF(unsigned r) {
    return {r==255 ? Availability::NotUsed : Availability::Unverified,r,0};
}
// No numeric/boolean display for Missing, NotUsed or Unverified.
struct Measurements {
    Value ambient, fuel, pn, ac, idleAmplitude, idleSigned, idleHot, learnVoltage,
          throttleVoltage, ignitionOff, injectionTime, idleBase, idleError,
          throttleReference[4], learnCount, throttleAngle;
    Value lambdaMv, lambdaFault, closedLoop;
    bool signedIdleConsistent;
};
inline Measurements decode(const Profile *p, Frame a, Frame b) {
    Measurements m{};
    // Raw evidence is independent of a decoder profile. Never drop an
    // octet solely because the ECU identity is not in the catalogue.
    auto present=[](Frame f,unsigned i){return f.bytes&&f.size>i&&f.bytes[0]==f.size;};
    auto byte=[&](Frame f,unsigned i){return present(f,i)?unverified(f.bytes[i]):missing();};
    auto wide=[&](Frame f,unsigned i){return present(f,i+1)?unverified(word(f,i)):missing();};
    m.ambient=byte(a,4);m.fuel=byte(a,6);
    m.pn=byte(a,11);m.ac=byte(a,12);m.idleAmplitude=byte(a,15);
    m.idleHot=byte(a,16);m.learnVoltage=byte(a,17);
    m.throttleVoltage=byte(a,9);m.ignitionOff=byte(a,27);
    m.injectionTime=byte(b,11);m.idleBase=byte(b,15);m.idleError=wide(b,20);
    for(unsigned i=0;i<4;++i)m.throttleReference[i]=wide(b,23+2*i);
    m.learnCount=byte(b,31);m.throttleAngle=byte(b,2);
    m.idleSigned=present(b,19)?ordinaryIdleSigned(b.bytes[19]):missing();
    m.lambdaMv=present(b,6)?ordinaryLambdaMv(b.bytes[6]):missing();
    m.lambdaFault=byte(b,9);m.closedLoop=byte(b,10);
    if (!p) return m;
    // Apply the documented mapping to present fields, not total packet size.
    if (present(a,0)) {
        const auto r=a.bytes;
        if(present(a,4))m.ambient=constantFF(r[4]);
        // Existing temperature conversion maintained for confirmed FRT.
        if(present(a,6))m.fuel=p->fuelTemperature ? available(r[6],int(r[6])-55) : constantFF(r[6]);
        // 80/0B retains the profile-specific source bit; 80/0C and 80/1B are normalized inverted bits.
        if(present(a,11))m.pn=p->pnSourceMask && (r[11]==0 || r[11]==p->pnSourceMask)
            ? available(r[11],r[11]==0) : unverified(r[11]);
        if(present(a,12))m.ac=r[12]<=1
            ? available(r[12],r[12]==0) : unverified(r[12]);
        if(present(a,15))m.idleAmplitude=available(r[15],r[15]*6.25);
        if(present(a,16))m.idleHot=available(r[16],r[16]);
        if(present(a,17))m.learnVoltage=available(r[17],r[17]*0.1);
        if(present(a,9))m.throttleVoltage=available(r[9],r[9]*5.0/255.0);
        if(present(a,27))m.ignitionOff=r[27]<=1
            ? available(r[27],r[27]) : unverified(r[27]);
    }
    if (present(b,0)) {
        const auto r=b.bytes;
        if(present(b,2))m.throttleAngle=available(r[2],r[2]*0.5);
        if(present(b,11))m.injectionTime=available(r[11],(int(r[11])-128)*8);
        if(present(b,15))m.idleBase=available(r[15],r[15]);
        if(present(b,21)) {
            const unsigned err=word(b,20);
            m.idleError=available(err,int(err)-32768);
        }
        for (unsigned i=0;i<4;++i) {
            if(!present(b,24+2*i))continue;
            const unsigned w=word(b,23+2*i);
            m.throttleReference[i]=available(w,w/256.0);
        }
        if(present(b,31))m.learnCount=available(r[31],r[31]);
        if(present(b,9))m.lambdaFault=r[9]<=1 ? available(r[9],r[9]==0) : unverified(r[9]);
        if(present(b,10))m.closedLoop=available(r[10],r[10]!=0);
    }
    // Caller must also establish temporal coherence before displaying the
    // signed correction as a combined 80/0F and 7D/13 interpretation.
    if (m.idleAmplitude.availability==Availability::Available && m.idleSigned.availability==Availability::Available) {
        const double s=m.idleSigned.calculated;
        m.signedIdleConsistent=m.idleAmplitude.calculated==(s<0 ? -s : s);
    }
    return m;
}
// The signed octet is an independently decoded measurement. Coherence with
// the amplitude is a separate observation, not a condition for retaining it.
inline Value qualifiedIdleSigned(const Measurements &m) { return m.idleSigned; }
enum class Group { Dtc0, Dtc1, Dtc2, Dtc3, Dtc4, Dtc5, Indirect7D10 };
struct DtcDefinition {
    std::uint8_t faultMask, stateMask;
    bool constant;
};
inline DtcDefinition definition(const Profile *p, Group g) {
    if (!p) return {0,0,false};
    switch(g) {
    case Group::Dtc0: return {p->dtc0Mask,0,false};
    case Group::Dtc1: return {0xBE,0,false};
    case Group::Dtc2: return {0x14,0x40,false};
    default: return {0,0,true};
    }
}
// Common ordinary-frame masks from the historical reader and shared 1.x reference.
// A positive common bit is usable without a catalogue; the other bits remain raw.
inline unsigned ordinaryFaultMask(Group g) {
    return g==Group::Dtc0?0x03u:g==Group::Dtc1?0xA2u:0u;
}
inline Circuit circuit(const Profile *p, Group g, unsigned mask) {
    if (!p && !(ordinaryFaultMask(g)&mask)) return Circuit::UnidentifiedIndicator;
    switch(g) {
    case Group::Dtc0:
        if(mask==1) return Circuit::CoolantSensor;
        if(mask==2) return Circuit::IntakeSensor;
        if(mask==0x20 && p && p->fuelTemperature) return Circuit::FuelTemperatureSensor;
        break;
    case Group::Dtc1:
        switch(mask) {
        case 2: return Circuit::FuelPump;
        case 4: return p?p->dtc1Bit04:Circuit::UnidentifiedIndicator;
        case 8: return p?p->dtc1Bit08:Circuit::UnidentifiedIndicator;
        case 0x10: return Circuit::Canister;
        case 0x20: return Circuit::MapSensor;
        case 0x80: return Circuit::ThrottlePot;
        default: break;
        }
        break;
    case Group::Dtc2:
        if(mask==4) return p?p->dtc2Bit04:Circuit::UnidentifiedIndicator;
        if(mask==0x10) return Circuit::EngineSync;
        if(mask==0x40) return Circuit::ThrottleSwitch;
        break;
    default: break;
    }
    return Circuit::UnidentifiedIndicator;
}
struct DtcResult {
    Availability availability;
    std::uint8_t raw, faultBits, stateBits, unknownBits;
    bool noFault() const {
        return availability==Availability::Available && !faultBits && !unknownBits;
    }
};
// Interpret an actual received DTC octet independently of its container.
inline DtcResult decodeDtcByte(const Profile *p,Group g,std::uint8_t r) {
    if(static_cast<unsigned>(g)>static_cast<unsigned>(Group::Indirect7D10))
        return {Availability::Missing,0,0,0,0};
    if(!p){
        const unsigned common=ordinaryFaultMask(g);
        return {Availability::Unverified,r,static_cast<std::uint8_t>(r&common),0,
            static_cast<std::uint8_t>(r&~common)};
    }
    const auto d=definition(p,g);
    if (d.constant) return {r==255?Availability::NotUsed:Availability::Unverified,
        r,0,0,static_cast<std::uint8_t>(r==255?0:r)};
    return {Availability::Available,r,
        static_cast<std::uint8_t>(r&d.faultMask),
        static_cast<std::uint8_t>(r&d.stateMask),
        static_cast<std::uint8_t>(r&~(d.faultMask|d.stateMask))};
}
inline DtcResult decodeDtc(const Profile *p,Group g,Frame a,Frame b) {
    Frame f=b;
    unsigned offset=0;
    switch(g) {
    case Group::Dtc0: f=a; offset=13; break;
    case Group::Dtc1: f=a; offset=14; break;
    case Group::Dtc2: offset=5; break;
    case Group::Dtc3: offset=14; break;
    case Group::Dtc4: offset=17; break;
    case Group::Dtc5: offset=22; break;
    case Group::Indirect7D10: offset=16; break;
    default: return {Availability::Missing,0,0,0,0};
    }
    if(!f.bytes||f.size<=offset||f.bytes[0]!=f.size)
        return {Availability::Missing,0,0,0,0};
    const std::uint8_t r=f.bytes[offset];
    return decodeDtcByte(p,g,r);
}
} // namespace Mems16Na
