#pragma once
#include "mems_structured_sample_qt.h"
#include <cmath>
namespace Mems2JWorkshop {
struct Spread {
    int count=0, minSlot=0, maxSlot=0;
    double minimum=0, maximum=0;
    bool complete=false;
    double difference()const{return maximum-minimum;}
};
inline bool currentNumber(const QVariantMap &v,const QString &key,qint64 now,double &n){
    if(v.value(QStringLiteral("_terminal_receipt")).toBool()||
       !v.value(QStringLiteral("_measurement_available")).toMap().value(key).toBool()||
       !MemsStructuredSample::fieldFresh(v,key,now))return false;
    bool ok=false;n=v.value(key).toDouble(&ok);
    return ok&&std::isfinite(n)&&MemsStructuredSample::fieldReceiptSequence(v,key)>0;
}
inline Spread compare(const QVariantMap &v,qint64 now,bool injection){
    Spread result;
    const auto block=QString::fromLatin1(injection?"0C":"0B");
    const auto packet=v.value(QStringLiteral("_measurement_packets")).toMap().value(block).toByteArray();
    const auto sequence=v.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(block).toULongLong();
    const auto received=v.value(QStringLiteral("_measurement_packets_at")).toMap().value(block).toLongLong();
    if(!sequence||!MemsStructuredSample::fresh(received,now)||
       !v.value(QStringLiteral("_measurement_block_available")).toMap().value(block).toBool()||
       packet.size()<2||quint8(packet.at(0))!=0x61||quint8(packet.at(1))!=(injection?0x0c:0x0b))return result;
    const int count=injection?(packet.size()==22?4:packet.size()==30?6:0):
                              (packet.size()==15?2:packet.size()==21?3:0);
    if(!count)return result;
    const auto sources=v.value(QStringLiteral("_measurement_sources")).toMap();
    for(int slot=1;slot<=count;++slot){
        const auto key=(injection?QStringLiteral("injection_calculated%1_ms"):QStringLiteral("coil%1_ms")).arg(slot);
        double n=0;
        if(!currentNumber(v,key,now,n)||n<0||sources.value(key).toUInt()!=(injection?0x0cu:0x0bu)||
           MemsStructuredSample::fieldReceiptSequence(v,key)!=sequence)return Spread{};
        if(!result.count||n<result.minimum){result.minimum=n;result.minSlot=slot;}
        if(!result.count||n>result.maximum){result.maximum=n;result.maxSlot=slot;}
        ++result.count;
    }
    result.complete=true;return result;
}
enum class StartEvidence { Unavailable, NotCranking, RpmZero, PrimaryNotSynchronized, PrimarySynchronized };
inline StartEvidence starting(const QVariantMap &v,qint64 now){
    double crank=0,rpm=0,sync=0;
    if(!currentNumber(v,QStringLiteral("engine_cranking"),now,crank)||(crank!=0&&crank!=1))return StartEvidence::Unavailable;
    if(crank==0)return StartEvidence::NotCranking;
    if(!currentNumber(v,QStringLiteral("rpm"),now,rpm)||rpm<0)return StartEvidence::Unavailable;
    const auto sources=v.value(QStringLiteral("_measurement_sources")).toMap();
    const auto crankSeq=MemsStructuredSample::fieldReceiptSequence(v,QStringLiteral("engine_cranking"));
    const auto rpmSeq=MemsStructuredSample::fieldReceiptSequence(v,QStringLiteral("rpm"));
    // A previous RPM must not be paired with a later cranking flag.
    if(sources.value(QStringLiteral("rpm")).toUInt()!=0x09u||rpmSeq<=crankSeq||rpmSeq-crankSeq!=1)return StartEvidence::Unavailable;
    if(rpm==0)return StartEvidence::RpmZero;
    if(!currentNumber(v,QStringLiteral("primary_sync"),now,sync)||(sync!=0&&sync!=1))return StartEvidence::Unavailable;
    const auto syncSeq=MemsStructuredSample::fieldReceiptSequence(v,QStringLiteral("primary_sync"));
    if(syncSeq<=rpmSeq||syncSeq-rpmSeq!=1)return StartEvidence::Unavailable;
    return sync==0?StartEvidence::PrimaryNotSynchronized:StartEvidence::PrimarySynchronized;
}
struct StartHistory {
    StartEvidence evidence=StartEvidence::Unavailable;
    qint64 at=0;
    qulonglong sequence=0;
    void reset(){*this=StartHistory{};}
    void observe(const QVariantMap &v,qint64 now){
        const auto result=starting(v,now);
        if(result==StartEvidence::Unavailable||result==StartEvidence::NotCranking)return;
        const QString key=result==StartEvidence::RpmZero?QStringLiteral("rpm"):QStringLiteral("primary_sync");
        const auto seq=MemsStructuredSample::fieldReceiptSequence(v,key);
        if(seq<=sequence)return;
        evidence=result;at=MemsStructuredSample::receivedAt(v,key);sequence=seq;
    }
};
}
