#pragma once
#include "mems_structured_sample.h"
#include "mems_structured_display.h"
#include <QVariantMap>
#include <QStringList>
#include <QJsonDocument>
#include <QTextStream>
#include <QPair>
#include <QHash>
#include <QList>
#include <QVector>
#include <QtGlobal>
namespace MemsStructuredSample {
// A generated startup name is not the recording time. Preserve explicit
// user names and use exactly one actual segment-start stamp for 2J files.
inline QString logStem2J(const QString &requested,bool defaultName,const QString &segmentStamp){
    return (defaultName?QStringLiteral("Mesures"):requested)+QStringLiteral("_MEMS2J_")+segmentStamp;
}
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
    qint64 latest=qMax(latestReceived(values),latestPacketReceived(values));
    const auto ram=values.value(QStringLiteral("_ram_packets_at")).toMap();
    for(auto it=ram.cbegin();it!=ram.cend();++it)latest=qMax(latest,it.value().toLongLong());
    return latest;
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
    QString description;
    QString translationKey; // only the additional 2J catalogue rows
    QString documentaryUnit; // presentation-only; never a received value
    QString rowIdentity; // stable evidence identity, independent of value and status
};
// Only the two mechanic tables use this projection. Raw words remain
// in the complete diagnostic evidence, reports and session files.
inline bool mechanic2JField(const QString &key){
    return !internalSelfTest2JField(key.toStdString())&&!key.endsWith(QStringLiteral("_raw"),Qt::CaseInsensitive);
}
inline QVector<MemsStructuredDisplay::Field> mechanic2JBaseFields(){
    QVector<MemsStructuredDisplay::Field> result;
    const auto fields=MemsStructuredDisplay::fields(false);
    for(int i=0;i<fields.count;++i)if(mechanic2JField(QString::fromLatin1(fields.rows[i].key)))result.append(fields.rows[i]);
    return result;
}
// Presentation-only descriptors, without any received data or timestamp.
// The existing table renderers use these solely for the disconnected view.
inline QList<Received2JRow> catalogue2JDisplayRows(bool includeTechnical=true){
    QList<Received2JRow> rows;
    const auto fields=MemsStructuredDisplay::additional2JFields();
    for(int i=0;i<fields.count;++i){
        const auto &f=fields.rows[i];
        if(!includeTechnical&&!mechanic2JField(QString::fromLatin1(f.key)))continue;
        rows.append(Received2JRow{QString::fromLatin1(f.packet),QStringLiteral("--"),QStringLiteral("--"),0,false,false,
            QString::fromUtf8(f.rawLabel),QString::fromLatin1(f.key),QString::fromUtf8(f.unit)});
    }
    return rows;
}
// A passive numeric field may be used in any existing 2J page, without
// a firmware whitelist or unrelated-field prerequisites.
inline bool numeric2J(const QVariantMap &values,const QString &key,qint64 now,double *number){
    if(!number||values.value(QStringLiteral("_terminal_receipt")).toBool()||
       !fieldAvailableForDisplay(values,key,now))return false;
    bool ok=false;
    const QVariant stored=values.value(key);
    if(!stored.isValid()||stored.isNull())return false;
    const double v=stored.toDouble(&ok);
    if(!ok||!qIsFinite(v))return false;
    *number=v;return true;
}
// Same precision as the interpreted 2J data rows, without changing
// the stored double or the original integer/raw representation.
inline QString diagnosticNumberText2J(const QVariant &value){
    if(value.type()==QVariant::Double&&!value.isNull()&&qIsFinite(value.toDouble()))
        return QString::number(value.toDouble(),'g',12);
    return value.toString();
}
// Nominal sensor-side estimate, not a direct measurement or fault test.
inline double lambdaSensorEstimate2J(double internalMv){return internalMv/4.5;}
// Only for old MEMS2J recording rows with original signed word and matching
// receipt evidence. Never modify the archived internal channels or reapply
// gain to an already projected value.
inline QVariantMap withLegacyLambdaEstimate2J(QVariantMap evidence){
    const QString key=QStringLiteral("lambda_sensor_estimated_mv");
    const QString source=QStringLiteral("lambda_voltage_v");
    if(evidence.contains(key)||!evidence.contains(source))return evidence;
    auto raw=evidence.value(QStringLiteral("_received")).toMap();
    auto sources=evidence.value(QStringLiteral("_measurement_sources")).toMap();
    auto times=evidence.value(QStringLiteral("_received_at")).toMap();
    auto sequences=evidence.value(QStringLiteral("_measurement_field_sequence")).toMap();
    auto status=evidence.value(QStringLiteral("_measurement_available")).toMap();
    bool rawOk=false,valueOk=false;
    const uint word=raw.value(source).toUInt(&rawOk);
    const double internalV=evidence.value(source).toDouble(&valueOk);
    if(!rawOk||word>65535u||!valueOk||!qIsFinite(internalV)||
       sources.value(source).toUInt()!=0x0au||times.value(source).toLongLong()<=0||
       !status.contains(source))return evidence;
    const int internalMv=word<0x8000u?int(word):int(word)-65536;
    if(qAbs(internalV*1000.0-internalMv)>1e-6)return evidence;
    evidence.insert(key,lambdaSensorEstimate2J(internalMv));
    raw.insert(key,word);sources.insert(key,0x0au);times.insert(key,times.value(source));
    status.insert(key,status.value(source));
    if(sequences.contains(source))sequences.insert(key,sequences.value(source));
    evidence.insert(QStringLiteral("_received"),raw);
    evidence.insert(QStringLiteral("_measurement_sources"),sources);
    evidence.insert(QStringLiteral("_received_at"),times);
    evidence.insert(QStringLiteral("_measurement_available"),status);
    evidence.insert(QStringLiteral("_measurement_field_sequence"),sequences);
    return evidence;
}
inline bool injectionField2J(const QString &key){
    return key.startsWith(QStringLiteral("injection_"))||
           key.startsWith(QStringLiteral("injector"))||
           key.startsWith(QStringLiteral("ignition_"))||
           key.startsWith(QStringLiteral("lambda_"))||
           key.startsWith(QStringLiteral("coil"))||
           key==QStringLiteral("rpm")||key==QStringLiteral("map_kpa")||
           key==QStringLiteral("throttle_deg")||key==QStringLiteral("battery_v")||
           key==QStringLiteral("coolant_c")||key==QStringLiteral("closed_loop");
}
// A calculated pulse belongs to its actual ECU slot, never to an
// inferred physical injector. Keep zero valid and reject absent/invalid words.
inline bool calculatedInjection2J(const QVariantMap &values,int slot,qint64 now,double *ms){
    if(slot<1||slot>6||!ms)return false;
    double v=0;
    if(!numeric2J(values,QStringLiteral("injection_calculated%1_ms").arg(slot),now,&v)||v<0)return false;
    *ms=v;return true;
}
// The existing Injection page has its own rolling curve. Store actual
// receipt times and one discontinuity per observed loss; do not apply the
// Mode-4 polling interval to the slower ordinary 2J diagnostic dialogue.
struct InjectionPlotHistory2J {
    QVector<double> time,points,observed;
    qint64 origin=0,lastAt=0;
    qulonglong sequence=0;
    double lastValue=0;
    bool gap=false;
    void reset(){*this=InjectionPlotHistory2J{};}
    bool observe(const QVariantMap &values,qint64 wallNow,double monotonicNow){
        const QString key=QStringLiteral("injection_calculated1_ms");
        if(origin<=0)origin=wallNow-qint64(monotonicNow*1000.0);
        const qint64 stamp=receivedAt(values,key);
        const auto seq=fieldReceiptSequence(values,key);
        double value=0;
        const bool available=calculatedInjection2J(values,1,wallNow,&value);
        const bool renewed=available&&newFieldReceipt(stamp,lastAt,lastAt>0&&value!=lastValue,seq,sequence);
        bool changed=false;
        if(renewed){
            time.append((stamp-origin)/1000.0);points.append(value);observed.append(monotonicNow);
            lastAt=stamp;sequence=seq;lastValue=value;gap=false;changed=true;
        }else if(!available&&lastAt>0&&!gap){
            time.append((wallNow-origin)/1000.0);
            points.append(std::numeric_limits<double>::quiet_NaN());
            observed.append(monotonicNow);gap=true;changed=true;
        }
        // Keep the existing 120-second window by monotonic observation
        // time even if a real receipt's wall clock moved backwards.
        while(!observed.isEmpty()&&observed.first()<monotonicNow-120.0){
            time.removeFirst();points.removeFirst();observed.removeFirst();changed=true;
        }
        return changed;
    }
};
inline QString coilDurationRawKey2J(const QString &key){
    if(key!=QStringLiteral("coil1_ms")&&key!=QStringLiteral("coil2_ms")&&
       key!=QStringLiteral("coil3_ms"))return {};
    return key.left(5)+QStringLiteral("_raw");
}
// Latest actual word, even if a later read failed. A historical positive
// duration must not replace the newer negative word in the data tables.
// The default remains the live-only check used by the dwell gauge.
inline QString coilWordWithoutDuration(const QVariantMap &values,const QString &key,qint64 now,
                                       bool requireCurrent=true){
    const QString rawKey=coilDurationRawKey2J(key);
    if(rawKey.isEmpty()||!values.contains(rawKey)||receivedAt(values,rawKey)<=0)return {};
    if(requireCurrent&&(!fieldAvailableForDisplay(values,rawKey,now)||
       values.value(QStringLiteral("_terminal_receipt")).toBool()))return {};
    bool ok=false;
    const quint32 raw=values.value(rawKey).toUInt(&ok);
    return ok&&raw>=0x8000u&&raw<=0xffffu?QString::number(raw):QString();
}
inline QByteArray diagnosticPayload(const QVariant &stored){
    if(stored.type()==QVariant::ByteArray)return stored.toByteArray();
    // Structured evidence JSON serializes packet bytes as hexadecimal.
    const QByteArray hex=stored.toString().simplified().remove(QLatin1Char(' ')).toLatin1();
    if(hex.size()%2)return {};
    for(char c:hex)if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f')))return {};
    return QByteArray::fromHex(hex);
}
// Identification is evidence from the ECU, not a condition for acquisition.
// 0E holds duplicated ROM bytes, 32 and 33 hold the same eight ROM characters.
inline QStringList firmwareCandidates2J(const QVariantMap &values){
    const auto packets=values.value(QStringLiteral("_measurement_packets")).toMap();
    QStringList candidates;
    const auto add=[&](const QByteArray &id){
        if(id.size()!=8)return;
        for(char c:id)if(quint8(c)<0x20||quint8(c)>0x7e)return;
        const QString name=QString::fromLatin1(id).trimmed().toUpper();
        if(!name.isEmpty())candidates<<name;
    };
    const auto p0e=diagnosticPayload(packets.value(QStringLiteral("0E")));
    if(p0e.size()>=18&&quint8(p0e.at(0))==0x61&&quint8(p0e.at(1))==0x0e){
        QByteArray id;bool paired=true;
        for(int i=2;i<18;i+=2){if(p0e.at(i)!=p0e.at(i+1))paired=false;id.append(p0e.at(i));}
        if(paired)add(id);
    }
    const auto p32=diagnosticPayload(packets.value(QStringLiteral("32")));
    if(p32.size()>=10&&quint8(p32.at(0))==0x61&&quint8(p32.at(1))==0x32)add(p32.mid(2,8));
    const auto p33=diagnosticPayload(packets.value(QStringLiteral("33")));
    if(p33.size()>=18&&quint8(p33.at(0))==0x61&&quint8(p33.at(1))==0x33)add(p33.mid(10,8));
    return candidates;
}
inline QString firmwareName2J(const QVariantMap &values){
    const auto candidates=firmwareCandidates2J(values);
    if(candidates.isEmpty())return {};
    for(const auto &candidate:candidates)if(candidates.count(candidate)>=2)return candidate;
    return candidates.size()==1?candidates.first():QString();
}
// Absolute addresses need consistent ROM evidence, independently of the
// ordinary diagnostic display's identity policy.
inline QString ramIdentity2J(const QVariantMap &values){
    const auto candidates=firmwareCandidates2J(values);
    if(candidates.isEmpty())return {};
    for(const auto &candidate:candidates)if(candidate!=candidates.first())return {};
    return candidates.first();
}
// Lot 99: these labels depend on the layout at receipt, not on permission
// to acquire the common diagnostic data.
// Service 21/20 describes the ECU configuration, not the physical sensors.
inline bool declaresTwoBanks2J(const QVariantMap &values){
    const auto key=QStringLiteral("feature_two_banks");
    return values.value(key).toBool()&&receivedAt(values,key)>0&&
        values.value(QStringLiteral("_measurement_available")).toMap().value(key).toBool()&&
        !values.value(QStringLiteral("_terminal_receipt")).toBool();
}
inline bool variantLambda2JField(const QString &key){
    return key==QStringLiteral("lambda_bank2_feedback_percent")||
           key==QStringLiteral("lambda_bank2_voltage_v")||
           key==QStringLiteral("lambda_bank2_closed_loop")||
           key==QStringLiteral("lambda_bank1_average_percent");
}
inline bool currentVariantLambda2J(const QVariantMap &values,const QString &key,qint64 now){
    if(!variantLambda2JField(key)||values.value(QStringLiteral("_terminal_receipt")).toBool()||
       !fieldAvailableForDisplay(values,key,now)||
       !values.value(QStringLiteral("_measurement_available")).toMap().value(key,false).toBool()||
       !values.value(QStringLiteral("_received")).toMap().contains(key))return false;
    const auto rom=ramIdentity2J(values);
    if(key==QStringLiteral("lambda_bank1_average_percent"))
        return rom==QStringLiteral("ADJMP002")||rom==QStringLiteral("ADJMP003")||
            rom==QStringLiteral("KSJBI009")||rom==QStringLiteral("KSJBP005")||rom==QStringLiteral("KSJBP007");
    return rom==QStringLiteral("KMJ7P003")||rom==QStringLiteral("KMJ7V001")||declaresTwoBanks2J(values);
}
// Lot 87: the named MM2 references are documentary, not an authorization
// list or a measurement of the installed calibration's actual bytes.
inline QString miniMpiReference2J(const QVariantMap &values,qint64 now){
    const QString block=QStringLiteral("32");
    const auto at=values.value(QStringLiteral("_measurement_packets_at")).toMap().value(block).toLongLong();
    if(at<=0||at>now||values.value(QStringLiteral("_terminal_receipt")).toBool()||
       !values.value(QStringLiteral("_measurement_block_available")).toMap().value(block,false).toBool()||
       !latest2JBlockRefusal(values,QStringLiteral("61/32")).isEmpty())return {};
    const auto p=diagnosticPayload(values.value(QStringLiteral("_measurement_packets")).toMap().value(block));
    if(p.size()<18||quint8(p.at(0))!=0x61||quint8(p.at(1))!=0x32)return {};
    const auto rom=ramIdentity2J(values);
    const auto calibration=QString::fromLatin1(p.mid(10,8)).toUpper();
    if(rom==QStringLiteral("ADJMP002")&&calibration==QStringLiteral("ADHME002"))return calibration;
    if(rom==QStringLiteral("ADJMP003")&&calibration==QStringLiteral("ADHME005"))return calibration;
    return {};
}
struct AnalogReference2J {const char *name;int low,high,backup;};
inline QList<AnalogReference2J> miniMpiAnalogReference2J(){
    // Same exact values in both distinct images, all 32 indices.
    QList<AnalogReference2J> r={
        {"MAP",10,940,843},{"Air admission",31,1001,586},
        {"Papillon",46,891,290},{"Cliquetis",0,1023,1},
        {"Lambda banc 1",0,1023,368},{"Lambda banc 2",0,1023,368},
        {"Potentiomètre EGR",0,1023,1},{"Batterie",239,837,558},
        {"Système (circuit non attribué)",882,1013,980},{"Pression atmosphérique",10,940,843},
        {"Température liquide",31,1001,252},{"Température carburant",31,1001,252},
        {"Température huile",26,1001,252},{"Alimentation capteurs",742,1013,928},
        {"Température extérieure",31,1001,593},{"Purge",0,1023,1},{"VIS 1",0,1023,1}};
    while(r.size()<32)r.append(AnalogReference2J{"Indice non attribué",0,1023,1});
    return r;
}
struct FunctionalReference2J {const char *symbol;int raw;const char *value;};
inline QList<FunctionalReference2J> miniMpiFunctionalReference2J(){
    return {{"fb_clamp_hi_corr",12000,"120 %"},{"fb_clamp_lo_corr",8000,"80 %"},
        {"fb_clamp_hi_time",120,"120 s"},{"fb_clamp_lo_time",60,"60 s"},
        {"fb_o2s_check_count",1500,"1500 tours"},{"fb_o2s_detect_count",2000,"2000 tours"},
        {"pbu_low_dif_limit",60,"60 (unité non établie)"},{"pbu_pres_dif_enbd",100,"1 kPa"},
        {"pbu_pres_enbi",8001,"80,01 kPa"},{"vs_0_4_sensor_fitted",2,"2 (code non interprété)"},
        {"vs_fault_jump_enbi",20,"20 km/h"},{"vs_fault_spd_enbi",250,"250 km/h"},
        {"vs_load_test_time",500,"5 s"},{"cam_tooth_int_limit",4,"4 tours"}};
}
// Complementary lambda fault flags are independent of 61/19. A missing,
// rejected or pre-clear receipt never supplies a negative fault result.
inline bool complementaryLambda2JField(const QString &key){
    return key==QStringLiteral("lambda_fault1_present")||key==QStringLiteral("lambda_fault1_logged")||
           key==QStringLiteral("lambda_fault2_present")||key==QStringLiteral("lambda_fault2_logged")||
           key==QStringLiteral("lambda_fitted1")||key==QStringLiteral("lambda_fitted2");
}
inline bool complementaryBackup2JField(const QString &key){
    return key==QStringLiteral("intake_air_backup_active")||key==QStringLiteral("ambient_air_failure_flag")||
           key==QStringLiteral("map_range_backup_logged")||key==QStringLiteral("map_variation_backup_logged")||
           key==QStringLiteral("map_backup_active");
}
inline bool complementaryEngine2JField(const QString &key){
    return key==QStringLiteral("engine_failed_start")||
           key==QStringLiteral("crank_missing_tooth_validation_failed")||
           key==QStringLiteral("crank_missing_tooth_interval_invalid")||
           key==QStringLiteral("cam_signal_ok")||key==QStringLiteral("cam_sync_loss_detected")||
           key==QStringLiteral("idle_control_abort_flag")||key==QStringLiteral("adaptation_disabled_fault_flag");
}
inline bool complementaryCommunication2JField(const QString &key){
    return key==QStringLiteral("ecu_serial_noise_flag")||key==QStringLiteral("ecu_serial_data_loss_flag")||
           key==QStringLiteral("ecu_serial_frame_error_flag")||key==QStringLiteral("ecu_serial_unexpected_interrupt_flag")||
           key==QStringLiteral("ecu_message_contents_error_flag")||key==QStringLiteral("ecu_tx_buffer_loss_flag");
}
inline bool complementaryStorage2JField(const QString &key){
    return key==QStringLiteral("ecu_saved_data_defaults_warning")||key==QStringLiteral("ecu_saved_data_not_latest_warning");
}
inline bool idleMonitoring2JField(const QString &key){
    return key.startsWith(QStringLiteral("idle_test_"))||
        key==QStringLiteral("idle_learning_phase")||key==QStringLiteral("idle_learning_authorized")||
        key==QStringLiteral("iac_monitor_pass_signal")||key==QStringLiteral("iac_monitor_abort_signal")||
        key==QStringLiteral("iac_monitor_phase")||key==QStringLiteral("idle_learned_base_steps");
}
inline bool ecuSelfTest2JRamField(const QString &key){
    return internalSelfTest2JField(key.toStdString());
}
inline bool complementaryDiagnostic2JField(const QString &key){
    if(idleMonitoring2JField(key)||ecuSelfTest2JRamField(key))return true;
    return complementaryLambda2JField(key)||complementaryBackup2JField(key)||complementaryEngine2JField(key)||
           complementaryCommunication2JField(key)||complementaryStorage2JField(key)||
           key==QStringLiteral("throttle_strategy_state")||key==QStringLiteral("map_strategy_state")||
           key==QStringLiteral("fuel_cranking_inhibited")||key==QStringLiteral("ignition_coil_stop_request")||
           key==QStringLiteral("cpu32_stack_word0_raw")||key==QStringLiteral("cpu32_stack_word1_raw")||
           key==QStringLiteral("idle_test_conditions_met")||key==QStringLiteral("idle_test_pass_signal")||
           key==QStringLiteral("idle_test_speed_difference_in_range")||
           key==QStringLiteral("idle_test_phase")||key==QStringLiteral("idle_test_speed_difference_rpm")||
           key==QStringLiteral("idle_test_max_difference_rpm")||key==QStringLiteral("idle_test_error_reference_rpm")||
           key==QStringLiteral("ecu_immobilised")||
           key==QStringLiteral("iac_force_requested")||key==QStringLiteral("iac_lock_requested")||
           key==QStringLiteral("iac_forced_position_steps")||key==QStringLiteral("iac_selected_position_steps")||
           key==QStringLiteral("iac_commanded_position_steps")||key==QStringLiteral("iac_moving")||
           key==QStringLiteral("diagnostic_fuel_disable")||key==QStringLiteral("diagnostic_ignition_disable")||
           key==QStringLiteral("purge_applied_percent")||key==QStringLiteral("purge_output_requested")||
           key==QStringLiteral("purge_on_time_ms")||key==QStringLiteral("purge_off_time_ms");
}
inline bool currentComplementaryDiagnostic2J(const QVariantMap &values,const QString &key,qint64 now){
    return complementaryDiagnostic2JField(key)&&
        !values.value(QStringLiteral("_terminal_receipt")).toBool()&&
        !values.value(QStringLiteral("_clear_acknowledged")).toBool()&&
        fieldAvailableForDisplay(values,key,now)&&
        values.value(QStringLiteral("_ram_field_addresses")).toMap().contains(key)&&
        values.value(QStringLiteral("_received")).toMap().contains(key)&&
        !ramIdentity2J(values).isEmpty();
}
inline bool currentComplementaryLambda2J(const QVariantMap &values,const QString &key,qint64 now){
    return complementaryLambda2JField(key)&&currentComplementaryDiagnostic2J(values,key,now);
}
struct ComplementaryLambda2JFault {
    QString key,label;
    bool current,asserted;
};
inline QList<ComplementaryLambda2JFault> complementaryLambda2JFaults(const QVariantMap &values,qint64 now,bool offline=false){
    QList<ComplementaryLambda2JFault> result;
    const auto fields=MemsStructuredDisplay::additional2JFields();
    const auto available=values.value(QStringLiteral("_measurement_available")).toMap();
    for(int i=0;i<fields.count;++i){
        const auto &f=fields.rows[i];
        const QString key=QString::fromLatin1(f.key);
        if(!key.startsWith(QStringLiteral("lambda_fault"))||!complementaryLambda2JField(key)||
           (!offline&&!values.contains(key)&&!available.contains(key)))continue;
        const bool current=!offline&&currentComplementaryLambda2J(values,key,now);
        result.append(ComplementaryLambda2JFault{key,QString::fromUtf8(f.rawLabel),current,
            current&&values.value(key).toBool()});
    }
    return result;
}
inline QList<ComplementaryLambda2JFault> complementaryBackup2JStates(const QVariantMap &values,qint64 now,bool offline=false){
    QList<ComplementaryLambda2JFault> result;
    const auto fields=MemsStructuredDisplay::additional2JFields();
    const auto available=values.value(QStringLiteral("_measurement_available")).toMap();
    for(int i=0;i<fields.count;++i){
        const auto &f=fields.rows[i];
        const QString key=QString::fromLatin1(f.key);
        if(!complementaryBackup2JField(key)||(!offline&&!values.contains(key)&&!available.contains(key)))continue;
        const bool current=!offline&&currentComplementaryDiagnostic2J(values,key,now);
        result.append(ComplementaryLambda2JFault{key,QString::fromUtf8(f.rawLabel),current,
            current&&values.value(key).toBool()});
    }
    return result;
}
inline QList<ComplementaryLambda2JFault> complementaryEngine2JStates(const QVariantMap &values,qint64 now,bool offline=false){
    QList<ComplementaryLambda2JFault> result;
    const auto fields=MemsStructuredDisplay::additional2JFields();
    const auto available=values.value(QStringLiteral("_measurement_available")).toMap();
    for(int i=0;i<fields.count;++i){
        const auto &f=fields.rows[i];
        const QString key=QString::fromLatin1(f.key);
        if(!complementaryEngine2JField(key)||(!offline&&!values.contains(key)&&!available.contains(key)))continue;
        const bool current=!offline&&currentComplementaryDiagnostic2J(values,key,now);
        result.append(ComplementaryLambda2JFault{key,QString::fromUtf8(f.rawLabel),current,
            current&&values.value(key).toBool()});
    }
    return result;
}
inline QList<ComplementaryLambda2JFault> complementaryCommunication2JStates(const QVariantMap &values,qint64 now,bool offline=false){
    QList<ComplementaryLambda2JFault> result;
    const auto fields=MemsStructuredDisplay::additional2JFields();
    const auto available=values.value(QStringLiteral("_measurement_available")).toMap();
    for(int i=0;i<fields.count;++i){
        const auto &f=fields.rows[i];
        const QString key=QString::fromLatin1(f.key);
        if(!complementaryCommunication2JField(key)||(!offline&&!values.contains(key)&&!available.contains(key)))continue;
        const bool current=!offline&&currentComplementaryDiagnostic2J(values,key,now);
        result.append(ComplementaryLambda2JFault{key,QString::fromUtf8(f.rawLabel),current,
            current&&values.value(key).toBool()});
    }
    return result;
}
inline QList<ComplementaryLambda2JFault> complementaryStorage2JStates(const QVariantMap &values,qint64 now,bool offline=false){
    QList<ComplementaryLambda2JFault> result;
    const auto fields=MemsStructuredDisplay::additional2JFields();
    const auto available=values.value(QStringLiteral("_measurement_available")).toMap();
    for(int i=0;i<fields.count;++i){
        const auto &f=fields.rows[i];
        const QString key=QString::fromLatin1(f.key);
        if(!complementaryStorage2JField(key)||(!offline&&!values.contains(key)&&!available.contains(key)))continue;
        const bool current=!offline&&currentComplementaryDiagnostic2J(values,key,now);
        result.append(ComplementaryLambda2JFault{key,QString::fromUtf8(f.rawLabel),current,
            current&&values.value(key).toBool()});
    }
    return result;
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
                QString::number(byte),interpreted,at,current,false,{},{},{},
                QStringLiteral("ordinary:")+id+QLatin1Char(':')+QString::number(i)});
        }
    }
    // RAM responses are address-free on the wire. The address here is the
    // retained outstanding request, not a byte fabricated in the reply.
    const auto ram=values.value(QStringLiteral("_ram_packets")).toMap();
    const auto ramTimes=values.value(QStringLiteral("_ram_packets_at")).toMap();
    const auto ramSeq=values.value(QStringLiteral("_ram_packets_sequence")).toMap();
    const auto ramIds=values.value(QStringLiteral("_ram_packets_identity")).toMap();
    const auto refusalSeq=values.value(QStringLiteral("_read_refusals_sequence")).toMap();
    const auto ramAddress=values.value(QStringLiteral("_ram_field_addresses")).toMap();
    const auto fieldStatus=values.value(QStringLiteral("_measurement_available")).toMap();
    const auto fieldSequences=values.value(QStringLiteral("_measurement_field_sequence")).toMap();
    const auto identity=ramIdentity2J(values);
    for(auto it=ram.cbegin();it!=ram.cend();++it){
        const auto request=diagnosticPayload(it.key());
        const auto p=diagnosticPayload(it.value());
        if(request.size()!=5||quint8(request.at(0))!=0x23||
           p.size()!=int(quint8(request.at(4)))+1||quint8(p.at(0))!=0x63)continue;
        const auto at=ramTimes.value(it.key()).toLongLong();
        const unsigned address=(unsigned(quint8(request.at(1)))<<16)|(unsigned(quint8(request.at(2)))<<8)|quint8(request.at(3));
        bool accepted=false;
        const auto packetSequence=ramSeq.value(it.key()).toULongLong();
        for(auto f=ramAddress.cbegin();f!=ramAddress.cend();++f)
            if(f.value().toUInt()>=address&&f.value().toUInt()<address+unsigned(p.size()-1)&&
               fieldStatus.value(f.key()).toBool()&&fieldSequences.value(f.key()).toULongLong()==packetSequence){
                accepted=true;
                break;
            }
        const bool current=accepted&&at>0&&!identity.isEmpty()&&identity==ramIds.value(it.key()).toString()&&
            ramSeq.value(it.key()).toULongLong()>refusalSeq.value(it.key()).toULongLong()&&
            !values.value(QStringLiteral("_terminal_receipt")).toBool();
        for(int i=1;i<p.size();++i){
            const unsigned v=quint8(p.at(i));
            rows.append(Received2JRow{QStringLiteral("63/%1 [%2]").arg(address,4,16,QLatin1Char('0')).arg(i-1,2,10,QLatin1Char('0')).toUpper(),
                QString::number(v),QStringLiteral("0x")+QStringLiteral("%1").arg(v,2,16,QLatin1Char('0')).toUpper(),at,current,false,{},{},{},
                QStringLiteral("ram:")+it.key()+QLatin1Char(':')+QString::number(i-1)});
        }
    }
    const auto unmatched=values.value(QStringLiteral("_ram_unmatched")).toMap();
    const auto unmatchedAt=values.value(QStringLiteral("_ram_unmatched_at")).toMap();
    for(auto it=unmatched.cbegin();it!=unmatched.cend();++it){
        const auto request=it.key();
        const auto p=diagnosticPayload(it.value());
        if(request.size()!=10||!request.startsWith(QStringLiteral("23"))||p.isEmpty()||quint8(p.at(0))!=0x63)continue;
        // Only request context is known for an unexpected-length response.
        // Never show those bytes as decoded RAM or as a current measure.
        rows.append(Received2JRow{QStringLiteral("23/")+(request.startsWith(QStringLiteral("2300"))?request.mid(4,4):request.mid(2,6)),
            QString::fromLatin1(p.toHex(' ').toUpper()),QString(),unmatchedAt.value(request).toLongLong(),false,false,{},{},{},
            QStringLiteral("unmatched:")+request});
    }
    const auto refusals=values.value(QStringLiteral("_read_refusals")).toMap();
    const auto refusalTimes=values.value(QStringLiteral("_read_refusals_at")).toMap();
    for(auto it=refusals.cbegin();it!=refusals.cend();++it){
        const QString request=it.key().toUpper();
        if(request.size()==10&&request.startsWith(QStringLiteral("23"))){
            const auto p=diagnosticPayload(it.value());
            if(p.size()<3||quint8(p.at(0))!=0x7f||quint8(p.at(1))!=0x23)continue;
            rows.append(Received2JRow{QStringLiteral("23/")+(request.startsWith(QStringLiteral("2300"))?request.mid(4,4):request.mid(2,6)),
                QString::fromLatin1(p.toHex(' ').toUpper()),QString(),refusalTimes.value(it.key()).toLongLong(),
                refusalSeq.value(it.key()).toULongLong()>ramSeq.value(it.key()).toULongLong(),true,{},{},{},
                QStringLiteral("refusal:")+request});
            continue;
        }
        if(request.size()!=4||!request.startsWith(QStringLiteral("21")))continue;
        const QByteArray p=diagnosticPayload(it.value());
        if(p.size()<3||quint8(p.at(0))!=0x7f||quint8(p.at(1))!=0x21)continue;
        const QString packet=QStringLiteral("61/")+request.right(2);
        rows.append(Received2JRow{QStringLiteral("21/")+request.right(2),
            QString::fromLatin1(p.toHex(' ').toUpper()),QString(),refusalTimes.value(it.key()).toLongLong(),
            !latest2JBlockRefusal(values,packet).isEmpty(),true,{},{},{},
            QStringLiteral("refusal:")+request});
    }
    return rows;
}
// Additional fully decoded fields share the existing scrolling data rows.
// Keep the original received bytes as separate evidence, without collapsing them.
// One passive status for both data pages, distinct from strict diagnostic
// freshness. Do not equate an ordinary polling interval with a failed read.
inline bool currentDataRow2J(const QVariantMap &values,const QString &key,qint64 now){
    if(values.value(QStringLiteral("_terminal_receipt")).toBool())return false;
    if(key==QStringLiteral("faults_raw"))return currentFaultRead(values,now);
    if(complementaryDiagnostic2JField(key))return currentComplementaryDiagnostic2J(values,key,now);
    if(variantLambda2JField(key))return currentVariantLambda2J(values,key,now);
    return fieldAvailableForDisplay(values,key,now);
}
// A grouped 61 reply may supply a common field normally documented under
// a different ID. Use the actual source for display/refusal attribution.
inline QString dataRowPacket2J(const QVariantMap &values,const QString &key,const QString &documented){
    const auto sources=values.value(QStringLiteral("_measurement_sources")).toMap();
    bool ok=false;
    const uint id=sources.value(key).toUInt(&ok);
    return ok&&id<=255u&&receivedAt(values,key)>0?
        QStringLiteral("61/%1").arg(id,2,16,QLatin1Char('0')).toUpper():documented;
}
inline QList<Received2JRow> received2JDisplayRows(const QVariantMap &values,qint64 now,bool includeTechnical=true){
    QList<Received2JRow> rows;
    const auto fields=MemsStructuredDisplay::additional2JFields();
    const auto raw=values.value(QStringLiteral("_received")).toMap();
    const auto sources=values.value(QStringLiteral("_measurement_sources")).toMap();
    const auto ramAddresses=values.value(QStringLiteral("_ram_field_addresses")).toMap();
    const auto fieldTimes=values.value(QStringLiteral("_received_at")).toMap();
    for(int i=0;i<fields.count;++i){
        const auto &f=fields.rows[i];
        const QString key=QString::fromLatin1(f.key);
        if(!includeTechnical&&!mechanic2JField(key))continue;
        const QString coilWord=coilWordWithoutDuration(values,key,now,false);
        if(!coilWord.isEmpty()){
            const QString rawKey=coilDurationRawKey2J(key);
            // Keep the existing third-coil row, even when the first reply
            // supplies no interpretable duration. An empty interpretation
            // uses the existing raw/uninterpreted status in both tables.
            rows.append(Received2JRow{QStringLiteral("61/0B"),coilWord,QString(),
                receivedAt(values,rawKey),currentDataRow2J(values,rawKey,now),false,
                QString::fromUtf8(f.rawLabel),key,QString::fromUtf8(f.unit)});
            continue;
        }
        const qint64 at=fieldTimes.value(key).toLongLong();
        if(!values.contains(key)||!raw.contains(key)||at<=0)continue;
        const QString address=ramAddresses.contains(key)?
            QStringLiteral("63/%1").arg(ramAddresses.value(key).toUInt(),4,16,QLatin1Char('0')).toUpper():
            sources.contains(key)?QStringLiteral("61/%1").arg(sources.value(key).toUInt(),2,16,QLatin1Char('0')).toUpper():QString::fromLatin1(f.packet);
        const QString unit=QString::fromUtf8(f.unit);
        const QString interpreted=key.endsWith(QStringLiteral("_raw"))?
            QStringLiteral("0x")+QString::number(raw.value(key).toUInt(),16).toUpper():
            unit==QStringLiteral("0/1")?(values.value(key).toBool()?QStringLiteral("Oui"):QStringLiteral("Non")):
            QString::number(values.value(key).toDouble(),'g',12)+(unit.isEmpty()?QString():QStringLiteral(" ")+unit);
        const bool current=currentDataRow2J(values,key,now);
        rows.append(Received2JRow{address,raw.value(key).toString(),interpreted,at,
            current,false,QString::fromUtf8(f.rawLabel),key});
    }
    if(includeTechnical)rows.append(received2JRows(values,now));
    return rows;
}
// Layout state belongs to the current presentation, not the decoder or journal.
inline QString stable2JRowIdentity(const Received2JRow &row){
    return !row.translationKey.isEmpty()?QStringLiteral("field:")+row.translationKey:row.rowIdentity;
}
using Stable2JColumns=QList<QList<Received2JRow>>;
inline void updateStable2JColumns(Stable2JColumns &columns,const QList<Received2JRow> &incoming,
                                   const QList<int> &baseCounts){
    if(columns.size()!=baseCounts.size()){
        columns.clear();
        for(int i=0;i<baseCounts.size();++i)columns.append(QList<Received2JRow>{});
    }
    if(columns.isEmpty())return;
    QHash<QString,QPair<int,int>> positions;
    for(int col=0;col<columns.size();++col){
        for(int row=0;row<columns[col].size();++row){
            auto &old=columns[col][row];
            positions.insert(stable2JRowIdentity(old),qMakePair(col,row));
            // A row omitted from this snapshot keeps its name and position,
            // not its former value, timestamp or assertion of availability.
            old.received=QStringLiteral("--");old.hex=QStringLiteral("--");
            old.at=0;old.current=false;old.refused=false;
        }
    }
    // Preserve the initial balanced column-major distribution. Later arrivals
    // are appended to the shortest column, never moving an existing row.
    int initialTotal=incoming.size();
    for(int n:baseCounts)initialTotal+=n;
    const int initialTarget=(initialTotal+columns.size()-1)/columns.size();
    const bool initial=positions.isEmpty();
    int initialCol=0;
    for(const auto &entry:incoming){
        const auto key=stable2JRowIdentity(entry);
        const auto existing=positions.constFind(key);
        if(existing!=positions.cend()){
            columns[existing.value().first][existing.value().second]=entry;
            continue;
        }
        int col=0;
        if(initial){
            while(initialCol+1<columns.size()&&baseCounts.at(initialCol)+columns.at(initialCol).size()>=initialTarget)
                ++initialCol;
            col=initialCol;
        }else for(int i=1;i<columns.size();++i)
            if(baseCounts.at(i)+columns.at(i).size()<baseCounts.at(col)+columns.at(col).size())col=i;
        positions.insert(key,qMakePair(col,int(columns.at(col).size())));
        columns[col].append(entry);
    }
}
inline qint64 latestRefusalReceived(const QVariantMap &values){
    const auto replies=values.value(QStringLiteral("_read_refusals")).toMap();
    const auto times=values.value(QStringLiteral("_read_refusals_at")).toMap();
    qint64 latest=0;
    for(auto it=replies.cbegin();it!=replies.cend();++it)
        if(!it.value().toString().isEmpty())latest=qMax(latest,times.value(it.key()).toLongLong());
    return latest;
}
// Unattributed 21 replies count for the journal, not for fresh measurements.
inline qint64 latestUnattributed21Received(const QVariantMap &values){
    const auto packets=values.value(QStringLiteral("_unattributed_21")).toMap();
    const auto times=values.value(QStringLiteral("_unattributed_21_at")).toMap();
    qint64 latest=0;
    for(auto it=times.cbegin();it!=times.cend();++it)
        if(!packets.value(it.key()).toString().isEmpty())latest=qMax(latest,it.value().toLongLong());
    return latest;
}
inline qint64 latestJournalEvidence(const QVariantMap &values){
    return qMax(qMax(qMax(latestEvidenceReceived(values),clearAcknowledgedAt(values)),latestRefusalReceived(values)),
                latestUnattributed21Received(values));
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
        if(prior.contains(QStringLiteral("_faults_2j_registers")))evidence.insert(QStringLiteral("_faults_2j_registers"),prior.value(QStringLiteral("_faults_2j_registers")));
    }
    return evidence;
}
// Historical pre-clear DTCs retain their original per-field timestamps.
// The row belongs to the later acknowledgement event, not to an earlier
// point in the CSV timeline where replay would reject it as out of order.
inline qint64 recordTime(const QVariantMap &values,const QString &family,qint64 now){
    const qint64 received=qMax(qMax(latestEvidenceReceived(values),latestRefusalReceived(values)),
                              latestUnattributed21Received(values));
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
                          qMakePair(QStringLiteral("_read_refusals_at"),QStringLiteral("_read_refusals")),
                          qMakePair(QStringLiteral("_ram_packets_at"),QStringLiteral("_ram_packets")),
                          qMakePair(QStringLiteral("_unattributed_21_at"),QStringLiteral("_unattributed_21"))}){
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
// New 2J segments are UTF-8 regardless of the Windows ANSI code page.
// The existing CSV reader auto-detects the BOM and already accepts one
// at the schema marker. Old files keep their original reading path.
inline void configureJournalStream2J(QTextStream &stream){
    stream.setCodec("UTF-8");
    stream.setGenerateByteOrderMark(true);
}
// Same two lines and field order as the structured schema-1 writer.
// Group the output in a single stream insertion without changing the
// decimal conversion, packet representation, empty cells or newline.
inline QString journalRecord2J(const QVariantMap &values,const QStringList &keys,const QString &stamp){
    const auto times=values.value(QStringLiteral("_received_at")).toMap();
    QString record=QStringLiteral("# RECEIVED_JSON=")+QString::fromUtf8(receivedEvidenceJson(values));
    record+=QLatin1Char('\n');record+=stamp;
    for(const auto &key:keys){record+=QLatin1Char(',');record+=values.value(key).toString();}
    for(const auto &key:keys){record+=QLatin1Char(',');record+=times.value(key).toString();}
    record+=values.value(QStringLiteral("_faults_current")).toBool()?QStringLiteral(",1"):QStringLiteral(",0");
    record+=values.value(QStringLiteral("_faults_complete")).toBool()?QStringLiteral(",1"):QStringLiteral(",0");
    record+=QLatin1Char('\n');
    return record;
}
inline bool duplicateJournalCycle2J(const QVariantMap &values,qint64 rowTime,const QString &record,const QString &previous){
    // No deduplication for unnumbered records, fallback wall-clock times,
    // terminal events or clear acknowledgements. Do not compare only
    // measurements: all JSON proof, status flags and CSV text must match.
    return values.value(QStringLiteral("_receipt_sequence")).toULongLong()>0&&rowTime>0&&
        values.value(QStringLiteral("_cycle_received_at")).toLongLong()==rowTime&&
        !values.value(QStringLiteral("_terminal_receipt")).toBool()&&
        !values.value(QStringLiteral("_clear_acknowledged")).toBool()&&
        !previous.isEmpty()&&record==previous;
}
inline QVariantMap readReceivedEvidenceJson(const QByteArray &json){
    QJsonParseError error;
    const auto doc=QJsonDocument::fromJson(json,&error);
    return error.error==QJsonParseError::NoError&&doc.isObject()?doc.toVariant().toMap():QVariantMap{};
}
// A 2J CSV cell and its JSON receipt describe the same observation. Old
// CSV-only rows remain readable; a conflicting recorded pair is not a
// measured plot point. Keep the original text independently of this check.
enum class RecordedPlotEvidence2J { Absent, Matching, Conflict };
inline RecordedPlotEvidence2J recordedPlotEvidence2J(const QVariantMap &evidence,const QString &key,
                                                     const QString &original,qint64 received){
    const qint64 at=receivedAt(evidence,key);
    if(!evidence.contains(key)||at<=0)return RecordedPlotEvidence2J::Absent;
    if(at!=received)return RecordedPlotEvidence2J::Conflict;
    const auto recorded=evidence.value(key).toString();
    if(recorded==original)return RecordedPlotEvidence2J::Matching;
    bool aOk=false,bOk=false;
    const double a=recorded.toDouble(&aOk);
    QString normalized=original;normalized.replace(QLatin1Char(','),QLatin1Char('.'));
    const double b=normalized.toDouble(&bOk);
    return aOk&&bOk&&qIsFinite(a)&&qIsFinite(b)&&a==b?
        RecordedPlotEvidence2J::Matching:RecordedPlotEvidence2J::Conflict;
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
