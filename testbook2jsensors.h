#pragma once
#include "mems2jprotocol.h"
#include "mems_structured_sample_qt.h"
#include <cmath>
namespace TestBook2JSensors {
enum class Vehicle { Mini, R3R8, R17KV6, PR3 };
// DDBR3902 SETMILEAGE values (lot 133); explicit operator selection.
enum class MileageBand { Under100=1, From100To500=2, Over500=3 };
enum class Verdict { Incomplete, Within, Outside, Indeterminate };
enum class MapFault { Unknown, Clear, Present };
// ISO0008 LASTPOST.TSG GENERALCHECKS: externally entered minimum of
// the applicable supply points (V) or signal-to-ground isolation (kOhm).
// A negative supply reading is below reference; resistance cannot be negative.
inline Verdict lastPostMeasurementVerdict(bool supply,double value){
    if(!std::isfinite(value)||(!supply&&value<0))return Verdict::Incomplete;
    return value>=(supply?11.7:10.0)?Verdict::Within:Verdict::Outside;
}
// ISO0008 DIAGTEXT/DDBR5913.TSG v1.15, RESULTS4/RESULTS6.
// These limits classify the returned charge value, not physical operation
// or the age of the stored result. Never use live dwell reference limits.
inline QList<int> coilOrder(int topology){
    if(topology==4)return {1,2};
    if(topology==6)return {3,1,2};
    return {};
}
inline Verdict coilChargeVerdict(const QVariantMap &report,int *charge=nullptr){
    if(report.value("interrupted").toBool()||report.value("recovery_required").toBool()||
       !report.value("routine_return_confirmed").toBool())return Verdict::Incomplete;
    const auto read=report.value("coil_testbook_result").toMap();
    bool ok=false;
    const int value=read.value("charge_testbook_us").toInt(&ok);
    if(read.value("read_state").toString()!=QStringLiteral("received")||!ok)return Verdict::Incomplete;
    if(charge)*charge=value;
    return value>=1300&&value<=8400?Verdict::Within:Verdict::Outside;
}
// DDBR3902 MINI/MINIMILE3 and PR3 mileage assignments; DDBR5101 kPa.
// Keep the existing R3R8 reference separate from PR3.
inline void mapLimits(Vehicle vehicle,double &low,double &high,MileageBand mileage=MileageBand::Under100){
    switch(vehicle){
    case Vehicle::Mini:
        low=mileage==MileageBand::Over500?29:32;
        high=mileage==MileageBand::Over500?44:48;break;
    case Vehicle::R3R8: low=34;high=44;break;
    case Vehicle::R17KV6: low=30;high=50;break;
    case Vehicle::PR3:
        low=mileage==MileageBand::Over500?30:mileage==MileageBand::From100To500?32:34;
        high=mileage==MileageBand::Over500?40:mileage==MileageBand::From100To500?42:44;break;
    }
}
inline MapFault mapFault(const QVariantMap &v,qint64 now){
    const QString key=QStringLiteral("faults_raw");
    if(!MemsStructuredSample::currentFaultRead(v,now))return MapFault::Unknown;
    const auto p=MemsStructuredSample::diagnosticPayload(v.value(key));
    if(!Mems2JProtocol::isFaultPayload(p))return MapFault::Unknown;
    if((p.size()>13&&(quint8(p.at(13))&1u))||
       (p.size()>23&&(quint8(p.at(23))&8u)))return MapFault::Present;
    return Mems2JProtocol::faultReportReceipt(v,now).complete?MapFault::Clear:MapFault::Unknown;
}
struct Reading {double value=0;qint64 at=0;qulonglong sequence=0;};
inline bool reading(const QVariantMap &v,const QString &key,qint64 now,Reading &out){
    if(v.value(QStringLiteral("_terminal_receipt")).toBool()||
       !MemsStructuredSample::fieldFresh(v,key,now)||
       !v.value(QStringLiteral("_measurement_available")).toMap().value(key).toBool())return false;
    bool ok=false;const double n=v.value(key).toDouble(&ok);
    const auto seq=MemsStructuredSample::fieldReceiptSequence(v,key);
    if(!ok||!std::isfinite(n)||n<0||!seq)return false;
    out={n,MemsStructuredSample::receivedAt(v,key),seq};return true;
}
struct Series {
    qint64 start=0,last=0;
    qulonglong sequence=0;
    int count=0;
    double sum=0,minimum=0,maximum=0;
    bool interrupted=false;
    void begin(qulonglong baseline){*this=Series{};sequence=baseline;}
    void add(const Reading &r){
        if(interrupted||r.sequence<=sequence)return;
        if(!std::isfinite(r.value)||r.value<0||r.at<=0||
           (count&&(r.at<last||r.at-last>3000))){interrupted=true;return;}
        sequence=r.sequence;
        if(!count){start=r.at;minimum=maximum=r.value;}
        else{minimum=qMin(minimum,r.value);maximum=qMax(maximum,r.value);}
        last=r.at;sum+=r.value;++count;
    }
    bool current(qint64 now)const{return !interrupted&&count>=2&&MemsStructuredSample::fresh(last,now);}
    double mean()const{return count?sum/count:0;}
};
// ISO0008 DDBR3902 vehicle parameters for DDBR4301 warm-up.
// 4000/4002 are the ECU temperatures, not proof of physical sensor health.
inline bool warmupTargets(int profile,int &coolant,int &oil){
    switch(profile){
    case 0: coolant=85;oil=88;return true; // Mini
    case 1: coolant=88;oil=70;return true; // PR3/R3R8
    case 2: coolant=85;oil=80;return true; // R17 KV6
    default:return false;
    }
}
inline bool warmupWord(const QVariantMap &v,qint64 now,const QString &key,quint8 id,
                       qulonglong baseline,qint64 startedAt,Reading &out){
    if(v.value("_terminal_receipt").toBool()||
       !MemsStructuredSample::fieldFresh(v,key,now)||
       !v.value("_measurement_available").toMap().value(key).toBool()||
       v.value("_measurement_sources").toMap().value(key).toUInt()!=id)return false;
    bool ok=false;const double value=v.value(key).toDouble(&ok);
    const auto seq=MemsStructuredSample::fieldReceiptSequence(v,key);
    const auto at=MemsStructuredSample::receivedAt(v,key);
    const QString block=QStringLiteral("%1").arg(id,2,16,QLatin1Char('0')).toUpper();
    const auto packet=v.value("_measurement_packets").toMap().value(block).toByteArray();
    const auto packetAt=v.value("_measurement_packets_at").toMap().value(block).toLongLong();
    if(!ok||!std::isfinite(value)||!seq||seq<=baseline||at<startedAt||
       !v.value("_measurement_block_available").toMap().value(block).toBool()||
       packet.size()<4||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=id||
       v.value("_measurement_packets_sequence").toMap().value(block).toULongLong()!=seq||
       packetAt<startedAt||packetAt>at||!MemsStructuredSample::fresh(packetAt,now))return false;
    const unsigned raw=(unsigned(quint8(packet.at(2)))<<8)|quint8(packet.at(3));
    const int signedRaw=raw<0x8000u?int(raw):int(raw)-65536;
    const double expected=(id==0x09)?double(signedRaw):signedRaw*0.1-273.2;
    if(signedRaw<0||std::abs(value-expected)>0.00001)return false;
    out={value,at,seq};return true;
}
struct WarmupObservation {
    Reading rpm,coolant,oil;
    bool coolantReceived=false,oilReceived=false;
    bool targetsReached(int coolantTarget,int oilTarget)const{
        return coolantReceived&&oilReceived&&qRound(coolant.value*10)>=coolantTarget*10&&
            qRound(oil.value*10)>=oilTarget*10;
    }
};
// DDBR4301: coolant first, then oil. DAUU0017 timer parameter 240,
// seconds display confirmed in the original executable. Monotonic host clock;
// live monitoring and simultaneous final qualification are host adaptations.
struct WarmupProgress {
    static constexpr qint64 oilWaitMs=240000;
    bool coolantReached=false;
    qint64 oilReadAfterMs=-1;
    qulonglong initialOilSequence=0;
    bool observe(const WarmupObservation &sample,int coolantTarget,int oilTarget,qint64 elapsedMs,qint64 nowWallMs){
        if(!coolantReached&&sample.coolantReceived&&qRound(sample.coolant.value*10)>=coolantTarget*10)
            coolantReached=true;
        if(!coolantReached||!sample.oilReceived)return false;
        if(oilReadAfterMs<0&&qRound(sample.oil.value*10)<oilTarget*10){
            oilReadAfterMs=elapsedMs+oilWaitMs;
            initialOilSequence=sample.oil.sequence;
            return false;
        }
        if(oilReadAfterMs>=0){
            if(elapsedMs<oilReadAfterMs||sample.oil.sequence<=initialOilSequence)return false;
            // A queued receipt acquired before the deadline cannot qualify
            // merely because its UI callback runs after the deadline.
            if(sample.oil.at<=0||sample.oil.at>nowWallMs||
               nowWallMs-sample.oil.at>elapsedMs-oilReadAfterMs)return false;
        }
        return sample.targetsReached(coolantTarget,oilTarget);
    }
};
// Host watchdog, separate from the constructor's oil timer.
inline const char *warmupMissingData(qint64 elapsedMs,qint64 lastCoolantMs,qint64 lastOilMs,bool coolantReached){
    if(elapsedMs-lastCoolantMs>15000)return "coolant_receipt_timeout";
    if(coolantReached&&elapsedMs-lastOilMs>15000)return "oil_receipt_timeout";
    return nullptr;
}
inline bool warmupCycle(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,WarmupObservation &out){
    Reading started,rpm,coolant,oil;
    if(!reading(v,QStringLiteral("engine_started"),now,started)||started.value!=1||
       started.sequence<=baseline||started.at<startedAt||
       v.value("_measurement_sources").toMap().value("engine_started").toUInt()!=0x14u||
       !warmupWord(v,now,QStringLiteral("rpm"),0x09,baseline,startedAt,rpm)||
       rpm.value<600||rpm.sequence!=started.sequence+1)return false;
    const QString stateBlock=QStringLiteral("14");
    const auto packet=v.value("_measurement_packets").toMap().value(stateBlock).toByteArray();
    const auto packetAt=v.value("_measurement_packets_at").toMap().value(stateBlock).toLongLong();
    if(!v.value("_measurement_block_available").toMap().value(stateBlock).toBool()||
       packet.size()<3||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=0x14||
       !(quint8(packet.at(2))&0x10u)||
       v.value("_measurement_packets_sequence").toMap().value(stateBlock).toULongLong()!=started.sequence||
       packetAt<startedAt||packetAt>started.at||!MemsStructuredSample::fresh(packetAt,now))return false;
    WarmupObservation next;next.rpm=rpm;
    next.coolantReceived=warmupWord(v,now,QStringLiteral("coolant_c"),0x01,baseline,startedAt,coolant)&&
        coolant.sequence==rpm.sequence+1;
    next.oilReceived=warmupWord(v,now,QStringLiteral("oil_c"),0x02,baseline,startedAt,oil)&&
        oil.sequence==rpm.sequence+2;
    if(next.coolantReceived)next.coolant=coolant;
    if(next.oilReceived)next.oil=oil;
    out=next;return true;
}
// TestBook DAVP0046 descriptor indices 50/51 use 61/11 payload byte
// zero with masks 02/04 and scaling 1/2, 1/4. These are raw constructor
// values, NOT the application's inverted secondary_sync interpretation.
// DDBR5305 ECRANKING uses min(4051)==1; CHECKSYNC uses avg(4052)==1.
// Keep the original result separate from the independent live signal diagnosis.
enum class ConstructorCrankVerdict { Incomplete, CrankPassed, CrankFailed, IntermittentFault };
inline ConstructorCrankVerdict constructorCrankVerdict(bool started,int samples4051,int minimum4051,
                                                       bool received4052,int value4052){
    if(started){
        if(!received4052||(value4052!=0&&value4052!=1))return ConstructorCrankVerdict::Incomplete;
        return value4052==1?ConstructorCrankVerdict::CrankPassed:ConstructorCrankVerdict::IntermittentFault;
    }
    if(samples4051<4||(minimum4051!=0&&minimum4051!=1))return ConstructorCrankVerdict::Incomplete;
    return minimum4051==1?ConstructorCrankVerdict::CrankPassed:ConstructorCrankVerdict::CrankFailed;
}
inline bool constructorCrankRaw(const QVariantMap &v,qint64 now,int &id4051,int &id4052,qulonglong &seq){
    Reading secondary,loss;
    if(!reading(v,QStringLiteral("secondary_sync"),now,secondary)||
       !reading(v,QStringLiteral("sync_loss_logged"),now,loss)||secondary.sequence!=loss.sequence)return false;
    const auto p=v.value(QStringLiteral("_measurement_packets")).toMap().value(QStringLiteral("11")).toByteArray();
    seq=v.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(QStringLiteral("11")).toULongLong();
    if(p.size()<3||quint8(p.at(0))!=0x61||quint8(p.at(1))!=0x11||!seq||seq!=secondary.sequence)return false;
    id4051=(quint8(p.at(2))&2u)?1:0;id4052=(quint8(p.at(2))&4u)?1:0;
    return true;
}
// DDBR3906 global 4050: DAVP0046 descriptor 49, group 11, data byte
// zero, mask 01. Use a fresh consecutive stopped/cranking-state, RPM,
// synchronization cycle. The 600 rpm qualification is a host adaptation.
inline bool constructorCamCycle(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,int &id4050,double &rpmValue){
    Reading started,rpm,sync;
    if(!reading(v,QStringLiteral("engine_started"),now,started)||
       !reading(v,QStringLiteral("rpm"),now,rpm)||
       !reading(v,QStringLiteral("primary_sync"),now,sync))return false;
    const auto sources=v.value(QStringLiteral("_measurement_sources")).toMap();
    if(started.value!=1||rpm.value<600||started.sequence<=baseline||
       started.at<startedAt||rpm.at<startedAt||sync.at<startedAt||
       rpm.sequence!=started.sequence+1||sync.sequence!=rpm.sequence+1||
       sources.value(QStringLiteral("engine_started")).toUInt()!=0x14u||
       sources.value(QStringLiteral("rpm")).toUInt()!=0x09u||
       sources.value(QStringLiteral("primary_sync")).toUInt()!=0x11u)return false;
    // The retained positive packets must still be current and belong to
    // these exact three field receipts, not an earlier acquisition attempt.
    const auto packets=v.value(QStringLiteral("_measurement_packets")).toMap();
    const auto sequences=v.value(QStringLiteral("_measurement_packets_sequence")).toMap();
    const auto times=v.value(QStringLiteral("_measurement_packets_at")).toMap();
    const auto available=v.value(QStringLiteral("_measurement_block_available")).toMap();
    const auto matches=[&](const QString &key,quint8 id,const Reading &r,int minSize){
        const auto p=packets.value(key).toByteArray();
        const auto at=times.value(key).toLongLong();
        return available.value(key).toBool()&&p.size()>=minSize&&
            quint8(p.at(0))==0x61&&quint8(p.at(1))==id&&
            sequences.value(key).toULongLong()==r.sequence&&
            at>=startedAt&&at<=r.at&&MemsStructuredSample::fresh(at,now);
    };
    if(!matches(QStringLiteral("14"),0x14,started,3)||
       !matches(QStringLiteral("09"),0x09,rpm,4)||
       !matches(QStringLiteral("11"),0x11,sync,3))return false;
    const auto packet=packets.value(QStringLiteral("11")).toByteArray();
    const int raw=(quint8(packet.at(2))&1u)?1:0;
    if(sync.value!=1-raw)return false;
    id4050=raw;rpmValue=rpm.value;return true;
}
// Independent live-signal observation; never equate it with the original
// constructor branch names.
enum class CrankVerdict { Incomplete, NoSpeed, NoPrimarySync, SyncLossObserved, SyncObserved, SpeedOnly };
struct CrankObservation {
    qulonglong baseline=0,lastSequence=0;
    int samples=0,rotating=0,synchronized=0,unsynchronized=0,zeroCranking=0;
    double maxRpm=0;
    bool lastSync=false,wasSynchronized=false,lostSync=false,logged=false,loggedTransition=false;
    int previousLog=-1;
    int constructorSamples=0,constructorMinimum=1,constructorLast4052=0;
    qulonglong constructorSequence=0;
    bool constructorReceived4052=false,engineStartedObserved=false;
    void begin(qulonglong seq){*this=CrankObservation{};baseline=seq;lastSequence=seq;}
    void observe(const QVariantMap &v,qint64 now){
        Reading crank,started,rpm,primary,loss;
        const auto sources=v.value(QStringLiteral("_measurement_sources")).toMap();
        if(!reading(v,QStringLiteral("engine_cranking"),now,crank)||
           !reading(v,QStringLiteral("engine_started"),now,started)||
           !reading(v,QStringLiteral("rpm"),now,rpm)||
           !reading(v,QStringLiteral("primary_sync"),now,primary)||
           !reading(v,QStringLiteral("sync_loss_logged"),now,loss))return;
        if(crank.sequence<=baseline||crank.sequence!=started.sequence||
           rpm.sequence!=crank.sequence+1||primary.sequence!=rpm.sequence+1||
           loss.sequence!=primary.sequence||primary.sequence<=lastSequence||
           sources.value(QStringLiteral("rpm")).toUInt()!=0x09u||
           sources.value(QStringLiteral("engine_cranking")).toUInt()!=0x14u||
           sources.value(QStringLiteral("primary_sync")).toUInt()!=0x11u)return;
        if((crank.value!=0&&crank.value!=1)||(started.value!=0&&started.value!=1)||
           (primary.value!=0&&primary.value!=1)||(loss.value!=0&&loss.value!=1))return;
        lastSequence=primary.sequence;
        // A stopped engine never supplies a negative synchronization verdict.
        if(crank.value==0&&started.value==0){wasSynchronized=false;previousLog=int(loss.value);return;}
        ++samples;maxRpm=qMax(maxRpm,rpm.value);
        int a=0,b=0;qulonglong seq=0;
        if(constructorCrankRaw(v,now,a,b,seq)&&seq==primary.sequence&&seq>constructorSequence){
            constructorSequence=seq;
            if(crank.value==1&&constructorSamples<4){++constructorSamples;constructorMinimum=qMin(constructorMinimum,a);}
            if(started.value==1){
                engineStartedObserved=true;
                // CHECKSYNC requests one sample. Do not overwrite that
                // result with a later, potentially intermittent state.
                if(!constructorReceived4052){constructorLast4052=b;constructorReceived4052=true;}
            }
        }
        if(loss.value==1){logged=true;if(previousLog==0)loggedTransition=true;}
        previousLog=int(loss.value);
        if(rpm.value==0){if(crank.value==1)++zeroCranking;wasSynchronized=false;return;}
        ++rotating;lastSync=primary.value==1;
        if(lastSync)++synchronized;else{++unsynchronized;if(wasSynchronized)lostSync=true;}
        wasSynchronized=lastSync;
    }
    CrankVerdict verdict(bool attemptConfirmed)const{
        if(!attemptConfirmed||!samples)return CrankVerdict::Incomplete;
        if(lostSync||loggedTransition)return CrankVerdict::SyncLossObserved;
        if(!rotating)return zeroCranking>=2?CrankVerdict::NoSpeed:CrankVerdict::Incomplete;
        if(!synchronized)return unsynchronized>=2?CrankVerdict::NoPrimarySync:CrankVerdict::SpeedOnly;
        return CrankVerdict::SyncObserved;
    }
};
// DAVP0046 descriptors 41/43: local ID 0F, byte 0, masks 02/08.
inline bool switchReading(const QVariantMap &v,bool ignition,qint64 now,Reading &out){
    const QString key=ignition?QStringLiteral("ignition_on"):QStringLiteral("ac_requested");
    if(!reading(v,key,now,out)||(out.value!=0&&out.value!=1))return false;
    const auto packet=v.value(QStringLiteral("_measurement_packets")).toMap().value(QStringLiteral("0F")).toByteArray();
    const auto seq=v.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(QStringLiteral("0F")).toULongLong();
    if(packet.size()<3||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=0x0f||seq!=out.sequence)return false;
    return out.value==((quint8(packet.at(2))&(ignition?2u:8u))?1:0);
}
// Passive observation only: the 21/15 request bit is not main-relay feedback.
inline bool powerdownRequestReading(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,Reading &out){
    const auto key=QStringLiteral("output_request_extended_powerdown");
    const auto block=QStringLiteral("15");
    Reading candidate;
    if(!reading(v,key,now,candidate)||
       candidate.sequence<=baseline||candidate.at<startedAt||(candidate.value!=0&&candidate.value!=1)||
       v.value(QStringLiteral("_measurement_sources")).toMap().value(key).toUInt()!=0x15u||
       !v.value(QStringLiteral("_measurement_block_available")).toMap().value(block).toBool())return false;
    const auto packet=v.value(QStringLiteral("_measurement_packets")).toMap().value(block).toByteArray();
    const auto seq=v.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(block).toULongLong();
    const auto packetAt=v.value(QStringLiteral("_measurement_packets_at")).toMap().value(block).toLongLong();
    if(packet.size()<4||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=0x15||
       seq!=candidate.sequence||packetAt<startedAt||packetAt>candidate.at||
       !MemsStructuredSample::fresh(packetAt,now)||
       candidate.value!=((quint8(packet.at(3))&1u)?1:0))return false;
    out=candidate;return true;
}
// DRIVESW6: descriptor 44, local ID 0F, mask 0x10. No P/N/D polarity inferred.
inline bool driveSwitchReading(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,Reading &out){
    const auto key=QStringLiteral("drive_neutral_input"),block=QStringLiteral("0F");
    Reading candidate;
    if(!reading(v,key,now,candidate)||candidate.sequence<=baseline||candidate.at<startedAt||
       (candidate.value!=0&&candidate.value!=1)||
       v.value(QStringLiteral("_measurement_sources")).toMap().value(key).toUInt()!=0x0fu||
       !v.value(QStringLiteral("_measurement_block_available")).toMap().value(block).toBool())return false;
    const auto packet=v.value(QStringLiteral("_measurement_packets")).toMap().value(block).toByteArray();
    const auto seq=v.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(block).toULongLong();
    const auto at=v.value(QStringLiteral("_measurement_packets_at")).toMap().value(block).toLongLong();
    if(packet.size()<3||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=0x0f||
       seq!=candidate.sequence||at<startedAt||at>candidate.at||!MemsStructuredSample::fresh(at,now)||
       !(quint8(packet.at(2))&0x02u)||candidate.value!=((quint8(packet.at(2))&0x10u)?1:0))return false;
    out=candidate;return true;
}
// FANSWI6: descriptor 42, local ID 0F, mask 0x04.
inline bool fanRequestReading(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,Reading &out){
    const auto key=QStringLiteral("fan_request_input"),block=QStringLiteral("0F");
    Reading candidate;
    if(!reading(v,key,now,candidate)||candidate.sequence<=baseline||candidate.at<startedAt||
       (candidate.value!=0&&candidate.value!=1)||
       v.value(QStringLiteral("_measurement_sources")).toMap().value(key).toUInt()!=0x0fu||
       !v.value(QStringLiteral("_measurement_block_available")).toMap().value(block).toBool())return false;
    const auto packet=v.value(QStringLiteral("_measurement_packets")).toMap().value(block).toByteArray();
    const auto seq=v.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(block).toULongLong();
    const auto at=v.value(QStringLiteral("_measurement_packets_at")).toMap().value(block).toLongLong();
    if(packet.size()<3||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=0x0f||
       seq!=candidate.sequence||at<startedAt||at>candidate.at||!MemsStructuredSample::fresh(at,now)||
       !(quint8(packet.at(2))&0x02u)||candidate.value!=((quint8(packet.at(2))&0x04u)?1:0))return false;
    out=candidate;return true;
}
inline bool driveSwitchChanged(const Series &series,qint64 now){
    return series.current(now)&&series.minimum==0&&series.maximum==1;
}
// Count only receipts inside the operator-confirmed acquisition window.
inline bool switchWindowContains(const Reading &r,qint64 start,int duration){
    return start>0&&duration>0&&r.at>=start&&r.at-start<=duration;
}
inline bool switchWindowComplete(const Series &s,qint64 start,int duration){
    return start>0&&duration>0&&!s.interrupted&&s.count>=2&&
        s.start>=start&&s.start-start<=duration/2&&
        s.last>=s.start&&s.last-start>=duration/2&&s.last-start<=duration;
}
// DDBR3908.SS, DAUU0017 PAR 10; elapsed host monotonic time after link close.
inline bool ignitionCycleDelayComplete(qint64 elapsedMs){return elapsedMs>=10000;}
// The second ignition phase is accepted only from the same restart token.
inline bool linkRestartConfirmed(const QVariantMap &report){
    return report.value(QStringLiteral("link_recovery_only")).toBool()&&
        report.value(QStringLiteral("link_closed")).toBool()&&
        report.value(QStringLiteral("link_reinitialized")).toBool()&&
        report.value(QStringLiteral("link_recovery_complete")).toBool()&&
        !report.value(QStringLiteral("interrupted")).toBool()&&
        !report.value(QStringLiteral("recovery_required")).toBool();
}
inline bool switchRestartSeries(const QVariantMap &report,Series &out,bool timedIgnitionCycle=false){
    if(timedIgnitionCycle){
        bool ok=false;const auto elapsed=report.value(QStringLiteral("off_wait_ms")).toLongLong(&ok);
        if(!ok||!ignitionCycleDelayComplete(elapsed))return false;
    }
    if(!report.value(QStringLiteral("link_closed")).toBool()||
       !report.value(QStringLiteral("link_reinitialized")).toBool()||
       !report.value(QStringLiteral("engine_stopped")).toBool()||
       !report.value(QStringLiteral("phase2_complete")).toBool())return false;
    bool n=false,lo=false,hi=false;
    const int count=report.value(QStringLiteral("count")).toInt(&n);
    const double minimum=report.value(QStringLiteral("minimum")).toDouble(&lo);
    const double maximum=report.value(QStringLiteral("maximum")).toDouble(&hi);
    if(!n||!lo||!hi||count<2||(minimum!=0&&minimum!=1)||(maximum!=0&&maximum!=1)||minimum>maximum)return false;
    out=Series{};out.count=count;out.minimum=minimum;out.maximum=maximum;return true;
}
inline Verdict switchVerdict(const Series &s,bool expected,int minimumSamples){
    if(s.interrupted||s.count<minimumSamples||(s.minimum!=0&&s.minimum!=1)||(s.maximum!=0&&s.maximum!=1))return Verdict::Incomplete;
    if(s.minimum!=s.maximum)return Verdict::Indeterminate;
    return s.minimum==(expected?1:0)?Verdict::Within:Verdict::Outside;
}
// DDBR3902.SS assigns string bounds to these outputs.
// DDBR6901 uses an external clamp, not amperage returned by the ECU.
inline bool currentReference(int profile,quint8 output,double &low,double &high){
    if(profile<0||profile>2)return false; // Mini, PR3, R17KV6
    switch(output){
    case 0xa1:low=1;high=12;return true;
    case 0xa3:low=0.7;high=10;return true;
    case 0xa4:low=1;high=20;return true;
    case 0xa5:low=1;high=25;return true;
    case 0xa6:if(profile==2)return false;low=0.5;high=7;return true;
    case 0xa9:if(profile!=1)return false;low=0.5;high=5;return true;
    case 0xaa:low=0.5;high=5;return true; // DDBR3902: Mini, PR3, R17KV6; DDBR5604.
    default:return false;
    }
}
inline Verdict measuredCurrentVerdict(double baseline,double active,double low,double high){
    if(!std::isfinite(baseline)||!std::isfinite(active)||!std::isfinite(low)||!std::isfinite(high)||
       baseline<0||active<0||baseline>500||active>500||active<baseline||low<0||high<low)return Verdict::Incomplete;
    // Compare at the entry precision (1 mA), avoiding binary floating-point boundary errors.
    const auto change=qRound64(active*1000)-qRound64(baseline*1000);
    return change>=qRound64(low*1000)&&change<=qRound64(high*1000)?Verdict::Within:Verdict::Outside;
}
// DDBR3902 SETMILEAGE (lots 132–133): 1=<100 mi, 2=100–500 mi, 3=>500 mi.
// The DDBR5203 dialog orders those choices in reverse.
struct StepperReference {int low=-1,high=-1,nominal=-1;};
inline StepperReference stepperReference(Vehicle vehicle,MileageBand mileage){
    if(mileage!=MileageBand::Under100&&mileage!=MileageBand::From100To500&&mileage!=MileageBand::Over500)return {};
    switch(vehicle){
    case Vehicle::Mini:
        return mileage==MileageBand::Over500?StepperReference{10,45,20}:StepperReference{15,50,30};
    case Vehicle::PR3:
        return mileage==MileageBand::Over500?StepperReference{10,55,20}:
            mileage==MileageBand::From100To500?StepperReference{15,60,25}:StepperReference{20,65,30};
    case Vehicle::R17KV6:
        return mileage==MileageBand::Over500?StepperReference{10,40,20}:
            mileage==MileageBand::From100To500?StepperReference{10,40,25}:StepperReference{15,45,30};
    default:return {}; // R3R8-specific assignment not established by lot 132.
    }
}
inline MileageBand mileageFromDescendingChoice(int choice){
    return static_cast<MileageBand>(choice>=0&&choice<=2?3-choice:0);
}
inline int throttleStopNominal(int vehicle,int mileage){
    if(vehicle!=0&&vehicle!=1)return -1; // KV6 has no adjustable stop.
    return stepperReference(vehicle==0?Vehicle::Mini:Vehicle::PR3,mileageFromDescendingChoice(mileage)).nominal;
}
// Independent observation of the fresh pre-test idle snapshot; this does not
// replace the original SML branch or the active B2 result.
inline Verdict initialStepperReferenceVerdict(const QVariantMap &report,const StepperReference &ref){
    const auto sample=report.value(QStringLiteral("initial")).toMap();
    bool ok=false;const double position=sample.value(QStringLiteral("idle_steps")).toDouble(&ok);
    if(ref.low<0||ref.high<ref.low||!ok||!std::isfinite(position)||position<0||
       !sample.value(QStringLiteral("complete")).toBool()||
       !report.value(QStringLiteral("complete")).toBool()||
       report.value(QStringLiteral("interrupted")).toBool()||
       report.value(QStringLiteral("recovery_required")).toBool()||
       !report.value(QStringLiteral("release_verified")).toBool())return Verdict::Incomplete;
    return position>=ref.low&&position<=ref.high?Verdict::Within:Verdict::Outside;
}
// DDBR5201 CHECKSPDERROR: signed limits -50/+50 rpm. This qualifies
// only the current read-only idle observation, not the active stepper test.
enum class IdleErrorObservation { Incomplete, Within, Below, Above };
inline IdleErrorObservation idleErrorObservation(const QVariantMap &report){
    if(!report.value(QStringLiteral("complete")).toBool()||
       report.value(QStringLiteral("interrupted")).toBool()||
       report.value(QStringLiteral("recovery_required")).toBool())return IdleErrorObservation::Incomplete;
    for(const auto &key:QStringList{"rpm","rpm_error","idle_steps","throttle_closed","idle_control_closed_loop",
                                    "idle_target_correction_rpm","ac_requested","output_request_ac",
                                    "output_request_radiator_fan","output_request_auxiliary_fan","output_request_engine_bay_fan"})
        if(!report.contains(key))return IdleErrorObservation::Incomplete;
    bool rpmOk=false,errorOk=false,offsetOk=false,stepsOk=false;
    const double rpm=report.value("rpm").toDouble(&rpmOk);
    const double error=report.value("rpm_error").toDouble(&errorOk);
    const double offset=report.value("idle_target_correction_rpm").toDouble(&offsetOk);
    const double steps=report.value("idle_steps").toDouble(&stepsOk);
    if(!rpmOk||!errorOk||!offsetOk||!stepsOk||!std::isfinite(rpm)||!std::isfinite(error)||
       !std::isfinite(offset)||!std::isfinite(steps)||rpm<=0||steps<0||offset!=0||
       !report.value("throttle_closed").toBool()||!report.value("idle_control_closed_loop").toBool()||
       report.value("ac_requested").toBool()||report.value("output_request_ac").toBool()||
       report.value("output_request_radiator_fan").toBool()||report.value("output_request_auxiliary_fan").toBool()||
       report.value("output_request_engine_bay_fan").toBool())return IdleErrorObservation::Incomplete;
    return error < -50 ? IdleErrorObservation::Below : error > 50 ? IdleErrorObservation::Above : IdleErrorObservation::Within;
}
// DDBR4301 vehicle targets already established for the DDBR5201
// warm-engine prerequisite. A one-shot passive check does not reproduce
// the original 240-second oil waiting procedure.
// Both documented current-temperature fault groups must be clear.
// This is evidence against reported faults, not proof of sensor health
// or of the absence of every possible replacement strategy.
inline bool passiveIdleTemperatureFaultsClear(const QVariantMap &report){
    if(!report.value("thermal_faults_current").toBool())return false;
    const auto packet=MemsStructuredSample::diagnosticPayload(report.value("thermal_faults_raw"));
    return Mems2JProtocol::faultReadComplete(packet)&&
        !(quint8(packet.at(12))&0x14u)&&!(quint8(packet.at(23))&0x05u);
}
inline bool passiveIdleTemperatureQualified(const QVariantMap &report,int profile){
    int coolantTarget=0,oilTarget=0;
    if(!warmupTargets(profile,coolantTarget,oilTarget)||
       !report.value("complete").toBool()||report.value("interrupted").toBool()||
       report.value("recovery_required").toBool()||!passiveIdleTemperatureFaultsClear(report))return false;
    bool coolantOk=false,oilOk=false;
    const double coolant=report.value("coolant_c").toDouble(&coolantOk);
    const double oil=report.value("oil_c").toDouble(&oilOk);
    return coolantOk&&oilOk&&std::isfinite(coolant)&&std::isfinite(oil)&&
        coolant+0.00001>=coolantTarget&&oil+0.00001>=oilTarget;
}
inline IdleErrorObservation warmIdleErrorObservation(const QVariantMap &report,int profile){
    return passiveIdleTemperatureQualified(report,profile)?idleErrorObservation(report):IdleErrorObservation::Incomplete;
}
enum class StopPosition { Unknown, Low, InRange, High };
inline StopPosition throttleStopPosition(const QVariantMap &sample,int nominal){
    bool ok=false;
    const double position=sample.value(QStringLiteral("idle_steps")).toDouble(&ok);
    if(nominal<0||!ok||!std::isfinite(position)||position<0||
       !sample.value(QStringLiteral("complete")).toBool()||
       !sample.value(QStringLiteral("b5_override_confirmed")).toBool())return StopPosition::Unknown;
    return position<nominal-5?StopPosition::Low:position>nominal+5?StopPosition::High:StopPosition::InRange;
}
// A target reached under B5 does not prove that normal idle was restored.
// DDBR5203 MEMSREJECT3: the closed-throttle state was lost during
// adjustment. Never recommend the corrective procedure with an unproved release.
inline bool throttleStopCorrectiveProcedureNeeded(const QVariantMap &report){
    if(report.value(QStringLiteral("recovery_required")).toBool()||
       (report.value(QStringLiteral("force_submitted")).toBool()&&!report.value(QStringLiteral("release_verified")).toBool()))return false;
    const auto reason=report.value(QStringLiteral("reason")).toString();
    if(reason!=QStringLiteral("idle_conditions_lost")&&reason!=QStringLiteral("idle_conditions_lost_after_force"))return false;
    const auto last=report.value(QStringLiteral("last")).toMap();
    return last.value(QStringLiteral("complete")).toBool()&&last.contains(QStringLiteral("throttle_closed"))&&
        !last.value(QStringLiteral("throttle_closed")).toBool();
}
inline bool throttleStopFinished(const QVariantMap &report,int nominal){
    return report.value(QStringLiteral("force_submitted")).toBool()&&
        report.value(QStringLiteral("release_verified")).toBool()&&
        report.value(QStringLiteral("idle_restored")).toBool()&&
        !report.value(QStringLiteral("recovery_required")).toBool()&&
        report.value(QStringLiteral("reason")).toString()==QStringLiteral("operator_stop")&&
        throttleStopPosition(report.value(QStringLiteral("last_confirmed")).toMap(),nominal)==StopPosition::InRange;
}
inline Verdict mapVerdict(const Series &s,Vehicle vehicle,MapFault fault,qint64 now,MileageBand mileage=MileageBand::Under100){
    if(!s.current(now)||s.last-s.start<10000||fault!=MapFault::Clear)return Verdict::Incomplete;
    double low=0,high=0;mapLimits(vehicle,low,high,mileage);
    return s.mean()>=low&&s.mean()<=high?Verdict::Within:Verdict::Outside;
}
// TestBook DAVP0046 global IDs 4048, 4016, 4019, 4056, 4057.
// These workshop readings use the actual retained 61 packet and its receipt,
// not a similarly named display field or an inferred sensor-side voltage.
inline bool constructorElectricalPacket(const QVariantMap &v,quint8 id,qint64 now,QByteArray &packet,Reading &out){
    if(v.value(QStringLiteral("_terminal_receipt")).toBool())return false;
    const auto key=QStringLiteral("%1").arg(id,2,16,QLatin1Char('0')).toUpper();
    if(!v.value(QStringLiteral("_measurement_block_available")).toMap().value(key).toBool())return false;
    packet=v.value(QStringLiteral("_measurement_packets")).toMap().value(key).toByteArray();
    const auto at=v.value(QStringLiteral("_measurement_packets_at")).toMap().value(key).toLongLong();
    const auto seq=v.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(key).toULongLong();
    if(packet.size()<2||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=id||!seq||
       !MemsStructuredSample::fresh(at,now))return false;
    out={0,at,seq};return true;
}
inline bool constructorElectricalWord(const QVariantMap &v,quint8 id,int offset,qint64 now,Reading &out){
    QByteArray packet;
    if(!constructorElectricalPacket(v,id,now,packet,out)||offset<2||packet.size()<offset+2)return false;
    const unsigned raw=Mems2JProtocol::u16(packet,offset);
    // Negative signed readings cannot be a physical voltage.
    if(raw>=0x8000u)return false;
    out.value=raw*0.001;return true;
}
// DDBR5405 EVALFC1/EVALFC2: DAVP0059 M2JBit25_4/5, current
// deduced fault byte (61/19 packet index 26), not the historic byte 27.
enum class LambdaPreflight { Unavailable, Clear, Bank1Clamped, Bank2Clamped };
inline LambdaPreflight constructorLambdaPreflight(const QVariantMap &v,qint64 now,
                                                   qulonglong baseline,qint64 startedAt){
    if(v.value(QStringLiteral("_terminal_receipt")).toBool()||
       v.value(QStringLiteral("_faults_receipt_sequence")).toULongLong()<=baseline||
       MemsStructuredSample::receivedAt(v,QStringLiteral("faults_raw"))<startedAt||
       !Mems2JProtocol::faultReportReceipt(v,now).complete)return LambdaPreflight::Unavailable;
    const auto packet=MemsStructuredSample::diagnosticPayload(v.value(QStringLiteral("faults_raw")));
    if(packet.size()<=26)return LambdaPreflight::Unavailable;
    const auto bits=quint8(packet.at(26));
    if(bits&0x10u)return LambdaPreflight::Bank1Clamped;
    if(bits&0x20u)return LambdaPreflight::Bank2Clamped;
    return LambdaPreflight::Clear;
}
// DDBR5101 global 4010: DAVP0046 descriptor 10, local ID 07,
// first unsigned data word, 0.01 kPa. Do not substitute block 06.
inline bool constructorMapReading(const QVariantMap &v,qint64 now,Reading &out){
    QByteArray packet;
    if(!constructorElectricalPacket(v,0x07,now,packet,out)||packet.size()<4)return false;
    out.value=Mems2JProtocol::u16(packet,2)*0.01;return true;
}
inline bool constructorMapQualified(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,Reading &out){
    Reading rpm;
    return constructorMapReading(v,now,out)&&out.sequence>baseline&&out.at>=startedAt&&
        reading(v,QStringLiteral("rpm"),now,rpm)&&rpm.value>0&&rpm.sequence>baseline&&rpm.at>=startedAt&&
        v.value(QStringLiteral("_measurement_sources")).toMap().value(QStringLiteral("rpm")).toUInt()==0x09u&&
        out.sequence==rpm.sequence+1;
}
inline bool constructorMapCycle(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,Reading &out){
    const auto faultSeq=v.value(QStringLiteral("_faults_receipt_sequence")).toULongLong();
    return faultSeq>baseline&&MemsStructuredSample::receivedAt(v,QStringLiteral("faults_raw"))>=startedAt&&
        mapFault(v,now)==MapFault::Clear&&constructorMapQualified(v,now,baseline,startedAt,out)&&
        out.sequence>faultSeq&&out.sequence-faultSeq==2;
}
// DDBR5704 EVALFC1/2: M2JBit9_2 and M2JBit21_4.
inline MapFault constructorThrottleFault(const QVariantMap &v,qint64 now){
    const QString key=QStringLiteral("faults_raw");
    if(!MemsStructuredSample::currentFaultRead(v,now))return MapFault::Unknown;
    const auto p=MemsStructuredSample::diagnosticPayload(v.value(key));
    if(!Mems2JProtocol::isFaultPayload(p))return MapFault::Unknown;
    if((p.size()>13&&(quint8(p.at(13))&4u))||
       (p.size()>23&&(quint8(p.at(23))&16u)))return MapFault::Present;
    return Mems2JProtocol::faultReportReceipt(v,now).complete?MapFault::Clear:MapFault::Unknown;
}
// DAVP0046 global 4012: descriptor 12, local ID 08, selector 07,
// unsigned first data word, 0.01 degree; block 06 is not the constructor source.
inline bool constructorThrottleCycle(const QVariantMap &v,qint64 now,qulonglong baseline,qint64 startedAt,Reading &out){
    const auto faultSeq=v.value(QStringLiteral("_faults_receipt_sequence")).toULongLong();
    if(faultSeq<=baseline||MemsStructuredSample::receivedAt(v,QStringLiteral("faults_raw"))<startedAt||
       constructorThrottleFault(v,now)!=MapFault::Clear)return false;
    Reading rpm;
    QByteArray packet;
    if(!constructorElectricalPacket(v,0x08,now,packet,out)||packet.size()<4||
       out.at<startedAt||out.sequence<=faultSeq||out.sequence-faultSeq!=2||
       !reading(v,QStringLiteral("rpm"),now,rpm)||rpm.value!=0||rpm.at<startedAt||
       rpm.sequence!=faultSeq+1||
       v.value(QStringLiteral("_measurement_sources")).toMap().value(QStringLiteral("rpm")).toUInt()!=0x09u)return false;
    out.value=Mems2JProtocol::u16(packet,2)*0.01;return true;
}
inline bool constructorBatteryReading(const QVariantMap &v,qint64 now,Reading &out){
    return constructorElectricalWord(v,0x10,4,now,out);
}
inline bool constructorLambdaReading(const QVariantMap &v,int bank,bool six,qint64 now,Reading &out){
    if(bank<0||bank>1||(bank==1&&!six))return false;
    return constructorElectricalWord(v,0x0a,bank?10:4,now,out);
}
inline bool constructorLambdaActive(const QVariantMap &v,int bank,bool six,qint64 now,Reading &out){
    if(bank<0||bank>1||(bank==1&&!six))return false;
    QByteArray packet;
    if(!constructorElectricalPacket(v,0x13,now,packet,out)||packet.size()<3)return false;
    out.value=(quint8(packet.at(2))&(1u<<bank))?1:0;return true;
}
// DDBR5405 4056/4057: zero selects the inactive branch, not a sensor fault.
enum class LambdaFeedbackState { Unavailable, Inactive, Active };
inline LambdaFeedbackState lambdaFeedbackState(const Reading &r,qint64 now){
    if(!r.sequence||!MemsStructuredSample::fresh(r.at,now))return LambdaFeedbackState::Unavailable;
    if(r.value==0)return LambdaFeedbackState::Inactive;
    if(r.value==1)return LambdaFeedbackState::Active;
    return LambdaFeedbackState::Unavailable;
}
inline bool freshLambdaFeedback(const QVariantMap &v,int bank,bool six,qint64 now,
                                qulonglong baseline,qint64 startedAt,Reading &out){
    out=Reading{};
    Reading r;
    if(!constructorLambdaActive(v,bank,six,now,r)||r.sequence<=baseline||r.at<startedAt)return false;
    out=r;return true;
}
// The temperature and speed must precede or accompany the voltage; the
// feedback status must follow it. Independent 61/09 covers short 61/0A.
inline bool constructorLambdaQualified(const QVariantMap &v,int bank,bool six,qint64 now,
                                       qulonglong baseline,qint64 startedAt,Reading &value){
    Reading temp,rpm,loop;
    return constructorLambdaReading(v,bank,six,now,value)&&value.sequence>baseline&&value.at>=startedAt&&
        reading(v,QStringLiteral("coolant_c"),now,temp)&&temp.value>20&&temp.sequence>baseline&&temp.at>=startedAt&&
        reading(v,QStringLiteral("rpm"),now,rpm)&&rpm.value>0&&rpm.at>=startedAt&&
        rpm.sequence>temp.sequence&&rpm.sequence<=value.sequence&&
        constructorLambdaActive(v,bank,six,now,loop)&&loop.value==1&&loop.at>=startedAt&&
        loop.sequence==value.sequence+1;
}
inline Verdict batteryVerdict(const Reading &r,qint64 now){
    if(!r.sequence||!MemsStructuredSample::fresh(r.at,now)||!std::isfinite(r.value)||r.value<0)return Verdict::Incomplete;
    return r.value>=11.0?Verdict::Within:Verdict::Outside;
}
struct LambdaObservation {
    Series samples;
    int lastExtreme=0,transitions=0;
    void begin(qulonglong baseline){*this=LambdaObservation{};samples.begin(baseline);}
    void add(const Reading &r,bool six){
        // A new qualified receipt may start a fresh observation after a gap.
        // Never carry extremes or transitions across an interrupted interval.
        if(samples.count&&r.sequence>samples.sequence&&r.at>=samples.last&&
           std::isfinite(r.value)&&r.value>=0&&
           (samples.interrupted||r.at-samples.last>3000))begin(samples.sequence);
        const int before=samples.count;samples.add(r);
        if(samples.count==before)return;
        const int extreme=r.value<(six?1.575:1.4)?-1:r.value>(six?2.025:2.2)?1:0;
        if(extreme){if(lastExtreme&&lastExtreme!=extreme)++transitions;lastExtreme=extreme;}
    }
    bool switching(qint64 now)const{return samples.current(now)&&transitions>0;}
    bool stationaryInOpenCircuitBand(qint64 now)const{return samples.current(now)&&samples.minimum==samples.maximum&&samples.minimum>=1.8&&samples.maximum<=2.2;}
};
// DDBR5704.TSG v1.14 CHECKTHROTTLE: operator completes the pedal sweep.
// Apply the documented minimum opening of 85 degrees after observed movement.
// A fixed signal is an observation, not proof of a defective potentiometer.
enum class ThrottleObservation { Incomplete, NoMovement, NotFullyOpened, Within };
// Record the opening and subsequent release from accepted receipts only.
// No new angle tolerance is imposed; physical completion is still confirmed by the operator.
struct ThrottleSweep : Series {
    double previous=0,openingMaximum=0;
    bool openingObserved=false,releaseObserved=false;
    void begin(qulonglong baseline){*this=ThrottleSweep{};sequence=baseline;}
    void add(const Reading &r){
        const int before=count;
        const double priorMaximum=maximum;
        Series::add(r);
        if(count==before)return;
        if(before){
            if(r.value>previous){
                openingObserved=true;
                openingMaximum=qMax(openingMaximum,r.value);
                releaseObserved=false;
            }else if(r.value<previous&&openingObserved){
                releaseObserved=true;
            }
        }
        if(before&&r.value>priorMaximum)releaseObserved=false;
        previous=r.value;
    }
};
inline ThrottleObservation throttleObservation(const ThrottleSweep &s,bool cycleConfirmed,qint64 now){
    if(!cycleConfirmed||!s.current(now))return ThrottleObservation::Incomplete;
    if(s.minimum==s.maximum)return ThrottleObservation::NoMovement;
    if(!s.openingObserved||!s.releaseObserved)return ThrottleObservation::Incomplete;
    // A high value captured before an observed rise cannot prove full travel.
    // If it conflicts with the observed opening, repeat rather than diagnose a limit.
    if(s.maximum>=85.0&&s.openingMaximum<85.0)return ThrottleObservation::Incomplete;
    return s.openingMaximum>=85.0?ThrottleObservation::Within:ThrottleObservation::NotFullyOpened;
}
inline Verdict throttleVerdict(const ThrottleSweep &s,bool cycleConfirmed,qint64 now){
    switch(throttleObservation(s,cycleConfirmed,now)){
    case ThrottleObservation::Within:return Verdict::Within;
    case ThrottleObservation::NoMovement:
    case ThrottleObservation::NotFullyOpened:return Verdict::Outside;
    default:return Verdict::Incomplete;
    }
}
}
