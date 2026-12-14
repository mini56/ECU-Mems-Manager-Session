#pragma once
#include "mems2jprotocol.h"
#include "mems_structured_sample_qt.h"
#include <cmath>
namespace TestBook2JSensors {
enum class Vehicle { Mini, R3R8, R17KV6 };
enum class Verdict { Incomplete, Within, Outside, Indeterminate };
enum class MapFault { Unknown, Clear, Present };
inline void mapLimits(Vehicle vehicle,double &low,double &high){
    switch(vehicle){
    case Vehicle::Mini: low=32;high=48;break;
    case Vehicle::R3R8: low=34;high=44;break;
    case Vehicle::R17KV6: low=30;high=50;break;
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
inline Verdict mapVerdict(const Series &s,Vehicle vehicle,MapFault fault,qint64 now){
    if(!s.current(now)||s.last-s.start<10000||fault!=MapFault::Clear)return Verdict::Incomplete;
    double low=0,high=0;mapLimits(vehicle,low,high);
    return s.mean()>=low&&s.mean()<=high?Verdict::Within:Verdict::Outside;
}
inline Verdict throttleVerdict(const Series &s,bool cycleConfirmed,qint64 now){
    if(!cycleConfirmed||!s.current(now))return Verdict::Incomplete;
    if(s.maximum>=85)return Verdict::Within;
    if(s.maximum<=84)return Verdict::Outside;
    return Verdict::Indeterminate;
}
}
