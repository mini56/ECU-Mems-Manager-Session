#pragma once
#include "mems16na_session_evidence.h"
#include "mems16na_received.h"
#include "mems_partial_state.h"
#include "memsextendeddtc_presentation.h"
#include <QVariantMap>
#include <QStringList>
#include <QDateTime>
#include <QByteArray>
namespace MemsPartial {
inline QString name(bool kline){return kline?QStringLiteral("MEMS 1.9 80/7D"):QStringLiteral("ROSCO 80/7D");}
inline QString logName(bool kline){return kline?QStringLiteral("MEMS19_PARTIAL"):QStringLiteral("ROSCO_PARTIAL");}
inline QVariantMap values(const Mems16Na::SessionEvidence &s){
    QVariantMap out,raw,times;
    if(!s.hasReceivedFrame())return out;
    const std::vector<std::uint8_t> absent;
    const auto &a=s.frame80().bytes?s.extended80():absent;
    const auto &b=s.frame7d().bytes?s.extended7d():absent;
    const qint64 now=s.rawPairReceivedAt();
    out.insert(QStringLiteral("_sample_received_at"),now);
    // Exact session identity travels in the existing evidence comment,
    // never as a new CSV column or a fabricated identity.
    if(s.hasIdentity())out.insert(QStringLiteral("_ecu_id_hex"),QString::fromLatin1(
        QByteArray(reinterpret_cast<const char*>(s.identity().data()),int(s.identity().size())).toHex().toUpper()));
    if(!s.firmwareName().empty())out.insert(QStringLiteral("_firmware_hex"),QString::fromLatin1(
        QByteArray(s.firmwareName().data(),int(s.firmwareName().size())).toHex().toUpper()));
    auto add=[&](const char *key,unsigned r,double v){
        const QString k=QString::fromLatin1(key);raw.insert(k,r);out.insert(k,v);times.insert(k,now);
    };
    auto byte=[&](const char *key,const std::vector<std::uint8_t> &v,unsigned i,double scale){
        if(i<v.size())add(key,v[i],v[i]*scale);
    };
    auto word=[&](const char *key,const std::vector<std::uint8_t> &v,unsigned i,double scale){
        if(i+1<v.size()){const unsigned r=unsigned(v[i])*256u+v[i+1];add(key,r,r*scale);}
    };
    auto temp=[&](const char *key,unsigned i){
        if(i<a.size()&&Mems219::temperatureAvailable(a[i]))add(key,a[i],Mems219::temperatureC(a[i]));
    };
    word("rpm",a,1,1.0);temp("coolant_c",3);temp("intake_c",5);
    byte("map_kpa",a,7,1.0);byte("battery_v",a,8,0.1);
    if(present(b,2))add("throttle_deg",b[2],Mems219::ordinaryThrottleDeg(s,b[2]));
    byte("lambda_mv",b,6,5.0);
    byte("idle_steps",a,18,1.0);word("coil1_us",a,23,2.0);
    // Retain received octets even if their physical meaning varies by ECU.
    byte("coolant_raw",a,3,1.0);byte("intake_raw",a,5,1.0);
    byte("ambient_raw",a,4,1.0);byte("fuel_temp_raw",a,6,1.0);
    byte("throttle_angle_raw",b,2,1.0);
    byte("throttle_pot_raw",a,9,1.0);byte("idle_switch_raw",a,10,1.0);
    byte("input_80_0B_raw",a,11,1.0);byte("input_80_0C_raw",a,12,1.0);
    byte("input_80_1B_raw",a,27,1.0);
    byte("lambda_status_raw",b,9,1.0);byte("loop_status_raw",b,10,1.0);
    // Feed the existing structured diagnostic/IA keys from actual ordinary
    // fields. Do not require a complete legacy structure to report them.
    if(present(b,10)&&Mems217::ordinaryLoopKnown(s,b[10]))add("closed_loop",b[10],b[10]!=0);
    if(present(a,10)&&Mems217::ordinaryIdleSwitchKnown(s,a[10]))add("throttle_closed",a[10],a[10]==0);
    byte("injection_correction_raw",b,11,1.0);byte("lambda_correction_raw",b,12,1.0);
    byte("hot_idle_raw",a,16,1.0);byte("idle_correction_raw",b,19,1.0);
    byte("learn_count_raw",b,31,1.0);byte("dtc_indirect_raw",b,16,1.0);
    if(present(a,22))add("ignition_advance_deg",a[22],ignitionDegrees(a[22]));
    if(present(b,18)){
        byte("ignition_adjustment_raw",b,18,1.0);
        const auto adjustment=Mems219::ordinaryIgnitionAdjustment(s);
        if(adjustment.availability==Mems16Na::Availability::Available&&adjustment.minHalfDegrees==adjustment.maxHalfDegrees)
            add("ignition_adjustment_deg",b[18],adjustment.minHalfDegrees*0.5);
    }
    byte("fan_request_raw",b,32,1.0);
    const auto input=Mems220::decode(s);
    const auto measured=Mems16Na::receivedMeasurements(s,nullptr);
    auto physical=[&](const char *key,const Mems16Na::Value &v){
        if(v.availability==Mems16Na::Availability::Available)add(key,v.raw,v.calculated);
    };
    physical("ignition_on",input.ignition7d);
    physical("pn_input",input.dn);
    physical("ambient_c",measured.ambient);
    physical("fuel_temp_c",measured.fuel);
    physical("lambda_fault",measured.lambdaFault);
    physical("injection_time_us",measured.injectionTime);
    if(present(b,12)){
        const auto correction=Mems219::correctionReading(s,true);
        if(correction.kind==Mems219::CorrectionKind::Qualified)
            add("lambda_correction_percent",b[12],correction.value);
    }
    physical("fan_request",input.fanRequest);
    physical("idle_amplitude_rpm",measured.idleAmplitude);
    physical("idle_signed_rpm",measured.idleSigned);
    physical("idle_error_rpm",measured.idleError);
    const char *refs[]={"tps_ref1","tps_ref2","tps_ref3","tps_ref4"};
    for(unsigned i=0;i<4;++i)physical(refs[i],measured.throttleReference[i]);
    // Preserve supplementary decoded fields in the existing receipt JSON,
    // without adding a column or changing the fixed measurement layout.
    QVariantMap supplementary;
    auto retain=[&](const char *key,const Mems16Na::Value &v){
        if(v.availability==Mems16Na::Availability::Missing)return;
        QVariantMap item{{QStringLiteral("raw"),v.raw},
            {QStringLiteral("availability"),int(v.availability)},
            {QStringLiteral("received_at"),now}};
        if(v.availability==Mems16Na::Availability::Available)item.insert(QStringLiteral("value"),v.calculated);
        supplementary.insert(QString::fromLatin1(key),item);
    };
    const auto common=Mems16Na::ordinaryCommonMeasurements(s);
    retain("air_fuel_ratio",common.airFuelRatio);
    retain("lambda_frequency",common.lambdaFrequency);
    retain("lambda_duty_percent",common.lambdaDuty);
    retain("canister_duty_percent",common.canisterDuty);
    retain("idle_deviation_rpm",common.idleDeviation);
    retain("crank_signal",common.crankSignal);
    retain("idle_contact",common.idleContact);
    retain("ignition_on",common.ignitionOn);
    retain("idle_hot_steps",measured.idleHot);
    retain("learn_voltage_v",measured.learnVoltage);
    retain("throttle_voltage_v",measured.throttleVoltage);
    retain("idle_base_steps",measured.idleBase);
    retain("learn_count",measured.learnCount);
    retain("ac_active",measured.ac);
    retain("pn_active",measured.pn);
    retain("ignition_off",measured.ignitionOff);
    if(!supplementary.isEmpty())out.insert(QStringLiteral("_ordinary_received_fields"),supplementary);
    auto packet=[&](const char *key,const std::vector<std::uint8_t> &v){
        if(v.empty()||v[0]!=v.size())return;
        const QString k=QString::fromLatin1(key);
        out.insert(k,QString::fromLatin1(QByteArray(reinterpret_cast<const char*>(v.data()),int(v.size())).toHex().toUpper()));
        times.insert(k,now);
    };
    packet("frame80_raw",a);packet("frame7d_raw",b);
    QStringList confirmed;
    for(unsigned g=0;g<6;++g){
        const auto f=faultGroup(s,g);
        if(!f.received)continue;
        const QString key=QStringLiteral("dtc%1_raw").arg(g);
        out.insert(key,f.raw);times.insert(key,now);
        for(unsigned bit=1;bit<=128;bit<<=1)if(f.confirmed&bit){
            QString name=QStringLiteral("DTC%1 %2").arg(g).arg(MemsExtendedDtc::mask(bit));
            if(!s.identifiedProfile()&&(g>=2||(g==0&&bit==4&&MemsExtendedDtc::pressurePipeFaultKnown(s.firmwareName().c_str()))))
                name+=QStringLiteral(" — ")+I18n::text(MemsExtendedDtc::labelKey(s.firmwareName().c_str(),int(g),bit));
            confirmed<<name;
        }
    }
    // Preserve all seven received groups and the independent bit qualification
    // in the existing JSON evidence. No new visible DTC group or CSV column.
    QVariantMap faultEvidence;
    for(unsigned g=0;g<=static_cast<unsigned>(Mems16Na::Group::Indirect7D10);++g){
        const auto f=faultGroup(s,g);
        if(!f.received)continue;
        const auto d=s.dtc(static_cast<Mems16Na::Group>(g));
        faultEvidence.insert(QString::number(g),QVariantMap{
            {QStringLiteral("raw"),unsigned(d.raw)},
            {QStringLiteral("availability"),int(d.availability)},
            {QStringLiteral("fault_bits"),unsigned(d.faultBits)},
            {QStringLiteral("state_bits"),unsigned(d.stateBits)},
            {QStringLiteral("unknown_bits"),unsigned(d.unknownBits)}});
    }
    if(!faultEvidence.isEmpty())out.insert(QStringLiteral("_dtc_evidence"),faultEvidence);
    out.insert(QStringLiteral("_confirmed_faults"),confirmed);
    out.insert(QStringLiteral("_faults_complete"),faultsComplete(s));
    out.insert(QStringLiteral("_received"),raw);out.insert(QStringLiteral("_received_at"),times);
    return out;
}
inline QStringList keys(){
    return QStringLiteral("rpm,coolant_c,intake_c,map_kpa,battery_v,throttle_deg,lambda_mv,idle_steps,coil1_us,ignition_advance_deg,ignition_adjustment_deg,frame80_raw,frame7d_raw,dtc0_raw,dtc1_raw,dtc2_raw,dtc3_raw,dtc4_raw,dtc5_raw,coolant_raw,intake_raw,throttle_pot_raw,idle_switch_raw,input_80_0B_raw,input_80_0C_raw,input_80_1B_raw,lambda_status_raw,loop_status_raw,injection_correction_raw,lambda_correction_raw,hot_idle_raw,idle_correction_raw,learn_count_raw,dtc_indirect_raw,ignition_adjustment_raw,fan_request_raw,closed_loop,throttle_closed,ignition_on,fan_request,idle_amplitude_rpm,idle_signed_rpm,idle_error_rpm,tps_ref1,tps_ref2,tps_ref3,tps_ref4,pn_input,lambda_fault,injection_time_us,lambda_correction_percent,ambient_raw,fuel_temp_raw,throttle_angle_raw,ambient_c,fuel_temp_c").split(QLatin1Char(','));
}
}
