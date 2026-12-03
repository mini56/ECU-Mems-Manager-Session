#ifndef MEMS2JPROTOCOL_H
#define MEMS2JPROTOCOL_H

// MEMS 2J read-only K-Line transport. Based on the already archived RoverMEMS
// sources (James Portman, GPLv3), research/mems/lecture-ecu-19-2j-3/.
// Independent of librosco: do not feed MEMS 2J replies to ROSCO 0x80/0x7D.
#include <QByteArray>
#include <QElapsedTimer>
#include <QDateTime>
#include <QSerialPort>
#include "ecucommunicationtraceio.h"
#include <QStringList>
#include <QThread>
#include <QList>
#include <QVariantMap>
#include <QtGlobal>
#include <functional>

namespace Mems2JProtocol {

inline quint8 byte(const QByteArray &s, int i)
{
    return quint8(static_cast<unsigned char>(s.at(i)));
}
inline quint16 u16(const QByteArray &s, int i)
{
    return quint16((quint16(byte(s, i)) << 8) | byte(s, i + 1));
}
inline QByteArray frame(const QByteArray &payload)
{
    // The protocol carries an unsigned one-byte payload length.
    if (payload.isEmpty() || payload.size() > 255)
        return QByteArray();
    QByteArray result;
    result.append(char(payload.size()));
    result.append(payload);
    unsigned int checksum = 0;
    for (char ch : result)
        checksum += quint8(static_cast<unsigned char>(ch));
    result.append(char(checksum & 0xFFu));
    return result;
}
inline bool unpack(const QByteArray &packet, QByteArray *payload)
{
    if (packet.size() < 3)
        return false;
    const int size = byte(packet, 0);
    if (size < 1 || packet.size() != size + 2)
        return false;
    unsigned int checksum = 0;
    for (int i = 0; i <= size; ++i)
        checksum += byte(packet, i);
    if ((checksum & 0xFFu) != byte(packet, size + 1))
        return false;
    if (payload)
        *payload = packet.mid(1, size);
    return true;
}
inline quint16 generateKey(quint16 seed)
{
    // Portage exact de rovermems-reference/ecu-auth.go.
    const auto bit = [](quint16 v, int n) { return (v >> n) & 1u; };
    int loops = 1 + (bit(seed,15) ? 8 : 0) + (bit(seed,7) ? 4 : 0)
                  + (bit(seed,4) ? 2 : 0) + (bit(seed,0) ? 1 : 0);
    quint16 key = 0;
    while (loops-- > 0)
    {
        key = quint16(seed >> 1);
        if (bit(seed,13) && bit(seed,3))
            key = quint16(key & 0xFFFEu);
        else
            key = quint16(key | 0x0001u);
        if (bit(seed,9) ^ bit(seed,8) ^ bit(seed,2) ^ bit(seed,1))
            key = quint16(key | 0x8000u);
        seed = key;
    }
    return key;
}

// 21 19 bit names are documented for Mini MPi ONLY, not proven universal
// on VVC/other MEMS 2J. Keep this qualification in the UI.
struct FaultBitLabel { int index; quint8 mask; const char *text; };
inline const QList<FaultBitLabel>& faultBitLabels(){
    static const QList<FaultBitLabel> bits = {
        {4,0x40,"Température extérieure : tension basse"},
        {4,0x20,"Alimentation : tension basse"},
        {4,0x10,"Température huile : tension basse"},
        {4,0x04,"Température liquide : tension basse"},
        {4,0x01,"Système : tension basse"},
        {5,0x80,"Batterie : tension basse"},
        {5,0x10,"Lambda banc 1 : tension basse"},
        {5,0x04,"Papillon : tension basse"},
        {5,0x02,"Air admission : tension basse"},
        {5,0x01,"MAP : tension basse"},
        {8,0x40,"Température extérieure : tension haute"},
        {8,0x20,"Alimentation : tension haute"},
        {8,0x10,"Température huile : tension haute"},
        {8,0x04,"Température liquide : tension haute"},
        {8,0x01,"Système : tension haute"},
        {9,0x80,"Batterie : tension haute"},
        {9,0x10,"Lambda banc 1 : tension haute"},
        {9,0x04,"Papillon : tension haute"},
        {9,0x02,"Air admission : tension haute"},
        {9,0x01,"MAP : tension haute"},
        {12,0x40,"Température extérieure : présent"},
        {12,0x20,"Alimentation : présent"},
        {12,0x10,"Température huile : présent"},
        // bit2 index 12 is ambiguous in the original Go source.
        {12,0x04,"Bit 12.2 : liquide / tension système (ambigu, non attribué)"},
        {13,0x80,"Batterie : présent"},
        {13,0x10,"Lambda banc 1 : présent"},
        {13,0x04,"Papillon : présent"},
        {13,0x02,"Air admission : présent"},
        {13,0x01,"MAP : présent"},
        {23,0x08,"MAP : présent (second groupe)"},
        {23,0x04,"Température huile : présent (second groupe)"},
        {23,0x02,"Air admission : présent (second groupe)"},
        {23,0x01,"Température liquide : présent (second groupe)"},
        {25,0x08,"MAP : historique"},
        {25,0x04,"Température huile : historique"},
        {25,0x02,"Air admission : historique"},
        {25,0x01,"Température liquide : historique"},
        {26,0x01,"Vitesse route : présent"},
        {26,0x02,"Communication boîte auto : présent"},
        {26,0x10,"Correction carburant banc 1 : présent"},
        {26,0x20,"Correction carburant banc 2 : présent"},
        {28,0x01,"Vitesse route : historique"},
        {28,0x02,"Communication boîte auto : historique"},
        {28,0x10,"Correction carburant : historique"}
    };
    return bits;
}
inline QStringList decodeFaults(const QByteArray &p)
{
    QStringList result;
    if(p.size()<2||byte(p,0)!=0x61||byte(p,1)!=0x19)return result;
    for(const auto &b:faultBitLabels())
        if(p.size()>b.index&&(byte(p,b.index)&b.mask))
            result.append(QString::fromUtf8(b.text));
    return result;
}
// Set bits without a documented interpretation are evidence, not faults
// or proof of health. Preserve their exact position in the payload.
inline QStringList unassignedFaultBits(const QByteArray &p){
    QStringList result;
    if(p.size()<2||byte(p,0)!=0x61||byte(p,1)!=0x19)return result;
    for(int i=2;i<p.size();++i){
        unsigned mask=0;
        for(const auto &b:faultBitLabels())if(b.index==i)mask|=b.mask;
        const unsigned unknown=unsigned(byte(p,i))&~mask;
        if(unknown)result<<QStringLiteral("61/19 [%1] = %2").arg(i).arg(unknown,2,16,QLatin1Char('0')).toUpper();
    }
    return result;
}

inline void noteReceivedAt(QVariantMap *out,const QString &key)
{
    QVariantMap times=out->value(QStringLiteral("_received_at")).toMap();
    times.insert(key,QDateTime::currentMSecsSinceEpoch());
    out->insert(QStringLiteral("_received_at"),times);
}
// A reception counter belongs to the transport session, not the wall clock.
// Only a verified positive packet or an actual ECU refusal increments it;
// a timeout, stale cache or unsent request cannot create a receipt.
inline void notePacketReceipt(QVariantMap *out){
    const auto key=QStringLiteral("_receipt_sequence");
    out->insert(key,QVariant::fromValue(out->value(key).toULongLong()+qulonglong(1)));
}
// A negative response is proof of communication, not a sensor value.
// Preserve it separately from positive measurements and fault reads.
inline bool retainReadRefusal(QVariantMap *out,const QByteArray &request,const QByteArray &reply){
    if(!out||request.isEmpty()||reply.size()<3||byte(reply,0)!=0x7f||
       byte(reply,1)!=byte(request,0)||byte(reply,2)==0x78)return false;
    const QString key=QString::fromLatin1(request.toHex().toUpper());
    QVariantMap refusals=out->value(QStringLiteral("_read_refusals")).toMap();
    QVariantMap times=out->value(QStringLiteral("_read_refusals_at")).toMap();
    refusals.insert(key,QString::fromLatin1(reply.toHex().toUpper()));
    times.insert(key,QDateTime::currentMSecsSinceEpoch());
    out->insert(QStringLiteral("_read_refusals"),refusals);
    out->insert(QStringLiteral("_read_refusals_at"),times);
    notePacketReceipt(out);
    auto sequences=out->value(QStringLiteral("_read_refusals_sequence")).toMap();
    sequences.insert(key,out->value(QStringLiteral("_receipt_sequence")));
    out->insert(QStringLiteral("_read_refusals_sequence"),sequences);
    return true;
}
// A validated response already in the receive buffer is not a timeout.
// A deadline limits additional I/O; cancellation or a failed transport
// still prevents continuing the session even when a final reply exists.
enum class ReplyStatus { Timeout, Positive, Negative, StoppedPositive, StoppedNegative };
inline ReplyStatus validatedReplyStatus(bool positive,bool cancelled,bool transportFailed){
    if(cancelled||transportFailed)
        return positive?ReplyStatus::StoppedPositive:ReplyStatus::StoppedNegative;
    return positive?ReplyStatus::Positive:ReplyStatus::Negative;
}
struct PollCoverage {
    bool responded=false;
    void observe(bool positive,bool refused){responded=responded||positive||refused;}
    bool shouldRequest(int index,int scheduled) const{return index<scheduled||!responded;}
};
// Existing read-only services, first the usual rotating subset, then the
// remaining documented blocks as fallback. No new command is introduced.
inline QList<quint8> pollPlan(int &primaryPosition,int &extraPosition){
    static const quint8 primary[]={0x01,0x03,0x07,0x08,0x0A,0x0F,0x10,0x12,0x13};
    static const quint8 extra[]={0x00,0x02,0x05,0x06,0x0B,0x0C,0x0D,0x11,0x21,0x25,0x3A};
    constexpr int np=sizeof(primary)/sizeof(primary[0]),ne=sizeof(extra)/sizeof(extra[0]);
    QList<quint8> ids={0x09,0x19};
    for(int i=0;i<4;++i){
        ids.append(primary[primaryPosition]);
        primaryPosition=(primaryPosition+1)%np;
    }
    ids.append(extra[extraPosition]);
    extraPosition=(extraPosition+1)%ne;
    for(quint8 id:primary)if(!ids.contains(id))ids.append(id);
    for(quint8 id:extra)if(!ids.contains(id))ids.append(id);
    return ids;
}
inline constexpr int scheduledPollCount(){return 7;}
// Track each field by the block which actually supplied it, not by
// firmware or a fixed wall-clock limit. A new attempt invalidates only
// fields owned by that block; their historical values are preserved.
inline void beginMeasurementAttempt(QVariantMap *out,quint8 id){
    auto blocks=out->value(QStringLiteral("_measurement_block_available")).toMap();
    blocks.insert(QStringLiteral("%1").arg(id,2,16,QLatin1Char('0')).toUpper(),false);
    out->insert(QStringLiteral("_measurement_block_available"),blocks);
    const auto sources=out->value(QStringLiteral("_measurement_sources")).toMap();
    auto current=out->value(QStringLiteral("_measurement_available")).toMap();
    for(auto it=sources.cbegin();it!=sources.cend();++it)
        if(it.value().toUInt()==unsigned(id))current.insert(it.key(),false);
    out->insert(QStringLiteral("_measurement_available"),current);
}
inline void noteMeasurementField(QVariantMap *out,quint8 id,const QString &key){
    auto sources=out->value(QStringLiteral("_measurement_sources")).toMap();
    auto current=out->value(QStringLiteral("_measurement_available")).toMap();
    sources.insert(key,unsigned(id));current.insert(key,true);
    out->insert(QStringLiteral("_measurement_sources"),sources);
    out->insert(QStringLiteral("_measurement_available"),current);
    noteReceivedAt(out,key);
    // retainMeasurementPacket already advanced the session counter.
    // Attribute that actual packet to each field it supplied, not to
    // unrelated cached fields in the same polling cycle.
    auto sequences=out->value(QStringLiteral("_measurement_field_sequence")).toMap();
    sequences.insert(key,out->value(QStringLiteral("_receipt_sequence")));
    out->insert(QStringLiteral("_measurement_field_sequence"),sequences);
}
// A failed request invalidates the current status, not the last received bytes.
inline void noteFaultReadFailure(QVariantMap *out){
    out->insert(QStringLiteral("_faults_current"),false);
    out->insert(QStringLiteral("_faults_complete"),false);
}
// 28-byte positive payload observed on the MKC104290 in 160 checksummed
// replies. Longer variants may carry the optional historic byte at index 28.
// Completeness describes the received layout, not exhaustive bit semantics.
inline bool faultReadComplete(const QByteArray &reply){
    return reply.size()>=28&&byte(reply,0)==0x61&&byte(reply,1)==0x19;
}
inline void noteFaultReadSuccess(QVariantMap *out,const QByteArray &reply,bool complete){
    out->insert(QStringLiteral("faults_raw"),QString::fromLatin1(reply.toHex(' ').toUpper()));
    noteReceivedAt(out,QStringLiteral("faults_raw"));
    notePacketReceipt(out);
    out->insert(QStringLiteral("_faults_receipt_sequence"),out->value(QStringLiteral("_receipt_sequence")));
    out->insert(QStringLiteral("_faults_current"),true);
    out->insert(QStringLiteral("_faults_complete"),complete);
    out->insert(QStringLiteral("_faults_last_complete"),complete);
    out->insert(QStringLiteral("_faults_uninterpreted"),unassignedFaultBits(reply));
}
// An acknowledged clear changes ECU state, not the historical receipt.
// Move the last read to metadata so it cannot be mistaken for a fresh
// zero-fault reply and remains available to the existing evidence logger.
inline void archiveFaultReadBeforeClear(QVariantMap *out){
    const QString key=QStringLiteral("faults_raw");
    QVariantMap times=out->value(QStringLiteral("_received_at")).toMap();
    const qint64 at=times.value(key).toLongLong();
    if(at>0&&out->contains(key)){
        QVariantMap prior{{QStringLiteral("raw"),out->value(key)},
                          {QStringLiteral("received_at"),at},
                          {QStringLiteral("complete"),out->value(QStringLiteral("_faults_last_complete"),out->value(QStringLiteral("_faults_complete")))},
                          {QStringLiteral("uninterpreted"),out->value(QStringLiteral("_faults_uninterpreted"))}};
        out->insert(QStringLiteral("_previous_fault_read"),prior);
    }
    out->remove(key);times.remove(key);
    out->insert(QStringLiteral("_received_at"),times);
    out->remove(QStringLiteral("_faults_complete"));
    out->remove(QStringLiteral("_faults_last_complete"));
    out->remove(QStringLiteral("_faults_uninterpreted"));
    out->remove(QStringLiteral("_faults_current"));
}
// Preserve the complete positive measurement payload, independently of
// the number of fields with an established interpretation. Internal
// metadata: not a physical field, plot channel or CSV column.
inline void retainMeasurementPacket(QVariantMap *out,quint8 id,const QByteArray &payload)
{
    const QString key=QStringLiteral("%1").arg(id,2,16,QLatin1Char('0')).toUpper();
    QVariantMap packets=out->value(QStringLiteral("_measurement_packets")).toMap();
    QVariantMap times=out->value(QStringLiteral("_measurement_packets_at")).toMap();
    packets.insert(key,payload);
    times.insert(key,QDateTime::currentMSecsSinceEpoch());
    auto blocks=out->value(QStringLiteral("_measurement_block_available")).toMap();
    blocks.insert(key,true);
    out->insert(QStringLiteral("_measurement_block_available"),blocks);
    out->insert(QStringLiteral("_measurement_packets"),packets);
    out->insert(QStringLiteral("_measurement_packets_at"),times);
    notePacketReceipt(out);
    auto sequences=out->value(QStringLiteral("_measurement_packets_sequence")).toMap();
    sequences.insert(key,out->value(QStringLiteral("_receipt_sequence")));
    out->insert(QStringLiteral("_measurement_packets_sequence"),sequences);
}
inline bool decodeMeasurement(quint8 id, const QByteArray &p, QVariantMap *out)
{
    if (!out || p.size() < 2 || p.size()>255 || byte(p,0)!=0x61 || byte(p,1)!=id)
        return false;
    beginMeasurementAttempt(out,id);
    retainMeasurementPacket(out,id,p);
    const auto set = [out,id](const char *name, double n, unsigned received) {
        const QString key=QString::fromLatin1(name);
        out->insert(key,n);
        noteMeasurementField(out,id,key);
        QVariantMap raw=out->value(QStringLiteral("_received")).toMap();
        raw.insert(key,received);
        out->insert(QStringLiteral("_received"),raw);
    };
    switch (id)
    {
    case 0x00: case 0x06:
        // RoverMEMS knows these packets but does not assign proven units.
        // Retain exact bytes instead of inventing sensor conversions.
        out->insert(QStringLiteral("data_%1_raw").arg(id,2,16,QChar('0')).toUpper(),
                    QString::fromLatin1(p.toHex(' ').toUpper()));
        noteMeasurementField(out,id,QStringLiteral("data_%1_raw").arg(id,2,16,QChar('0')).toUpper());
        return true;
    case 0x01: case 0x02: case 0x03:
        if (p.size()<4) return false;
        set(id==0x01?"coolant_c":id==0x02?"oil_c":"intake_c",
            (double(u16(p,2))-2732.0)/10.0,u16(p,2));
        return true;
    case 0x05: if (p.size()<4) return false; set("fuel_raw",u16(p,2),u16(p,2)); return true;
    case 0x07: if (p.size()<4) return false; set("map_kpa",u16(p,2)/100.0,u16(p,2)); return true;
    case 0x08: if (p.size()<4) return false; set("throttle_deg",u16(p,2)/100.0,u16(p,2)); return true;
    case 0x09: if (p.size()<4) return false; set("rpm",u16(p,2),u16(p,2)); return true;
    case 0x0A:
        if (p.size()<4) return false;
        set("lambda_feedback_percent",u16(p,2)/100.0,u16(p,2));
        if(p.size()>=6)set("lambda_o2_raw",u16(p,4),u16(p,4)); // source Go: unit not independently established
        return true;
    case 0x0B:
        if (p.size()<3) return false;
        set("coil1_raw",byte(p,2),byte(p,2));
        if(p.size()>=4)set("coil2_raw",byte(p,3),byte(p,3));
        return true;
    case 0x0C:
        if (p.size()<3) return false;
        for(int i=0;i<4&&i+2<p.size();++i){
            const QString key=QStringLiteral("injector%1_raw").arg(i+1);
            out->insert(key,int(byte(p,i+2)));
            QVariantMap raw=out->value(QStringLiteral("_received")).toMap();
            raw.insert(key,int(byte(p,i+2)));
            out->insert(QStringLiteral("_received"),raw);
            noteMeasurementField(out,id,key);
        }
        return true;
    case 0x0D: if (p.size()<3) return false; set("speed_raw",byte(p,2),byte(p,2)); return true;
    case 0x0F:
        if (p.size()<3) return false;
        set("throttle_closed",(byte(p,2)&1u)?1:0,byte(p,2));
        set("ignition_on",(byte(p,2)&2u)?1:0,byte(p,2));
        set("ac_requested",(byte(p,2)&8u)?1:0,byte(p,2));
        return true;
    case 0x10: if (p.size()<6) return false; set("battery_v",u16(p,4)/1000.0,u16(p,4)); return true;
    case 0x11:
        if (p.size()<3) return false;
        set("primary_sync",(byte(p,2)&1u)?0:1,byte(p,2));
        set("secondary_sync",(byte(p,2)&2u)?0:1,byte(p,2));
        return true;
    case 0x12: if (p.size()<4) return false; set("idle_steps",u16(p,2)/2.0,u16(p,2)); return true;
    case 0x13: if (p.size()<3) return false; set("closed_loop",(byte(p,2)&1u)?1:0,byte(p,2)); return true;
    case 0x21:
        if (p.size()<4) return false;
        set("rpm_error",int(qint16(u16(p,2))),u16(p,2)); // signed 2's-complement; fixes Go boundary bug
        return true;
    case 0x25: if (p.size()<4) return false; set("cam_raw",u16(p,2),u16(p,2)); return true;
    case 0x3A:
        if (p.size()<4) return false;
        set("idle_offset_raw10",u16(p,2)/10.0,u16(p,2));
        if(p.size()>=6)set("idle_target_rpm",u16(p,4),u16(p,4));
        return true;
    default:
        return false;
    }
}

// Documented 25 ms recessive interval, plus the archived RoverMEMS
// implementation's additional 50 ms. Retry only absent wake response.
inline constexpr int wakeHighMs(unsigned attempt){return attempt==0?25:75;}
inline constexpr qint64 wakeDurationNs(int ms){return qint64(ms)*1000000;}
// Absolute monotonic deadlines, independent of the Windows scheduler tick.
// These short waits are confined to the wake-up worker, never the GUI.
// Caller must release BREAK even when the low interval is cancelled.
template<class Now,class Cancelled>
inline bool waitWakeDeadline(qint64 deadline,const Now &now,const Cancelled &cancelled){
    while(!cancelled()){
        if(now()>=deadline)return !cancelled();
    }
    return false;
}
inline bool retryWake(ReplyStatus status,bool cancelled,bool usable){
    return status==ReplyStatus::Timeout&&!cancelled&&usable;
}
class Session
{
public:
    bool connectTo(const QString &portName, const std::function<bool()> &cancelled,
                   QVariantMap *initialReceipt=nullptr,
                   const std::function<void(const QString&)> &report={})
    {
        if(initialReceipt)initialReceipt->clear();
        close();
        const auto note=[&](const QString &s){if(report)report(s);};
        const auto fail=[&](const QString &s){note(s);close();return false;};
        if(cancelled())return fail(QStringLiteral("cancelled"));
        m_serial.setPortName(portName);
        note(QStringLiteral("open-10400-8N1"));
        if (!m_serial.setBaudRate(10400) ||
            !m_serial.setDataBits(QSerialPort::Data8) ||
            !m_serial.setParity(QSerialPort::NoParity) ||
            !m_serial.setStopBits(QSerialPort::OneStop) ||
            !m_serial.setFlowControl(QSerialPort::NoFlowControl) ||
            !m_serial.open(QIODevice::ReadWrite))
            return fail(QStringLiteral("port-open-or-configuration-failed: ")+m_serial.errorString());
        QByteArray reply;
        bool woke=false;
        for(unsigned attempt=0;attempt<2;++attempt){
            if(cancelled())return fail(QStringLiteral("cancelled"));
            m_receive.clear();m_lastSent.clear();
            m_serial.clear(QSerialPort::AllDirections);
            if(!m_serial.setBreakEnabled(false))return fail(QStringLiteral("break-release-failed"));
            // Idle line before each independent wake; allow recovery after
            // another protocol or failed initialisation, without ECU writes.
            for(int i=0;i<40;++i){
                if(cancelled())return fail(QStringLiteral("cancelled"));
                QThread::msleep(50);
            }
            note(QStringLiteral("fast-init attempt=%1 low=25 high=%2").arg(attempt+1).arg(wakeHighMs(attempt)));
            // Prepare bytes before the time-critical interval. The timer
            // measures host API boundaries, not physical K-Line transitions.
            m_lastSent=QByteArray::fromHex("8113f7810c");
            QElapsedTimer timing;timing.start();
            const auto now=[&timing](){return timing.nsecsElapsed();};
            const auto assertStart=now();
            if(!m_serial.setBreakEnabled(true))return fail(QStringLiteral("break-assert-failed"));
            const auto asserted=now();
            const bool lowFinished=waitWakeDeadline(asserted+wakeDurationNs(25),now,cancelled);
            const auto releaseStart=now();
            // Always release the line, including on cancellation.
            if(!m_serial.setBreakEnabled(false))return fail(QStringLiteral("break-release-failed"));
            const auto released=now();
            if(!lowFinished||cancelled())return fail(QStringLiteral("cancelled"));
            if(!waitWakeDeadline(released+wakeDurationNs(wakeHighMs(attempt)),now,cancelled))
                return fail(QStringLiteral("cancelled"));
            const auto writeStart=now();
            const auto written=traceWrite(m_lastSent);
            const bool flushed=written==m_lastSent.size()&&m_serial.waitForBytesWritten(400);
            // Log after transmission so journal I/O cannot disturb the pulse.
            const auto ms=[](qint64 ns){return QString::number(double(ns)/1000000.0,'f',3);};
            note(QStringLiteral("host-break-elapsed=%1 host-release-to-write=%2 ms")
                 .arg(ms(releaseStart-asserted),ms(writeStart-released)));
            note(QStringLiteral("host-break-assert-api=%1 release-api=%2 total-to-write=%3 ms")
                 .arg(ms(asserted-assertStart),ms(released-releaseStart),ms(writeStart-assertStart)));
            if(!flushed)return fail(QStringLiteral("wake-write-failed"));
            const auto status=receive(QByteArray::fromHex("c1d58f"),0x81,1200,cancelled,&reply);
            if(status==Status::Positive){woke=true;note(QStringLiteral("wake-response-confirmed"));break;}
            note(QStringLiteral("wake-response-not-confirmed status=%1").arg(int(status)));
            if(!retryWake(status,cancelled(),transportUsable()))break;
        }
        if(!woke)return fail(QStringLiteral("wake-failed"));
        if(exchange(QByteArray::fromHex("10a0"),QByteArray::fromHex("50"),900,cancelled,&reply)!=Status::Positive)
            return fail(QStringLiteral("diagnostic-session-not-confirmed"));
        note(QStringLiteral("diagnostic-session-confirmed"));
        if(exchange(QByteArray::fromHex("2701"),QByteArray::fromHex("6701"),900,cancelled,&reply)!=Status::Positive||reply.size()<4)
            return fail(QStringLiteral("seed-response-not-confirmed"));
        note(QStringLiteral("seed-response-confirmed"));
        const quint16 seed = u16(reply,2);
        const quint16 key = seed ? generateKey(seed) : 0;
        QByteArray sendKey = QByteArray::fromHex("2702");
        sendKey.append(char(key>>8)); sendKey.append(char(key&0xFFu));
        if (exchange(sendKey,QByteArray::fromHex("6702"),900,cancelled,&reply) != Status::Positive)
            return fail(QStringLiteral("session-key-not-confirmed"));
        note(QStringLiteral("session-key-confirmed"));

        // The ECU has already confirmed wake-up, session, seed and key.
        // Some 2J variants can reject an individual sensor such as 21 09;
        // it must not invalidate a successfully established ECU session.
        exchange(QByteArray::fromHex("3e"),QByteArray::fromHex("7e"),350,cancelled,&reply);
        if (cancelled()) { close(); return false; }
        const Status initialStatus=exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),
                                            900,cancelled,&reply);
        if(initialStatus==Status::Positive||initialStatus==Status::StoppedPositive)
            decodeMeasurement(0x09,reply,&m_values);
        else if(initialStatus==Status::Negative||initialStatus==Status::StoppedNegative)
            retainReadRefusal(&m_values,QByteArray::fromHex("2109"),reply);
        // Initial refusals, too, belong to the actual ECU dialogue.
        if(initialReceipt)*initialReceipt=m_values;
        if(cancelled()||!transportUsable()){close();return false;}
        m_ready = true;
        note(QStringLiteral("connected"));
        return true;
    }

    bool readCycle(const std::function<bool()> &cancelled)
    {
        if (!isOpen() || cancelled()) return false;
        const auto ids=pollPlan(m_primaryPosition,m_extraPosition);
        PollCoverage coverage;
        for(int index=0;index<ids.size()&&coverage.shouldRequest(index,scheduledPollCount());++index)
        {
            if(cancelled()||!transportUsable())return false;
            const quint8 id=ids.at(index);
            QByteArray payload;
            payload.append(char(0x21)); payload.append(char(id));
            QByteArray reply;
            const Status status = exchange(payload,payloadPrefix(id),400,cancelled,&reply);
            const bool received=status==Status::Positive||status==Status::StoppedPositive;
            if(!received){
                if(id==0x19)noteFaultReadFailure(&m_values);
                else beginMeasurementAttempt(&m_values,id);
            }
            const bool refused=status==Status::Negative||status==Status::StoppedNegative;
            if(refused)retainReadRefusal(&m_values,payload,reply);
            coverage.observe(received,refused);
            if(!received){
                // A refusal is not a transport failure or a permanent blacklist.
                if(status==Status::StoppedNegative||cancelled()||!transportUsable())return false;
                continue;
            }
            if (id==0x19)
            {
                // A shorter reply can still contain recognized faults.
                noteFaultReadSuccess(&m_values,reply,faultReadComplete(reply));
                m_faults=decodeFaults(reply);
            }
            else {
                // A positive, framed response proves communication even if
                // this variant has no complete documented field in the block.
                // Only fields actually decoded receive measurement timestamps.
                decodeMeasurement(id,reply,&m_values);
            }
            if(status==Status::StoppedPositive||cancelled()||!transportUsable())return false;
        }
        return coverage.responded&&!cancelled()&&transportUsable();
    }

    // RoverMEMS 2J routine 31 CB + 15 zero bytes; acknowledgement 71 CB.
    // Never used during connection, only on explicit clear-fault request.
    bool clearFaults(const std::function<bool()> &cancelled,QByteArray *acknowledgement=nullptr)
    {
        if(acknowledgement)acknowledgement->clear();
        if (!isOpen() || cancelled()) return false;
        QByteArray command=QByteArray::fromHex("31cb");
        command.append(QByteArray(15,char(0)));
        QByteArray reply;
        const Status status=exchange(command,QByteArray::fromHex("71cb"),1000,cancelled,&reply);
        const bool ok=status==Status::Positive||status==Status::StoppedPositive;
        if(ok){
            if(acknowledgement)*acknowledgement=reply;
            // A clear acknowledgement is not a fresh fault read. Invalidate
            // only the previous fault data, retaining all other measurements.
            m_faults.clear();
            archiveFaultReadBeforeClear(&m_values);
        }
        return ok;
    }

    QVariantMap values() const { return m_values; }
    QStringList faults() const { return m_faults; }
    bool isOpen() const { return m_ready && m_serial.isOpen(); }
    void close()
    {
        m_ready = false;
        if (m_serial.isOpen()) m_serial.close();
        m_receive.clear(); m_lastSent.clear();
        m_values.clear(); m_faults.clear();
        m_primaryPosition=0; m_extraPosition=0;
    }

