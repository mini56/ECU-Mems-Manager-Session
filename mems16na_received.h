#pragma once
// Merge fields of a complete, current DLL sample without inventing a raw packet.
// The raw member layout follows mems_raw_decode.h. No serial I/O.
#include "mems16na_session_evidence.h"
#include "rosco.h"
namespace Mems16Na {
inline Measurements receivedMeasurements(const SessionEvidence &s,const mems_data *d) {
    auto m=s.measurements();
    if(!d||s.partialPair())return m;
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
    return qualifyMeasurements(s.identifiedProfile(),m);
}
inline DtcResult receivedDtc(const SessionEvidence &s,Group g,const mems_data *d) {
    const auto result=s.dtc(g);
    if(result.availability!=Availability::Missing||!d||s.partialPair())return result;
    const std::uint8_t received[]={d->dtc0,d->dtc1,d->dtc2,d->dtc3,d->dtc4,d->dtc5,d->uk7};
    const auto index=static_cast<unsigned>(g);
    if(index>=sizeof(received)/sizeof(received[0]))return result;
    const auto r=received[index];
    // A successful complete sample contains the actual DTC octet at the
    // documented legacy offset. No supplementary wire trace is needed.
    // Unknown identities still retain the byte without claiming a circuit.
    return decodeDtcByte(s.identifiedProfile(),g,r);
}
}
