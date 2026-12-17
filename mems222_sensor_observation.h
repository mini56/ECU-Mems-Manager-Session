#pragma once
// Observation of already-received ordinary frames only. No new ECU request.
// No access to current fault/substitution RAM flags, no physical switch claim.
#include "mems220_measurements.h"
namespace Mems222 {
struct Sample {
    bool valid=false, stationary=false, airValid=false, switchValid=false;
    bool tpsValid=false, mapValid=false;
    bool tpsStored=false, airStored=false, mapStored=false, idle=false;
    unsigned tps=0, map=0;
    int air=0;
};
inline Sample sample(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    using namespace Mems16Na;
    Sample r;
    const auto a=Mems217::frame80(s);
    if(s.incompleteReceipt())complete=nullptr;
    // Each observation depends only on the received bytes it actually uses.
    // The throttle/switch check still requires a positively received zero RPM.
    const bool haveRpm=Mems217::present(a,2)||complete;
    r.stationary=haveRpm&&(Mems217::present(a,2)?word(a,1):complete->engine_rpm)==0;
    const bool haveAir=Mems217::present(a,5)||complete;
    const bool haveSwitch=Mems217::present(a,10)||complete;
    r.tpsValid=Mems217::present(a,9)||complete;
    r.mapValid=Mems217::present(a,7)||complete;
    r.valid=haveAir||r.tpsValid||r.mapValid||haveSwitch;
    if(haveAir){
        const unsigned air=Mems217::present(a,5)?a.bytes[5]:complete->intake_air_temp;
        r.airValid=Mems219::temperatureAvailable(air);
        r.air=Mems219::temperatureC(air);
    }
    if(r.tpsValid)r.tps=Mems217::present(a,9)?a.bytes[9]:complete->throttle_pot;
    if(r.mapValid)r.map=Mems217::present(a,7)?a.bytes[7]:complete->map_kpa;
    // NA table returns a masked bit, not necessarily the normalized value 1.
    // Ordinary binary states do not require a catalogue.
    if(haveSwitch){
        const unsigned sw=Mems217::present(a,10)?a.bytes[10]:complete->idle_switch;
        r.switchValid=Mems217::ordinaryIdleSwitchKnown(s,sw);
        r.idle=sw==0;
    }
    const unsigned dtc0=Mems217::present(a,13)?a.bytes[13]:complete?complete->dtc0:0;
    const unsigned dtc1=Mems217::present(a,14)?a.bytes[14]:complete?complete->dtc1:0;
    // Common ordinary-frame fault bits also used by the legacy diagnostic.
    r.airStored=(dtc0&2)!=0;
    r.tpsStored=(dtc1&0x80)!=0;
    r.mapStored=(dtc1&0x20)!=0;
    return r;
}
struct Range {
    unsigned count=0;
    int first=0,last=0,low=0,high=0;
    bool stored=false;
    void clear(){*this=Range();}
    void clearMeasurements(){const bool recorded=stored;clear();stored=recorded;}
    void add(int v,bool fault){
        if(!count){first=low=high=v;}
        last=v;if(v<low)low=v;if(v>high)high=v;
        stored=stored||fault;if(count<1000000u)++count;
    }
    bool changed()const{return count>=2&&high>low;}
};
// Ordinary 80 RPM and crank signal, independent of calibration identity.
struct CrankReading {
    bool rpmKnown=false,signalKnown=false;
    unsigned rpm=0,signal=0;
};
inline CrankReading crankReading(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    const auto a=Mems217::frame80(s);
    if(s.incompleteReceipt())complete=nullptr;
    CrankReading r;
    r.rpmKnown=Mems217::present(a,2)||complete;
    r.signalKnown=Mems217::present(a,25)||complete;
    if(r.rpmKnown)r.rpm=Mems217::present(a,2)?Mems16Na::word(a,1):complete->engine_rpm;
    if(r.signalKnown)r.signal=Mems217::present(a,25)?a.bytes[25]:complete->uk3;
    return r;
}
enum class CrankResult { Incomplete, RotationAndSignal, RotationOnly, SignalOnly, NeitherObserved };
struct LegacyCrankObservation {
    Range rpm,signal;
    unsigned paired=0,positivePair=0,receipts=0;
    std::int64_t baselineAt=0,startedAt=0,last=0;
    bool interrupted=false;
    void baseline(const CrankReading &r,std::int64_t at){
        if(!startedAt&&at>baselineAt)
            baselineAt=r.rpmKnown&&r.rpm==0&&(!r.signalKnown||r.signal==0)?at:0;
    }
    bool canStart(std::int64_t at)const{
        return !interrupted&&!startedAt&&baselineAt>0&&at>=baselineAt&&at-baselineAt<=1500;
    }
    bool start(std::int64_t at){
        if(!canStart(at))return false;
        startedAt=at;return true;
    }
    void add(const CrankReading &r,std::int64_t at){
        if(interrupted||!startedAt||at<=startedAt||(last&&at<=last))return;
        if(last&&at-last>3000){interrupted=true;return;}
        if(!r.rpmKnown&&!r.signalKnown)return;
        last=at;++receipts;
        if(r.rpmKnown)rpm.add(int(r.rpm),false);
        if(r.signalKnown)signal.add(int(r.signal),false);
        if(r.rpmKnown&&r.signalKnown){++paired;if(r.rpm>0&&r.signal>0)++positivePair;}
    }
    CrankResult result(bool confirmed,std::int64_t now)const{
        if(!confirmed||interrupted||!last||now<last||now-last>3000||receipts<2)return CrankResult::Incomplete;
        if(positivePair)return CrankResult::RotationAndSignal;
        if(rpm.count&&rpm.high>0&&(!signal.count||signal.high==0))return CrankResult::RotationOnly;
        if(signal.count&&signal.high>0&&(!rpm.count||rpm.high==0))return CrankResult::SignalOnly;
        if(paired>=2&&rpm.high==0&&signal.high==0)return CrankResult::NeitherObserved;
        return CrankResult::Incomplete;
    }
};
// Ordinary 7D lambda voltage, circuit status and loop state. Keep missing
// fields separate from a genuine zero; a voltage change alone is not a pass.
struct LambdaReading {
    bool voltageKnown=false,statusKnown=false,loopKnown=false,rpmKnown=false;
    unsigned voltageRaw=0,statusRaw=0,loopRaw=0,rpm=0;
    bool frequencyKnown=false,dutyKnown=false;
    unsigned frequencyRaw=0,dutyRaw=0;
};
inline LambdaReading lambdaReading(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    const auto a=Mems217::frame80(s),b=Mems217::frame7d(s);
    if(s.incompleteReceipt())complete=nullptr;
    LambdaReading r;
    r.rpmKnown=Mems217::present(a,2)||complete;
    if(r.rpmKnown)r.rpm=Mems217::present(a,2)?Mems16Na::word(a,1):complete->engine_rpm;
    r.voltageKnown=Mems217::present(b,6)||complete;
    if(r.voltageKnown)r.voltageRaw=Mems217::present(b,6)?b.bytes[6]:complete->lambda_voltage;
    r.statusKnown=Mems217::present(b,9)||complete;
    if(r.statusKnown)r.statusRaw=Mems217::present(b,9)?b.bytes[9]:complete->lambda_sensor_status;
    r.loopKnown=Mems217::present(b,10)||complete;
    if(r.loopKnown){
        r.loopRaw=Mems217::present(b,10)?b.bytes[10]:complete->closed_loop;
        r.loopKnown=Mems217::ordinaryLoopKnown(s,r.loopRaw);
    }
    r.frequencyKnown=Mems217::present(b,7)||complete;
    if(r.frequencyKnown)r.frequencyRaw=Mems217::present(b,7)?b.bytes[7]:complete->lambda_sensor_frequency;
    r.dutyKnown=Mems217::present(b,8)||complete;
    if(r.dutyKnown)r.dutyRaw=Mems217::present(b,8)?b.bytes[8]:complete->lambda_sensor_dutycycle;
    return r;
}
struct LambdaObservation {
    Range voltage,closedVoltage,closedFrequency,closedDuty;
    unsigned closedVoltageChanges=0,closedFrequencyMissing=0,closedDutyMissing=0,closedDutyInvalid=0;
    bool previousClosedVoltageKnown=false;
    unsigned previousClosedVoltage=0;
    unsigned statusFault=0,statusNormal=0,statusUnknown=0,openLoop=0,closedLoop=0,loopMissing=0;
    std::int64_t first=0,last=0,firstVoltage=0,lastVoltage=0;
    bool interrupted=false;
    void add(const LambdaReading &r,std::int64_t at){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(!r.rpmKnown||!r.rpm||(last&&at-last>3000)){interrupted=true;return;}
        if(!first)first=at;
        last=at;
        if(r.statusKnown&&r.statusRaw==0)++statusFault;
        else if(r.statusKnown&&r.statusRaw==1)++statusNormal;
        else ++statusUnknown;
        if(!r.loopKnown)++loopMissing;
        else if(r.loopRaw==0)++openLoop;
        else ++closedLoop;
        const bool closed=r.loopKnown&&r.loopRaw!=0;
        if(closed){
            if(r.frequencyKnown)closedFrequency.add(int(r.frequencyRaw),false);
            else ++closedFrequencyMissing;
            if(!r.dutyKnown)++closedDutyMissing;
            else if(r.dutyRaw<=100u)closedDuty.add(int(r.dutyRaw),false);
            else ++closedDutyInvalid;
        }
        if(closed&&r.voltageKnown&&r.voltageRaw<=255u){
            if(previousClosedVoltageKnown&&previousClosedVoltage!=r.voltageRaw)++closedVoltageChanges;
            previousClosedVoltage=r.voltageRaw;previousClosedVoltageKnown=true;
        }else previousClosedVoltageKnown=false;
        if(r.voltageKnown&&r.voltageRaw<=255){
            if(!voltage.count)firstVoltage=at;
            lastVoltage=at;
            voltage.add(int(r.voltageRaw)*5,false);
            if(r.loopKnown&&r.loopRaw!=0)closedVoltage.add(int(r.voltageRaw)*5,false);
        }
    }
    bool ready(std::int64_t now)const{
        return !interrupted&&voltage.count>=3&&lastVoltage-firstVoltage>=5000&&now>=last&&now-lastVoltage<=3000;
    }
};
// Qualified host observation only, not the complete DDBC5405 tactic.
// A reported ECU status is not a diagnosis of a particular physical part.
enum class LegacyLambdaVerdict {Incomplete,ReportedFault,ActivityObserved};
inline LegacyLambdaVerdict legacyLambdaVerdict(const LambdaObservation &o,bool accepted,bool sameSession,std::int64_t now,bool regulation){
    if(!accepted||!sameSession||!o.ready(now))return LegacyLambdaVerdict::Incomplete;
    // Repeated and consistent binary fault state, without contradictory or missing state.
    if(o.statusFault>=3&&!o.statusNormal&&!o.statusUnknown)return LegacyLambdaVerdict::ReportedFault;
    if(o.statusFault||o.statusUnknown||o.statusNormal<3||o.loopMissing||o.openLoop||
       o.closedLoop<3||o.closedVoltage.count!=o.closedLoop||!o.closedVoltageChanges)
        return LegacyLambdaVerdict::Incomplete;
    // Frequency/duty are auxiliary evidence only: no inferred OEM threshold or units.
    if(regulation&&(o.closedFrequencyMissing||o.closedDutyMissing||o.closedDutyInvalid||
       o.closedFrequency.count!=o.closedLoop||o.closedDuty.count!=o.closedLoop||
       o.closedFrequency.low<=0||o.closedFrequency.high>=255))return LegacyLambdaVerdict::Incomplete;
    return LegacyLambdaVerdict::ActivityObserved;
}
// DDBC5201 host observation of actual received idle/stepper fields.
// Independent availability: no missing field is converted to zero.
struct LegacyIdleReading {
    bool rpmKnown=false,contactKnown=false,closed=false;
    bool positionKnown=false,hotKnown=false,baseKnown=false;
    unsigned rpm=0,position=0,hot=0,base=0;
};
inline LegacyIdleReading legacyIdleReading(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    const auto a=Mems217::frame80(s),b=Mems217::frame7d(s);
    if(s.incompleteReceipt())complete=nullptr;
    LegacyIdleReading r;
    r.rpmKnown=Mems217::present(a,2)||complete;
    if(r.rpmKnown)r.rpm=Mems217::present(a,2)?Mems16Na::word(a,1):complete->engine_rpm;
    const auto contact=sample(s,complete);
    r.contactKnown=contact.switchValid;r.closed=contact.idle;
    r.positionKnown=Mems217::present(a,18)||complete;
    if(r.positionKnown)r.position=Mems217::present(a,18)?a.bytes[18]:complete->iac_position;
    r.hotKnown=Mems217::present(a,16)||complete;
    if(r.hotKnown)r.hot=Mems217::present(a,16)?a.bytes[16]:complete->idle_hot;
    r.baseKnown=Mems217::present(b,15)||complete;
    if(r.baseKnown)r.base=Mems217::present(b,15)?b.bytes[15]:complete->idle_base_pos;
    return r;
}
struct LegacyIdleObservation {
    Range rpm,position,hot,base;
    unsigned receipts=0,positionMissing=0,hotMissing=0,baseMissing=0,contactMissing=0;
    std::int64_t first=0,last=0;
    bool interrupted=false;
    void add(const LegacyIdleReading &r,std::int64_t at){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(!r.rpmKnown||r.rpm==0||(r.contactKnown&&!r.closed)||(last&&at-last>3000)){interrupted=true;return;}
        if(!receipts)first=at;
        last=at;++receipts;
        rpm.add(int(r.rpm),false);
        if(!r.contactKnown)++contactMissing;
        if(r.positionKnown)position.add(int(r.position),false);else ++positionMissing;
        if(r.hotKnown)hot.add(int(r.hot),false);else ++hotMissing;
        if(r.baseKnown)base.add(int(r.base),false);else ++baseMissing;
    }
    bool ready(std::int64_t now)const{
        return !interrupted&&receipts>=3&&last-first>=5000&&now>=last&&now-last<=3000;
    }
};
// DDBC5201: distinguish a complete warm-idle reception from an OEM
// mechanical or calibration pass. Raw step counts and nominal rpm are not
// compared to unverified manufacturer limits.
enum class LegacyIdleVerdict {Incomplete,ReceptionObserved};
inline LegacyIdleVerdict legacyIdleVerdict(const LegacyIdleObservation &o,
    bool accepted,bool sameSession,std::int64_t now,bool referenceKnown,
    const Range &coolant,unsigned unqualifiedWarm,unsigned invalidPosition,
    const Range &pairedHotGap){
    if(!accepted||!sameSession||!referenceKnown||!o.ready(now)||
       unqualifiedWarm||invalidPosition||o.contactMissing||
       o.positionMissing||o.hotMissing||o.baseMissing||
       o.rpm.count!=o.receipts||o.position.count!=o.receipts||
       o.hot.count!=o.receipts||o.base.count!=o.receipts||
       coolant.count!=o.receipts||pairedHotGap.count!=o.receipts)
        return LegacyIdleVerdict::Incomplete;
    // 88 is the existing indicative warm condition; 110 is a conservative
    // host qualification bound already used by the legacy hot-idle check.
    // Neither is a DDBC5201 OEM fault threshold.
    if(coolant.low<88||coolant.high>110||
       o.position.low<0||o.position.high>254||
       o.hot.low<0||o.hot.high>254||
       o.base.low<0||o.base.high>254)
        return LegacyIdleVerdict::Incomplete;
    return LegacyIdleVerdict::ReceptionObserved;
}
// ROSCO historical outputs plus TestBook DDBC4101 (DAVP0003) and DDBC5922.
// Group labels describe the documented GMPI layout, not a firmware whitelist.
struct LegacyOutputCommands {unsigned on,off;};
inline LegacyOutputCommands legacyOutputCommands(int output){
    switch(output){
    case 1:return {0xf7,0xf4};
    case 2:return {0x1d,0x0d};
    case 3:return {0x1e,0x0e};
    case 4:return {0x19,0x09};
    case 5:return {0x18,0x08};
    case 8:return {0xef,0xf4}; // MPI, all injectors (DDBC4101)
    case 9:return {0xda,0xf4}; // GMPI group 1: cylinders 1 and 4
    case 10:return {0xdb,0xf4}; // GMPI group 2: cylinders 2 and 3
    case 11:return {0x30,0x20}; // DDBC5922 base 32 + 16 / base 32
    case 12:return {0x13,0x03}; // existing A/C relay
    case 13:return {0x12,0x02}; // existing PTC relay
    case 14:return {0x1b,0x0b}; // existing wastegate solenoid
    case 15:return {0x11,0x01}; // existing fuel pump relay
    default:return {0,0};
    }
}
// Existing 89/8A maintenance controls; the measured 80/10 delta is
// reported, never assumed to equal a constructor HOTDBPOS step.
inline unsigned legacyHotCommand(int output){return output==6?0x89u:output==7?0x8au:0u;}
// Local dispatch selector for read-only observation, never an ECU command.
inline bool legacyHotReadOnly(int output){return output==16;}
inline bool legacyHotAutomatic(int output){return output==17;}
// DAVP0002: host selector, never sent to ECU. Direction threshold from original tactic.
inline bool legacyTrimExercise(int output){return output==18;}
inline unsigned legacyTrimDirection(unsigned raw){return raw==0?0x79u:raw<=255?0x7au:0u;}
inline unsigned legacyTrimInverse(unsigned command){return command==0x79u?0x7au:command==0x7au?0x79u:0u;}
inline bool legacyTrimRestored(unsigned before,unsigned changed,unsigned restored){return before<=255&&changed<=255&&restored<=255&&before!=changed&&before==restored;}
struct LegacyHotSample {
    unsigned rpm=0,coolant=0,contact=255,hot=0,dtc0=0,dtc1=0,position=0;
    bool valid=false,positionKnown=false;
};
// DDBC5921: DAVP0027 global 25/27 = legacy normalized 80/10 and 80/12.
// Shared scale 0..254, factor 1. 0 is a received value; FF is out of scale.
inline bool decodeLegacyHotRaw(const std::uint8_t *raw,unsigned count,LegacyHotSample &s){
    s=LegacyHotSample{};
    if(!raw||count<=16||raw[0]!=count||count>255)return false;
    s.rpm=unsigned(raw[1])*256u+raw[2];s.coolant=raw[3];s.contact=raw[10];
    s.dtc0=raw[13];s.dtc1=raw[14];s.hot=raw[16];s.valid=true;
    if(count>18){s.positionKnown=true;s.position=raw[18];}
    return true;
}
enum class LegacyHotRelation {Unavailable,Lower,WithinThree,Higher};
inline LegacyHotRelation legacyHotRelation(const LegacyHotSample &s){
    if(!s.valid||!s.positionKnown||s.hot>254||s.position>254)return LegacyHotRelation::Unavailable;
    const int gap=int(s.hot)-int(s.position);
    // Indicative host boundary: the compiled card contains a difference
    // reference of three counts, not a certified reproduction of its loop.
    return gap< -3?LegacyHotRelation::Lower:gap>3?LegacyHotRelation::Higher:LegacyHotRelation::WithinThree;
}
// DDBC5921 compares @iRetByte with @IMemsStepper. Numeric observation only:
// no reply unit, success criterion or automatic loop inferred.
inline bool legacyHotReplyGap(bool received,unsigned reply,const LegacyHotSample &s,int &gap){
    if(!received||reply>254||!s.valid||!s.positionKnown||s.position>254)return false;
    gap=int(reply)-int(s.position);
    return true;
}
struct LegacyHotMovement {
    bool hotKnown=false,positionKnown=false,gapKnown=false;
    int hotDelta=0,positionDelta=0,gapReduction=0;
};
inline LegacyHotMovement legacyHotMovement(const LegacyHotSample &before,const LegacyHotSample &after){
    LegacyHotMovement r;
    if(!before.valid||!after.valid)return r;
    r.hotKnown=before.hot<=254&&after.hot<=254;
    r.positionKnown=before.positionKnown&&after.positionKnown&&before.position<=254&&after.position<=254;
    if(r.hotKnown)r.hotDelta=int(after.hot)-int(before.hot);
    if(r.positionKnown)r.positionDelta=int(after.position)-int(before.position);
    if(r.hotKnown&&r.positionKnown){
        const int a=int(before.hot)-int(before.position),b=int(after.hot)-int(after.position);
        r.gapKnown=true;r.gapReduction=(a<0?-a:a)-(b<0?-b:b);
    }
    return r;
}
inline bool legacyHotReady(const LegacyHotSample &s){
    // Host precautions, not TestBook calibration limits.
    return s.valid&&s.rpm>=500&&s.rpm<=1500&&Mems219::temperatureAvailable(s.coolant)&&
        Mems219::temperatureC(s.coolant)>=70&&Mems219::temperatureC(s.coolant)<=110&&
        s.contact==0&&s.hot>0&&s.hot<255&&!(s.dtc0&1u)&&!(s.dtc1&0x80u);
}
// DDBC5921 CHECKSTP / FINDERROR. Keep the initial target fixed.
struct LegacyHotAutoPlan {bool valid;unsigned target,command;constexpr LegacyHotAutoPlan(bool v=false,unsigned t=0,unsigned c=0):valid(v),target(t),command(c){}};
inline LegacyHotAutoPlan legacyHotAutoPlan(const LegacyHotSample &s){
    if(!legacyHotReady(s)||!s.positionKnown||s.position>254)return {};
    const unsigned target=s.position<5?5:s.position>50?50:s.position;
    const int initial=int(s.position)-int(s.hot);
    const int bounded=int(target)-int(s.hot);
    if((initial>=-3&&initial<=3)||(bounded>=-3&&bounded<=3))return {true,target,0};
    // Host guard: never adjust if the bounded and original directions disagree.
    if((initial>0)!=(bounded>0))return {};
    return {true,target,initial>0?0x89u:0x8au};
}
enum class LegacyHotAutoStep {Invalid,Continue,Reached};
inline LegacyHotAutoStep legacyHotAutoStep(const LegacyHotAutoPlan &plan,unsigned previous,unsigned reply,const LegacyHotSample &after){
    // DDBC5921 checks zero response and directional error. Additional host
    // guards require a fresh matching HOTDBPOS and strictly closer movement.
    if(!plan.valid||(plan.command!=0x89&&plan.command!=0x8a)||plan.target<5||plan.target>50||
       previous>254||reply==0||reply>254||!legacyHotReady(after)||!after.positionKnown||
       after.position>254||reply!=after.hot)return LegacyHotAutoStep::Invalid;
    const int beforeError=int(plan.target)-int(previous),afterError=int(plan.target)-int(reply);
    const int beforeAbs=beforeError<0?-beforeError:beforeError,afterAbs=afterError<0?-afterError:afterError;
    if(afterAbs>=beforeAbs||(plan.command==0x89&&reply<=previous)||(plan.command==0x8a&&reply>=previous))
        return LegacyHotAutoStep::Invalid;
    if(afterAbs<=3)return LegacyHotAutoStep::Reached;
    if((plan.command==0x89&&afterError<0)||(plan.command==0x8a&&afterError>0))
        return LegacyHotAutoStep::Invalid;
    return LegacyHotAutoStep::Continue;
}
// Contact observation: no internal self-test or universal polarity inferred.
struct LegacyContactReading {
    bool rpmKnown=false,primaryKnown=false,secondaryKnown=false,trimKnown=false;
    unsigned rpm=0,primary=0,secondary=0,trim=0;
};
inline LegacyContactReading legacyContactReading(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    const auto a=Mems217::frame80(s),b=Mems217::frame7d(s);
    if(s.incompleteReceipt())complete=nullptr;
    LegacyContactReading r;
    r.rpmKnown=Mems217::present(a,2)||complete;
    if(r.rpmKnown)r.rpm=Mems217::present(a,2)?Mems16Na::word(a,1):complete->engine_rpm;
    r.primaryKnown=Mems217::present(b,1)||complete;
    if(r.primaryKnown)r.primary=Mems217::present(b,1)?b.bytes[1]:complete->ignition_switch;
    r.secondaryKnown=Mems217::present(a,27)||complete;
    if(r.secondaryKnown)r.secondary=Mems217::present(a,27)?a.bytes[27]:complete->uk5;
    // Raw 7D/0B: require actual received bytes, not a decoded fallback.
    r.trimKnown=Mems217::present(b,11);
    if(r.trimKnown)r.trim=b.bytes[11];
    return r;
}
struct LegacyContactObservation {
    Range primary,secondary,trim;
    unsigned receipts=0,primaryMissing=0,secondaryMissing=0,trimMissing=0;
    std::int64_t first=0,last=0;
    bool interrupted=false;
    void add(const LegacyContactReading &r,std::int64_t at){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(!r.rpmKnown||r.rpm!=0||(last&&at-last>3000)){interrupted=true;return;}
        if(!receipts)first=at;
        last=at;++receipts;
        if(r.primaryKnown)primary.add(int(r.primary),false);else ++primaryMissing;
        if(r.secondaryKnown)secondary.add(int(r.secondary),false);else ++secondaryMissing;
        if(r.trimKnown)trim.add(int(r.trim),false);else ++trimMissing;
    }
    bool ready(std::int64_t now)const{
        return !interrupted&&receipts>=3&&last-first>=500&&now>=last&&now-last<=3000;
    }
};
// Read-only comparison: neither unchanged nor changed trim proves EEPROM integrity.
enum class LegacyTrimObservation {Unavailable,Variable,Unchanged,Changed};
inline LegacyTrimObservation legacyContactTrimComparison(const LegacyContactObservation &before,const LegacyContactObservation &after,bool identityMatched){
    if(!identityMatched||before.interrupted||after.interrupted||before.receipts<3||after.receipts<3||
       before.last-before.first<500||after.last-after.first<500||after.first<=before.last||
       before.trimMissing||after.trimMissing||before.trim.count!=before.receipts||after.trim.count!=after.receipts)
        return LegacyTrimObservation::Unavailable;
    if(before.trim.changed()||after.trim.changed())return LegacyTrimObservation::Variable;
    return before.trim.low==after.trim.low?LegacyTrimObservation::Unchanged:LegacyTrimObservation::Changed;
}
// DDBC4702: observe contact cycle without triggering DAVP0002 EEPROM test.
struct LegacyContactCycle {
    enum class Phase {AwaitLoss,AwaitOff,AwaitReconnect,AwaitReceipt,Failed};
    Phase phase=Phase::AwaitLoss;
    std::int64_t offAt=0,reconnectAt=0;
    LegacyContactObservation after;
    void closed(){phase=phase==Phase::AwaitLoss?Phase::AwaitOff:Phase::Failed;}
    bool confirmOff(std::int64_t at){
        if(phase!=Phase::AwaitOff||at<=0)return false;
        offAt=at;phase=Phase::AwaitReconnect;return true;
    }
    void connected(std::int64_t at){
        if(phase!=Phase::AwaitReconnect||at<offAt){phase=Phase::Failed;return;}
        reconnectAt=at;phase=Phase::AwaitReceipt;
    }
    void receipt(const LegacyContactReading &r,std::int64_t at){
        if(phase!=Phase::AwaitReceipt||at<=reconnectAt)return;
        after.add(r,at);
        if(after.interrupted)phase=Phase::Failed;
    }
    bool ready(std::int64_t now)const{return phase==Phase::AwaitReceipt&&after.ready(now);}
};
// DDBC5301: independent received temperature and historical DTC evidence.
// A plausible value or a clear historical bit cannot certify a sensor circuit.
struct TemperatureReading {
    bool received=false,plausible=false,faultKnown=false,storedFault=false;
    int celsius=0;
    bool notUsed=false;
    unsigned raw=0;
};
inline TemperatureReading temperatureReading(const Mems16Na::SessionEvidence &s,const mems_data *complete,bool coolant){
    const auto a=Mems217::frame80(s);
    if(s.incompleteReceipt())complete=nullptr;
    TemperatureReading out;
    const unsigned offset=coolant?3u:5u,mask=coolant?1u:2u;
    out.received=Mems217::present(a,offset)||complete;
    if(out.received){
        const unsigned raw=Mems217::present(a,offset)?a.bytes[offset]:(coolant?complete->coolant_temp:complete->intake_air_temp);
        out.plausible=Mems219::temperatureAvailable(raw);
        out.celsius=Mems219::temperatureC(raw);
    }
    out.faultKnown=Mems217::present(a,13)||complete;
    if(out.faultKnown)out.storedFault=((Mems217::present(a,13)?a.bytes[13]:complete->dtc0)&mask)!=0;
    return out;
}
// DDBC4301: indicative thermal target only, not a thermostat/circuit test.
// Count distinct consecutive ECU receipts, not queued UI timer callbacks.
struct LegacyWarmupTarget {
    unsigned consecutive=0;
    std::int64_t first=0,last=0;
    bool interrupted=false;
    void add(const CrankReading &engine,const TemperatureReading &temp,
             bool referenceKnown,std::int64_t at){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(last&&at-last>3000){interrupted=true;return;}
        last=at;
        // A stored fault is not evidence of a current failed sensor.
        // 110 C is a host observation stop condition, not an OEM limit.
        if((engine.rpmKnown&&engine.rpm==0)||temp.storedFault||
           (temp.received&&temp.plausible&&temp.celsius>110)){
            interrupted=true;return;
        }
        if(!referenceKnown||!engine.rpmKnown||!temp.received||
           !temp.plausible||!temp.faultKnown||temp.celsius<88){
            consecutive=0;first=0;return;
        }
        if(!consecutive)first=at;
        ++consecutive;
    }
    bool reached(std::int64_t now)const{
        return !interrupted&&consecutive>=3&&last-first>=500&&
            now>=last&&now-last<=3000;
    }
    bool qualified(bool accepted,bool sameSession,bool referenceKnown,std::int64_t now)const{
        return accepted&&sameSession&&referenceKnown&&reached(now);
    }
};
// Optional sensors are real 80/04 and 80/06 bytes. Preserve even
// placeholders and unknown equipment without reporting a fictional temperature.
// The fuel-temperature DTC assignment is only interpreted where proven;
// there is no qualified ambient-temperature DTC mapping in the current decoder.
inline TemperatureReading optionalTemperatureReading(const Mems16Na::SessionEvidence &s,const mems_data *complete,bool fuel){
    using namespace Mems16Na;
    const auto a=Mems217::frame80(s);
    if(s.incompleteReceipt())complete=nullptr;
    TemperatureReading out;
    const unsigned offset=fuel?6u:4u;
    out.received=Mems217::present(a,offset)||complete;
    if(out.received){
        out.raw=Mems217::present(a,offset)?a.bytes[offset]:(fuel?complete->fuel_temp:complete->ambient_temp);
        const auto v=Mems219::optionalTemperature(s,out.raw,offset);
        out.plausible=v.availability==Availability::Available;
        out.notUsed=v.availability==Availability::NotUsed;
        if(out.plausible)out.celsius=Mems219::temperatureC(out.raw);
    }
    const auto *profile=s.readingProfile().documented;
    if(fuel&&profile&&circuit(profile,Group::Dtc0,0x20u)==Circuit::FuelTemperatureSensor&&
        (definition(profile,Group::Dtc0).faultMask&0x20u)!=0u){
        out.faultKnown=Mems217::present(a,13)||complete;
        if(out.faultKnown)out.storedFault=((Mems217::present(a,13)?a.bytes[13]:complete->dtc0)&0x20u)!=0;
    }
    return out;
}
struct TemperatureObservation {
    Range coolant,air,ambient,fuel,ambientRaw,fuelRaw;
    unsigned receipts=0,coolantMissing=0,airMissing=0,coolantInvalid=0,airInvalid=0;
    unsigned ambientMissing=0,fuelMissing=0,ambientInvalid=0,fuelInvalid=0,ambientUnused=0,fuelUnused=0;
    unsigned coolantDtc=0,airDtc=0,ambientDtc=0,fuelDtc=0;
    std::int64_t first=0,last=0;
    bool interrupted=false;
    void add(const TemperatureReading &c,const TemperatureReading &a,std::int64_t at,
             const TemperatureReading &outside=TemperatureReading(),const TemperatureReading &rail=TemperatureReading()){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(last&&at-last>3000){interrupted=true;return;}
        if(!receipts)first=at;
        ++receipts;last=at;
        auto collect=[](const TemperatureReading &r,Range &range,unsigned &missing,unsigned &invalid,unsigned &dtc){
            if(r.faultKnown){++dtc;range.stored=range.stored||r.storedFault;}
            if(!r.received)++missing;
            else if(!r.plausible)++invalid;
            else range.add(r.celsius,r.storedFault);
        };
        collect(c,coolant,coolantMissing,coolantInvalid,coolantDtc);
        collect(a,air,airMissing,airInvalid,airDtc);
        auto optional=[&](const TemperatureReading &r,Range &physical,Range &raw,unsigned &missing,unsigned &invalid,unsigned &unused,unsigned &dtc){
            if(r.received)raw.add(int(r.raw),false);
            if(r.notUsed){
                ++unused;
                if(r.faultKnown){++dtc;physical.stored=physical.stored||r.storedFault;}
            }else collect(r,physical,missing,invalid,dtc);
        };
        optional(outside,ambient,ambientRaw,ambientMissing,ambientInvalid,ambientUnused,ambientDtc);
        optional(rail,fuel,fuelRaw,fuelMissing,fuelInvalid,fuelUnused,fuelDtc);
    }
    bool ready(std::int64_t now)const{return !interrupted&&receipts>=3&&last-first>=500&&now>=last&&now-last<=3000;}
};
// DDBC5101: received pressure at idle, and during an operator-performed
// transient. Do not equate packet extrema to unseen ECU internal extrema.
struct MapTransient {
    Range idle,pressure,rpm;
    std::int64_t first=0,last=0,transientStart=0;
    bool started=false,interrupted=false,storedFault=false,faultUnknown=false;
    void add(bool valid,int kpa,int speed,bool closed,bool faultKnown,bool fault,std::int64_t at){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(!valid||speed<=0||(last&&at-last>3000)){interrupted=true;return;}
        if(!first)first=at;
        last=at;storedFault=storedFault||fault;faultUnknown=faultUnknown||!faultKnown;
        if(started){if(at>transientStart){pressure.add(kpa,fault);rpm.add(speed,false);}}
        else if(closed){idle.add(kpa,fault);}
        else idle.clearMeasurements();
    }
    bool start(std::int64_t now){
        if(interrupted||started||idle.count<3||now<last||now-last>3000)return false;
        started=true;transientStart=now;return true;
    }
    bool ready(std::int64_t now)const{return !interrupted&&started&&pressure.count>=3&&rpm.high>3500&&now>=last&&now-last<=3000;}
};
// DDBC5101: qualify only the documented received-pressure checks.
// A missing transient peak is inconclusive, not proof of a fault.
enum class LegacyMapVerdict { Incomplete, WithinObservedChecks, OutsideIdleReference };
inline LegacyMapVerdict legacyMapVerdict(const MapTransient &m,bool accepted,bool closed,
                                        std::int64_t now,int idleReference,int low,int high,int transientReference){
    if(!accepted||!closed||!m.ready(now)||m.idle.count<3||m.storedFault||m.faultUnknown||
       idleReference<1||idleReference>12||low>high)return LegacyMapVerdict::Incomplete;
    if(m.idle.low<low||m.idle.high>high)return LegacyMapVerdict::OutsideIdleReference;
    if(transientReference!=1&&transientReference!=2)return LegacyMapVerdict::Incomplete;
    const int upper=transientReference==1?70:90;
    return m.pressure.high>upper&&m.pressure.low<25?
        LegacyMapVerdict::WithinObservedChecks:LegacyMapVerdict::Incomplete;
}
// MEMS 3 block 61/00 temperatures and 61/06 pressure: preserve raw word
// and signed physical conversion, without assuming an OEM pass threshold.
struct StructuredRange {
    Range raw;
    std::uint64_t sequence=0;
    std::int64_t first=0,last=0;
    bool interrupted=false;
    void begin(std::uint64_t baseline){*this=StructuredRange();sequence=baseline;}
    void add(unsigned word,std::uint64_t seq,std::int64_t at){
        if(interrupted||seq<=sequence)return;
        if(word>65535u||at<=0||(last&&(at<last||at-last>3000))){interrupted=true;return;}
        if(!raw.count)first=at;
        raw.add(int(word),false);sequence=seq;last=at;
    }
    bool ready(std::int64_t now)const{return !interrupted&&raw.count>=3&&last-first>=500&&now>=last&&now-last<=3000;}
};
inline double mems3Temperature(unsigned word){return (double(word)-2730.0)/10.0;}
inline double mems3Pressure(unsigned word){return double(word)/100.0;}
// DDBC3907: voltage observation using the received 80/08 byte (0.1 V).
// Keep the test range distinct from a claim to reproduce the complete OEM tactic.
inline bool batteryRaw(const Mems16Na::SessionEvidence &s,const mems_data *complete,unsigned &raw){
    const auto a=Mems217::frame80(s);
    if(Mems217::present(a,8)){raw=a.bytes[8];return true;}
    if(complete&&!s.incompleteReceipt()){raw=complete->battery_voltage;return true;}
    return false;
}
enum class BatteryResult { Incomplete, BelowReference, WithinReference, AboveReference };
struct BatteryObservation {
    Range range;
    std::int64_t start=0,last=0;
    std::uint64_t total=0;
    bool interrupted=false;
    void add(bool stopped,bool available,unsigned raw,std::int64_t at){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(!stopped||!available||raw>255||(last&&at-last>3000)){interrupted=true;return;}
        if(!range.count)start=at;
        if(range.count>=1000000u){interrupted=true;return;}
        range.add(int(raw),false);total+=raw;last=at;
    }
    bool ready(std::int64_t now)const{
        return !interrupted&&range.count>=3&&last-start>=500&&now>=last&&now-last<=3000;
    }
    double meanV()const{return range.count?double(total)/(10.0*range.count):0.0;}
    BatteryResult result(std::int64_t now)const{
        if(!ready(now))return BatteryResult::Incomplete;
        if(total<110ull*range.count)return BatteryResult::BelowReference;
        if(total>160ull*range.count)return BatteryResult::AboveReference;
        return BatteryResult::WithinReference;
    }
};
// DDBC5703: guided observation of the ordinary 80/0B input. The
// operator identifies selector positions; no assumption about input polarity.
inline bool pnRaw(const Mems16Na::SessionEvidence &s,const mems_data *complete,unsigned &raw){
    const auto a=Mems217::frame80(s);
    if(Mems217::present(a,11))raw=a.bytes[11];
    else if(complete&&!s.incompleteReceipt())raw=complete->uk1;
    else return false;
    return raw<=255u&&(raw&(raw-1u))==0u;
}
// A/C request observation: ordinary 80/0C; no inferred polarity.
inline bool acSwitchRaw(const Mems16Na::SessionEvidence &s,const mems_data *complete,unsigned &raw){
    const auto a=Mems217::frame80(s);
    if(Mems217::present(a,12))raw=a.bytes[12];
    else if(complete&&!s.incompleteReceipt())raw=complete->park_neutral_switch;
    else return false;
    return raw<=1u;
}
enum class PnResult { Incomplete, ResponseObserved, NoChange, Inconsistent };
struct PnObservation {
    Range range;
    unsigned stages=0, mask=0;
    int positions[3]={0,0,0};
    std::int64_t start=0,firstAt=0,last=0;
    bool interrupted=false, measuring=false, unstable=false;
    void begin(std::int64_t at){
        if(interrupted||measuring||stages>=3||at<=0)return;
        range.clear();start=at;firstAt=last=0;measuring=true;
    }
    void add(bool stopped,bool available,unsigned raw,std::int64_t at){
        if(interrupted||!measuring||at<=start||(last&&at<=last))return;
        if(!stopped||!available||raw>255u||(raw&(raw-1u))!=0u||(last&&at-last>3000)){interrupted=true;return;}
        if(raw&&mask&&raw!=mask){interrupted=true;return;}
        if(raw)mask=raw;
        if(!range.count)firstAt=at;
        else if(int(raw)!=range.first)unstable=true;
        range.add(int(raw),false);last=at;
    }
    bool ready(std::int64_t now)const{
        return measuring&&!interrupted&&range.count>=3&&last-firstAt>=500&&now>=last&&now-last<=3000;
    }
    bool finish(std::int64_t now){
        if(!ready(now)||stages>=3)return false;
        positions[stages++]=range.last;measuring=false;return true;
    }
    PnResult result()const{
        if(interrupted||stages!=3)return PnResult::Incomplete;
        if(unstable||positions[0]!=positions[2])return PnResult::Inconsistent;
        return positions[0]==positions[1]?PnResult::NoChange:PnResult::ResponseObserved;
    }
};
// Operator-confirmed stationary full pedal sweep, independent of ECU identity.
// DDBC5704 BYPASS: regular, irregular or no signal. This host observer
// compares a confirmed vehicle reference only on the documented legacy raw scale.
// A sampled amplitude is not a certification of full physical travel.
enum class SweepChoice { Regular, Irregular, NoSignal };
enum class SweepResult { Incomplete, RegularObserved, IrregularReported, NoVariation, Contradictory };
enum class SweepReference { Unavailable, Below, Equal, Above };
struct ThrottleSweep {
    Range range;
    std::int64_t start=0,last=0;
    bool rising=false,falling=false,interrupted=false;
    void add(bool stopped,bool available,int value,std::int64_t at){
        if(interrupted||at<=0||(last&&at<=last))return;
        if(!stopped||!available||value<0||(last&&at-last>3000)){interrupted=true;return;}
        if(!range.count)start=at;
        else {rising=rising||value>range.last;falling=falling||value<range.last;}
        range.add(value,false);last=at;
    }
    bool ready(std::int64_t now)const{
        return !interrupted&&range.count>=3&&last-start>=500&&now>=last&&now-last<=3000;
    }
    // DAVP0027 legacy parameter 7: one-byte value, factor 1, range 0..254.
    // Compare observed extrema only; never compare MEMS3 millivolts or 0xff.
    SweepReference referenceComparison(bool legacyScale,int threshold,std::int64_t now)const{
        if(!legacyScale||(threshold!=100&&threshold!=130)||!ready(now)||
           range.low<0||range.high>254||!rising||!falling)return SweepReference::Unavailable;
        const int amplitude=range.high-range.low;
        return amplitude<threshold?SweepReference::Below:amplitude>threshold?SweepReference::Above:SweepReference::Equal;
    }
    // The operator confirms pedal movement, not the electrical verdict.
    SweepResult automaticResult(bool physicalSweepConfirmed,std::int64_t now)const{
        if(!physicalSweepConfirmed||!ready(now))return SweepResult::Incomplete;
        if(!range.changed())return SweepResult::NoVariation;
        return rising&&falling?SweepResult::RegularObserved:SweepResult::Incomplete;
    }
    SweepResult result(SweepChoice choice,std::int64_t now)const{
        if(!ready(now))return SweepResult::Incomplete;
        if(choice==SweepChoice::NoSignal)return range.changed()?SweepResult::Contradictory:SweepResult::NoVariation;
        if(choice==SweepChoice::Irregular)return SweepResult::IrregularReported;
        return rising&&falling?SweepResult::RegularObserved:SweepResult::Contradictory;
    }
};
// DAVP0011 reads four DTC0 masks (01/02/10/20). Preserve their
// individual observations without assuming a circuit for an unknown bit.
// Elapsed times describe received frames, not ECU-internal detection times.
struct LegacyTemperatureRecurrence {
    unsigned before=0,after=0,seen=0,samples=0;
    bool baselineKnown=false;
    unsigned hits[4]={0,0,0,0};
    std::int64_t firstMs[4]={-1,-1,-1,-1};
    std::int64_t lastMs=-1;
    static unsigned mask(unsigned i){return i==0?1u:i==1?2u:i==2?0x10u:i==3?0x20u:0u;}
    void baseline(unsigned value){*this=LegacyTemperatureRecurrence();if(value<=255){before=value;baselineKnown=true;}}
    bool add(unsigned value,std::int64_t elapsed){
        if(!baselineKnown||value>255||elapsed<0||elapsed<=lastMs)return false;
        after=value;seen|=value;lastMs=elapsed;++samples;
        for(unsigned i=0;i<4;++i)if(value&mask(i)){
            if(!hits[i])firstMs[i]=elapsed;
            ++hits[i];
        }
        return true;
    }
    bool complete()const{return baselineKnown&&samples>=2&&lastMs>=10000;}
};
// DDBC3902 CHECKENGINETYPE standard table, not XDEV. Reference only;
// DDBC6901 uses the negative battery lead, not direct load current.
// DDBC5601 MEASUREDUALFAN selects 1D for the series circuit.
// Parallel command mapping is not established. Separate manual comparison only; unknown installations remain free measurements.
struct LegacyCurrentRange {int low,high;constexpr LegacyCurrentRange(int l=0,int h=0):low(l),high(h){}};
inline LegacyCurrentRange legacyCurrentRange(int output,bool standardBatteryReference,bool seriesFans=false){
    if(!standardBatteryReference)return {};
    if(seriesFans)return output==2?LegacyCurrentRange{2000,50000}:LegacyCurrentRange{};
    switch(output){
    case 2:case 3:return {5000,80000};
    case 4:return {500,8000};
    case 5:case 14:return {100,1000};
    case 12:return {1000,10000};
    case 13:return {0,10000};
    case 15:return {2000,10000};
    default:return {};
    }
}
// DDBC3902 XDEV ASN assignments 17..32, ISO0008 47550691..47550977.
// Select only the explicitly confirmed XDEV reference; no combined-fan range is assigned here.
inline LegacyCurrentRange legacyXdevCurrentRange(int output){
    switch(output){
    case 2:case 3:return {10000,100000};
    case 4:return {500,8000};
    case 5:return {100,1000};
    case 12:return {1000,10000};
    case 13:return {0,10000};
    case 14:return {400,1000};
    case 15:return {3000,10000};
    default:return {};
    }
}
enum class LegacyCurrentComparison {Unavailable,Below,Within,Above};
inline LegacyCurrentRange legacyParallelFanCurrentRange(bool standardParallelReference){
    return standardParallelReference?LegacyCurrentRange{6500,100000}:LegacyCurrentRange{};
}
// DDBC5601 MEASUREFAN2: force output 1E, $SPARRFANMIN/MAX.
inline LegacyCurrentRange legacyActiveParallelFanRange(int output,bool standardParallelReference){
    return legacyParallelFanCurrentRange(output==3&&standardParallelReference);
}
inline LegacyCurrentComparison legacyCurrentComparisonForRange(LegacyCurrentRange range,int beforeMa,int activeMa){
    if(!range.high||beforeMa<0||activeMa<beforeMa||activeMa>500000)return LegacyCurrentComparison::Unavailable;
    const int delta=activeMa-beforeMa;
    return delta<range.low?LegacyCurrentComparison::Below:delta>range.high?LegacyCurrentComparison::Above:LegacyCurrentComparison::Within;
}
inline LegacyCurrentComparison legacyCurrentComparison(int output,bool standardBatteryReference,int beforeMa,int activeMa,bool seriesFans=false){
    return legacyCurrentComparisonForRange(legacyCurrentRange(output,standardBatteryReference,seriesFans),beforeMa,activeMa);
}
// Active host check for the mechanical non-bypass throttle stepper.
// Existing FB/FD/FE/F4 protocol; three counts is a bounded host choice,
// not the manufacturer's DAVP0008 scan or a physical end-stop calibration.
struct LegacyStepperSample {
    bool stopped=false;
    unsigned tps=0;
};
struct LegacyStepperCycle {
    bool attempted=false,released=false,positionRestored=false,complete=false,communicationLost=false,interrupted=false;
    int initial=-1,target=-1,position=-1;
    int tpsInitial=-1,tpsTarget=-1,tpsReturned=-1;
    Range tps;
    unsigned outward=0,returning=0;
};
template<class ReadPosition,class ReadSample,class Step,class Release,class Cancelled>
LegacyStepperCycle runLegacyStepperCycle(ReadPosition readPosition,ReadSample readSample,Step step,Release release,Cancelled cancelled){
    LegacyStepperCycle out;
    constexpr unsigned travel=3;
    unsigned position=0;
    LegacyStepperSample sample;
    const auto fresh=[&](){
        if(cancelled()){out.interrupted=true;return false;}
        if(!readSample(sample)){out.communicationLost=true;return false;}
        if(cancelled()||!sample.stopped||sample.tps>254){out.interrupted=true;return false;}
        out.tps.add(int(sample.tps),false);return true;
    };
    if(cancelled()){out.interrupted=true;return out;}
    if(!readPosition(position)){out.communicationLost=true;return out;}
    if(position>IAC_MAXIMUM||!fresh())return out;
    out.initial=out.position=int(position);
    out.tpsInitial=int(sample.tps);
    out.target=out.initial<=IAC_MAXIMUM-int(travel)?out.initial+int(travel):out.initial-int(travel);
    const auto go=[&](int target,unsigned &commands){
        while(out.position!=target&&commands<travel){
            if(cancelled()){out.interrupted=true;return false;}
            const int previous=out.position;const bool opening=target>previous;
            ++commands;out.attempted=true;
            if(!step(opening)){out.communicationLost=true;return false;}
            if(cancelled()){out.interrupted=true;return false;}
            if(!readPosition(position)){out.communicationLost=true;return false;}
            out.position=int(position);
            if(position>IAC_MAXIMUM||(opening?(out.position<=previous||out.position>target):(out.position>=previous||out.position<target)))return false;
            if(!fresh())return false;
        }
        return out.position==target;
    };
    if(go(out.target,out.outward)){
        out.tpsTarget=int(sample.tps);
        if(go(out.initial,out.returning)){
            out.positionRestored=true;
            out.tpsReturned=int(sample.tps);
        }
    }
    // Do not move again after cancellation, unexpected position or missing reply.
    // Always try to release our own force, even if a command's receipt was lost.
    if(out.attempted)out.released=release();
    if(cancelled())out.interrupted=true;
    out.complete=out.attempted&&out.positionRestored&&out.released&&!out.interrupted&&!out.communicationLost;
    return out;
}
struct Observation {
    Range air,tps,map;
    bool valid=false,switchKnown=false,lastIdle=false;
    unsigned transitions=0;
    void reset(){*this=Observation();}
    void observe(const Sample &s){
        if(!s.valid){
            valid=false;air.clearMeasurements();tps.clearMeasurements();map.clearMeasurements();
            switchKnown=false;lastIdle=false;transitions=0;return;
        }
        valid=true;
        // A received DTC is independent of the corresponding physical
        // measurement and of the stationary throttle progression test.
        air.stored=air.stored||s.airStored;
        tps.stored=tps.stored||s.tpsStored;
        map.stored=map.stored||s.mapStored;
        if(s.airValid)air.add(s.air,s.airStored);else air.clearMeasurements();
        // Only observe throttle progression and idle-state transitions with
        // the engine stopped. Restarting discards progression, not a DTC.
        if(!s.stationary){tps.clearMeasurements();switchKnown=false;transitions=0;}
        else {
            if(s.tpsValid)tps.add(int(s.tps),s.tpsStored);else tps.clearMeasurements();
            if(s.switchValid){
                if(switchKnown&&lastIdle!=s.idle&&transitions<1000000u)++transitions;
                lastIdle=s.idle;switchKnown=true;
            }else {switchKnown=false;transitions=0;}
        }
        if(s.mapValid)map.add(int(s.map),s.mapStored);else map.clearMeasurements();
    }
    bool switchResponse()const{return switchKnown&&transitions>=2&&tps.changed()&&!tps.stored;}
};
}