private:
    qint64 traceWrite(const QByteArray &bytes)
    {
        const qint64 n=m_serial.write(bytes);
        if(n>0)ecu_trace_bytes("TX",(const uint8_t*)bytes.constData(),(size_t)n);
        return n;
    }
    QByteArray traceReadAll()
    {
        const QByteArray result=m_serial.readAll();
        if(!result.isEmpty())ecu_trace_bytes("RX",(const uint8_t*)result.constData(),(size_t)result.size());
        return result;
    }
    bool transportUsable() const {
        return m_serial.isOpen()&&m_serial.error()!=QSerialPort::ResourceError&&
            m_serial.error()!=QSerialPort::DeviceNotFoundError;
    }
    using Status=ReplyStatus;
    static QByteArray payloadPrefix(quint8 id)
    {
        QByteArray p;
        p.append(char(0x61)); p.append(char(id)); return p;
    }
    Status exchange(const QByteArray &command, const QByteArray &positive,
                    int timeout, const std::function<bool()> &cancelled,
                    QByteArray *reply)
    {
        if(cancelled()||!transportUsable())return Status::Timeout;
        m_lastSent=frame(command);
        if (m_lastSent.isEmpty() ||
            traceWrite(m_lastSent)!=m_lastSent.size() ||
            !m_serial.waitForBytesWritten(400))
            return Status::Timeout;
        return receive(positive,byte(command,0),timeout,cancelled,reply);
    }
    Status receive(const QByteArray &positive, quint8 service, int timeout,
                   const std::function<bool()> &cancelled, QByteArray *reply)
    {
        QElapsedTimer timer;
        timer.start();
        bool transportFailed=false;
        for(;;)
        {
            const bool stopped=transportFailed||timer.elapsed()>=timeout||cancelled();
            // Validate bytes already acquired even if the request has stopped.
            // Never perform an additional serial read after that boundary.
            while (!m_receive.isEmpty())
            {
                // Echo can arrive in several USB chunks. The init echo is
                // unframed; regular KWP payloads are length-framed.
                if (!m_lastSent.isEmpty() && m_receive.startsWith(m_lastSent))
                { m_receive.remove(0,m_lastSent.size()); continue; }
                if (!m_lastSent.isEmpty() && m_lastSent.startsWith(m_receive))
                    break;
                const int n=byte(m_receive,0);
                if (n<1) { m_receive.remove(0,1); continue; }
                if (m_receive.size()<n+2) break;
                const QByteArray candidate=m_receive.left(n+2);
                QByteArray payload;
                if (!unpack(candidate,&payload))
                { m_receive.remove(0,1); continue; }
                m_receive.remove(0,n+2);
                if (candidate==m_lastSent) continue;
                if (payload.startsWith(positive))
                { if(reply)*reply=payload; return validatedReplyStatus(true,cancelled(),transportFailed||!transportUsable()); }
                if (payload.size()>=3 && byte(payload,0)==0x7F &&
                    byte(payload,1)==service)
                {
                    if (byte(payload,2)==0x78) continue; // response pending
                    if(reply)*reply=payload;
                    return validatedReplyStatus(false,cancelled(),transportFailed||!transportUsable());
                }
                // Ignore a frame from a previous request; never mislabel it.
            }
            const int remaining=timeout-int(timer.elapsed());
            if (stopped||cancelled()||remaining<=0) break;
            m_serial.waitForReadyRead(qMin(60,remaining));
            m_receive.append(traceReadAll());
            if (!m_serial.isOpen() || m_serial.error()==QSerialPort::ResourceError ||
                m_serial.error()==QSerialPort::DeviceNotFoundError)
                transportFailed=true;
        }
        return Status::Timeout;
    }

    QSerialPort m_serial;
    QByteArray m_receive, m_lastSent;
    QVariantMap m_values;
    QStringList m_faults;
    int m_primaryPosition=0, m_extraPosition=0;
    bool m_ready=false;
};
}
#endif // MEMS2JPROTOCOL_H
