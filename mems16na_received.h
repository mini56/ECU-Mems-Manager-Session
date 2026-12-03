#pragma once
// Merge fields of a complete, current DLL sample without inventing a raw packet.
// The raw member layout follows mems_raw_decode.h. No serial I/O.
#include "mems16na_session_evidence.h"
#include "rosco.h"
#include "mems220_measurements.h"
namespace Mems16Na {
// Do not lose a documented ordinary conversion merely because it was
// implemented in the later 1.9 decoder rather than in the NA catalogue.
// Fields with different meanings (DN/P-N, ignition polarity) remain raw.
inline Measurements qualifyReceivedMeasurements(const SessionEvidence &s,Measurements m) {
    // A negotiated 1.9 transport takes precedence over a coincidentally
    // matching catalogue identity. A genuine NA session keeps its scales.
    const bool ordinary=Mems220::profile19(s);
    m=qualifyMeasurements(ordinary?nullptr:s.identifiedProfile(),m);
    if(!ordinary&&s.identifiedProfile())return m;
    auto has=[](const Value &v){return v.availability!=Availability::Missing;};
    if(has(m.injectionTime)&&Mems217::injectionConversionProfile(s))
        m.injectionTime=available(m.injectionTime.raw,Mems217::injectionUs(m.injectionTime.raw));
    // These are already established ordinary legacy measurements: the
    // historic ROSCO display and CSV use 20 mV/count and the received base
    // position directly. Expose the same decoded fields in the shared
    // evidence path even without a D1 profile. Unattributed offline
    // captures retain their prior conservative interpretation.
    if(ordinary||s.ordinaryTransportKnown()){
        if(has(m.idleBase))m.idleBase=available(m.idleBase.raw,m.idleBase.raw);
        if(has(m.throttleVoltage))m.throttleVoltage=available(m.throttleVoltage.raw,Mems219::throttleVoltage(m.throttleVoltage.raw,false));
    }
    if(ordinary){
        if(has(m.idleAmplitude)){
            m.idleAmplitude=Mems219::ordinaryIdleAmplitude(m.idleAmplitude.raw,m.idleSigned);
            m.signedIdleConsistent=m.idleAmplitude.availability==Availability::Available;
        }
        Mems220::qualifyCommonFields(m.idleHot,m.learnVoltage,m.idleError,m.learnCount,m.throttleReference);
        if(has(m.ac)&&m.ac.raw<=1)m.ac=available(m.ac.raw,m.ac.raw==0);
        // MEMS 1.9 wire mask is the inverse of the internal D/N flag on
        // the proven port layout: a set mask means P/N, not D/N.
        // The electrical state is always decoded separately by
        // ordinaryPnInput. The historical pn_active field denotes the
        // physical P/N interpretation, which must not be invented.
        if(has(m.pn)){
            const auto state=Mems220::ordinaryPnInput(m.pn);
            m.pn=Mems19FieldFacts::pnAcPolarityKnown(s.firmwareName().c_str())?state:unverified(state.raw);
        }
        if(has(m.ignitionOff)&&m.ignitionOff.raw<=1)m.ignitionOff=available(m.ignitionOff.raw,m.ignitionOff.raw!=0);
    }
    // Optional constant fields are a documentary fact, not a permission.
    // A different received value remains raw rather than being overwritten.
    if(has(m.ambient))m.ambient=Mems219::optionalTemperature(s,m.ambient.raw,4);
    if(has(m.fuel))m.fuel=Mems219::optionalTemperature(s,m.fuel.raw,6);
    // The existing ordinary display uses this same family-specific scale.
    if(has(m.throttleAngle))m.throttleAngle=available(m.throttleAngle.raw,Mems219::ordinaryThrottleDeg(s,m.throttleAngle.raw));
    return m;
}
inline Measurements receivedMeasurements(const SessionEvidence &s,const mems_data *d) {
    auto m=s.measurements();
    if(!d||s.incompleteReceipt()){
        m=qualifyReceivedMeasurements(s,m);
        if(Mems220::profile19(s)||s.identifiedProfile())m.ignitionOff=Mems220::decode(s).ignition80;
        return m;
    }
    auto raw=[](Value &v,unsigned r){if(v.availability==Availability::Missing)v=unverified(r);};
    raw(m.ambient,d->ambient_temp);raw(m.fuel,d->fuel_temp);
    raw(m.pn,d->uk1);raw(m.ac,d->park_neutral_switch);
    raw(m.idleAmplitude,d->idle_set_point);raw(m.idleHot,d->idle_hot);
    raw(m.learnVoltage,d->uk2);raw(m.throttleVoltage,d->throttle_pot);
    raw(m.ignitionOff,d->uk5);raw(m.injectionTime,d->long_term_fuel_trim);
    raw(m.idleBase,d->idle_base_pos);raw(m.idleError,unsigned(d->idle_error2)*256u+d->uk10);
    raw(m.throttleReference[0],unsigned(d->uk11)*256u+d->uk12);
    raw(m.throttleReference[1],unsigned(d->uk13)*256u+d->uk14);
    raw(m.throttleReference[2],unsigned(d->uk15)*256u+d->uk16);
    raw(m.throttleReference[3],unsigned(d->uk1A)*256u+d->uk1B);
    raw(m.learnCount,d->uk1C);raw(m.throttleAngle,d->throttle_angle);
    // A validated complete legacy read already contains these octets.
    // Do not require an optional second capture to restore their ordinary units.
    if(m.idleSigned.availability==Availability::Missing)m.idleSigned=ordinaryIdleSigned(d->idle_speed_offset);
    if(m.lambdaMv.availability==Availability::Missing)m.lambdaMv=ordinaryLambdaMv(d->lambda_voltage);
    raw(m.lambdaFault,d->lambda_sensor_status);raw(m.closedLoop,d->closed_loop);
    m=qualifyReceivedMeasurements(s,m);
    if(Mems220::profile19(s)||s.identifiedProfile())m.ignitionOff=Mems220::decode(s,d).ignition80;
    return m;
}
// Common legacy measurements already decoded by the complete data pages.
// A short receipt uses exactly the fields it contains, never a padded tail.
// Keep raw-only/invalid values separate from established physical units.
struct OrdinaryCommonMeasurements {
    Value airFuelRatio=missing(),lambdaDuty=missing(),canisterDuty=missing(),
        lambdaFrequency=missing(),idleDeviation=missing(),crankSignal=missing(),
        idleContact=missing(),ignitionOn=missing();
};
inline OrdinaryCommonMeasurements ordinaryCommonMeasurements(const SessionEvidence &s,const mems_data *d=nullptr) {
    if(s.incompleteReceipt())d=nullptr;
    const auto a=s.frame80(),b=s.frame7d();
    auto raw=[&](Frame frame,unsigned off,bool wide,unsigned fallback)->Value{
        if(Mems217::present(frame,off)&&(!wide||Mems217::present(frame,off+1)))
            return unverified(wide?word(frame,off):frame.bytes[off]);
        return d?unverified(fallback):missing();
    };
    OrdinaryCommonMeasurements m;
    m.airFuelRatio=raw(b,4,false,d?d->air_fuel_ratio:0);
    m.lambdaFrequency=raw(b,7,false,d?d->lambda_sensor_frequency:0);
    m.lambdaDuty=raw(b,8,false,d?d->lambda_sensor_dutycycle:0);
    m.canisterDuty=raw(b,13,false,d?d->carbon_canister_dutycycle:0);
    m.idleDeviation=raw(a,19,true,d?d->idle_error:0);
    m.crankSignal=raw(a,25,false,d?d->uk3:0);
    m.idleContact=raw(a,10,false,d?d->idle_switch:0);
    m.ignitionOn=raw(b,1,false,d?d->ignition_switch:0);
    auto has=[](const Value &v){return v.availability!=Availability::Missing;};
    if(has(m.airFuelRatio))m.airFuelRatio=available(m.airFuelRatio.raw,m.airFuelRatio.raw/10.0);
    if(has(m.lambdaDuty)&&m.lambdaDuty.raw<=100)m.lambdaDuty=available(m.lambdaDuty.raw,m.lambdaDuty.raw);
    if(has(m.canisterDuty)&&m.canisterDuty.raw<=100)m.canisterDuty=available(m.canisterDuty.raw,m.canisterDuty.raw);
    if(has(m.idleDeviation))m.idleDeviation=available(m.idleDeviation.raw,m.idleDeviation.raw);
    if(has(m.crankSignal))m.crankSignal=available(m.crankSignal.raw,m.crankSignal.raw!=0);
    if(has(m.idleContact)&&Mems217::ordinaryIdleSwitchKnown(s,m.idleContact.raw))
        m.idleContact=available(m.idleContact.raw,m.idleContact.raw==0);
    if(Mems220::profile19(s)||s.identifiedProfile())m.ignitionOn=Mems220::decode(s,d).ignition7d;
    else if(has(m.ignitionOn)&&m.ignitionOn.raw<=1)m.ignitionOn=available(m.ignitionOn.raw,m.ignitionOn.raw!=0);
    return m;
}
inline DtcResult receivedDtc(const SessionEvidence &s,Group g,const mems_data *d) {
    const auto result=s.dtc(g);
    if(result.availability!=Availability::Missing||!d||s.incompleteReceipt())return result;
    const std::uint8_t received[]={d->dtc0,d->dtc1,d->dtc2,d->dtc3,d->dtc4,d->dtc5,d->uk7};
    const auto index=static_cast<unsigned>(g);
    if(index>=sizeof(received)/sizeof(received[0]))return result;
    const auto r=received[index];
    // A successful complete sample contains the actual DTC octet at the
    // documented legacy offset. No supplementary wire trace is needed.
    // Unknown identities still retain the byte without claiming a circuit.
    return s.receivedDtcByte(g,r);
}
// Keep each DTC group's observation independent. No synthetic absent byte,
// shared DTC4/DTC5 gate, or reset on a change of packet length.
struct FaultAlertHistory {
    std::uint64_t known=0,previous=0;
    SessionEvidence identity;
    void reset(){known=previous=0;identity.reset();}
    bool observe(const SessionEvidence &s,const mems_data *complete=nullptr){
        if((s.hasIdentity()&&identity.hasIdentity()&&s.identity()!=identity.identity())||
           (!s.firmwareName().empty()&&!identity.firmwareName().empty()&&s.firmwareName()!=identity.firmwareName()))
            reset();
        if(s.hasIdentity()&&(!identity.hasIdentity()||!s.firmwareName().empty()))identity=s;
        std::uint64_t current=0,received=0;
        for(unsigned group=0;group<6;++group){
            const auto g=static_cast<Group>(group);
            const auto d=receivedDtc(s,g,complete);
            if(d.availability==Availability::Missing||d.availability==Availability::NotUsed)continue;
            unsigned mask=0,bits=d.faultBits;
            // Documented mapping per bit, even if another bit is unverified.
            if(s.readingProfile().documented)mask=definition(s.readingProfile().documented,g).faultMask;
            else{
                for(unsigned bit=1;bit<=128;bit<<=1)
                    if(s.receivedDtcByte(g,static_cast<std::uint8_t>(bit)).faultBits&bit)mask|=bit;
                // Keep the historical complete legacy raw alerts. Partial
                // frames do not invent a complete legacy sample.
                if(complete&&!s.incompleteReceipt()&&(group<2||(group==2&&!MemsExtendedDtc::dtc2Known(s.firmwareName().c_str())&&!MemsExtendedDtc::short13(s.firmwareName().c_str())))){
                    mask=255;bits=d.raw;
                }else if(d.raw==255&&d.availability==Availability::Unverified&&group>=2)
                    mask=bits;
            }
            received|=std::uint64_t(mask)<<(group*8);
            current|=std::uint64_t(bits&mask)<<(group*8);
        }
        const bool appeared=(current&~previous&known&received)!=0;
        previous=(previous&~received)|current;
        known|=received;
        return appeared;
    }
};
}
