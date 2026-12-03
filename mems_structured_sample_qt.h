#pragma once
#include "mems_structured_sample.h"
#include <QVariantMap>
#include <QStringList>
#include <QJsonDocument>
#include <QPair>
#include <QList>
namespace MemsStructuredSample {
inline qint64 receivedAt(const QVariantMap &values,const QString &key){
    return values.value(QStringLiteral("_received_at")).toMap().value(key).toLongLong();
}
inline qulonglong fieldReceiptSequence(const QVariantMap &values,const QString &key){
    return values.value(QStringLiteral("_measurement_field_sequence")).toMap().value(key).toULongLong();
}
inline bool fieldLastAttemptAccepted(const QVariantMap &values,const QString &key){
    const auto status=values.value(QStringLiteral("_measurement_available")).toMap();
    return !status.contains(key)||status.value(key).toBool();
}
inline bool fieldFresh(const QVariantMap &values,const QString &key,qint64 now){
    return values.contains(key)&&fieldLastAttemptAccepted(values,key)&&fresh(receivedAt(values,key),now);
}
// Only passive gauges use this availability. Never use it to qualify
// an actuator interlock or a fresh diagnostic conclusion.
inline bool fieldAvailableForDisplay(const QVariantMap &values,const QString &key,qint64 now){
    if(!values.contains(key)||receivedAt(values,key)<=0)return false;
    const auto status=values.value(QStringLiteral("_measurement_available")).toMap();
    return status.contains(key)?status.value(key).toBool():fieldFresh(values,key,now);
}
// Passive DTC presentation follows the actual last fault-read result,
// not a fixed sensor-age window. The poll may legitimately take longer
// than that window. Failed reads, clear acknowledgements and terminal
// receipts cannot qualify as a current fault read.
inline bool currentFaultRead(const QVariantMap &values,qint64 now){
    const auto key=QStringLiteral("faults_raw");
    const auto received=receivedAt(values,key);
    return values.value(QStringLiteral("_faults_current")).toBool()&&
        !values.value(QStringLiteral("_terminal_receipt")).toBool()&&
        !values.value(QStringLiteral("_clear_acknowledged")).toBool()&&
        !values.value(key).toString().trimmed().isEmpty()&&
        fieldLastAttemptAccepted(values,key)&&received>0&&now>=received;
}
inline bool faultInterpretationComplete(const QVariantMap &values){
    return values.value(QStringLiteral("_faults_complete")).toBool()&&
           values.value(QStringLiteral("_faults_uninterpreted")).toStringList().isEmpty();
}
// Age indications for other measurements remain independent of their
// passive availability; no change to safety freshness or references.
inline bool fieldCurrentForReport(const QVariantMap &values,const QString &key,qint64 now){
    return key==QStringLiteral("faults_raw")?currentFaultRead(values,now):fieldFresh(values,key,now);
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
// A confirmed clear acknowledgement is journal evidence, not a sensor sample.
inline qint64 clearAcknowledgedAt(const QVariantMap &values){
    const qint64 at=values.value(QStringLiteral("_clear_acknowledged_at")).toLongLong();
    return values.value(QStringLiteral("_clear_acknowledged")).toBool()&&at>0?at:0;
}
inline bool hasRecordedReceipt(const QVariantMap &values){
    return latestEvidenceReceived(values)>0;
}
// Negative replies are journal evidence, never refreshed measurements.
// Exact last negative reply for a 2J 21 XX read. A later positive packet
// supersedes it using receipt sequence (not wall clock); older logs fall
// back to timestamps. Do not equate 7F 21 10 with a missing sensor.
inline QString latest2JBlockRefusal(const QVariantMap &values,const QString &packet){
    if(packet.size()!=5||!packet.startsWith(QStringLiteral("61/")))return {};
    const QString id=packet.right(2).toUpper(),request=QStringLiteral("21")+id;
    const auto refusal=values.value(QStringLiteral("_read_refusals")).toMap().value(request).toString();
    if(refusal.isEmpty())return {};
    const auto rs=values.value(QStringLiteral("_read_refusals_sequence")).toMap().value(request).toULongLong();
    const auto ps=id==QStringLiteral("19")?values.value(QStringLiteral("_faults_receipt_sequence")).toULongLong():
        values.value(QStringLiteral("_measurement_packets_sequence")).toMap().value(id).toULongLong();
    if(rs)return rs>ps?refusal:QString();
    const auto rt=values.value(QStringLiteral("_read_refusals_at")).toMap().value(request).toLongLong();
    const auto pt=id==QStringLiteral("19")?receivedAt(values,QStringLiteral("faults_raw")):
        values.value(QStringLiteral("_measurement_packets_at")).toMap().value(id).toLongLong();
    return rt>pt?refusal:QString();
}
// Lossless passive presentation of every positive diagnostic payload byte.
// Headers 61/id are represented in the address, not invented measurements.
// The same function is used on both data pages; no fixed record size,
// firmware allowlist or fixed row count controls visibility.
struct Received2JRow {
    QString address,received,hex;
    qint64 at;
    bool current,refused;
};
inline QByteArray diagnosticPayload(const QVariant &stored){
    if(stored.type()==QVariant::ByteArray)return stored.toByteArray();
    // Structured evidence JSON serializes packet bytes as hexadecimal.
    const QByteArray hex=stored.toString().simplified().remove(QLatin1Char(' ')).toLatin1();
    if(hex.size()%2)return {};
    for(char c:hex)if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f')))return {};
    return QByteArray::fromHex(hex);
}
inline QList<Received2JRow> received2JRows(const QVariantMap &values,qint64 now){
    QList<Received2JRow> rows;
    auto packets=values.value(QStringLiteral("_measurement_packets")).toMap();
    auto times=values.value(QStringLiteral("_measurement_packets_at")).toMap();
    const auto available=values.value(QStringLiteral("_measurement_block_available")).toMap();
    const auto projections=values.value(QStringLiteral("_measurement_projection")).toMap();
    if(values.contains(QStringLiteral("faults_raw"))){
        packets.insert(QStringLiteral("19"),values.value(QStringLiteral("faults_raw")));
        times.insert(QStringLiteral("19"),receivedAt(values,QStringLiteral("faults_raw")));
    }
    for(auto it=packets.cbegin();it!=packets.cend();++it){
        const QString id=it.key().toUpper();
        bool idOk=false;
        const auto numericId=id.toUInt(&idOk,16);
        const QByteArray payload=diagnosticPayload(it.value());
        if(!idOk||id.size()!=2||numericId>255||payload.size()<2||
           quint8(payload.at(0))!=0x61||quint8(payload.at(1))!=numericId)continue;
        const qint64 at=times.value(it.key()).toLongLong();
        const bool current=id==QStringLiteral("19")?currentFaultRead(values,now):
            at>0&&available.value(id,true).toBool()&&
            latest2JBlockRefusal(values,QStringLiteral("61/")+id).isEmpty()&&
            !values.value(QStringLiteral("_terminal_receipt")).toBool();
        const auto projection=projections.value(id).toMap();
        for(int i=2;i<payload.size();++i){
            const unsigned byte=quint8(payload.at(i));
            QString interpreted=QStringLiteral("0x")+QStringLiteral("%1").arg(byte,2,16,QLatin1Char('0')).toUpper();
            const QString physical=projection.value(QString::number(i)).toString();
            if(!physical.isEmpty())interpreted+=QStringLiteral(" — ")+physical;
            rows.append(Received2JRow{QStringLiteral("61/%1 [%2]").arg(id).arg(i,2,10,QLatin1Char('0')),
                QString::number(byte),interpreted,at,current,false});
        }
    }
    const auto refusals=values.value(QStringLiteral("_read_refusals")).toMap();
    const auto refusalTimes=values.value(QStringLiteral("_read_refusals_at")).toMap();
    for(auto it=refusals.cbegin();it!=refusals.cend();++it){
        const QString request=it.key().toUpper();
        if(request.size()!=4||!request.startsWith(QStringLiteral("21")))continue;
        const QByteArray p=diagnosticPayload(it.value());
        if(p.size()<3||quint8(p.at(0))!=0x7f||quint8(p.at(1))!=0x21)continue;
        const QString packet=QStringLiteral("61/")+request.right(2);
        rows.append(Received2JRow{QStringLiteral("21/")+request.right(2),
            QString::fromLatin1(p.toHex(' ').toUpper()),QString(),refusalTimes.value(it.key()).toLongLong(),
            !latest2JBlockRefusal(values,packet).isEmpty(),true});
    }
    return rows;
}
inline qint64 latestRefusalReceived(const QVariantMap &values){
    const auto replies=values.value(QStringLiteral("_read_refusals")).toMap();
    const auto times=values.value(QStringLiteral("_read_refusals_at")).toMap();
    qint64 latest=0;
    for(auto it=replies.cbegin();it!=replies.cend();++it)
        if(!it.value().toString().isEmpty())latest=qMax(latest,times.value(it.key()).toLongLong());
    return latest;
}
inline qint64 latestJournalEvidence(const QVariantMap &values){
    return qMax(qMax(latestEvidenceReceived(values),clearAcknowledgedAt(values)),latestRefusalReceived(values));
}
inline QVariantMap clearAcknowledgementEvidence(const QVariantMap &prior,const QByteArray &reply,qint64 at){
    if(reply.isEmpty()||at<=0)return {};
    QVariantMap evidence{{QStringLiteral("_clear_acknowledged"),true},
        {QStringLiteral("_clear_acknowledged_at"),at},
        {QStringLiteral("_clear_acknowledgement_raw"),QString::fromLatin1(reply.toHex(' ').toUpper())},
        {QStringLiteral("_faults_current"),false}};
    const QString key=QStringLiteral("faults_raw");
    const qint64 received=receivedAt(prior,key);
    if(received>0&&prior.contains(key)){
        evidence.insert(key,prior.value(key));
        evidence.insert(QStringLiteral("_received_at"),QVariantMap{{key,received}});
        evidence.insert(QStringLiteral("_faults_complete"),prior.value(QStringLiteral("_faults_last_complete"),prior.value(QStringLiteral("_faults_complete"))));
        if(prior.contains(QStringLiteral("_faults_uninterpreted")))evidence.insert(QStringLiteral("_faults_uninterpreted"),prior.value(QStringLiteral("_faults_uninterpreted")));
    }
    return evidence;
}
// Historical pre-clear DTCs retain their original per-field timestamps.
// The row belongs to the later acknowledgement event, not to an earlier
// point in the CSV timeline where replay would reject it as out of order.
inline qint64 recordTime(const QVariantMap &values,const QString &family,qint64 now){
    const qint64 received=qMax(latestEvidenceReceived(values),latestRefusalReceived(values));
    const qint64 clearedAt=values.value(QStringLiteral("_clear_acknowledged_at")).toLongLong();
    if(values.value(QStringLiteral("_clear_acknowledged")).toBool()&&clearedAt>=received&&clearedAt>0)
        return clearedAt;
    if(family.endsWith(QStringLiteral("_PARTIAL"))||values.value(QStringLiteral("_terminal_receipt")).toBool())return received;
    const qint64 cycleAt=values.value(QStringLiteral("_cycle_received_at")).toLongLong();
    return cycleAt>=received&&cycleAt>0?cycleAt:now;
}
inline bool hasNewEvidence(const QVariantMap &current,const QVariantMap &previous){
    // Both protocol sessions count verified replies independently of system
    // time. This also preserves identical responses at the same clock tick
    // and after a wall-clock adjustment. Older receipts retain the fallback.
    const auto sequence=QStringLiteral("_receipt_sequence");
    if(current.contains(sequence)&&previous.contains(sequence)&&
       current.value(sequence).toULongLong()>previous.value(sequence).toULongLong()&&
       latestJournalEvidence(current)>0)return true;
    // A changed packet at the same clock tick is still independently received
    // data; metadata-only status changes do not create an invented receipt.
    for(const auto &pair:{qMakePair(QStringLiteral("_received_at"),QString()),
                          qMakePair(QStringLiteral("_measurement_packets_at"),QStringLiteral("_measurement_packets")),
                          qMakePair(QStringLiteral("_read_refusals_at"),QStringLiteral("_read_refusals"))}){
        const auto times=current.value(pair.first).toMap(),oldTimes=previous.value(pair.first).toMap();
        const auto data=pair.second.isEmpty()?current:current.value(pair.second).toMap();
        const auto oldData=pair.second.isEmpty()?previous:previous.value(pair.second).toMap();
        for(auto it=times.cbegin();it!=times.cend();++it){
            if(it.value().toLongLong()<=0||!data.contains(it.key()))continue;
            if(!oldData.contains(it.key())||it.value().toLongLong()>oldTimes.value(it.key()).toLongLong()||
               (it.value().toLongLong()==oldTimes.value(it.key()).toLongLong()&&data.value(it.key())!=oldData.value(it.key())))return true;
        }
    }
    return false;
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
inline QVariantMap readReceivedEvidenceJson(const QByteArray &json){
    QJsonParseError error;
    const auto doc=QJsonDocument::fromJson(json,&error);
    return error.error==QJsonParseError::NoError&&doc.isObject()?doc.toVariant().toMap():QVariantMap{};
}
// Restore a missing CSV cell from its own recorded evidence, not from a
// previous measurement. Never overwrite conflicting original values or
// timestamps, and never create a column or a physical interpretation.
inline QStringList restoreRecordedFields(const QStringList &headers,const QStringList &fields,
                                         const QVariantMap &evidence){
    if(evidence.isEmpty()||fields.size()<2||fields.size()>headers.size())return fields;
    const auto times=evidence.value(QStringLiteral("_received_at")).toMap();
    QStringList result=fields;
    while(result.size()<headers.size())result<<QString();
    for(int i=1;i<headers.size();++i){
        const QString key=headers.at(i);
        if(!evidence.contains(key)||key.startsWith(QLatin1Char('_'))||
           key.endsWith(QStringLiteral("_received_at")))continue;
        const int timeIndex=headers.indexOf(key+QStringLiteral("_received_at"));
        if(timeIndex<1||headers.lastIndexOf(key)!=i||
           headers.lastIndexOf(key+QStringLiteral("_received_at"))!=timeIndex)continue;
        bool ok=false;const qint64 received=times.value(key).toLongLong(&ok);
        if(!ok||received<=0)continue;
        const QString value=evidence.value(key).toString();
        if(value.isEmpty())continue;
        if(!result.at(i).isEmpty()&&result.at(i)!=value)continue;
        if(!result.at(timeIndex).isEmpty()&&result.at(timeIndex)!=QString::number(received))continue;
        if(result.at(i).isEmpty())result[i]=value;
        if(result.at(timeIndex).isEmpty())result[timeIndex]=QString::number(received);
    }
    return result;
}
}
