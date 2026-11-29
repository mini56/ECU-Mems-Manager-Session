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
