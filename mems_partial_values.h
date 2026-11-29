#pragma once
#include "mems16na_session_evidence.h"
#include "mems219_units.h"
#include <QVariantMap>
#include <QStringList>
#include <QDateTime>
#include <QByteArray>
namespace MemsPartial {
inline QString name(bool kline){return kline?QStringLiteral("MEMS 1.9 80/7D"):QStringLiteral("ROSCO 80/7D");}
inline QString logName(bool kline){return kline?QStringLiteral("MEMS19_PARTIAL"):QStringLiteral("ROSCO_PARTIAL");}
inline QVariantMap values(const Mems16Na::SessionEvidence &s){
    QVariantMap out,raw,times;
    if(!s.partialPair())return out;
    const auto &a=s.extended80(), &b=s.extended7d();
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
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
    byte("throttle_deg",b,2,0.6);byte("lambda_mv",b,6,5.0);
    byte("idle_steps",a,18,1.0);word("coil1_us",a,23,2.0);
    auto packet=[&](const char *key,const std::vector<std::uint8_t> &v){
        const QString k=QString::fromLatin1(key);
        out.insert(k,QString::fromLatin1(QByteArray(reinterpret_cast<const char*>(v.data()),int(v.size())).toHex().toUpper()));
        times.insert(k,now);
    };
    packet("frame80_raw",a);packet("frame7d_raw",b);
    out.insert(QStringLiteral("_received"),raw);out.insert(QStringLiteral("_received_at"),times);
    return out;
}
inline QStringList keys(){
    return QStringLiteral("rpm,coolant_c,intake_c,map_kpa,battery_v,throttle_deg,lambda_mv,idle_steps,coil1_us,frame80_raw,frame7d_raw").split(QLatin1Char(','));
}
}
