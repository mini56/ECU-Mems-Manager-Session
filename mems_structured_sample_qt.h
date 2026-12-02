#pragma once
#include "mems_structured_sample.h"
#include <QVariantMap>
#include <QJsonDocument>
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
// A positive packet without a documented numeric field is still a receipt.
inline qint64 latestPacketReceived(const QVariantMap &values){
    const auto packets=values.value(QStringLiteral("_measurement_packets")).toMap();
    const auto times=values.value(QStringLiteral("_measurement_packets_at")).toMap();
    qint64 latest=0;
    for(auto it=packets.cbegin();it!=packets.cend();++it){
        if(it.value().toByteArray().isEmpty())continue;
        const qint64 received=times.value(it.key()).toLongLong();
        if(received>latest)latest=received;
    }
    return latest;
}
// Communication evidence is distinct from a qualified measurement receipt.
inline qint64 latestEvidenceReceived(const QVariantMap &values){
    return qMax(latestReceived(values),latestPacketReceived(values));
}
// Preserve all received fields and original packet bytes in a CSV comment
// record. Existing column names, data rows and analysis UI stay identical.
// Binary packets are explicitly hexadecimal, never lossy UTF-8 conversion.
inline QByteArray receivedEvidenceJson(const QVariantMap &values){
    QVariantMap evidence=values;
    QVariantMap packets=values.value(QStringLiteral("_measurement_packets")).toMap();
    for(auto it=packets.begin();it!=packets.end();++it)
        it.value()=QString::fromLatin1(it.value().toByteArray().toHex().toUpper());
    if(!packets.isEmpty())evidence.insert(QStringLiteral("_measurement_packets"),packets);
    return QJsonDocument::fromVariant(evidence).toJson(QJsonDocument::Compact);
}
}
