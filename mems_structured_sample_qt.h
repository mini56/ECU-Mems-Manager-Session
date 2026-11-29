#pragma once
#include "mems_structured_sample.h"
#include <QVariantMap>
namespace MemsStructuredSample {
inline qint64 receivedAt(const QVariantMap &values,const QString &key){
    return values.value(QStringLiteral("_received_at")).toMap().value(key).toLongLong();
}
inline bool fieldFresh(const QVariantMap &values,const QString &key,qint64 now){
    return values.contains(key)&&fresh(receivedAt(values,key),now);
}
inline bool currentFaultRead(const QVariantMap &values,qint64 now){
    return values.value(QStringLiteral("_faults_current")).toBool()&&
        fieldFresh(values,QStringLiteral("faults_raw"),now);
}
inline QVariantMap freshReference(const QVariantMap &values,qint64 now){
    QVariantMap result;
    for(auto it=values.cbegin();it!=values.cend();++it){
        if(it.key().startsWith(QLatin1Char('_'))||!plotColumn(it.key().toStdString()))continue;
        if(fieldFresh(values,it.key(),now))result.insert(it.key(),it.value());
    }
    return result;
}
inline qint64 latestReceived(const QVariantMap &values){
    const QVariantMap times=values.value(QStringLiteral("_received_at")).toMap();
    qint64 latest=0;
    for(auto it=times.cbegin();it!=times.cend();++it){
        if(!values.contains(it.key()))continue;
        const qint64 received=it.value().toLongLong();
        if(received>latest)latest=received;
    }
    return latest;
}
}
