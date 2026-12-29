#ifndef MEMS2JPROTOCOL_H
#define MEMS2JPROTOCOL_H

// MEMS 2J K-Line diagnostic transport. Based on the already archived RoverMEMS
// sources (James Portman, GPLv3), research/mems/lecture-ecu-19-2j-3/.
// Independent of librosco: do not feed MEMS 2J replies to ROSCO 0x80/0x7D.
#include <QByteArray>
#include <QElapsedTimer>
#include <QAtomicInteger>
#include <QDateTime>
#include <QSerialPort>
#include "ecucommunicationtraceapp.h"
#include <QStringList>
#include <QSet>
#include <QHash>
#include <QPair>
#include <QThread>
#include <QList>
#include <QVariantMap>
#include <QtGlobal>
#include <functional>
#include "mems_structured_sample_qt.h"
#include "mems2j_acquisition_scope.h"
#include "mems2jfirmwarebackup.h"

namespace Mems2JProtocol {

inline quint8 byte(const QByteArray &s, int i)
{
    return quint8(static_cast<unsigned char>(s.at(i)));
}
inline quint16 u16(const QByteArray &s, int i)
{
    return quint16((quint16(byte(s, i)) << 8) | byte(s, i + 1));
}
// T08-G/H: read-only ECU security status. Unknown enum values stay raw;
// a missing, refused or malformed reply cannot become an "insecure" result.
inline constexpr quint8 immobiliserStatusObservationId(){return 0xfe;} // host-only token, never transmitted
inline constexpr quint8 immobiliserAssociationId(){return 0xfc;} // host-only token, never transmitted
inline constexpr quint8 idleWorkshopObservationId(){return 0xfb;} // host-only token
inline constexpr quint8 throttleStopWorkshopId(){return 0xfa;} // host-only token
inline constexpr quint8 switchWorkshopRestartId(){return 0xf9;} // host-only token
inline constexpr quint8 firmwareBackupId(){return 0xf8;} // host-only token, never transmitted
inline bool appendImmobiliserSecurityReply(const QByteArray &reply,QVariantMap *report)
{
    if(!report||reply.size()!=3||byte(reply,0)!=0x61||byte(reply,1)!=0x24)return false;
    const int value=byte(reply,2);
    report->insert(QStringLiteral("security_status_raw"),value);
    if(value<=2)report->insert(QStringLiteral("security_status"),value);
    return true;
}
inline bool appendImmobiliserInputReply(const QByteArray &reply,QVariantMap *report)
{
    if(!report||reply.size()<3||byte(reply,0)!=0x61||byte(reply,1)!=0x0f)return false;
    const auto value=byte(reply,2);
    report->insert(QStringLiteral("ignition_on"),bool(value&0x02u));
    report->insert(QStringLiteral("security_input_high"),bool(value&0x20u));
    return true;
}
// Direct RAM read (23/63), distinct from ordinary 21/61 acquisition.
// Only the interpretation of absolute RAM addresses needs matching ROM
// evidence. An absent map must never disable normal diagnostic functions.
// XF3 volatile-storage symbols and nine disassemblies: report 38.
struct Ram2JLayout {
    quint16 corrected, base, asynchronous, transientPercent, advance, advanceBase, transientState, asyncCount;
    int banks;
};
inline bool documentedRam2JLayout(const QString &identity,Ram2JLayout *out)
{
    if(!out)return false;
    const QString name=identity.trimmed().toUpper();
    if(name==QStringLiteral("ADJMP002"))*out={0x0280,0x028c,0x0258,0x025c,0x0342,0x034a,0x0536,0x041e,1};
    else if(name==QStringLiteral("ADJMP003"))*out={0x0280,0x028c,0x0258,0x025c,0x0342,0x034a,0x0540,0x0428,1};
    else if(name==QStringLiteral("KMJ7P003"))*out={0x0310,0x0328,0x02d8,0x02dc,0x03ea,0x03f2,0x05ff,0x04c6,2};
    else if(name==QStringLiteral("KMJ7V001"))*out={0x0314,0x032c,0x02dc,0x02e0,0x03ee,0x03f6,0x0607,0x04cc,2};
    else if(name==QStringLiteral("KSJBI009"))*out={0x02e0,0x02ec,0x02b8,0x02bc,0x03a0,0x03a8,0x0597,0x0478,1};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))
        *out={0x028c,0x0298,0x0264,0x0268,0x034c,0x0354,0x0543,0x0424,1};
    // KSJ3 variants have no archived XF3: addresses established by the
    // homologous instruction sequences in their own ROM disassemblies.
    else if(name==QStringLiteral("KSJ3P008"))*out={0x0298,0x02a4,0x0270,0x0274,0x035a,0x0362,0x0557,0x0434,1};
    else if(name==QStringLiteral("KSJ3P010"))*out={0x0298,0x02a4,0x0270,0x0274,0x035a,0x0362,0x0555,0x0432,1};
    else return false;
    return true;
}
struct Ram2JField {
    QString key;
    quint32 address;
    int width;
    double factor;
    quint8 mask=0; // nonzero: explicit Boolean mask, never signed scalar
    bool unsignedValue=false; // raw enumerated byte, not a signed measurement
};
struct Ram2JRead {
    quint32 address;
    int count;
    QList<Ram2JField> fields;
};
// Lots 132/141 and ISO0008 DDBR5604: discrete outputs only. The command mapping is common
// to the nine examined tables, not an ECU-identity authorization list.
enum class DiscreteOutputState { Unknown, Normal, ForcedOff, ForcedOn, ForcedParameter };
inline int discreteOutputBit(quint8 id)
{
    switch(id){
    case 0xa1: case 0xa3: case 0xa4: case 0xa5:
    case 0xa6: case 0xa7: case 0xa8: case 0xa9: case 0xaa: return int(id)-0xa0;
    default: return -1; // other services/outputs need their own semantics
    }
}
inline QByteArray discreteOutputRequest(quint8 id,DiscreteOutputState state)
{
    if(discreteOutputBit(id)<0)return {};
    quint8 parameter=0;
    switch(state){
    case DiscreteOutputState::Normal: parameter=0x00;break;
    case DiscreteOutputState::ForcedOff: parameter=0xf0;break;
    case DiscreteOutputState::ForcedOn: parameter=0xff;break;
    default: return {};
    }
    QByteArray request;
    request.append(char(0x30));request.append(char(id));request.append(char(parameter));
    return request;
}
inline bool discreteOutputAcknowledged(quint8 id,const QByteArray &reply)
{
    return discreteOutputBit(id)>=0&&reply.size()==2&&byte(reply,0)==0x70&&byte(reply,1)==id;
}
// B1 is a word-valued duty request. A short 00 clears only bit 17 on both
// dispatcher architectures (lots 45–50, 126 and 146); a long 00 can call IAC.
inline QByteArray purgeForceRequest(int hundredthsPercent)
{
    if(hundredthsPercent<0||hundredthsPercent>10000)return {};
    QByteArray request=QByteArray::fromHex("30b1ff");
    request.append(char(hundredthsPercent>>8));request.append(char(hundredthsPercent&0xff));
    return request;
}
inline QByteArray purgeReleaseRequest(){return QByteArray::fromHex("30b100");}
// B2 is a signed position word in half-steps, not a discrete output.
// A valid target is bounded by the active calibration, not a ROM list.
inline QByteArray iacForceRequest(int targetHalfSteps,int courseHalfSteps)
{
    if(courseHalfSteps<=0||courseHalfSteps>32767||targetHalfSteps<0||targetHalfSteps>courseHalfSteps)return {};
    QByteArray request=QByteArray::fromHex("30b2ff");
    request.append(char(targetHalfSteps>>8));request.append(char(targetHalfSteps&0xff));
    return request;
}
// Long release selects the word branch on both dispatcher architectures.
// It requests unforce, not a movement to zero. Readback is mandatory.
inline QByteArray iacReleaseRequest(){return QByteArray::fromHex("30b2000000");}
inline bool iacCommandAcknowledged(const QByteArray &reply){return reply==QByteArray::fromHex("70b2");}
// Lot 132: variant-dependent instruments, kept separate from common outputs.
// A positive response, not a firmware whitelist, establishes acceptance.
inline int experimentalOutputBit(quint8 id){
    switch(id){case 0xa2:return 2;case 0xb7:return 23;case 0xba:return 26;default:return -1;}
}
inline QByteArray experimentalOutputRequest(quint8 id,DiscreteOutputState state){
    if(experimentalOutputBit(id)<0)return {};
    quint8 parameter=0;
    switch(state){
    case DiscreteOutputState::Normal:break;
    case DiscreteOutputState::ForcedOff:parameter=0xf0;break;
    case DiscreteOutputState::ForcedOn:parameter=0xff;break;
    default:return {};
    }
    QByteArray request;request.append(char(0x30));request.append(char(id));request.append(char(parameter));return request;
}
inline bool outputCommandAcknowledged(quint8 id,const QByteArray &reply){
    if(id==0xb1||experimentalOutputBit(id)>=0)return reply.size()==2&&byte(reply,0)==0x70&&byte(reply,1)==id;
    return discreteOutputAcknowledged(id,reply);
}
// These are logical requests, not independent electrical feedback.
struct DiscreteOutputReadback {
    bool valid=false;
    quint32 mask=0,value=0;
    DiscreteOutputState state(quint8 id) const {
        if(id==0xb1){
            if(!valid)return DiscreteOutputState::Unknown;
            return mask&(quint32(1u)<<17)?DiscreteOutputState::ForcedParameter:DiscreteOutputState::Normal;
        }
        const int commonBit=discreteOutputBit(id);
        const int bit=commonBit>=0?commonBit:experimentalOutputBit(id);
        if(!valid||bit<0)return DiscreteOutputState::Unknown;
        const quint32 flag=quint32(1u)<<bit;
        if(!(mask&flag))return DiscreteOutputState::Normal;
        return value&flag?DiscreteOutputState::ForcedOn:DiscreteOutputState::ForcedOff;
    }
};
// Lots 132/133: passive auxiliary override observations.
// AA also has a separately proven bounded command (DDBR5604); this readback alone never authorizes one.
inline QVariantMap auxiliaryOverrideObservation(const DiscreteOutputReadback &read)
{
    QVariantMap report;
    if(!read.valid)return report;
    const struct {const char *name;unsigned bit;} fields[]={
        {"A0_extended_powerdown",0},{"AA_cruise_disable",10},
        {"B5_idle_control",21},{"B6_lambda_control",22},
        {"B9_fuel_consumption_output",25}};
    for(const auto &field:fields){
        const quint32 flag=quint32(1u)<<field.bit;
        const QString key=QStringLiteral("_test2j_")+QString::fromLatin1(field.name);
        const bool forced=(read.mask&flag)!=0;
        report.insert(key+QStringLiteral("_override_active"),forced);
        // The value bit is meaningful as a forced request only with mask set.
        if(forced)report.insert(key+QStringLiteral("_forced_value_bit"),(read.value&flag)!=0);
    }
    return report;
}
// Only decode after the sole outstanding 23 request has been correlated.
inline DiscreteOutputReadback decodeDiscreteOutputReadback(const QByteArray &reply)
{
    DiscreteOutputReadback result;
    if(reply.size()!=9||byte(reply,0)!=0x63)return result;
    for(int i=1;i<=4;++i){
        result.mask=(result.mask<<8)|byte(reply,i);
        result.value=(result.value<<8)|byte(reply,i+4);
    }
    result.valid=true;
    return result;
}
// Absolute RAM interpretation requires an established layout (lot 141).
// Missing layout means readback unavailable, never command incompatibility.
// Lot 143: an ACK is acceptance of a request, never electrical feedback.
// An ambiguous start may leave the output forced even without a positive ACK.
struct DiscreteCommandReceipt {
    bool mayHaveSent=false;
    bool acknowledged=false;
    bool refused=false;
    bool acknowledgementAmbiguous=false;
    QByteArray response; // exact received payload, not a physical result
    DiscreteOutputState observed=DiscreteOutputState::Unknown;
    bool logicallyConfirmed(DiscreteOutputState expected) const {
        return expected!=DiscreteOutputState::Unknown&&observed==expected;
    }
};
struct DiscreteOutputTestResult {
    bool sessionGranted=false;
    bool engineStopped=false;
    bool interrupted=false;
    bool recoveryRequired=false;
    // Monotonic host timings; not an ECU or electrical pulse duration.
    qint64 hostStartExchangeEndOffsetMs=-1,hostStartReadbackEndOffsetMs=-1;
    qint64 hostReleaseRequestOffsetMs=-1,hostReleaseExchangeEndOffsetMs=-1,hostReadbackEndOffsetMs=-1;
    qint64 hostPostAckBeforeReleaseMs() const {
        return start.acknowledged&&hostStartExchangeEndOffsetMs>=0&&
            hostReleaseRequestOffsetMs>=hostStartExchangeEndOffsetMs?
            hostReleaseRequestOffsetMs-hostStartExchangeEndOffsetMs:-1;
    }
    DiscreteCommandReceipt start,release;
    // Optional bounded instrument cycle; the first receipt remains start.
    DiscreteCommandReceipt cycleSecond;
    bool cycleCompleted=false;
    bool releaseAccepted() const {
        return release.acknowledged&&!release.acknowledgementAmbiguous&&
            (release.observed==DiscreteOutputState::Unknown||
             release.logicallyConfirmed(DiscreteOutputState::Normal));
    }
};
// Exact fresh response, not cached values or a firmware list.
inline bool discreteSessionGranted(const QByteArray &reply){
    return reply.size()>=3&&byte(reply,0)==0x61&&byte(reply,1)==0x18&&byte(reply,2)==3;
}
inline bool discreteEngineStopped(const QByteArray &reply){
    return reply.size()>=4&&byte(reply,0)==0x61&&byte(reply,1)==0x09&&u16(reply,2)==0;
}

inline Ram2JRead documentedDiscreteOutputRead(const QString &identity)
{
    const QString name=identity.trimmed().toUpper();
    quint16 address=0;
    if(name==QStringLiteral("ADJMP002")||name==QStringLiteral("ADJMP003"))address=0x0230;
    else if(name==QStringLiteral("KMJ7P003"))address=0x02b0;
    else if(name==QStringLiteral("KMJ7V001"))address=0x02ac;
    else if(name==QStringLiteral("KSJ3P008"))address=0x0240;
    else if(name==QStringLiteral("KSJ3P010"))address=0x0248;
    else if(name==QStringLiteral("KSJBI009"))address=0x0290;
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))address=0x023c;
    if(!address)return {};
    return {address,8,{{QStringLiteral("_actuator_force_mask"),address,4,1.0,0,true},
                       {QStringLiteral("_actuator_force_value"),quint16(address+4),4,1.0,0,true}}};
}

inline QList<Ram2JRead> documentedRam2JReads(const QString &identity)
{
    Ram2JLayout m{};
    if(!documentedRam2JLayout(identity,&m))return {};
    Ram2JRead fuel{m.corrected,int(m.base)-int(m.corrected)+4*m.banks,{}};
    for(int i=0;i<m.banks;++i){
        fuel.fields.append(Ram2JField{QStringLiteral("injection_corrected%1_ms").arg(i+1),quint16(m.corrected+4*i),4,0.001});
        fuel.fields.append(Ram2JField{QStringLiteral("injection_base%1_ms").arg(i+1),quint16(m.base+4*i),4,0.001});
        // sf_pw_minimum follows the corrected bank array (report 41).
        fuel.fields.append(Ram2JField{QStringLiteral("injection_minimum%1_ms").arg(i+1),quint16(m.corrected+4*m.banks+4*i),4,0.001});
    }
    QList<Ram2JRead> plan={fuel,
        // Five contiguous cranking/electrical duration words precede the
        // existing asynchronous window in all nine examined ROMs (41/42).
        {quint16(m.asynchronous-20),28,{
            {QStringLiteral("injection_cranking_remaining_ms"),quint16(m.asynchronous-20),4,0.001},
            {QStringLiteral("injection_electrical1_ms"),quint16(m.asynchronous-16),4,0.001},
            {QStringLiteral("injection_cranking_base_ms"),quint16(m.asynchronous-12),4,0.001},
            {QStringLiteral("injection_cranking_battery_ms"),quint16(m.asynchronous-8),4,0.001},
            {QStringLiteral("injection_cranking_decayed_ms"),quint16(m.asynchronous-4),4,0.001},
            {QStringLiteral("injection_async_ms"),m.asynchronous,4,0.001},
            {QStringLiteral("injection_transient_percent"),m.transientPercent,4,0.01}}},
        {m.advance,10,{
            {QStringLiteral("ignition_advance_deg"),m.advance,2,0.1},
            {QStringLiteral("ignition_base_or_idle_deg"),quint16(m.advance+4),2,0.1},
            {QStringLiteral("ignition_base_advance_deg"),m.advanceBase,2,0.1}}},
        {quint16(m.transientState-1),2,{
            {QStringLiteral("injection_async_state"),quint16(m.transientState-1),1,1.0},
            {QStringLiteral("injection_transient_state"),m.transientState,1,1.0}}},
        // Original six words and four documented gains (40/42).
        // Intermediate unidentified words are retained as raw bytes only.
        {quint16(m.asyncCount-10),30,{
            {QStringLiteral("injection_transient_throttle_percent"),quint16(m.asyncCount-10),2,0.01},
            {QStringLiteral("injection_transient_map_fast_percent"),quint16(m.asyncCount-8),2,0.01},
            {QStringLiteral("injection_transient_map_medium_percent"),quint16(m.asyncCount-6),2,0.01},
            {QStringLiteral("injection_transient_map_slow_percent"),quint16(m.asyncCount-4),2,0.01},
            {QStringLiteral("injection_async_filter_deg"),quint16(m.asyncCount-2),2,0.01},
            {QStringLiteral("injection_async_count"),m.asyncCount,2,1.0},
            {QStringLiteral("injection_transient_map_fast_gain"),quint16(m.asyncCount+12),2,0.01},
            {QStringLiteral("injection_transient_map_medium_gain"),quint16(m.asyncCount+14),2,0.001},
            {QStringLiteral("injection_transient_map_slow_gain"),quint16(m.asyncCount+16),2,0.001},
            {QStringLiteral("injection_async_fine_gain"),quint16(m.asyncCount+18),2,0.001}}}};
    // Lots 63/64/86/102: lambda diagnostic bytes and idle-test phase in one window, separate from 61/19.
    const QString name=identity.trimmed().toUpper();
    quint16 address=0;
    if(name==QStringLiteral("ADJMP002"))address=0x04e4;
    else if(name==QStringLiteral("ADJMP003"))address=0x04ee;
    else if(name==QStringLiteral("KMJ7P003"))address=0x05ad;
    else if(name==QStringLiteral("KMJ7V001"))address=0x05b3;
    else if(name==QStringLiteral("KSJBI009"))address=0x0548;
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))address=0x04f4;
    else if(name==QStringLiteral("KSJ3P008"))address=0x0507;
    else if(name==QStringLiteral("KSJ3P010"))address=0x0505;
    if(address){
        Ram2JRead lambda{address,14,{}};
        for(int bank=1;bank<=m.banks;++bank){
            const quint8 mask=quint8(1u<<(bank-1));
            lambda.fields.append(Ram2JField{QStringLiteral("lambda_fault%1_present").arg(bank),address,1,1.0,mask});
            lambda.fields.append(Ram2JField{QStringLiteral("lambda_fault%1_logged").arg(bank),quint16(address+3),1,1.0,mask});
            // Fitted bit is not yet demonstrated on the two KSJ3 ROMs.
            if(name!=QStringLiteral("KSJ3P008")&&name!=QStringLiteral("KSJ3P010"))
                lambda.fields.append(Ram2JField{QStringLiteral("lambda_fitted%1").arg(bank),quint16(address+2),1,1.0,mask});
        }
        // T06-B/C: learning phase at +8, independent of the idle test.
        lambda.fields.append(Ram2JField{QStringLiteral("idle_learning_phase"),quint16(address+8),1,1.0,0,true});
        // Phase byte is at lambda base + 9 in all nine documented maps.
        lambda.fields.append(Ram2JField{QStringLiteral("idle_test_phase"),quint16(address+9),1,1.0,0,true});
        // T04-A/B: independent response monitor phase at +13 (unsigned raw state).
        lambda.fields.append(Ram2JField{QStringLiteral("iac_monitor_phase"),quint16(address+13),1,1.0,0,true});
        plan.append(lambda);
    }
    // Lots 76/77/65/85: one bounded read-only window for air/MAP,
    // SCI events, idle/adaptation and idle-test flags. Twenty-one bytes distinguish
    // it from every other window; no additional request per rotation.
    struct BackupFlags {quint16 air,range,variation,active;quint8 intakeMask,ambientMask,rangeMask,variationMask,activeMask;};
    BackupFlags b{};
    if(name==QStringLiteral("ADJMP002"))b={0x056c,0x056e,0x0571,0x0575,0x02,0x08,0x01,0x01,0x02};
    else if(name==QStringLiteral("ADJMP003"))b={0x0576,0x0578,0x057b,0x057f,0x02,0x08,0x01,0x01,0x02};
    else if(name==QStringLiteral("KMJ7P003"))b={0x0641,0x0642,0x0645,0x064a,0x02,0x08,0x80,0x80,0x02};
    else if(name==QStringLiteral("KMJ7V001"))b={0x0649,0x064a,0x064d,0x0652,0x02,0x08,0x80,0x80,0x02};
    else if(name==QStringLiteral("KSJBI009"))b={0x05d0,0x05d2,0x05d5,0x05d9,0x04,0x10,0x01,0x02,0x04};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))b={0x057c,0x057e,0x0581,0x0585,0x04,0x10,0x01,0x02,0x04};
    else if(name==QStringLiteral("KSJ3P008"))b={0x0590,0x0592,0x0595,0x0599,0x04,0x10,0x01,0x02,0x04};
    else if(name==QStringLiteral("KSJ3P010"))b={0x058e,0x0590,0x0593,0x0597,0x04,0x10,0x01,0x02,0x04};
    if(b.air)plan.append(Ram2JRead{b.air,21,{
        {QStringLiteral("intake_air_backup_active"),b.air,1,1.0,b.intakeMask},
        {QStringLiteral("ambient_air_failure_flag"),b.air,1,1.0,b.ambientMask},
        {QStringLiteral("map_range_backup_logged"),b.range,1,1.0,b.rangeMask},
        {QStringLiteral("map_variation_backup_logged"),b.variation,1,1.0,b.variationMask},
        {QStringLiteral("map_backup_active"),b.active,1,1.0,b.activeMask}}});
    // Lot 79: the four proven failed-start bits are already inside the
    // preceding window at offset 10; no additional request for this flag.
    if(b.air&&(name==QStringLiteral("ADJMP002")||name==QStringLiteral("ADJMP003")||
               name==QStringLiteral("KMJ7P003")||name==QStringLiteral("KMJ7V001")))
        plan.last().fields.append(Ram2JField{QStringLiteral("engine_failed_start"),quint16(b.air+10),1,1.0,0x04});
    // Lots 65/85: exact source addresses and masks, not physical DTCs.
    struct InternalFlags {quint16 noise,loss,frame,interrupt,idle;quint8 serialMask,frameMask,interruptMask,abortMask,adaptMask;};
    InternalFlags f{};
    if(name==QStringLiteral("ADJMP002"))f={0x0573,0x0574,0x0577,0x0224,0x057e,0x20,1,1,0x20,8};
    else if(name==QStringLiteral("ADJMP003"))f={0x057d,0x057e,0x0581,0x0224,0x0588,0x20,1,1,0x20,8};
    else if(name==QStringLiteral("KMJ7P003"))f={0x0648,0x0649,0x064c,0x02a2,0x0653,0x20,1,0x20,0x20,8};
    else if(name==QStringLiteral("KMJ7V001"))f={0x0650,0x0651,0x0654,0x02a5,0x065b,0x20,1,0x20,0x40,0x10};
    else if(name==QStringLiteral("KSJBI009"))f={0x05d7,0x05d8,0x05db,0x0281,0x05e2,0x40,4,0x10,0x80,0x20};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))f={0x0583,0x0584,0x0587,0x022f,0x058e,0x40,4,0x10,0x80,0x20};
    else if(name==QStringLiteral("KSJ3P008"))f={0x0597,0x0598,0x059b,0x0238,0x05a2,0x40,4,0x10,0x80,0x20};
    else if(name==QStringLiteral("KSJ3P010"))f={0x0595,0x0596,0x0599,0x0238,0x05a0,0x40,4,0x10,0x80,0x20};
    if(b.air&&f.noise){
        auto &fields=plan.last().fields;
        fields.append(Ram2JField{QStringLiteral("ecu_serial_noise_flag"),f.noise,1,1.0,f.serialMask});
        fields.append(Ram2JField{QStringLiteral("ecu_serial_data_loss_flag"),f.loss,1,1.0,f.serialMask});
        fields.append(Ram2JField{QStringLiteral("ecu_serial_frame_error_flag"),f.frame,1,1.0,f.frameMask});
        fields.append(Ram2JField{QStringLiteral("idle_control_abort_flag"),f.idle,1,1.0,f.abortMask});
        fields.append(Ram2JField{QStringLiteral("adaptation_disabled_fault_flag"),f.idle,1,1.0,f.adaptMask});
    }
    // Lots 66–69: independent warnings and transmission/content flags.
    // These are observations of ECU RAM, not extra 61/19 DTCs.
    struct SystemFlags {quint16 tx,defaults,previous,contents;quint8 defaultsMask,previousMask,contentsMask;};
    SystemFlags sys{};
    if(name==QStringLiteral("ADJMP002"))sys={0x05b4,0x0221,0x0222,0x057c,2,2,8};
    else if(name==QStringLiteral("ADJMP003"))sys={0x05bc,0x0221,0x0222,0x0586,2,2,8};
    else if(name==QStringLiteral("KMJ7P003"))sys={0x068a,0x029f,0x02a0,0x0651,1,4,8};
    else if(name==QStringLiteral("KMJ7V001"))sys={0x0692,0x02a2,0x02a3,0x0659,1,4,0x10};
    else if(name==QStringLiteral("KSJBI009"))sys={0x0618,0x027e,0x027f,0x05e0,0x10,0x10,0x20};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))sys={0x05c4,0x022c,0x022d,0x058c,0x10,0x10,0x20};
    else if(name==QStringLiteral("KSJ3P008"))sys={0x05d8,0x0235,0x0236,0x05a0,0x10,0x10,0x20};
    else if(name==QStringLiteral("KSJ3P010"))sys={0x05d4,0x0235,0x0236,0x059e,0x10,0x10,0x20};
    // Lots 82–84: fuel inhibition and coil-drive stop REQUEST, not
    // electrical feedback. Both bytes are already in the 21-byte window.
    struct CombustionFlags {quint16 inhibit,coilStop;quint8 inhibitMask,coilStopMask;};
    CombustionFlags c{};
    if(name==QStringLiteral("ADJMP002"))c={0x0579,0x0576,1,0x20};
    else if(name==QStringLiteral("ADJMP003"))c={0x0583,0x0580,1,0x20};
    else if(name==QStringLiteral("KMJ7P003"))c={0x064e,0x064b,1,0x20};
    else if(name==QStringLiteral("KMJ7V001"))c={0x0656,0x0653,2,0x20};
    else if(name==QStringLiteral("KSJBI009"))c={0x05dd,0x05da,4,0x80};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))c={0x0589,0x0586,4,0x80};
    else if(name==QStringLiteral("KSJ3P008"))c={0x059d,0x059a,4,0x80};
    else if(name==QStringLiteral("KSJ3P010"))c={0x059b,0x0598,4,0x80};
    if(c.inhibit&&b.air){
        auto &fields=plan.last().fields;
        fields.append(Ram2JField{QStringLiteral("fuel_cranking_inhibited"),c.inhibit,1,1.0,c.inhibitMask});
        fields.append(Ram2JField{QStringLiteral("ignition_coil_stop_request"),c.coilStop,1,1.0,c.coilStopMask});
    }
    // The high-speed cutoff source is already exported by 61/14 bit 7.
    // Do not count or poll that same state twice.
    if(sys.contents&&b.air)
        plan.last().fields.append(Ram2JField{QStringLiteral("ecu_message_contents_error_flag"),sys.contents,1,1.0,sys.contentsMask});
    // Lot 101: three distinct observations of the ECU's automatic idle test.
    // The range bit is not a DTC, and a cleared pass signal does not prove a failure.
    // All three bytes fit the existing read-only window extended to 21 bytes.
    struct IdleTestFlags {quint16 conditions,pass,range;quint8 conditionsMask,passMask,rangeMask;};
    IdleTestFlags it{};
    if(name==QStringLiteral("ADJMP002"))it={0x0570,0x057b,0x057f,0x01,0x80,0x80};
    else if(name==QStringLiteral("ADJMP003"))it={0x057a,0x0585,0x0589,0x01,0x80,0x80};
    else if(name==QStringLiteral("KMJ7P003"))it={0x0644,0x0650,0x0654,0x80,0x80,0x80};
    else if(name==QStringLiteral("KMJ7V001"))it={0x064c,0x0659,0x065d,0x80,0x01,0x01};
    else if(name==QStringLiteral("KSJBI009"))it={0x05d4,0x05e0,0x05e4,0x02,0x02,0x02};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))
        it={0x0580,0x058c,0x0590,0x02,0x02,0x02};
    else if(name==QStringLiteral("KSJ3P008"))it={0x0594,0x05a0,0x05a4,0x02,0x02,0x02};
    else if(name==QStringLiteral("KSJ3P010"))it={0x0592,0x059e,0x05a2,0x02,0x02,0x02};
    if(b.air&&it.conditions){
        auto &fields=plan.last().fields;
        fields.append(Ram2JField{QStringLiteral("idle_test_conditions_met"),it.conditions,1,1.0,it.conditionsMask});
        fields.append(Ram2JField{QStringLiteral("idle_test_pass_signal"),it.pass,1,1.0,it.passMask});
        fields.append(Ram2JField{QStringLiteral("idle_test_speed_difference_in_range"),it.range,1,1.0,it.rangeMask});
    }
    // Lots 46/112: diagnostic overrides, distinct from normal engine
    // strategy and electrical output feedback. Already in the 21-byte read.
    quint16 disableFuel=0,disableIgnition=0;
    quint8 disableFuelMask=0,disableIgnitionMask=0;
    if(name==QStringLiteral("ADJMP002")||name==QStringLiteral("ADJMP003")){
        disableFuel=quint16(b.air+4);disableIgnition=quint16(b.air+6);
        disableFuelMask=0x20;disableIgnitionMask=1;
    }else if(name==QStringLiteral("KMJ7P003")||name==QStringLiteral("KMJ7V001")){
        disableFuel=quint16(b.air+4);disableIgnition=quint16(b.air+6);
        disableFuelMask=0x10;disableIgnitionMask=1;
    }else if(b.air){
        disableFuel=quint16(b.air+4);disableIgnition=quint16(b.air+6);
        disableFuelMask=0x40;disableIgnitionMask=2;
    }
    if(b.air&&disableFuel&&disableIgnition){
        auto &fields=plan.last().fields;
        fields.append(Ram2JField{QStringLiteral("diagnostic_fuel_disable"),disableFuel,1,1.0,disableFuelMask});
        fields.append(Ram2JField{QStringLiteral("diagnostic_ignition_disable"),disableIgnition,1,1.0,disableIgnitionMask});
    }
    // Lot 103: ECU-reported immobilisation is independent of the 61/0F
    // electrical security input. Passive observation only, never a command
    // or a new connection/diagnostic gate. All bytes already in this window.
    quint16 immobilised=0;
    quint8 immobilisedMask=0;
    if(name==QStringLiteral("ADJMP002")){immobilised=0x0571;immobilisedMask=0x80;}
    else if(name==QStringLiteral("ADJMP003")){immobilised=0x057b;immobilisedMask=0x80;}
    else if(name==QStringLiteral("KMJ7P003")){immobilised=0x0646;immobilisedMask=0x40;}
    else if(name==QStringLiteral("KMJ7V001")){immobilised=0x064e;immobilisedMask=0x40;}
    else if(name==QStringLiteral("KSJBI009")){immobilised=0x05d6;immobilisedMask=0x01;}
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007")){
        immobilised=0x0582;immobilisedMask=0x01;
    }else if(name==QStringLiteral("KSJ3P008")){immobilised=0x0596;immobilisedMask=0x01;}
    else if(name==QStringLiteral("KSJ3P010")){immobilised=0x0594;immobilisedMask=0x01;}
    if(b.air&&immobilised)plan.last().fields.append(Ram2JField{
        QStringLiteral("ecu_immobilised"),immobilised,1,1.0,immobilisedMask});
    // Lots 77/78/79/80/81: exact documented state and synchronization addresses.
    // Unknown enum values stay numeric evidence; never infer a healthy sensor.
    struct Strategy {quint16 throttle,map,validation,interval,cam,camLoss;quint8 validationMask,intervalMask,camMask;};
    Strategy v{};
    if(name==QStringLiteral("ADJMP002"))v={0x051c,0x0523,0x021e,0x0226,0x0221,0,1,0x10,1};
    else if(name==QStringLiteral("ADJMP003"))v={0x0526,0x052d,0x021e,0x0226,0x0221,0,1,0x10,1};
    else if(name==QStringLiteral("KMJ7P003"))v={0x05e6,0x05ef,0x029b,0x02a5,0x029e,0x02a4,2,0x20,0x80};
    else if(name==QStringLiteral("KMJ7V001"))v={0x05ee,0x05f7,0x029e,0x02a8,0x02a1,0x02a7,2,0x20,0x80};
    else if(name==QStringLiteral("KSJBI009"))v={0x0580,0x0587,0x027b,0x0284,0x027e,0,1,1,8};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))v={0x052c,0x0533,0x0229,0x0232,0x022c,0,1,1,8};
    else if(name==QStringLiteral("KSJ3P008"))v={0x0540,0x0547,0x0232,0x023b,0x0235,0,1,1,8};
    else if(name==QStringLiteral("KSJ3P010"))v={0x053e,0x0545,0x0232,0x023b,0x0235,0,1,1,8};
    if(v.throttle){
        plan.append(Ram2JRead{v.throttle,12,{
            {QStringLiteral("throttle_strategy_state"),v.throttle,1,1.0,0,true},
            {QStringLiteral("map_strategy_state"),v.map,1,1.0,0,true}}});
        Ram2JRead sync{v.validation,13,{
            {QStringLiteral("crank_missing_tooth_validation_failed"),v.validation,1,1.0,v.validationMask},
            {QStringLiteral("crank_missing_tooth_interval_invalid"),v.interval,1,1.0,v.intervalMask},
            {QStringLiteral("cam_signal_ok"),v.cam,1,1.0,v.camMask}}};
        if(v.camLoss)sync.fields.append(Ram2JField{QStringLiteral("cam_sync_loss_detected"),v.camLoss,1,1.0,0x04});
        if(f.interrupt)sync.fields.append(Ram2JField{QStringLiteral("ecu_serial_unexpected_interrupt_flag"),f.interrupt,1,1.0,f.interruptMask});
        // Lots 45/48/51/109: independent internal IAC force and lock
        // requests, already in the synchronization window. These are not
        // electrical feedback, actual displacement, or DTCs.
        quint16 stepForce=0,stepLock=0;
        quint8 stepForceMask=0,stepLockMask=0;
        if(name==QStringLiteral("ADJMP002")||name==QStringLiteral("ADJMP003")){
            stepForce=0x0222;stepLock=0x0226;stepForceMask=4;stepLockMask=4;
        }else if(name==QStringLiteral("KMJ7P003")){
            stepForce=0x02a0;stepLock=0x02a5;stepForceMask=8;stepLockMask=4;
        }else if(name==QStringLiteral("KMJ7V001")){
            stepForce=0x02a3;stepLock=0x02a8;stepForceMask=8;stepLockMask=4;
        }else if(name==QStringLiteral("KSJBI009")){
            stepForce=0x027f;stepLock=0x0283;stepForceMask=0x20;stepLockMask=0x40;
        }else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007")){
            stepForce=0x022d;stepLock=0x0231;stepForceMask=0x20;stepLockMask=0x40;
        }else if(name==QStringLiteral("KSJ3P008")||name==QStringLiteral("KSJ3P010")){
            stepForce=0x0236;stepLock=0x023a;stepForceMask=0x20;stepLockMask=0x40;
        }
        // Lot 111: ECU's movement state, not independent mechanical
        // feedback. The bit shares the documented validation byte.
        const quint8 movingMask=(name==QStringLiteral("KMJ7P003")||
            name==QStringLiteral("KMJ7V001"))?0x20:0x08;
        if(stepForce&&stepLock){
            sync.fields.append(Ram2JField{QStringLiteral("iac_moving"),v.validation,1,1.0,movingMask});
            sync.fields.append(Ram2JField{QStringLiteral("iac_force_requested"),stepForce,1,1.0,stepForceMask});
            sync.fields.append(Ram2JField{QStringLiteral("iac_lock_requested"),stepLock,1,1.0,stepLockMask});
        }
        if(sys.defaults){
            sync.fields.append(Ram2JField{QStringLiteral("ecu_saved_data_defaults_warning"),sys.defaults,1,1.0,sys.defaultsMask});
            sync.fields.append(Ram2JField{QStringLiteral("ecu_saved_data_not_latest_warning"),sys.previous,1,1.0,sys.previousMask});
        }
        plan.append(sync);
    }
    // The transmit buffer flag is outside both existing windows.
    // One byte is a distinct response length; only bit 2 is interpreted.
    if(sys.tx)plan.append(Ram2JRead{sys.tx,1,{
        {QStringLiteral("ecu_tx_buffer_loss_flag"),sys.tx,1,1.0,0x04}}});
    // Lots 66/67/69/75: preserve the eight copied CPU32 stack bytes.
    // These are unsigned raw words, not proof of an exception or DTC.
    quint16 stack=0;
    if(name==QStringLiteral("KMJ7P003")||name==QStringLiteral("KMJ7V001"))stack=0x0048;
    else if(name==QStringLiteral("KSJBI009"))stack=0x0094;
    else if(sys.tx)stack=0x0040; // the other six documented maps
    if(stack)plan.append(Ram2JRead{stack,8,{
        {QStringLiteral("cpu32_stack_word0_raw"),stack,4,1.0,0,true},
        {QStringLiteral("cpu32_stack_word1_raw"),quint16(stack+4),4,1.0,0,true}}});
    // Lot 102: three contiguous signed words of the automatic idle test.
    // The error reference can contain an initialization sentinel (+/-12000).
    // Preserve the actual stored value, never treat it as engine RPM or a DTC.
    quint16 idleSpeed=0;
    if(name==QStringLiteral("ADJMP002")||name==QStringLiteral("ADJMP003"))idleSpeed=0x02c0;
    else if(name==QStringLiteral("KMJ7P003"))idleSpeed=0x0368;
    else if(name==QStringLiteral("KMJ7V001"))idleSpeed=0x036c;
    else if(name==QStringLiteral("KSJBI009"))idleSpeed=0x031e;
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))idleSpeed=0x02ca;
    else if(name==QStringLiteral("KSJ3P008")||name==QStringLiteral("KSJ3P010"))idleSpeed=0x02d8;
    if(idleSpeed)plan.append(Ram2JRead{idleSpeed,6,{
        {QStringLiteral("idle_test_speed_difference_rpm"),idleSpeed,2,1.0},
        {QStringLiteral("idle_test_max_difference_rpm"),quint16(idleSpeed+2),2,1.0},
        {QStringLiteral("idle_test_error_reference_rpm"),quint16(idleSpeed+4),2,1.0}}});
    // Lots 110/113: stored stepper positions remain independent of
    // 61/12. Share one read with nearby purge duty and software output
    // demand; the 24-byte reply length remains unique in each plan.
    quint16 stepPosition=0;
    if(name==QStringLiteral("KMJ7P003")||name==QStringLiteral("KMJ7V001"))stepPosition=0x00e2;
    else if(name==QStringLiteral("KSJBI009"))stepPosition=0x0118;
    else if(idleSpeed)stepPosition=0x00c6;
    quint16 purgeApplied=0,purgeOutput=0,purgeOn=0;
    if(name==QStringLiteral("ADJMP002")){purgeApplied=0x00bc;purgeOutput=0x00c0;purgeOn=0x03c6;}
    else if(name==QStringLiteral("ADJMP003")){purgeApplied=0x00bc;purgeOutput=0x00c0;purgeOn=0x03d0;}
    else if(name==QStringLiteral("KMJ7P003")){purgeApplied=0x00da;purgeOutput=0x00dc;purgeOn=0x046e;}
    else if(name==QStringLiteral("KMJ7V001")){purgeApplied=0x00da;purgeOutput=0x00dc;purgeOn=0x0476;}
    else if(name==QStringLiteral("KSJBI009")){purgeApplied=0x0110;purgeOutput=0x0112;purgeOn=0x0422;}
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007")){
        purgeApplied=0x00bc;purgeOutput=0x00c0;purgeOn=0x03ce;
    }else if(name==QStringLiteral("KSJ3P008")){purgeApplied=0x00bc;purgeOutput=0x00c0;purgeOn=0x03e0;}
    else if(name==QStringLiteral("KSJ3P010")){purgeApplied=0x00bc;purgeOutput=0x00c0;purgeOn=0x03dc;}
    if(stepPosition&&purgeApplied&&purgeOutput)plan.append(Ram2JRead{purgeApplied,24,{
        {QStringLiteral("iac_forced_position_steps"),stepPosition,2,0.5},
        {QStringLiteral("iac_selected_position_steps"),quint16(stepPosition+6),2,0.5},
        {QStringLiteral("iac_commanded_position_steps"),quint16(stepPosition+10),2,0.5},
        {QStringLiteral("purge_applied_percent"),purgeApplied,2,0.01},
        {QStringLiteral("purge_output_requested"),purgeOutput,1,1.0,2}}});
    // Both computed PWM intervals are signed words, not measured pulses.
    if(purgeOn)plan.append(Ram2JRead{purgeOn,4,{
        {QStringLiteral("purge_on_time_ms"),purgeOn,2,1.0},
        {QStringLiteral("purge_off_time_ms"),quint16(purgeOn+2),2,1.0}}});
    // T04-A/B and T06-B/C: exact independent bits in existing 21-byte
    // window. No new address request, no change to the B2 actuator command.
    if(b.air){
        auto &fields=plan[6].fields;
        const bool early=name==QStringLiteral("ADJMP002")||name==QStringLiteral("ADJMP003")||
            name==QStringLiteral("KMJ7P003");
        const bool v=name==QStringLiteral("KMJ7V001");
        fields.append(Ram2JField{QStringLiteral("idle_learning_authorized"),quint16(b.air+12),1,1.0,quint8(early?2:v?4:8)});
        fields.append(Ram2JField{QStringLiteral("iac_monitor_pass_signal"),quint16(b.air+(early?12:13)),1,1.0,quint8(early?0x80:v?1:2)});
        fields.append(Ram2JField{QStringLiteral("iac_monitor_abort_signal"),quint16(b.air+12),1,1.0,quint8(early?4:v?8:0x10)});
    }
    // T07-D/G: independent RAM-test positive signal and C8 read guard.
    // These are observations only, never a global ECU pass or running state.
    if(b.air){
        auto &fields=plan[6].fields;
        const bool early=name==QStringLiteral("ADJMP002")||name==QStringLiteral("ADJMP003");
        const bool kmj=name==QStringLiteral("KMJ7P003")||name==QStringLiteral("KMJ7V001");
        fields.append(Ram2JField{QStringLiteral("ecu_self_test_ram_positive_flag"),quint16(b.air+5),1,1.0,quint8(early?0x40:kmj?0x20:0x80)});
        fields.append(Ram2JField{QStringLiteral("ecu_self_test_read_guard"),quint16(b.air+10),1,1.0,quint8(early||kmj?0x10:0x20)});
    }
    // T06-A/B: learned base position, signed word in half steps. Three bytes
    // distinguish this window from the two-byte injection and four-byte purge
    // windows. The adjacent byte remains raw evidence only.
    quint16 learnedBase=0;
    if(name==QStringLiteral("ADJMP002"))learnedBase=0x059a;
    else if(name==QStringLiteral("ADJMP003"))learnedBase=0x05a2;
    else if(name==QStringLiteral("KMJ7P003"))learnedBase=0x066e;
    else if(name==QStringLiteral("KMJ7V001"))learnedBase=0x0676;
    else if(name==QStringLiteral("KSJ3P008"))learnedBase=0x05be;
    else if(name==QStringLiteral("KSJ3P010"))learnedBase=0x05ba;
    else if(name==QStringLiteral("KSJBI009"))learnedBase=0x05fe;
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))learnedBase=0x05aa;
    if(learnedBase)plan.append(Ram2JRead{learnedBase,3,{
        {QStringLiteral("idle_learned_base_steps"),learnedBase,2,0.5}}});
    return plan;
}
// Lot 147: a single coherent snapshot of the IAC command mask and the
// independent manager flags (including referencing, lot 148). Reuse the proven addresses, not another
// firmware catalogue; no ordinary read or active command is gated by this.
// Use the existing proven window and masks, not a guessed address.
inline Ram2JRead documentedSelfTestObservation(const QString &identity){
    for(const auto &window:documentedRam2JReads(identity)){
        Ram2JRead read=window;
        read.fields.clear();
        for(const auto &field:window.fields)
            if(MemsStructuredSample::ecuSelfTest2JRamField(field.key))read.fields.append(field);
        if(read.fields.size()==2)return read;
    }
    return {};
}
// T07: compare already received startup flags before/after a manual C8
// without asking for another RAM read or interpreting a flag as a timestamp.
inline QVariantMap cachedSelfTestObservation(const QVariantMap &values,const QString &identity,qint64 now){
    const auto window=documentedSelfTestObservation(identity);
    if(window.fields.size()!=2||values.value(QStringLiteral("_terminal_receipt")).toBool())return {};
    QVariantMap snapshot;
    qulonglong sequence=0;
    qint64 at=0;
    const auto available=values.value(QStringLiteral("_measurement_available")).toMap();
    for(const auto &field:window.fields){
        const auto key=field.key;
        const auto seq=MemsStructuredSample::fieldReceiptSequence(values,key);
        const auto stamp=MemsStructuredSample::receivedAt(values,key);
        bool ok=false;
        const auto n=values.value(key).toDouble(&ok);
        if(!available.value(key).toBool()||!MemsStructuredSample::fieldFresh(values,key,now)||
           !seq||stamp<=0||!ok||(n!=0.0&&n!=1.0)||(sequence&&seq!=sequence))return {};
        // Fields from the same packet may be timestamped across a millisecond boundary.
        sequence=seq;at=qMax(at,stamp);
        snapshot.insert(key,int(n));
    }
    snapshot.insert(QStringLiteral("identity"),identity);
    snapshot.insert(QStringLiteral("receipt_sequence"),QVariant::fromValue(sequence));
    snapshot.insert(QStringLiteral("received_at"),at);
    return snapshot;
}
inline QString compareSelfTestObservations(const QVariantMap &before,const QVariantMap &after){
    const auto unavailable=QStringLiteral("unavailable");
    const auto identity=before.value(QStringLiteral("identity")).toString();
    const auto window=documentedSelfTestObservation(identity);
    const auto seq=before.value(QStringLiteral("receipt_sequence")).toULongLong();
    const auto stamp=before.value(QStringLiteral("received_at")).toLongLong();
    if(window.fields.size()!=2||identity!=after.value(QStringLiteral("identity")).toString()||
       !seq||after.value(QStringLiteral("receipt_sequence")).toULongLong()<=seq||
       stamp<=0||after.value(QStringLiteral("received_at")).toLongLong()<stamp)return unavailable;
    bool changed=false;
    for(const auto &field:window.fields){
        bool a=false,b=false;
        const auto first=before.value(field.key).toDouble(&a),last=after.value(field.key).toDouble(&b);
        if(!a||!b||(first!=0.0&&first!=1.0)||(last!=0.0&&last!=1.0))return unavailable;
        changed=changed||first!=last;
    }
    return changed?QStringLiteral("changed"):QStringLiteral("unchanged");
}
inline Ram2JRead documentedIacControlRead(const QString &identity)
{
    const auto maskRead=documentedDiscreteOutputRead(identity);
    if(maskRead.count!=8||maskRead.fields.isEmpty())return {};
    Ram2JRead result{maskRead.address,4,{maskRead.fields.first()}};
    int first=maskRead.address,last=first+3;
    for(const auto &read:documentedRam2JReads(identity))
        for(const auto &field:read.fields)
            if(field.key==QStringLiteral("iac_force_requested")||
               field.key==QStringLiteral("iac_lock_requested")||
               field.key==QStringLiteral("iac_moving")){
                result.fields.append(field);
                if(field.key==QStringLiteral("iac_force_requested")){
                    // Lot 148: the referencing flag is in the next byte in
                    // all nine proven layouts. No new address is extrapolated
                    // outside these documented maps. This is not a DTC.
                    result.fields.append(Ram2JField{QStringLiteral("_iac_referencing"),
                        quint16(field.address+1),1,1.0,quint8(field.mask==4?4:0x40)});
                }
                first=qMin(first,int(field.address));
                last=qMax(last,int(field.address)+field.width-1);
            }
    if(result.fields.size()!=5||last-first+1>34)return {};
    // Lot 152: calibration forcing is independent of the diagnostic B2 mask.
    // All nine proven windows begin at the flag byte; both KMJ maps use bit 6.
    const quint8 calibrationMask=(first==0x029b||first==0x029e)?0x40:0x10;
    result.fields.append(Ram2JField{QStringLiteral("_iac_calibration_forced"),
        quint16(first),1,1.0,calibrationMask});
    for(const auto &field:result.fields)
        if(int(field.address)<first||int(field.address)+field.width-1>last)return {};
    result.address=quint16(first);
    result.count=last-first+1;
    return result;
}
// Lots 137/140/149/152: explicit absolute maps for read-only observation.
// These maps authorize interpretation of addresses only, never connection.
struct IacObservationLayout {
    quint16 pointer,course,speed,force,timeout,c2,counter,command,state,selected,demanded;
};
inline bool documentedIacObservationLayout(const QString &identity,IacObservationLayout *out)
{
    if(!out)return false;
    const auto name=identity.trimmed().toUpper();
    if(name==QStringLiteral("ADJMP002"))*out={0x28,0x22,0x18,0xd8,0x22e,0x236,0x148,0x1f0,0x50c,0xcc,0xe8};
    else if(name==QStringLiteral("ADJMP003"))*out={0x28,0x22,0x18,0xd8,0x234,0x23c,0x148,0x1f0,0x516,0xcc,0xe8};
    else if(name==QStringLiteral("KMJ7P003"))*out={0x30,0x26,0x1c,0xf0,0x256,0x25e,0x17a,0x267,0x5d6,0xe8,0x104};
    else if(name==QStringLiteral("KMJ7V001"))*out={0x30,0x26,0x1c,0xf8,0x25c,0x25e,0x17a,0x269,0x5e2,0xe8,0x104};
    else if(name==QStringLiteral("KSJBI009"))*out={0x7c,0x26,0x1c,0xda,0x230,0x238,0x19c,0x24b,0x570,0x11e,0x13a};
    else if(name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))*out={0x28,0x26,0x1c,0xda,0x230,0x238,0x14a,0x1f9,0x51c,0xcc,0xe8};
    else if(name==QStringLiteral("KSJ3P008"))*out={0x28,0x26,0x1c,0xe0,0x246,0x248,0x14a,0x1ff,0x530,0xcc,0xe8};
    else if(name==QStringLiteral("KSJ3P010"))*out={0x28,0x26,0x1c,0xdc,0x244,0x24c,0x14a,0x1ff,0x52e,0xcc,0xe8};
    else return false;
    return true;
}
inline Ram2JRead observationWord(const QString &key,quint32 address,int width=2,bool unsignedValue=true)
{
    return {address,width,{{key,address,width,1.0,0,unsignedValue}}};
}
// Lot 135: last stored C1 result, NOT proof of a newly completed test.
// Addresses are local evidence only; never guess one for an unknown ROM.
inline Ram2JRead documentedStoredCoilResultRead(const QString &identity)
{
    const auto name=identity.trimmed().toUpper();
    quint16 address=0;
    if(name==QStringLiteral("ADJMP002"))address=0x037c;
    else if(name==QStringLiteral("ADJMP003")||name==QStringLiteral("KSJBP005")||name==QStringLiteral("KSJBP007"))address=0x0386;
    else if(name==QStringLiteral("KMJ7P003"))address=0x0424;
    else if(name==QStringLiteral("KMJ7V001"))address=0x041c;
    else if(name==QStringLiteral("KSJ3P008"))address=0x0398;
    else if(name==QStringLiteral("KSJ3P010"))address=0x0394;
    else if(name==QStringLiteral("KSJBI009"))address=0x03da;
    else return {};
    return observationWord(QStringLiteral("_test2j_C1_stored_signed_raw"),address,2,false);
}
inline Ram2JRead activeCalibrationWord(const QString &key,quint32 base,quint16 offset)
{
    const quint64 address=quint64(base)+offset;
    if(base<0x100000u||base>0x11ffffu||(base&1u)||(address&1u)||address+1>0x11ffffu)return {};
    return observationWord(key,quint32(address));
}
// A short 23 response contains 63 followed by bytes, NOT the address.
// Build only documented windows; the caller must maintain outstanding
// request context, and must not relabel a delayed reply as another address.
inline QByteArray ram2JReadPayload(const Ram2JRead &read)
{
    if(read.count<1||read.count>34)return {};
    const quint64 last=quint64(read.address)+quint64(read.count)-1;
    // Lot 137: service 23 has an independently proven 24-bit ROM/calibration range.
    if(!(last<=0xffffu||(read.address>=0x100000u&&last<=0x11ffffu)))return {};
    QByteArray request;
    request.append(char(0x23));request.append(char((read.address>>16)&0xffu));
    request.append(char(read.address>>8));request.append(char(read.address&0xffu));
    request.append(char(read.count));return request;
}
// Interactive diagnostics may request a smaller slice of an established
// measurement window. The background acquisition plan is not a mandatory
// packet shape for manual reads. Preserve only fields wholly contained
// in the requested interval; partial fields remain uninterpreted bytes.
inline Ram2JRead interactiveMeasurementWindow(const QString &identity,const QByteArray &request)
{
    if(request.size()!=5||byte(request,0)!=0x23)return {};
    const quint32 address=(quint32(byte(request,1))<<16)|
        (quint32(byte(request,2))<<8)|quint32(byte(request,3));
    const int count=byte(request,4);
    Ram2JRead result{address,count,{}};
    if(ram2JReadPayload(result)!=request)return {};
    auto windows=documentedRam2JReads(identity);
    windows.append(documentedDiscreteOutputRead(identity));
    windows.append(documentedIacControlRead(identity));
    windows.append(documentedStoredCoilResultRead(identity));
    const quint64 end=quint64(address)+quint64(count);
    // Keep an exact established window unchanged when one exists.
    for(const auto &candidate:windows)
        if(ram2JReadPayload(candidate)==request)return candidate;
    for(const auto &candidate:windows){
        if(candidate.count<=0||ram2JReadPayload(candidate).isEmpty())continue;
        if(address<candidate.address||end>quint64(candidate.address)+quint64(candidate.count))continue;
        for(const auto &field:candidate.fields)
            if(field.address>=address&&quint64(field.address)+quint64(field.width)<=end)
                result.fields.append(field);
        return result;
    }
    // A valid read interval without a measurement definition is still
    // an experiment. Its bytes have no inferred sensor meaning or map.
    return result;
}
inline bool decodeRam2JRead(const Ram2JRead &read,const QByteArray &payload,QVariantMap *decoded)
{
    if(!decoded||ram2JReadPayload(read).isEmpty()||payload.size()!=read.count+1||byte(payload,0)!=0x63)return false;
    QVariantMap fields,raw;
    for(const auto &f:read.fields){
        const int offset=int(f.address)-int(read.address);
        if(offset<0||(f.width!=1&&f.width!=2&&f.width!=4)||offset+f.width>read.count||
           (f.mask&&f.width!=1)||f.key.isEmpty()||fields.contains(f.key))return false;
        quint32 n=0;
        for(int i=0;i<f.width;++i)n=(n<<8)|byte(payload,1+offset+i);
        const qint64 modulus=qint64(1)<<(8*f.width);
        const qint64 signedValue=qint64(n)>=modulus/2?qint64(n)-modulus:qint64(n);
        fields.insert(f.key,f.mask?double((n&f.mask)!=0):(f.unsignedValue?double(n):double(signedValue))*f.factor);
        raw.insert(f.key,n);
    }
    fields.insert(QStringLiteral("_received"),raw);
    fields.insert(QStringLiteral("_ram_address"),read.address);
    fields.insert(QStringLiteral("_ram_payload"),QString::fromLatin1(payload.toHex().toUpper()));
    *decoded=fields;
    return true;
}

struct IacControlReadback {
    bool valid=false;
    bool maskForced=false,forceRequested=false,lockRequested=false,moving=false,referencing=false,calibrationForced=false;
    bool otherOutputForced=false;
    bool exclusiveDiagnosticForce() const{
        return valid&&maskForced&&forceRequested&&!otherOutputForced&&!lockRequested&&!referencing&&!calibrationForced;
    }
    bool forceReleased() const{return valid&&!maskForced&&!forceRequested&&!calibrationForced;}
    // Referencing is an independent reason the normal idle controller is
    // inhibited. Absence of the three inhibitions is not physical feedback.
    bool normalSelectionConfirmed() const{return forceReleased()&&!lockRequested&&!referencing;}
    // A normal selection can move the stepper; this is only an ECU state.
    bool noMovementReported() const{return valid&&!moving;}
};
inline IacControlReadback decodeIacControlReadback(const Ram2JRead &read,const QByteArray &payload)
{
    QVariantMap decoded;
    if(!decodeRam2JRead(read,payload,&decoded))return {};
    for(const auto *key:{"_actuator_force_mask","iac_force_requested","iac_lock_requested","iac_moving","_iac_referencing","_iac_calibration_forced"})
        if(!decoded.contains(QString::fromLatin1(key)))return {};
    IacControlReadback result;
    result.valid=true;
    const quint32 mask=decoded.value(QStringLiteral("_actuator_force_mask")).toUInt();
    result.maskForced=(mask&(quint32(1u)<<18))!=0;
    result.otherOutputForced=(mask&~(quint32(1u)<<18))!=0;
    result.forceRequested=decoded.value(QStringLiteral("iac_force_requested")).toBool();
    result.lockRequested=decoded.value(QStringLiteral("iac_lock_requested")).toBool();
    result.moving=decoded.value(QStringLiteral("iac_moving")).toBool();
    result.referencing=decoded.value(QStringLiteral("_iac_referencing")).toBool();
    result.calibrationForced=decoded.value(QStringLiteral("_iac_calibration_forced")).toBool();
    return result;
}
enum class IacTargetMode { RelativeHalfSteps, AbsoluteHalfSteps, CalibratedQuarter };
struct IacMovePlan {
    bool valid=false;
    int initialHalfSteps=0,courseHalfSteps=0,targetHalfSteps=0;
};
inline IacMovePlan planIacMove(const QVariantMap &observation,IacTargetMode mode,int requested)
{
    // Missing evidence never converts to a zero position or an idle flag.
    for(const auto *key:{"engine_stopped","engine_stopped_after","calibration_pointer_stable",
                        "IAC_normal_selection","IAC_normal_selection_after","IAC_force_released","IAC_force_released_after"})
        if(!observation.contains(QString::fromLatin1(key))||!observation.value(QString::fromLatin1(key)).toBool())return {};
    for(const auto *key:{"interrupted","IAC_moving","IAC_moving_after"})
        if(!observation.contains(QString::fromLatin1(key))||observation.value(QString::fromLatin1(key)).toBool())return {};
    const auto number=[&](const char *key,int *out){
        bool ok=false;const auto v=observation.value(QString::fromLatin1(key));
        const int n=v.toInt(&ok);
        if(!ok||v.toDouble()!=double(n))return false;
        *out=n;return true;
    };
    int course=0,initial=0,final=0,demand=0,speed=0,force=0,counter=0,timerState=0,timerCommand=0,timeout=0;
    if(!number("_test2j_course_raw_half_steps",&course)||!number("_test2j_iac_estimated_half_steps",&initial)||
       !number("_test2j_iac_estimated_half_steps_after",&final)||!number("_test2j_iac_demanded_half_steps",&demand)||
       !number("_test2j_speed_raw_steps_s",&speed)||!number("_test2j_calibration_force_raw",&force)||
       !number("_test2j_timer_raw",&counter)||!number("_test2j_timer_state",&timerState)||
       !number("_test2j_timer_command",&timerCommand)||!number("_test2j_timeout_calibration_raw",&timeout))return {};
    if(course<=0||course>32767||initial<0||initial>course||final!=initial||demand!=initial||
       speed<=0||speed>32767||force!=65535||counter!=0||timerState!=1||timerCommand!=0||
       timeout<=0||timeout>32767)return {};
    for(const auto *key:{"iac_selected_position_steps","iac_commanded_position_steps"}){
        bool ok=false;const double position=observation.value(QString::fromLatin1(key)).toDouble(&ok);
        if(!ok||position*2.0!=initial)return {};
    }
    qint64 target=0;
    switch(mode){
    case IacTargetMode::RelativeHalfSteps:target=qint64(initial)+requested;break;
    case IacTargetMode::AbsoluteHalfSteps:target=requested;break;
    case IacTargetMode::CalibratedQuarter:
        if(requested<0||requested>4)return {};
        target=(qint64(course)*requested+2)/4;break;
    default:return {};
    }
    if(target<0||target>course||target==initial)return {};
    IacMovePlan plan;plan.valid=true;plan.initialHalfSteps=initial;
    plan.courseHalfSteps=course;plan.targetHalfSteps=int(target);return plan;
}
// First supervised experiment only: one renewal at most, with the original
// 1000 ms host deadline unchanged. The ECU counter has a nominal 10 ms tick
// (lots 47/52/140/J); the margin is an admission rule, not a latency guarantee.
// Charge the entire counter read against the remaining budget and subtract
// a tick for phase. Also charge time since the original TX to the nominal limit.
inline constexpr int iacFirstHoldDeadlineMs(){return 1000;}
inline constexpr int iacRenewalMarginMs(){return 100;}
inline qint64 iacRenewalRemainingFromMs(int calibrationRaw,int counterRaw,qint64 lastTxMs,
                                      qint64 counterReadStartMs,qint64 nowMs)
{
    if(calibrationRaw<=0||calibrationRaw>32767||counterRaw<=0||counterRaw>calibrationRaw||
       lastTxMs<0||counterReadStartMs<lastTxMs||nowMs<counterReadStartMs)return 0;
    return qMax(qint64(0),qMin(qint64(calibrationRaw-1)*10-(nowMs-lastTxMs),
        qint64(counterRaw-1)*10-(nowMs-counterReadStartMs)));
}
inline qint64 iacRenewalRemainingMs(int calibrationRaw,int counterRaw,qint64 counterReadStartMs,qint64 nowMs)
{
    return iacRenewalRemainingFromMs(calibrationRaw,counterRaw,0,counterReadStartMs,nowMs);
}
// P10-IAC-O: experimental bounded maintenance for the absolute quarter
// selector only. Never extend the deadline or renewal limit on another ACK.
inline constexpr int iacMaintainedDeadlineMs(){return 3000;}
inline constexpr int iacMaintainedRenewalLimit(){return 8;}
// A read after a renewal must demonstrate a counter reload above the upper
// bound of the previous counter at TX. Charge only whole elapsed ticks since
// the previous RX (latest possible sample time) and allow one tick for phase.
// This is a conservative nominal-clock check, not a physical guarantee.
inline bool iacCounterReloadObserved(int calibrationRaw,int previousCounter,qint64 previousReadEndMs,
                                    qint64 renewalTxMs,int afterCounter)
{
    if(calibrationRaw<=0||calibrationRaw>32767||previousCounter<=0||previousCounter>calibrationRaw||
       afterCounter<=0||afterCounter>calibrationRaw||previousReadEndMs<0||renewalTxMs<previousReadEndMs)return false;
    const qint64 upper=qMax(qint64(0),qint64(previousCounter)+1-(renewalTxMs-previousReadEndMs)/10);
    return qint64(afterCounter)>upper;
}
inline bool iacProgressTowardTarget(const IacMovePlan &plan,int previous,int observed)
{
    if(!plan.valid||previous<0||previous>plan.courseHalfSteps||observed<0||observed>plan.courseHalfSteps)return false;
    return plan.targetHalfSteps>plan.initialHalfSteps?
        previous>=plan.initialHalfSteps&&observed>previous&&observed<=plan.targetHalfSteps:
        previous<=plan.initialHalfSteps&&observed<previous&&observed>=plan.targetHalfSteps;
}
inline bool iacFirstRenewalAllowed(const IacMovePlan &plan,const DiscreteCommandReceipt &start,
    const IacControlReadback &state,int observed,bool engineStopped,bool cancelled,int renewalCount,
    qint64 nowMs,qint64 remainingMs)
{
    return start.mayHaveSent&&start.acknowledged&&!start.refused&&!start.acknowledgementAmbiguous&&
        state.exclusiveDiagnosticForce()&&state.moving&&engineStopped&&!cancelled&&renewalCount==0&&
        observed!=plan.targetHalfSteps&&iacProgressTowardTarget(plan,plan.initialHalfSteps,observed)&&
        nowMs>=0&&nowMs<iacFirstHoldDeadlineMs()-iacRenewalMarginMs()&&remainingMs>iacRenewalMarginMs();
}
// A maintenance renewal is admitted at the observed target, or while
// freshly progressing toward it. A stationary sample elsewhere, reversal,
// overshoot, lost exclusive force, cancellation or late budget ends renewal.
inline bool iacMaintainedRenewalAllowed(const IacMovePlan &plan,const DiscreteCommandReceipt &prior,
    const IacControlReadback &state,int previous,int observed,bool engineStopped,bool cancelled,int renewalCount,
    qint64 nowMs,qint64 remainingMs)
{
    if(!plan.valid||plan.courseHalfSteps<=0||plan.initialHalfSteps<0||plan.initialHalfSteps>plan.courseHalfSteps||
       plan.targetHalfSteps<0||plan.targetHalfSteps>plan.courseHalfSteps||plan.initialHalfSteps==plan.targetHalfSteps||
       !prior.mayHaveSent||!prior.acknowledged||prior.refused||prior.acknowledgementAmbiguous||
       !state.exclusiveDiagnosticForce()||!engineStopped||cancelled||renewalCount<0||
       renewalCount>=iacMaintainedRenewalLimit()||nowMs<0||
       nowMs>=iacMaintainedDeadlineMs()-iacRenewalMarginMs()||remainingMs<=iacRenewalMarginMs())return false;
    const bool progress=iacProgressTowardTarget(plan,previous,observed);
    if(observed==plan.targetHalfSteps)return previous==observed||progress;
    return state.moving&&progress;
}
// A normal state after an observed active force, before any release TX,
// demonstrates logical automatic release. Do not rearm the ECU timer
// with an unnecessary stop request (lot 151).
inline bool iacNaturalReleaseVerified(bool acknowledged,const IacControlReadback &active,
                                      const IacControlReadback &after)
{
    return acknowledged&&active.valid&&(active.maskForced||active.forceRequested)&&
        !active.calibrationForced&&after.normalSelectionConfirmed();
}
inline bool iacReleaseVerified(bool startUncertain,const DiscreteCommandReceipt &release,const IacControlReadback &state)
{
    return !startUncertain&&release.acknowledged&&!release.acknowledgementAmbiguous&&state.normalSelectionConfirmed();
}
// Termination is based on the actual start receipt, never on a UI timer.
enum class IacFinishAction { None, Natural, Release };
inline IacFinishAction iacFinishAction(const DiscreteCommandReceipt &start,
                                      const IacControlReadback &active,const IacControlReadback &after)
{
    if(iacNaturalReleaseVerified(start.acknowledged,active,after))return IacFinishAction::Natural;
    return start.mayHaveSent&&!start.refused?IacFinishAction::Release:IacFinishAction::None;
}
struct IacReleaseOutcome {
    bool contextReady=false,verified=false;
    DiscreteCommandReceipt receipt;
    IacControlReadback state;
};
// The caller owns the serial port throughout. Resolve an outstanding RAM
// reply in the original context before the single release. Never transmit
// or start another read if the preflight cannot establish that context.
template<class Prepare,class Send,class Read>
inline IacReleaseOutcome completeIacRelease(bool startUncertain,Prepare prepare,Send send,Read read)
{
    IacReleaseOutcome result;
    result.receipt.acknowledgementAmbiguous=startUncertain;
    result.contextReady=prepare();
    if(!result.contextReady)return result;
    result.receipt=send(iacReleaseRequest());
    result.receipt.acknowledgementAmbiguous=startUncertain;
    result.state=read();
    result.verified=iacReleaseVerified(startUncertain,result.receipt,result.state);
    return result;
}
// Flatten observations for the existing text/JSON experiment report.
// A missing second snapshot never confirms persistence or normal selection.
inline void appendIacObservationState(QVariantMap *report,const IacControlReadback &state,
                                      const QString &suffix=QString())
{
    if(!report||!state.valid)return;
    const auto put=[&](const char *key,bool value){
        report->insert(QString::fromLatin1(key)+suffix,value);
    };
    put("B2_mask",state.maskForced);
    put("IAC_force_requested",state.forceRequested);
    put("IAC_lock_requested",state.lockRequested);
    put("IAC_moving",state.moving);
    put("IAC_referencing",state.referencing);
    put("IAC_calibration_forced",state.calibrationForced);
    put("IAC_force_released",state.forceReleased());
    put("IAC_normal_selection",state.normalSelectionConfirmed());
}
// Parse payload syntax independently of the diagnostic operation. Length
// and checksum are generated by the transport, not typed by the user.
inline QByteArray parseInteractiveRequest(const QString &text)
{
    QByteArray hex;
    for(const QChar ch:text){
        if(ch.isSpace())continue;
        const ushort c=ch.unicode();
        if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f')))return {};
        hex.append(char(c));
        if(hex.size()>510)return {};
    }
    if(hex.isEmpty()||hex.size()%2)return {};
    return QByteArray::fromHex(hex);
}
// Read-only local data and routine results; tester present. The ECU
// itself decides whether an identifier exists. Mutations use their
// existing dedicated implementations instead of the read exchange.
inline QByteArray interactiveReadPrefix(const QByteArray &request)
{
    if(request.isEmpty()||request.size()>255)return {};
    const auto service=byte(request,0);
    // Exploration of read-oriented KWP services: do not require a known
    // identifier, a known ECU, or the automatic poll's fixed payload size.
    // These prefixes are hypotheses for correlation, not evidence that
    // MEMS implements the requested service; negative replies are real too.
    if(request.size()>=2&&(service==0x21||service==0x33||service==0x1a))
        return QByteArray(1,char(service+0x40))+request.mid(1,1);
    if(request.size()>=3&&service==0x22)
        return QByteArray(1,char(0x62))+request.mid(1,2);
    if(service==0x17||service==0x18||service==0x19)
        return QByteArray(1,char(service+0x40));
    if(request==QByteArray::fromHex("3e"))return QByteArray::fromHex("7e");
    if(request.size()==5&&service==0x23)return QByteArray::fromHex("63");
    return {};
}
inline bool interactiveIgnitionRequest(const QByteArray &request)
{
    return request.size()==3&&byte(request,0)==0x31&&
        (byte(request,1)==0xc1||byte(request,1)==0xc2)&&byte(request,2)>=1&&
        byte(request,2)<=(byte(request,1)==0xc1?3:6);
}
inline bool interactiveActuatorRequest(const QByteArray &request)
{
    if(request.size()<3||byte(request,0)!=0x30)return false;
    const auto id=byte(request,1),mode=byte(request,2);
    if(request.size()==3&&(discreteOutputBit(id)>=0||experimentalOutputBit(id)>=0))
        return mode==0||mode==0xf0||mode==0xff;
    if(id==0xb1)return request==purgeReleaseRequest()||
        (request.size()==5&&request==purgeForceRequest(u16(request,3)));
    if(id==0xb2)return request==iacReleaseRequest()||
        (request.size()==5&&mode==0xff&&u16(request,3)<=32767);
    return false;
}
inline bool interactiveMaintenanceRequest(const QByteArray &request)
{
    return interactiveActuatorRequest(request)||interactiveIgnitionRequest(request)||
        request==QByteArray::fromHex("31c8")||request==QByteArray::fromHex("31c9")||
        request==QByteArray::fromHex("31cb")+QByteArray(15,char(0))||
        request==QByteArray::fromHex("20");
}
// A known actuator's invalid parameter must not bypass its established
// bounded transaction by falling through to an experimental command.
inline bool interactiveInvalidKnownActuator(const QByteArray &request)
{
    if(request.size()<2)return false;
    const auto service=byte(request,0),id=byte(request,1);
    if(service==0x30&&(discreteOutputBit(id)>=0||experimentalOutputBit(id)>=0||id==0xb1||id==0xb2))
        return !interactiveActuatorRequest(request);
    if(service==0x31&&(id==0xc1||id==0xc2))
        return !interactiveIgnitionRequest(request);
    return false;
}
inline bool interactiveSupportedRequest(const QByteArray &request)
{
    if(request.isEmpty()||request.size()>255)return false;
    if(byte(request,0)==0x23&&request.size()!=5)return false;
    return !interactiveInvalidKnownActuator(request);
}
inline bool interactiveExperimentalRequest(const QByteArray &request)
{
    return interactiveSupportedRequest(request)&&interactiveReadPrefix(request).isEmpty()&&
        !interactiveMaintenanceRequest(request);
}
inline bool interactiveRequiresConfirmation(const QByteArray &request)
{
    // Only the dedicated maintenance routes use physical confirmation and
    // topology. Experimental transport retains its existing serial checks.
    return interactiveMaintenanceRequest(request);
}
// Raw service exploration does not assume a documented subfunction.
// The ordinary KWP positive-service convention is a correlation hint;
// a nonmatching validated frame remains raw evidence, not a success.
inline QByteArray interactiveExperimentalPrefix(const QByteArray &request)
{
    if(!interactiveExperimentalRequest(request))return {};
    const int service=int(byte(request,0));
    if(service>0xbf||service+0x40==0x7f||service+0x40==0x63)return {};
    return QByteArray(1,char(service+0x40));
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
// Lot 124: nine ROM receivers accept short length 2, additive checksum.
// Service 31 dispatch uses byte 2; C9 consumes no additional argument.
inline QByteArray learnedDataResetRequest(){return QByteArray::fromHex("31c9");}
inline bool learnedDataResetAcknowledged(const QByteArray &payload){return payload==QByteArray::fromHex("71c9");}
// Report 46: the common service 31 positive constructor returns two bytes.
// A different payload is retained as evidence, not proof of this clear.
inline bool faultClearAcknowledged(const QByteArray &payload){return payload==QByteArray::fromHex("71cb");}
// Lot 122: these three (or four) words are zero in the initial learned page.
// A fresh matching readback is evidence of the resulting state, not proof
// of persistence or of every internal byte having been reset.
inline bool learnedAdaptationsAtDefaults(const QByteArray &payload){
    if((payload.size()!=8&&payload.size()!=10)||!payload.startsWith(QByteArray::fromHex("613a")))return false;
    for(int i=2;i<payload.size();i+=2)if(u16(payload,i)!=0)return false;
    return true;
}
// CB clears exactly these five historical registers (lot 70). The four
// other registers and longer variant bytes are not proven targets of CB.
// Use all 15 historical bytes, including bits with no textual decoder.
enum class FaultClearReadback { Unavailable, HistoriesRemain, HistoriesCleared };
inline FaultClearReadback faultClearReadback(const QByteArray &payload){
    if(payload.size()<28||!payload.startsWith(QByteArray::fromHex("6119")))
        return FaultClearReadback::Unavailable;
    for(int i:{2,3,4,5,6,7,8,9,18,19,20,21,24,25,27})
        if(byte(payload,i)!=0)return FaultClearReadback::HistoriesRemain;
    return FaultClearReadback::HistoriesCleared;
}
struct LearnedResetReadback {
    int sessionLevel=-1;
    QByteArray adaptations, faults;
    bool faultsLive=false, adaptationsLive=false, interrupted=false;
    bool adaptationsAtDefaults() const{return learnedAdaptationsAtDefaults(adaptations);}
    bool faultsRead() const{return faults.size()>=28&&faults.startsWith(QByteArray::fromHex("6119"));}
    // Current faults may persist or reappear. The five historical masks
    // are zero in the learned page defaults (lots 53, 70, 122, 129).
    bool historiesAtDefaults() const{
        return faultClearReadback(faults)==FaultClearReadback::HistoriesCleared;
    }
    bool consistent() const{return adaptationsAtDefaults()&&historiesAtDefaults();}
    bool liveConfirmed() const{return !interrupted&&faultsLive&&adaptationsLive&&consistent();}
};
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
// Shared parser: preserve incomplete frames, strip the last echo and
// accept only an envelope with a verified length and checksum.
inline bool takeFramedPayload(QByteArray &buffer,const QByteArray &lastSent,QByteArray *payload,
                              bool *corruptExpectedOrdinary=nullptr)
{
    while(!buffer.isEmpty()){
        if(!lastSent.isEmpty()&&buffer.startsWith(lastSent)){
            buffer.remove(0,lastSent.size());continue;
        }
        if(!lastSent.isEmpty()&&lastSent.startsWith(buffer))return false;
        const int n=byte(buffer,0);
        if(n<1){buffer.remove(0,1);continue;}
        if(buffer.size()<n+2)return false;
        const auto candidate=buffer.left(n+2);
        QByteArray decoded;
        if(!unpack(candidate,&decoded)){
            // Only a complete envelope with the expected ordinary service
            // and ID is evidence for a bounded retry. Never accept its data.
            if(corruptExpectedOrdinary&&lastSent.size()==4&&byte(lastSent,0)==2&&
               byte(lastSent,1)==0x21&&unpack(lastSent,nullptr)&&n>=2&&
               byte(candidate,1)==0x61&&byte(candidate,2)==byte(lastSent,2))
                *corruptExpectedOrdinary=true;
            // A service 23 positive envelope has a payload length of
            // 1 + the requested byte count. If that independent length
            // agrees, discard the entire damaged envelope instead of
            // reading its corrupted service/data as new frame lengths.
            // SESSION 354: 1F 67 ... 94 after 23 00 04 14 1E.
            // This is NOT a valid reply and must not release the RAM
            // address context. Raw RX evidence remains in the trace.
            const bool knownRamEnvelope=lastSent.size()==7&&
                byte(lastSent,0)==5&&byte(lastSent,1)==0x23&&
                unpack(lastSent,nullptr)&&n==int(byte(lastSent,5))+1;
            buffer.remove(0,knownRamEnvelope?n+2:1);
            continue;
        }
        buffer.remove(0,n+2);
        if(candidate==lastSent)continue;
        if(payload)*payload=decoded;
        return true;
    }
    return false;
}
// A response prefix can prove that a scheduled ordinary reply started,
// even if a damaged length byte or a lost byte prevents completion.
// It is only retry evidence after a genuine deadline, never a value.
inline bool incompleteExpectedOrdinary(const QByteArray &buffer,const QByteArray &lastSent){
    return lastSent.size()==4&&byte(lastSent,0)==2&&byte(lastSent,1)==0x21&&
        unpack(lastSent,nullptr)&&buffer.size()>=3&&byte(buffer,0)>=2&&
        buffer.size()<int(byte(buffer,0))+2&&byte(buffer,1)==0x61&&
        byte(buffer,2)==byte(lastSent,2);
}
inline bool isRamReply(const QByteArray &payload){
    return !payload.isEmpty()&&(byte(payload,0)==0x63||
        (payload.size()>=3&&byte(payload,0)==0x7f&&byte(payload,1)==0x23));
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
        { 4,0x02,"Pression atmosphérique : tension basse"},
        {4,0x08,"Température carburant : tension basse"},
        {4,0x80,"Purge : tension basse"},
        {3,0x01,"VIS 1 : tension basse"},
        {4,0x01,"Système : tension basse"},
        {5,0x80,"Batterie : tension basse"},
        {5,0x10,"Lambda banc 1 : tension basse"},
        {5,0x08,"Cliquetis : tension basse"},
        {5,0x20,"Lambda banc 2 : tension basse"},
        {5,0x40,"Potentiomètre EGR : tension basse"},
        {5,0x04,"Papillon : tension basse"},
        {5,0x02,"Air admission : tension basse"},
        {5,0x01,"MAP : tension basse"},
        {8,0x40,"Température extérieure : tension haute"},
        {8,0x20,"Alimentation : tension haute"},
        {8,0x10,"Température huile : tension haute"},
        {8,0x04,"Température liquide : tension haute"},
        { 8,0x02,"Pression atmosphérique : tension haute"},
        {8,0x08,"Température carburant : tension haute"},
        {8,0x80,"Purge : tension haute"},
        {7,0x01,"VIS 1 : tension haute"},
        {8,0x01,"Système : tension haute"},
        {9,0x80,"Batterie : tension haute"},
        {9,0x10,"Lambda banc 1 : tension haute"},
        {9,0x08,"Cliquetis : tension haute"},
        {9,0x20,"Lambda banc 2 : tension haute"},
        {9,0x40,"Potentiomètre EGR : tension haute"},
        {9,0x04,"Papillon : tension haute"},
        {9,0x02,"Air admission : tension haute"},
        {9,0x01,"MAP : tension haute"},
        // Same channel bit in the low/high logged and active masks: nine ROMs, lot 53.
        {11,0x01,"VIS 1 : présent"},
        {12,0x80,"Purge : présent"},
        {12,0x40,"Température extérieure : présent"},
        {12,0x20,"Alimentation : présent"},
        {12,0x10,"Température huile : présent"},
        // ADJMP002 sub_105AD0, 105B22..105B3A: bit 3 selects fuel-temperature substitute.
        {12,0x08,"Température carburant : présent"},
        // Nine ROMs: bit 2 of the third byte of block 3 sets
        // ms_coolant_sensor_fail (seven XF3 and two homologous ASM paths).
        {12,0x04,"Température liquide : présent"},
        { 12,0x02,"Pression atmosphérique : présent"},
        // Lot 59: analog index 8 supplies the battery-voltage correction divisor.
        // Same channel as the existing system low/high logs; physical circuit not established.
        {12,0x01,"Système : présent"},
        {13,0x80,"Batterie : présent"},
        {13,0x40,"Potentiomètre EGR : présent"},
        {13,0x20,"Lambda banc 2 : présent"},
        {13,0x10,"Lambda banc 1 : présent"},
        {13,0x08,"Cliquetis : présent"},
        {13,0x04,"Papillon : présent"},
        {13,0x02,"Air admission : présent"},
        {13,0x01,"MAP : présent"},
        // Lot 54: VIS/VVT mismatch and proven drive fault log bits.
        // Port E bit-to-component attribution is not established; no claim of live fault.
        {15,0x01,"VIS/VVT : incohérence détectée"},
        // Lot 56: Port E bits 3/2/1 are the A/B/C drive group trip inputs.
        // The register is latched evidence, not proof of an instantaneous trip.
        // Lot 57: fourth accumulated input (Port E bit 4); component unknown.
        {15,0x02,"Étage de commande : déclenchement détecté (bit 1)"},
        {15,0x04,"Étage de commande groupe A : déclenchement détecté"},
        {15,0x08,"Étage de commande groupe B : déclenchement détecté"},
        {15,0x10,"Étage de commande groupe C : déclenchement détecté"},
        {19,0x01,"VIS/VVT : historique (incohérence)"},
        {19,0x02,"Étage de commande : historique (bit 1)"},
        {19,0x04,"Étage de commande : historique (bit 2)"},
        {19,0x08,"Étage de commande : historique (bit 3)"},
        {19,0x10,"Étage de commande : historique (bit 4)"},
        {23,0x08,"MAP : présent (second groupe)"},
        {23,0x04,"Température huile : présent (second groupe)"},
        {23,0x02,"Air admission : présent (second groupe)"},
        {23,0x01,"Température liquide : présent (second groupe)"},
        {25,0x08,"MAP : historique"},
        {25,0x04,"Température huile : historique"},
        {25,0x02,"Air admission : historique"},
        {25,0x01,"Température liquide : historique"},
        {24,0x02,"Synchronisation moteur : historique"},
        {27,0x01,"Vitesse route : historique"},
        {27,0x02,"Communication boîte auto : historique"},
        {26,0x01,"Vitesse route : présent"},
        {26,0x02,"Communication boîte auto : présent"},
        {26,0x10,"Correction carburant banc 1 : présent"},
        {26,0x20,"Correction carburant banc 2 : présent"},
        // Lot 55: the nine ROMs set identical current and historical bits
        // after the fuel feedback clamp diagnostic, selected by fb_bank_number.
        {27,0x10,"Correction carburant banc 1 : historique"},
        {27,0x20,"Correction carburant banc 2 : historique"},
        {28,0x01,"Vitesse route : historique"},
        {28,0x02,"Communication boîte auto : historique"},
        {28,0x10,"Correction carburant : historique"}
    };
    return bits;
}
// The same physical component can have several independent register bits.
// Never infer that a logged high/low voltage is still present, or that a
// latched detection is an instantaneous electrical fault.
enum class FaultBitRole { Historical, Present, Detected, VariantHistorical, Unclassified };
enum class FaultBitState { Unavailable, Clear, Set };
inline bool isFaultPayload(const QByteArray &p){
    return p.size()>=2&&byte(p,0)==0x61&&byte(p,1)==0x19;
}
inline QString faultBitIdentity(const FaultBitLabel &bit){
    return QStringLiteral("%1_%2").arg(bit.index).arg(unsigned(bit.mask));
}
inline FaultBitRole faultBitRole(int index){
    if(index>=2&&index<=9)return FaultBitRole::Historical;
    if(index>=10&&index<=13)return FaultBitRole::Present;
    if((index>=14&&index<=17)||index==22||index==23)return FaultBitRole::Detected;
    if((index>=18&&index<=21)||index==24||index==25||index==27)return FaultBitRole::Historical;
    if(index==26)return FaultBitRole::Present;
    if(index==28)return FaultBitRole::VariantHistorical;
    return FaultBitRole::Unclassified;
}
inline bool storedFaultBit(int index){
    const auto role=faultBitRole(index);
    return role==FaultBitRole::Historical||role==FaultBitRole::VariantHistorical;
}
inline FaultBitState faultBitState(const QByteArray &p,const FaultBitLabel &bit){
    if(!isFaultPayload(p)||bit.index<2||p.size()<=bit.index)return FaultBitState::Unavailable;
    return (byte(p,bit.index)&bit.mask)?FaultBitState::Set:FaultBitState::Clear;
}
inline QString analogFaultComponent(int lowIndex,unsigned mask){
    return QStringLiteral("analog_%1_%2").arg(lowIndex).arg(mask);
}
// Explicit register/channel correlation, independent of translated labels
// and ECU identity. Grouping does not merge or discard the individual bits.
inline QString faultComponentId(const FaultBitLabel &bit){
    const int i=bit.index;const unsigned m=bit.mask;
    if(i>=2&&i<=13)return analogFaultComponent(2+(i-2)%4,m);
    if(i==15||i==19){
        if(m==1)return QStringLiteral("vis_vvt");
        if(m==2||m==4||m==8||m==16)return QStringLiteral("drive_%1").arg(m);
    }
    if(i==23||i==25){
        switch(m){
        case 8:return analogFaultComponent(5,1);
        case 4:return analogFaultComponent(4,16);
        case 2:return analogFaultComponent(5,2);
        case 1:return analogFaultComponent(4,4);
        }
    }
    if(i==24&&m==2)return QStringLiteral("engine_sync");
    if(i==26||i==27||i==28){
        if(m==1)return QStringLiteral("road_speed");
        if(m==2)return QStringLiteral("gearbox_link");
        if(i!=28&&m==16)return QStringLiteral("fuel_feedback_1");
        if(i!=28&&m==32)return QStringLiteral("fuel_feedback_2");
        if(i==28&&m==16)return QStringLiteral("fuel_feedback_variant");
    }
    return QStringLiteral("bit_")+faultBitIdentity(bit);
}
struct FaultBitObservation { FaultBitLabel bit; FaultBitRole role; FaultBitState state; };
inline QMap<QString,QList<FaultBitObservation>> faultComponents(const QByteArray &p){
    QMap<QString,QList<FaultBitObservation>> result;
    for(const auto &bit:faultBitLabels())
        result[faultComponentId(bit)].append(FaultBitObservation{bit,faultBitRole(bit.index),faultBitState(p,bit)});
    return result;
}
// A positive observation takes precedence over missing bytes. A clear
// indicator requires all applicable documented bits to have been received.
// The optional byte 28 is not required on the normal 28-byte layout.
inline FaultBitState faultComponentState(const QList<FaultBitObservation> &bits){
    bool observed=false,missing=false;
    for(const auto &obs:bits){
        if(obs.state==FaultBitState::Set)return FaultBitState::Set;
        if(obs.state==FaultBitState::Clear)observed=true;
        if(obs.state==FaultBitState::Unavailable&&obs.role!=FaultBitRole::VariantHistorical)missing=true;
    }
    return observed&&!missing?FaultBitState::Clear:FaultBitState::Unavailable;
}
// Compare actual DTC bits before and after the existing explicit CB clear.
// Never infer that a retained history was never erased, or that a cleared
// history proves a repair. Optional historical byte 28 is not a CB target.
struct FaultClearComparison {
    QStringList clearedHistories, remainingHistories, newlyObservedHistories;
    QStringList presentAfter, detectedAfter, unavailableHistories;
};
inline FaultClearComparison compareFaultsAfterClear(const QByteArray &before,const QByteArray &after){
    FaultClearComparison result;
    for(const auto &bit:faultBitLabels()){
        const auto oldState=faultBitState(before,bit),newState=faultBitState(after,bit);
        const auto role=faultBitRole(bit.index);
        const QString label=QString::fromUtf8(bit.text);
        if(role==FaultBitRole::Historical){
            if(oldState==FaultBitState::Set&&newState==FaultBitState::Clear)result.clearedHistories<<label;
            else if(newState==FaultBitState::Set){
                result.remainingHistories<<label;
                if(oldState==FaultBitState::Clear)result.newlyObservedHistories<<label;
            }else if(oldState==FaultBitState::Set&&newState==FaultBitState::Unavailable)
                result.unavailableHistories<<label;
        }else if(newState==FaultBitState::Set){
            if(role==FaultBitRole::Present)result.presentAfter<<label;
            else if(role==FaultBitRole::Detected)result.detectedAfter<<label;
        }
    }
    return result;
}
inline QStringList faultBitIds(const QByteArray &p){
    QStringList result;
    for(const auto &bit:faultBitLabels())
        if(faultBitState(p,bit)==FaultBitState::Set)result<<faultBitIdentity(bit);
    return result;
}
// A received clear bit can retire its own alert identity. An absent byte
// cannot, including the optional byte 28 of a shorter valid variant.
inline bool updateFaultAlertBaseline(const QByteArray &p,bool complete,QSet<QString> *baseline,bool *valid){
    if(!isFaultPayload(p))return false;
    bool added=false;
    for(const auto &bit:faultBitLabels()){
        const auto state=faultBitState(p,bit);
        const auto id=faultBitIdentity(bit);
        if(state==FaultBitState::Set){
            added|=*valid&&!baseline->contains(id);
            baseline->insert(id);
        }else if(state==FaultBitState::Clear)baseline->remove(id);
    }
    if(complete)*valid=true;
    return added;
}
inline QStringList decodeFaults(const QByteArray &p)
{
    QStringList result;
    for(const auto &b:faultBitLabels())
        if(faultBitState(p,b)==FaultBitState::Set)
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
// A framed 61 response with another ID, or a 7F 21 outside a
// matching transaction, is real communication evidence. It is not a
// current measurement, identity, DTC read or attributed refusal.
// Keep the latest raw packet per explicit ID / negative response kind.
inline bool retainUnattributed21(QVariantMap *out,const QByteArray &reply){
    if(!out||reply.size()<2)return false;
    QString key;
    if(byte(reply,0)==0x61)
        key=QStringLiteral("61/%1").arg(byte(reply,1),2,16,QLatin1Char('0')).toUpper();
    else if(reply.size()>=3&&byte(reply,0)==0x7f&&byte(reply,1)==0x21)
        key=QStringLiteral("7F/21/%1").arg(byte(reply,2),2,16,QLatin1Char('0')).toUpper();
    else return false;
    auto packets=out->value(QStringLiteral("_unattributed_21")).toMap();
    auto times=out->value(QStringLiteral("_unattributed_21_at")).toMap();
    auto sequences=out->value(QStringLiteral("_unattributed_21_sequence")).toMap();
    packets.insert(key,QString::fromLatin1(reply.toHex().toUpper()));
    times.insert(key,QDateTime::currentMSecsSinceEpoch());
    notePacketReceipt(out);
    sequences.insert(key,out->value(QStringLiteral("_receipt_sequence")));
    out->insert(QStringLiteral("_unattributed_21"),packets);
    out->insert(QStringLiteral("_unattributed_21_at"),times);
    out->insert(QStringLiteral("_unattributed_21_sequence"),sequences);
    return true;
}
// A validated response already in the receive buffer is not a timeout.
// A deadline limits additional I/O; cancellation or a failed transport
// still prevents continuing the session even when a final reply exists.
enum class ReplyStatus { Timeout, Positive, Negative, StoppedPositive, StoppedNegative };
// T07-A/G: C8 exposes a shared, potentially historical result byte.
// A cleared bit is not proof of a completed test; unknown bits stay raw.
// DDBR4406.SS ANARESULTS/ECUFAULT exact branches (NTB 8/9/10/11/12/13).
// The constructor labels the returned byte; it does not timestamp the bits.
inline QString testBookSelfTestResult(int raw){
    switch(raw){case 0:return QStringLiteral("TESTPASSED");case 1:return QStringLiteral("ROMFAULT");
    case 4:return QStringLiteral("ADCFAULT");case 5:return QStringLiteral("BOTHFAULTS");
    default:return QStringLiteral("DISPFAULT");}
}
inline bool appendEcuSelfTest2JReply(const QByteArray &reply,QVariantMap *report){
    if(!report||reply.size()!=3||byte(reply,0)!=0x73||byte(reply,1)!=0xc8)return false;
    const int raw=byte(reply,2);
    report->insert(QStringLiteral("ecu_self_test_raw"),raw);
    report->insert(QStringLiteral("ecu_self_test_testbook_result"),testBookSelfTestResult(raw));
    report->insert(QStringLiteral("ecu_self_test_rom_failure_flag"),bool(raw&0x01));
    report->insert(QStringLiteral("ecu_self_test_analog_failure_flag"),bool(raw&0x04));
    report->insert(QStringLiteral("ecu_self_test_unknown_bits"),raw&0xfa);
    return true;
}
template<class Exchange,class Stop>
inline QVariantMap readEcuSelfTest2JResult(Exchange exchange,Stop stop){
    QVariantMap report;
    const auto state=[&](const char *name){report.insert(QStringLiteral("ecu_self_test_read_state"),QString::fromLatin1(name));};
    if(stop()){state("interrupted");return report;}
    QByteArray reply;
    const auto status=exchange(QByteArray::fromHex("33c8"),QByteArray::fromHex("73c8"),400,&reply);
    if(stop()||status==ReplyStatus::StoppedPositive||status==ReplyStatus::StoppedNegative){
        state("interrupted");return report;
    }
    if(status==ReplyStatus::Negative){
        if(reply.size()==3&&byte(reply,0)==0x7f&&byte(reply,1)==0x33){
            report.insert(QStringLiteral("ecu_self_test_nrc"),byte(reply,2));
            state("refused");
        }else state("malformed");
        return report;
    }
    if(status!=ReplyStatus::Positive){state("no_response");return report;}
    if(!appendEcuSelfTest2JReply(reply,&report)){state("malformed");return report;}
    state("received"); // receipt, not execution or completion of any test
    return report;
}
// TestBook DAVP0050: 33 C1 returns an opaque byte and a BE word.
// Nine ROMs (T01-B/C) establish the five-byte positive payload.
// The constructor supplies a stored result, not proof of electrical action.
inline bool appendTestBookCoilResult(const QByteArray &reply,QVariantMap *report){
    if(!report||reply.size()!=5||byte(reply,0)!=0x73||byte(reply,1)!=0xc1)return false;
    const unsigned word=(unsigned(byte(reply,3))<<8)|unsigned(byte(reply,4));
    // DAVP0050 doubles AX and sign-extends the resulting 16-bit word.
    // Reproduce that arithmetic without implementation-defined signed casts.
    const unsigned doubled=(word*2u)&0xffffu;
    report->insert(QStringLiteral("opaque_result_byte"),int(byte(reply,2)));
    report->insert(QStringLiteral("charge_raw_signed"),word>=0x8000u?int(word)-65536:int(word));
    report->insert(QStringLiteral("charge_testbook_us"),doubled>=0x8000u?int(doubled)-65536:int(doubled));
    report->insert(QStringLiteral("result_age_known"),false);
    return true;
}
template<class Exchange,class Stop>
inline QVariantMap readTestBookCoilResult(Exchange exchange,Stop stop){
    QVariantMap report;
    const auto state=[&](const char *name){report.insert(QStringLiteral("read_state"),QString::fromLatin1(name));};
    if(stop()){state("interrupted");return report;}
    QByteArray reply;
    const auto status=exchange(QByteArray::fromHex("33c1"),QByteArray::fromHex("73c1"),400,&reply);
    report.insert(QStringLiteral("response_hex"),QString::fromLatin1(reply.toHex(' ').toUpper()));
    if(stop()||status==ReplyStatus::StoppedPositive||status==ReplyStatus::StoppedNegative){
        state("interrupted");return report;
    }
    if(status==ReplyStatus::Negative){
        if(reply.size()==3&&byte(reply,0)==0x7f&&byte(reply,1)==0x33){
            report.insert(QStringLiteral("nrc"),int(byte(reply,2)));state("refused");
        }else state("malformed");
        return report;
    }
    if(status!=ReplyStatus::Positive){state("no_response");return report;}
    if(!appendTestBookCoilResult(reply,&report)){state("malformed");return report;}
    state("received");
    return report;
}
// T08-I: one explicit diagnostic signal observation. The start only
// requests the ECU's signal test; never changes the immobiliser configuration.
// The ECU's reported outcome is separate from the security configuration.
inline bool immobiliserSignalResult(const QByteArray &reply,int *value){
    if(!value||reply.size()!=3||byte(reply,0)!=0x73||byte(reply,1)!=0xc0)return false;
    *value=byte(reply,2);
    return true;
}
// A point-in-time check of restored factory protection, based only on
// fresh diagnostic observations. It never writes security configuration
// and cannot establish persistence across a power cycle.
inline bool immobiliserProtectionObserved(const QVariantMap &report){
    return !report.value(QStringLiteral("interrupted")).toBool()&&
           !report.value(QStringLiteral("recovery_required")).toBool()&&
           report.value(QStringLiteral("security_status"),-1).toInt()==2&&
           report.value(QStringLiteral("security_status_raw"),-1).toInt()==2&&
           report.contains(QStringLiteral("ignition_on"))&&
           !report.value(QStringLiteral("ignition_on")).toBool()&&
           report.value(QStringLiteral("signal_test_acknowledged")).toBool()&&
           report.value(QStringLiteral("signal_test_state")).toString()==QStringLiteral("completed")&&
           report.value(QStringLiteral("signal_test_result"),-1).toInt()==3&&
           report.value(QStringLiteral("signal_test_result_raw"),-1).toInt()==3;
}
// A diagnostic request that may have left the host without any terminal
// reply cannot safely be repeated within the same serial context.
inline bool immobiliserObservationUnresolved(ReplyStatus status,bool mayHaveSent){
    return mayHaveSent&&status==ReplyStatus::Timeout;
}
// Preserve partial evidence in the journal, but never treat it as a valid
// observation once cancellation or a lost transport has been detected.
inline bool immobiliserObservationInterrupted(ReplyStatus status,bool mayHaveSent,bool stopped){
    return stopped||status==ReplyStatus::StoppedPositive||status==ReplyStatus::StoppedNegative||
           immobiliserObservationUnresolved(status,mayHaveSent);
}
inline constexpr int immobiliserSignalWindowMs(){return 5000;}
inline constexpr int immobiliserSignalGapMs(){return 50;} // host pacing, not a firmware constraint
template<class Exchange,class Elapsed,class Pause,class Stop>
inline void runImmobiliserSignalTest(Exchange exchange,Elapsed elapsed,Pause pause,Stop stop,QVariantMap *report,
                                    bool association=false)
{
    if(!report)return;
    const auto state=[&](const char *name){report->insert(QStringLiteral("signal_test_state"),QString::fromLatin1(name));};
    if(stop()){state("interrupted");return;}
    QByteArray reply;
    // EU2 Mapper LearnImmobiliserCode: starts normal EMS-code learning,
    // then reads the same C0 signal result. No supplied code, security
    // disable, EEPROM write service or alternate authentication is used.
    const auto startRequest=QByteArray::fromHex(association?"31d1":"31c0");
    const auto startPrefix=QByteArray::fromHex(association?"71d1":"71c0");
    const auto start=exchange(startRequest,startPrefix,400,&reply);
    if(stop()||start==ReplyStatus::StoppedPositive||start==ReplyStatus::StoppedNegative){state("interrupted");return;}
    if(start==ReplyStatus::Negative){
        state("start_refused");
        if(reply.size()>=3)report->insert(QStringLiteral("signal_test_last_nrc"),byte(reply,2));
        return;
    }
    if(start!=ReplyStatus::Positive){state("no_response");return;}
    if(reply!=startPrefix){state("malformed");return;}
    report->insert(QStringLiteral("signal_test_acknowledged"),true);
    const qint64 deadline=elapsed()+immobiliserSignalWindowMs();
    for(;;){
        if(stop()){state("interrupted");return;}
        // exchange() can spend up to 400 ms draining TX in addition to
        // its RX window. Reserve that time within the host deadline.
        const qint64 remaining=deadline-elapsed();
        if(remaining<=400+immobiliserSignalGapMs()){state("deadline");return;}
        if(!pause(immobiliserSignalGapMs())||stop()){state("interrupted");return;}
        const qint64 receiveBudget=deadline-elapsed()-400;
        if(receiveBudget<=0){state("deadline");return;}
        reply.clear();
        // Keep only the latest result attempt's raw byte/NRC. A previous
        // pending result must not be presented as a later malformed reply.
        report->remove(QStringLiteral("signal_test_result_raw"));
        report->remove(QStringLiteral("signal_test_last_nrc"));
        const auto result=exchange(QByteArray::fromHex("33c0"),QByteArray::fromHex("73c0"),
                                   int(qMin<qint64>(400,receiveBudget)),&reply);
        if(stop()||result==ReplyStatus::StoppedPositive||result==ReplyStatus::StoppedNegative){state("interrupted");return;}
        if(result==ReplyStatus::Negative){
            if(reply.size()>=3)report->insert(QStringLiteral("signal_test_last_nrc"),byte(reply,2));
            // The original result handler uses general reject while the
            // signal test is running. It is not proof of readiness or failure.
            if(reply==QByteArray::fromHex("7f3310")||
               (association&&reply.size()==3&&byte(reply,0)==0x7f&&byte(reply,1)==0x33&&byte(reply,2)==0x21))continue;
            state("result_refused");return;
        }
        // Never submit a new request after an unresolved timeout.
        if(result!=ReplyStatus::Positive){state("no_response");return;}
        int value=-1;
        if(!immobiliserSignalResult(reply,&value)){state("malformed");return;}
        report->insert(QStringLiteral("signal_test_result_raw"),value);
        if(value==7){report->insert(QStringLiteral("signal_test_pending_seen"),true);continue;}
        if(value>7){state("unknown_result");return;}
        report->insert(QStringLiteral("signal_test_result"),value);
        state("completed");return;
    }
}
inline bool mutationRefused(ReplyStatus status,const QByteArray &reply){
    return (status==ReplyStatus::Negative||status==ReplyStatus::StoppedNegative)&&
        reply.size()==3&&byte(reply,0)==0x7f&&byte(reply,1)==0x31&&byte(reply,2)!=0x78;
}
inline bool mutationUncertain(bool mayHaveSent,bool acknowledged,ReplyStatus status,const QByteArray &reply){
    return mayHaveSent&&!acknowledged&&!mutationRefused(status,reply);
}
inline bool mutationReadInterrupted(ReplyStatus status,bool mayHaveSent,bool stopped){
    return stopped||status==ReplyStatus::StoppedPositive||status==ReplyStatus::StoppedNegative||
        (status==ReplyStatus::Timeout&&mayHaveSent);
}
// Explicit maintenance actuator transactions (lots 127, 134–139).
// FD is a host-only request token; never transmit it to the ECU.
inline constexpr quint8 globalActuatorReleaseId(){return 0xfd;}
inline QByteArray ignitionInjectionTestRequest(quint8 id,int channel,int topology){
    if(topology!=4&&topology!=6)return {};
    const int limit=id==0xc1?topology/2:id==0xc2?topology:0;
    if(channel<1||channel>limit)return {};
    QByteArray request;request.append(char(0x31));request.append(char(id));request.append(char(channel));
    return request;
}
template<class Exchange,class Stop>
inline QVariantMap runIgnitionInjectionTest2J(quint8 id,int channel,int topology,Exchange exchange,Stop stop){
    QVariantMap report;
    const auto request=ignitionInjectionTestRequest(id,channel,topology);
    if(request.isEmpty()||stop())return report;
    report.insert(QStringLiteral("channel"),channel);
    report.insert(QStringLiteral("logical_topology"),topology);
    QByteArray reply;bool sent=false;
    const auto session=exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),400,&reply,&sent);
    const bool granted=session==ReplyStatus::Positive&&discreteSessionGranted(reply);
    report.insert(QStringLiteral("session_granted"),granted);
    if(!granted||stop()){if(session==ReplyStatus::Timeout&&sent)report.insert(QStringLiteral("recovery_required"),true);return report;}
    sent=false;reply.clear();
    const auto speed=exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),400,&reply,&sent);
    const bool stopped=speed==ReplyStatus::Positive&&discreteEngineStopped(reply);
    report.insert(QStringLiteral("engine_stopped"),stopped);
    if(!stopped||stop()){if(speed==ReplyStatus::Timeout&&sent)report.insert(QStringLiteral("recovery_required"),true);return report;}
    QByteArray positive;positive.append(char(0x71));positive.append(char(id));
    sent=false;reply.clear();
    // Communication budget only; it is NOT a physical pulse or cutoff timer.
    const auto status=exchange(request,positive,2000,&reply,&sent);
    const bool ack=(status==ReplyStatus::Positive||status==ReplyStatus::StoppedPositive)&&reply==positive;
    const bool refused=mutationRefused(status,reply);
    report.insert(QStringLiteral("start"),QVariantMap{{QStringLiteral("may_have_sent"),sent},
        {QStringLiteral("acknowledged"),ack},{QStringLiteral("refused"),refused},
        {QStringLiteral("response_hex"),QString::fromLatin1(reply.toHex(' ').toUpper())}});
    const bool interrupted=stop()||status==ReplyStatus::StoppedPositive||status==ReplyStatus::StoppedNegative;
    report.insert(QStringLiteral("interrupted"),interrupted);
    report.insert(QStringLiteral("recovery_required"),mutationUncertain(sent,ack,status,reply)||(interrupted&&sent&&!refused));
    // C1 returns from the routine before ACK. C2 merely requests a hardware
    // service; neither proves a physical spark or injection pulse.
    report.insert(QStringLiteral("routine_return_confirmed"),id==0xc1&&ack&&!interrupted);
    report.insert(QStringLiteral("electrical_confirmed"),false);
    return report;
}
template<class Exchange,class Stop>
inline QVariantMap requestGlobalActuatorRelease2J(Exchange exchange,Stop stop){
    QVariantMap report;
    if(stop())return report;
    QByteArray reply;bool sent=false;
    const auto status=exchange(QByteArray::fromHex("20"),QByteArray::fromHex("60"),1000,&reply,&sent);
    const bool ack=(status==ReplyStatus::Positive||status==ReplyStatus::StoppedPositive)&&reply==QByteArray::fromHex("60");
    const bool refused=(status==ReplyStatus::Negative||status==ReplyStatus::StoppedNegative)&&
        reply.size()==3&&byte(reply,0)==0x7f&&byte(reply,1)==0x20&&byte(reply,2)!=0x78;
    report.insert(QStringLiteral("start"),QVariantMap{{QStringLiteral("may_have_sent"),sent},
        {QStringLiteral("acknowledged"),ack},{QStringLiteral("refused"),refused},
        {QStringLiteral("response_hex"),QString::fromLatin1(reply.toHex(' ').toUpper())}});
    report.insert(QStringLiteral("session_closure_required"),sent&&!refused);
    report.insert(QStringLiteral("recovery_required"),sent&&!refused&&!ack);
    report.insert(QStringLiteral("interrupted"),stop()||status==ReplyStatus::StoppedPositive||status==ReplyStatus::StoppedNegative);
    report.insert(QStringLiteral("electrical_confirmed"),false);
    return report;
}
// Settings: 31 C5/C6 set signed 16-bit learned ignition/RPM offsets;
// 31 DB sets fuel adaptation on supporting ECUs. No firmware whitelist.
// DB changes every bank on dual-bank firmware, so it cannot implement the
// existing single-bank adjustment button without a different user action.
enum class LearnedSettingOutcome {
    NotSent, BeforeUnavailable, MultiBank, Limit, Refused, Uncertain,
    ReadbackUnconfirmed, Confirmed, ResetReadbackUnconfirmed, ResetAdaptationsConfirmed,
    SaveRequested, ResetCorrectionsConfirmed, ResetCorrectionsIncomplete
};
enum class LearnedSettingsOperation { Step, Save, ResetCorrections, GuidedIdleTarget };
inline bool guidedIdleTargetValid(int target,bool automaticGearbox){
    return target>=0&&target<=(automaticGearbox?50:200)&&target%25==0;
}
struct LearnedSettingResult {
    LearnedSettingOutcome outcome=LearnedSettingOutcome::NotSent;
    QByteArray before,after,ack;
    int target=0;
    bool recoveryRequired=false;
};
inline bool fullLearnedSettings(const QByteArray &p){
    return (p.size()==8||p.size()==10)&&p.startsWith(QByteArray::fromHex("613a"));
}
inline int learnedSettingOffset(quint8 id){
    return id==0xc5?2:id==0xc6?4:id==0xdb?6:-1;
}
inline QByteArray learnedSettingStepRequest(quint8 id,int direction,const QByteArray &before,int *target,
                                          LearnedSettingOutcome *failure,bool guidedIdle=false){
    if(failure)*failure=LearnedSettingOutcome::NotSent;
    const int offset=learnedSettingOffset(id);
    if(offset<0||(guidedIdle?(id!=0xc6||!guidedIdleTargetValid(direction,false)):(direction!=1&&direction!=-1)))return {};
    if(!fullLearnedSettings(before)){
        if(failure)*failure=LearnedSettingOutcome::BeforeUnavailable;return {};
    }
    if(id==0xdb&&before.size()!=8){
        if(failure)*failure=LearnedSettingOutcome::MultiBank;return {};
    }
    const auto raw=u16(before,offset);
    const int current=raw<0x8000u?int(raw):int(raw)-65536;
    // DDBR5202 selects an absolute nonnegative offset, not a relative step.
    const int requested=guidedIdle?direction:current+direction;
    if(requested<-32768||requested>32767){
        if(failure)*failure=LearnedSettingOutcome::Limit;return {};
    }
    if(target)*target=requested;
    const quint16 encoded=quint16(requested&0xffff);
    QByteArray request;request.append(char(0x31));request.append(char(id));
    request.append(char(encoded>>8));request.append(char(encoded&255));
    return request;
}
inline bool learnedSettingMatches(quint8 id,int target,const QByteArray &before,const QByteArray &after){
    const int offset=learnedSettingOffset(id);
    return offset>=0&&fullLearnedSettings(before)&&fullLearnedSettings(after)&&
        before.size()==after.size()&&u16(after,offset)==quint16(target&0xffff);
}
// A single explicit read-write-read transaction. ACK is not success.
// No automatic retries, guessed calibration limits, RAM writes or session changes.
template<class Exchange,class Stop>
inline LearnedSettingResult adjustLearnedSetting2J(quint8 id,int direction,Exchange exchange,Stop stop,bool guidedIdle=false){
    using O=LearnedSettingOutcome;
    using S=ReplyStatus;
    LearnedSettingResult result;
    if(learnedSettingOffset(id)<0||(guidedIdle?(id!=0xc6||!guidedIdleTargetValid(direction,false)):(direction!=1&&direction!=-1))||stop())return result;
    const QByteArray read=QByteArray::fromHex("213a"),prefix=QByteArray::fromHex("613a");
    bool sent=false;
    const auto initial=exchange(read,prefix,400,&result.before,&sent);
    if(initial!=S::Positive||stop()){
        result.outcome=O::BeforeUnavailable;
        result.recoveryRequired=initial==S::Timeout&&sent;
        return result;
    }
    const auto request=learnedSettingStepRequest(id,direction,result.before,&result.target,&result.outcome,guidedIdle);
    if(request.isEmpty()||stop())return result;
    QByteArray expected;expected.append(char(0x71));expected.append(char(id));
    sent=false;
    const auto status=exchange(request,expected,1000,&result.ack,&sent);
    const bool acknowledged=(status==S::Positive||status==S::StoppedPositive)&&result.ack==expected;
    result.recoveryRequired=mutationUncertain(sent,acknowledged,status,result.ack);
    if(!acknowledged){
        result.outcome=mutationRefused(status,result.ack)?O::Refused:sent?O::Uncertain:O::NotSent;
        return result;
    }
    result.outcome=O::ReadbackUnconfirmed;
    if(status!=S::Positive||stop())return result;
    sent=false;
    const auto verify=exchange(read,prefix,400,&result.after,&sent);
    if(verify==S::Timeout&&sent)result.recoveryRequired=true;
    if(verify==S::Positive&&!stop()&&learnedSettingMatches(id,result.target,result.before,result.after))
        result.outcome=O::Confirmed;
    return result;
}

// C5 requests a nonvolatile page update even when writing its current value
// (T03-B: all nine examined handlers). A matching 61/3A is not EEPROM proof.
// ResetCorrections uses the individual setters, NOT C9 (which also resets
// history and other learned data). DB may reset both banks because this
// explicit operation targets every correction, not just bank 1.
template<class Exchange,class Stop>
inline LearnedSettingResult manageLearnedSettings2J(LearnedSettingsOperation operation,Exchange exchange,Stop stop){
    using O=LearnedSettingOutcome;
    using S=ReplyStatus;
    LearnedSettingResult result;
    if((operation!=LearnedSettingsOperation::Save&&operation!=LearnedSettingsOperation::ResetCorrections)||stop())return result;
    const bool reset=operation==LearnedSettingsOperation::ResetCorrections;
    const QByteArray read=QByteArray::fromHex("213a"),prefix=QByteArray::fromHex("613a");
    bool sent=false;
    const auto first=exchange(read,prefix,400,&result.before,&sent);
    if(first!=S::Positive||stop()||!fullLearnedSettings(result.before)){
        result.outcome=O::BeforeUnavailable;
        result.recoveryRequired=first==S::Timeout&&sent;
        return result;
    }
    result.after=result.before;
    bool submitted=false;
    const auto fail=[&](O outcome){
        result.outcome=reset&&submitted?O::ResetCorrectionsIncomplete:outcome;
        return result;
    };
    for(const quint8 id:{quint8(0xc5),quint8(0xc6),quint8(0xdb)}){
        if(!reset&&id!=0xc5)break;
        if(stop())return fail(O::NotSent);
        const int offset=learnedSettingOffset(id);
        const quint16 current=u16(result.after,offset);
        const bool secondBank=id==0xdb&&result.after.size()==10;
        if(reset&&current==0&&(!secondBank||u16(result.after,8)==0))continue;
        const quint16 target=reset?0:current;
        result.target=target<0x8000u?int(target):int(target)-65536;
        QByteArray request;request.append(char(0x31));request.append(char(id));
        request.append(char(target>>8));request.append(char(target&255));
        QByteArray expected;expected.append(char(0x71));expected.append(char(id));
        sent=false;result.ack.clear();
        const auto status=exchange(request,expected,1000,&result.ack,&sent);
        const bool acknowledged=(status==S::Positive||status==S::StoppedPositive)&&result.ack==expected;
        const bool refused=mutationRefused(status,result.ack);
        result.recoveryRequired=mutationUncertain(sent,acknowledged,status,result.ack);
        submitted|=acknowledged||(sent&&!refused);
        if(!acknowledged)return fail(refused?O::Refused:sent?O::Uncertain:O::NotSent);
        if(status!=S::Positive||stop())return fail(O::ReadbackUnconfirmed);
        QByteArray observed;
        sent=false;
        const auto verify=exchange(read,prefix,400,&observed,&sent);
        if(verify==S::Timeout&&sent)result.recoveryRequired=true;
        if(verify!=S::Positive||stop()||!fullLearnedSettings(observed)||
           observed.size()!=result.before.size())return fail(O::ReadbackUnconfirmed);
        result.after=observed;
        if(u16(observed,offset)!=target||(secondBank&&u16(observed,8)!=target))
            return fail(O::ReadbackUnconfirmed);
        if(!reset){
            result.outcome=observed==result.before?O::SaveRequested:O::ReadbackUnconfirmed;
            return result;
        }
    }
    result.outcome=learnedAdaptationsAtDefaults(result.after)?O::ResetCorrectionsConfirmed:O::ResetCorrectionsIncomplete;
    return result;
}

// T07: explicitly requested ROM checksum only. Analog/RAM startup
// checks are independent. Never retry a start with an ambiguous receipt.
template<class Exchange,class Stop>
inline QVariantMap runEcuRomChecksum2J(bool confirmed,Exchange exchange,Stop stop){
    QVariantMap report;
    const auto state=[&](const char *name){report.insert(QStringLiteral("ecu_self_test_start_state"),QString::fromLatin1(name));};
    if(!confirmed){state("not_confirmed");return report;}
    if(stop()){state("interrupted");return report;}
    QByteArray reply;
    bool sent=false;
    const auto speed=exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),400,&reply,&sent);
    if(stop()||speed==ReplyStatus::StoppedPositive||speed==ReplyStatus::StoppedNegative){
        state("interrupted");return report;
    }
    if(speed!=ReplyStatus::Positive||!discreteEngineStopped(reply)){
        state("engine_stop_not_confirmed");return report;
    }
    if(stop()){state("interrupted");return report;}
    reply.clear();sent=false;
    const auto start=exchange(QByteArray::fromHex("31c8"),QByteArray::fromHex("71c8"),1000,&reply,&sent);
    const bool ack=(start==ReplyStatus::Positive||start==ReplyStatus::StoppedPositive)&&
        reply==QByteArray::fromHex("71c8");
    report.insert(QStringLiteral("ecu_self_test_start_response_hex"),QString::fromLatin1(reply.toHex()));
    report.insert(QStringLiteral("ecu_self_test_start_may_have_sent"),sent);
    report.insert(QStringLiteral("ecu_self_test_start_acknowledged"),ack);
    report.insert(QStringLiteral("ecu_self_test_start_uncertain"),mutationUncertain(sent,ack,start,reply));
    if(stop()||start==ReplyStatus::StoppedPositive||start==ReplyStatus::StoppedNegative){
        state("interrupted");return report;
    }
    if(mutationRefused(start,reply)){
        report.insert(QStringLiteral("ecu_self_test_start_nrc"),byte(reply,2));
        state("refused");return report;
    }
    if(!ack){state("not_acknowledged");return report;}
    state("acknowledged");
    const auto result=readEcuSelfTest2JResult(
        [&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *response){
            return exchange(request,positive,timeout,response,nullptr);
        },stop);
    for(auto it=result.cbegin();it!=result.cend();++it)report.insert(it.key(),it.value());
    // An acknowledgement and a received zero are NOT a pass/freshness proof.
    return report;
}
// An explicit request may wait for the already submitted RAM read, but
// the wait never releases its address or submits another request.
inline bool explicitRamWaitAllowed(bool unresolved,qint64 txQueued,bool stopped,bool recoveryRequired,int remaining){
    return unresolved&&txQueued==0&&!stopped&&!recoveryRequired&&remaining>0;
}
inline bool mutationPreflightReady(bool contextResolved,qint64 rxQueued,qint64 txQueued,bool stopped,bool recoveryRequired){
    return contextResolved&&rxQueued==0&&txQueued==0&&!stopped&&!recoveryRequired;
}
inline ReplyStatus validatedReplyStatus(bool positive,bool cancelled,bool transportFailed){
    if(cancelled||transportFailed)
        return positive?ReplyStatus::StoppedPositive:ReplyStatus::StoppedNegative;
    return positive?ReplyStatus::Positive:ReplyStatus::Negative;
}
// A positive wait is needed only if no bytes are already buffered.
inline int receiveWaitMs(qint64 bufferedBytes,int remaining){
    return bufferedBytes>0||remaining<=0?0:qMin(60,remaining);
}
// QSerialPort::waitForBytesWritten signals progress, not an empty
// output queue. Use one bounded deadline for the entire queued frame.
template<class Pending,class Wait,class Clock,class Stop>
inline bool drainQueuedWrite(int budget,Pending pending,Wait wait,Clock elapsed,Stop stop){
    while(pending()>0){
        if(stop())return false;
        const qint64 remaining=qint64(budget)-elapsed();
        if(remaining<=0)return false;
        if(!wait(int(remaining)))return false;
    }
    return !stop();
}
// A read timeout is not a port I/O failure. Only hard errors reported
// by the serial API terminate passive acquisition immediately.
inline bool passiveSerialFatal(QSerialPort::SerialPortError error){
    return error==QSerialPort::ResourceError||error==QSerialPort::DeviceNotFoundError||
        error==QSerialPort::NotOpenError||error==QSerialPort::PermissionError||
        error==QSerialPort::ReadError||error==QSerialPort::WriteError;
}
inline bool passiveWriteConfirmed(qint64 expected,qint64 written,bool drained,qint64 queued){
    return expected>0&&written==expected&&drained&&queued==0;
}
struct PollCoverage {
    bool responded=false;
    void observe(bool positive,bool refused){responded=responded||positive||refused;}
    bool shouldRequest(int index,int scheduled) const{return index<scheduled||!responded;}
};
// Read-only service 21: existing blocks plus the twelve IDs evidenced
// by the nine archived diagnostic tables (report 36). The ECU decides
// permissions; a negative reply is not a permanent blacklist.
inline QList<quint8> pollPlan(int &primaryPosition,int &extraPosition){
    // Fast physical quantities first: grouped MAP/throttle/RPM, calculated
    // injection, lambda (also an alternate RPM source). Temperatures and
    // faults need not be requested at the engine-speed cadence.
    static const quint8 primary[]={0x00,0x19,0x0B,0x0F,0x10,0x12,0x13};
    static const quint8 extra[]={0x01,0x03,0x07,0x08,0x09,0x02,0x05,0x0D,0x11,0x21,0x25,0x3A,
        0x04,0x0E,0x14,0x15,0x16,0x17,0x18,0x20,0x24,0x32,0x33,0x35};
    constexpr int np=sizeof(primary)/sizeof(primary[0]),ne=sizeof(extra)/sizeof(extra[0]);
    QList<quint8> ids={0x06,0x0C,0x0A};
    for(int i=0;i<2;++i){
        ids.append(primary[primaryPosition]);
        primaryPosition=(primaryPosition+1)%np;
    }
    for(int i=0;i<2;++i){
        ids.append(extra[extraPosition]);
        extraPosition=(extraPosition+1)%ne;
    }
    for(quint8 id:primary)if(!ids.contains(id))ids.append(id);
    for(quint8 id:extra)if(!ids.contains(id))ids.append(id);
    return ids;
}
inline constexpr int scheduledPollCount(){return 7;}
// All eleven overview gauges and both state lamps are supplied by these
// ten ordinary blocks. 06 groups MAP, throttle and RPM; 00 groups the
// temperatures. The complete plan remains discoverable on every ECU.
inline constexpr int overviewScheduledPollCount(){return 11;}
inline QList<quint8> overviewPollPlan(int &position){
    const QList<quint8> core={0x06,0x19,0x00,0x0A,0x0B,0x0C,0x10,0x12,0x0F,0x13};
    int primary=0,extra=0;
    const auto full=pollPlan(primary,extra);
    QList<quint8> complement;
    for(quint8 id:full)if(!core.contains(id))complement.append(id);
    QList<quint8> result=core;
    // Keep an ordinary background slot for all other established IDs.
    // No blacklist; a rejected block is retried in later rotations.
    result.append(complement.at(position%complement.size()));
    position=(position+1)%complement.size();
    for(quint8 id:complement)if(!result.contains(id))result.append(id);
    return result;
}
inline bool overviewFieldReceivedThisCycle(const QVariantMap &values,const char *name,qulonglong before){
    const QString key=QString::fromLatin1(name);
    return values.contains(key)&&MemsStructuredSample::fieldLastAttemptAccepted(values,key)&&
        MemsStructuredSample::fieldReceiptSequence(values,key)>before;
}
// Automatic session reinitialization is not an ordinary read. Do not
// interrupt a working ordinary diagnostic link for a missing supplementary
// RAM response while the engine is running or its speed is unknown.
inline bool ramRecoveryEngineStopped(const QVariantMap &values,qulonglong before,qint64 now){
    const QString key=QStringLiteral("rpm");
    if(!values.value(QStringLiteral("_measurement_available")).toMap().value(key).toBool()||
       !overviewFieldReceivedThisCycle(values,"rpm",before)||
       !MemsStructuredSample::fieldFresh(values,key,now))return false;
    bool ok=false;
    const double rpm=values.value(key).toDouble(&ok);
    return ok&&rpm==0.0;
}
// Only a real unresolved recovery candidate can require an RPM check
// outside the normal page plan. Use the existing 3 s freshness horizon
// as a minimum interval for this exceptional, read-only check.
inline bool ramRecoveryProbeRequired(bool candidate,bool permitted,bool rpmAttempted,bool currentRpm,
                                     qint64 elapsedSinceProbe){
    return candidate&&permitted&&!rpmAttempted&&!currentRpm&&
        (elapsedSinceProbe<0||elapsedSinceProbe>=3000);
}
inline bool overviewFallbackNeeded(quint8 id,const QVariantMap &values,qulonglong before){
    // Use individual blocks if the grouped response did not actually
    // supply the required field this cycle. No length or firmware
    // assumption. In particular 0A may already have supplied RPM.
    switch(id){
    case 0x01:return !overviewFieldReceivedThisCycle(values,"coolant_c",before);
    case 0x03:return !overviewFieldReceivedThisCycle(values,"intake_c",before);
    case 0x07:return !overviewFieldReceivedThisCycle(values,"map_kpa",before);
    case 0x08:return !overviewFieldReceivedThisCycle(values,"throttle_deg",before);
    case 0x09:return !overviewFieldReceivedThisCycle(values,"rpm",before);
    default:return false;
    }
}
// Single selection rule shared by the serial loop and its source tests.
// A scheduled block supplies its own raw evidence; a fallback outside that
// rotation is justified only by a missing current-cycle gauge field or by
// the need to establish communication. Each ID occurs once in the plan.
inline bool ordinaryPollRequired(const PollCoverage &coverage,int index,int scheduled,
                                 bool overview,quint8 id,const QVariantMap &values,qulonglong before,
                                 bool temperatureGroupScheduled=false){
    if(coverage.shouldRequest(index,scheduled))return true;
    // Both page policies require actual fast fields each cycle. Only
    // demand a temperature fallback in full-page mode when its grouped
    // request was scheduled. Preserve individual IDs in periodic rotation
    // for distinct packet evidence and variant discovery.
    const bool fastFallback=id==0x07||id==0x08||id==0x09;
    const bool temperatureFallback=id==0x01||id==0x03;
    return (overview||fastFallback||(temperatureGroupScheduled&&temperatureFallback))&&
        overviewFallbackNeeded(id,values,before);
}
// Page-specific polling is a separate plan, not a filter on an already
// advanced complete rotation. No background scan of unrelated block IDs.
struct ScopedPollPlan {QList<quint8> ids;int scheduled=0;};
inline ScopedPollPlan scopedPollPlan(int scope,unsigned cycle,bool needIdentity,bool needFeatures=true){
    using namespace Mems2JAcquisition;
    ScopedPollPlan p;
    QList<quint8> slow;
    switch(scope){
    case Overview:p.ids={0x06,0x0C,0x0A,0x0B};slow={0x00,0x10,0x12,0x0F,0x13,0x19};break;
    case Injection:p.ids={0x0C};break;
    case WorkshopPowerdownRead:
        p.ids.append(0x15);break;
    case WorkshopSwitch:
        p.ids.append(0x0F);if(cycle%8==0)p.ids.append(0x19);break;
    case WorkshopBattery:
        p.ids.append(0x10);if(cycle%8==0)p.ids.append(0x19);break;
    case WorkshopLambda:
        p.ids={0x00,0x09,0x0A,0x13};if(cycle%8==0)p.ids.append(0x19);break;
    case WorkshopMap:
        p.ids={0x19,0x09,0x07};break;
    case WorkshopThrottle:
        p.ids={0x19,0x09,0x08};break;
    case WorkshopWarmup:
        if(cycle%8==0)p.ids.append(0x19);
        p.ids.append(0x14);p.ids.append(0x09);p.ids.append(0x01);p.ids.append(0x02);break;
    case WorkshopCrank:
        if(cycle%4==0)p.ids.append(0x19);
        p.ids.append(0x14);p.ids.append(0x09);p.ids.append(0x11);break;
    case Workshop:{
        // Keep the entire ordinary diagnostic coverage, but put the
        // starting observation in one consecutive read group at the end.
        static const quint8 rotating[]={0x00,0x10,0x12,0x0F,0x13,0x19,
            0x01,0x03,0x07,0x08,0x02,0x05,0x0D,0x21,0x25,0x3A,
            0x04,0x0E,0x15,0x16,0x17,0x18,0x20,0x24,0x32,0x33,0x35};
        constexpr unsigned n=sizeof(rotating)/sizeof(rotating[0]);
        for(unsigned i=0;i<3;++i)p.ids.append(rotating[(cycle*3+i)%n]);
        // Global fault notifications and the guided tests retain their
        // normal sources; no parallel serial request or new command.
        for(quint8 id:{quint8(0x19),quint8(0x06),quint8(0x0A),quint8(0x0B),quint8(0x0C),
                       quint8(0x14),quint8(0x09),quint8(0x11)})
            if(!p.ids.contains(id))p.ids.append(id);
        break;
    }
    case Settings:p.ids={0x06,0x0A,0x21,0x12};slow={0x3A,0x0F,0x13,0x19};break;
    case Errors:p.ids={0x19,0x11,0x0F,0x13};break;
    case Actuators:p.ids={0x06,0x12};slow={0x00,0x19};break;
    // Guided 2J connection test displays RPM, MAP, battery and DTC.
    case ConnectionTest:p.ids={0x06,0x10,0x19};break;
    // File playback has no live measurement demand. Keep only the
    // established connection/RPM check and global fault notifications.
    case AnalysisFile:
    case PassivePage:p.ids={0x09,0x19};break;
    default:return p;
    }
    if(!slow.isEmpty()){
        const unsigned n=unsigned(slow.size());
        for(unsigned i=0;i<2&&i<n;++i)p.ids.append(slow.at((cycle*2+i)%n));
    }
    // Preserve global new-fault notifications on Injection at reduced
    // frequency; identification is requested only while evidence is missing.
    if(scope==Injection&&cycle%4==0)p.ids.append(0x19);
    if(scope!=Workshop&&scope!=WorkshopCrank&&scope!=WorkshopSwitch&&scope!=WorkshopBattery&&scope!=WorkshopLambda&&scope!=WorkshopMap&&scope!=WorkshopThrottle&&scope!=WorkshopWarmup&&scope!=WorkshopPowerdownRead&&needIdentity&&cycle%4==0){
        static const quint8 identities[]={0x0e,0x32,0x33};
        p.ids.append(identities[(cycle/4)%3]);
    }
    // Static capabilities: one initial read, sparse retries only while unavailable.
    if(scope==Overview&&needFeatures&&cycle%12==0)p.ids.insert(1,0x20);
    p.scheduled=p.ids.size();
    if(scope==Overview||scope==Settings||scope==Actuators){
        for(quint8 id:{quint8(0x07),quint8(0x08),quint8(0x09)})
            if((scope==Overview||id==0x09)&&!p.ids.contains(id))p.ids.append(id);
    }
    if(scope==ConnectionTest){p.ids.append(0x07);p.ids.append(0x09);}
    if((scope==Overview||scope==Actuators)&&p.ids.contains(0x00)){
        if(!p.ids.contains(0x01))p.ids.append(0x01);
        if(scope==Overview&&!p.ids.contains(0x03))p.ids.append(0x03);
    }
    return p;
}
// Keep each page's existing rotation across navigation and recording.
// A new connection, not a tab change, resets the ordinary cursor.
class ScopedPollCursor {
public:
    unsigned next(int scope){return m_cycles[scope]++;}
    void reset(){m_cycles.clear();}
private:
    QHash<int,unsigned> m_cycles;
};
// 12 cycles cover the existing 2/4/6 slow rotations and all three
// identity slots. Include optional fallbacks, not only scheduled IDs.
inline QSet<quint8> scopedOrdinarySources(int scope){
    QSet<quint8> ids;
    for(unsigned cycle=0;cycle<12;++cycle)
        for(quint8 id:scopedPollPlan(scope,cycle,true).ids)ids.insert(id);
    return ids;
}
// Do not claim a cached ordinary measurement is still live after moving
// to a page that no longer reads its actual source. The raw packet,
// timestamp, value and sequence remain historical evidence. Do not age
// fields whose source is still scheduled, or touch RAM and DTC metadata.
inline void retireUnpolledOrdinaryOnScopeChange(QVariantMap *values,int scope){
    if(!values||scope==Mems2JAcquisition::Full)return;
    const auto ids=scopedOrdinarySources(scope);
    if(ids.isEmpty())return;
    const auto sources=values->value(QStringLiteral("_measurement_sources")).toMap();
    const auto ram=values->value(QStringLiteral("_ram_field_addresses")).toMap();
    auto available=values->value(QStringLiteral("_measurement_available")).toMap();
    bool changed=false;
    for(auto it=sources.cbegin();it!=sources.cend();++it){
        bool ok=false;const unsigned id=it.value().toUInt(&ok);
        if(ok&&id<=255u&&!ids.contains(quint8(id))&&!ram.contains(it.key())&&
           available.value(it.key()).toBool()){
            available.insert(it.key(),false);changed=true;
        }
    }
    if(changed)values->insert(QStringLiteral("_measurement_available"),available);
}
inline bool scopedOrdinaryRequired(const ScopedPollPlan &p,int index,const QVariantMap &values,qulonglong before){
    return index<p.scheduled||overviewFallbackNeeded(p.ids.at(index),values,before);
}
// A scoped page may select a block that a particular ECU ignores.
// Probe an actual previously responsive ID, then the existing RPM/DTC
// monitoring IDs only if the entire page plan has produced no terminal
// response. Never duplicate a request or expand a responsive cycle.
inline QList<quint8> scopedCycleIds(const ScopedPollPlan &plan,int lastResponsive){
    auto ids=plan.ids;
    if(lastResponsive>=0&&lastResponsive<=255&&!ids.contains(quint8(lastResponsive)))
        ids.append(quint8(lastResponsive));
    for(quint8 id:{quint8(0x09),quint8(0x19)})if(!ids.contains(id))ids.append(id);
    return ids;
}
inline bool scopedCycleRequired(const ScopedPollPlan &plan,int index,const PollCoverage &coverage,
                                const QVariantMap &values,qulonglong before){
    return index<plan.ids.size()?scopedOrdinaryRequired(plan,index,values,before):!coverage.responded;
}
inline bool ramFieldNeededByScope(const QString &key,int scope){
    using namespace Mems2JAcquisition;
    switch(scope){
    case Full:
    case Workshop:return true;
    case Overview:return key==QStringLiteral("map_backup_active")||key==QStringLiteral("intake_air_backup_active");
    case Injection:return key.startsWith(QStringLiteral("injection_"));
    case Settings:return (key.startsWith(QStringLiteral("ignition_"))&&key.endsWith(QStringLiteral("_deg")))||
        key==QStringLiteral("idle_learned_base_steps");
    case Actuators:return MemsStructuredSample::idleMonitoring2JField(key);
    case Errors:return MemsStructuredSample::complementaryLambda2JField(key)||
        MemsStructuredSample::complementaryBackup2JField(key)||
        MemsStructuredSample::complementaryCommunication2JField(key)||
        MemsStructuredSample::complementaryStorage2JField(key)||
        MemsStructuredSample::complementaryEngine2JField(key)||
        MemsStructuredSample::ecuSelfTest2JRamField(key);
    default:return false;
    }
}
inline bool ramWindowNeededByScope(const Ram2JRead &read,int scope){
    if(scope==Mems2JAcquisition::Full)return true;
    for(const auto &field:read.fields)if(ramFieldNeededByScope(field.key,scope))return true;
    return false;
}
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
// Use the original packet, not an independently supplied label list,
// to establish the state of a diagnostic report. Retain stale bytes for
// historical evidence but do not claim a current read from them.
struct FaultReportReceipt {
    bool current=false,complete=false;
    QStringList faults,unassigned;
    bool interpreted() const{return complete&&unassigned.isEmpty();}
};
inline FaultReportReceipt faultReportReceipt(const QVariantMap &values,qint64 now){
    FaultReportReceipt result;
    const auto packet=MemsStructuredSample::diagnosticPayload(values.value(QStringLiteral("faults_raw")));
    if(!isFaultPayload(packet)||MemsStructuredSample::receivedAt(values,QStringLiteral("faults_raw"))<=0)return result;
    result.faults=decodeFaults(packet);
    result.unassigned=unassignedFaultBits(packet);
    result.current=MemsStructuredSample::currentFaultRead(values,now);
    result.complete=result.current&&values.value(QStringLiteral("_faults_complete")).toBool()&&faultReadComplete(packet);
    return result;
}
inline bool workshopFreshFaultRead(const QVariantMap &values,qint64 now,qulonglong baseline,qint64 startedAt){
    if(values.value(QStringLiteral("_terminal_receipt")).toBool()||
       values.value(QStringLiteral("_faults_receipt_sequence")).toULongLong()<=baseline||
       MemsStructuredSample::receivedAt(values,QStringLiteral("faults_raw"))<startedAt)return false;
    const auto receipt=faultReportReceipt(values,now);
    return receipt.current&&receipt.complete;
}
// The nine 21/19 descriptors use 4,4,4,4,4,2,2,1,1 byte blocks.
// Seven XF3 and the ROM correlation in research report 39 identify the
// stored low/high analog masks and the final current/logged deduced masks.
// ADJMP002 sub_100E26 (100E38..100E5E) sets the same analog channel
// in the historical low/high masks and the current combined mask.
// Preserve a partial block as partial; absent bytes are not zero.
// This is supplementary evidence, never a firmware authorization list.
inline QVariantMap faultRegisterEvidence(const QByteArray &reply){
    QVariantMap registers;
    if(reply.size()<2||byte(reply,0)!=0x61||byte(reply,1)!=0x19)return registers;
    struct Register {const char *key;int offset,length;};
    const Register fields[]={
        {"analog_low_log",2,4},{"analog_high_log",6,4},
        {"analog_current",10,4},{"drive_detected",14,4},{"drive_log",18,4},
        {"sensor_detected",22,2},{"sensor_log",24,2},
        {"deduced_current",26,1},{"deduced_log",27,1}
    };
    for(const auto &field:fields){
        if(reply.size()<=field.offset)continue;
        const QByteArray bytes=reply.mid(field.offset,field.length);
        const bool complete=bytes.size()==field.length;
        QVariantMap entry{{QStringLiteral("offset"),field.offset},
            {QStringLiteral("expected_bytes"),field.length},
            {QStringLiteral("raw"),QString::fromLatin1(bytes.toHex().toUpper())},
            {QStringLiteral("complete"),complete}};
        if(complete){
            quint32 mask=0;
            for(int i=0;i<bytes.size();++i)mask=(mask<<8)|byte(bytes,i);
            entry.insert(QStringLiteral("mask"),QVariant::fromValue(mask));
        }
        registers.insert(QString::fromLatin1(field.key),entry);
    }
    return registers;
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
    out->insert(QStringLiteral("_faults_2j_registers"),faultRegisterEvidence(reply));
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
        if(out->contains(QStringLiteral("_faults_2j_registers")))
            prior.insert(QStringLiteral("registers_2j"),out->value(QStringLiteral("_faults_2j_registers")));
        out->insert(QStringLiteral("_previous_fault_read"),prior);
    }
    out->remove(key);times.remove(key);
    out->insert(QStringLiteral("_received_at"),times);
    out->remove(QStringLiteral("_faults_complete"));
    out->remove(QStringLiteral("_faults_last_complete"));
    out->remove(QStringLiteral("_faults_uninterpreted"));
    out->remove(QStringLiteral("_faults_2j_registers"));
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
// Service 23 does not echo the address. Keep exactly one outstanding
// request across polling cycles, including after a timeout. A late reply
// can resolve that request during an ordinary 21 exchange. Never assign
// it to a new address. Diagnostic 21 remains independent.
inline void invalidateRam2JFields(QVariantMap *values){
    auto available=values->value(QStringLiteral("_measurement_available")).toMap();
    const auto addresses=values->value(QStringLiteral("_ram_field_addresses")).toMap();
    for(auto it=addresses.cbegin();it!=addresses.cend();++it)available.insert(it.key(),false);
    values->insert(QStringLiteral("_measurement_available"),available);
}
class Ram2JTracker {
public:
    bool waiting() const{return m_waiting;}
    bool unresolved() const{return m_waiting&&m_unresolved;}
    // Only a proved session boundary or an actual terminal response can
    // release a request that may have been transmitted.
    void finishTimeout(bool mayHaveSent,QVariantMap *values){
        if(!m_waiting)return;
        // A sent request remains reserved after its deadline. Keep the
        // earlier terminal coverage until this request actually resolves
        // or the session closes. No progress is credited at timeout.
        // A proved unsent request still interrupts the partial sweep.
        if(!mayHaveSent){releaseUnsent();return;}
        m_unresolved=true;
        if(values)invalidateRam2JFields(values);
    }
    // A terminal reply followed by a different timeout in the same cycle
    // must not be mistaken for persistence of the previous lost request.
    qulonglong unresolvedGeneration() const{return unresolved()?m_requestGeneration:0;}
    bool recoveryNeeded(qulonglong originalGeneration,bool ordinaryResponded,
                        bool required,bool uncertainActuation) const{
        return originalGeneration!=0&&unresolvedGeneration()==originalGeneration&&
            ordinaryResponded&&required&&!uncertainActuation;
    }
    int nextPosition() const{return m_next;}
    // Scheduling hint only, never an old response or an outstanding address.
    QPair<QString,QByteArray> backgroundRecoveryResumeHint() const{
        if(!unresolved()||!m_backgroundRead||m_projectionInvalidated||m_identity.isEmpty()||
           m_identity!=m_requestedIdentity||m_plan.isEmpty())return {};
        return {m_identity,ram2JReadPayload(m_plan.at(m_next%m_plan.size()))};
    }
    bool resumeBackgroundAt(const QPair<QString,QByteArray> &hint){
        if(m_waiting||m_requestGeneration!=0||hint.first.isEmpty()||hint.first!=m_identity||hint.second.isEmpty())return false;
        for(int i=0;i<m_plan.size();++i)if(ram2JReadPayload(m_plan.at(i))==hint.second){
            m_next=i;return true;
        }
        return false;
    }
    // One consumable proof, never granted by an ordinary reply or by a
    // reconnect alone. Every window must terminate and at least one
    // must supply decoded data; an explicit refusal is not a lost reply.
    bool takeBackgroundRecoveryProgress(){
        const bool complete=m_backgroundSweepComplete;
        m_backgroundSweepComplete=false;
        return complete;
    }
    void reset(){m_waiting=false;m_unresolved=false;m_requestGeneration=0;m_projectionInvalidated=false;m_next=0;m_identity.clear();m_requestedIdentity.clear();m_plan.clear();m_read=Ram2JRead{};m_backgroundRead=false;clearBackgroundCoverage();m_backgroundSweepComplete=false;}
    void learnedDataResetAcknowledged(QVariantMap *values){
        invalidateRam2JFields(values);
        if(m_waiting)m_projectionInvalidated=true;
    }
    void faultClearAcknowledged(QVariantMap *values){
        auto available=values->value(QStringLiteral("_measurement_available")).toMap();
        for(auto it=available.begin();it!=available.end();++it)
            if(MemsStructuredSample::complementaryDiagnostic2JField(it.key()))it.value()=false;
        values->insert(QStringLiteral("_measurement_available"),available);
        if(m_waiting)for(const auto &field:m_read.fields)
            if(MemsStructuredSample::complementaryDiagnostic2JField(field.key))m_projectionInvalidated=true;
    }
    void synchronize(const QString &identity,QVariantMap *values){
        if(identity==m_identity)return;
        // A pending reply has no echoed address. If ROM evidence changed
        // even temporarily, retain its bytes but never revive its projection.
        if(m_waiting)m_projectionInvalidated=true;
        invalidateRam2JFields(values);
        m_identity=identity;
        // The documented plan is immutable for a given ROM identity.
        // Rebuild only on a real identity transition, not on every poll.
        m_plan=documentedRam2JReads(identity);
        m_next=0;
        clearBackgroundCoverage();
        m_backgroundSweepComplete=false;
    }
    QByteArray begin(const QString &identity,QVariantMap *values,int scope=Mems2JAcquisition::Full){
        if(!values)return {};
        synchronize(identity,values);
        if(m_waiting||m_plan.isEmpty())return {};
        for(int i=0;i<m_plan.size();++i){
            const int pos=(m_next+i)%m_plan.size();
            if(!ramWindowNeededByScope(m_plan.at(pos),scope))continue;
            const auto request=startRead(m_plan.at(pos),identity,values);
            if(!request.isEmpty())m_next=(pos+1)%m_plan.size();
            return request;
        }
        return {};
    }
    // Page/recording policy affects only the automatic RAM rotation.
    // Pausing must neither advance the cursor nor discard an outstanding 23.
    QByteArray beginBackground(const QString &identity,QVariantMap *values,bool required,int scope=Mems2JAcquisition::Full){
        if(!required||m_waiting)return {};
        if(scope!=m_backgroundScope){
            clearBackgroundCoverage();
            m_backgroundSweepComplete=false;
            m_backgroundScope=scope;
        }
        const auto request=begin(identity,values,scope);
        if(!request.isEmpty())m_backgroundRead=true;
        return request;
    }
    void finishBackgroundCycle(QVariantMap *values,bool required,int scope=Mems2JAcquisition::Full){
        // Keep received bytes/timestamps for historical evidence, but do
        // not present the deliberately unpolled RAM cache as a live sample.
        // A late terminal response may resolve its original context during
        // an ordinary exchange; no reset or address reassignment occurs.
        if(!values)return;
        if(!required){
            if(!values->value(QStringLiteral("_ram_field_addresses")).toMap().isEmpty())invalidateRam2JFields(values);
        }else if(scope!=Mems2JAcquisition::Full){
            auto available=values->value(QStringLiteral("_measurement_available")).toMap();
            const auto addresses=values->value(QStringLiteral("_ram_field_addresses")).toMap();
            for(auto it=addresses.cbegin();it!=addresses.cend();++it)
                if(!ramFieldNeededByScope(it.key(),scope))available.insert(it.key(),false);
            values->insert(QStringLiteral("_measurement_available"),available);
        }
    }
    // On-demand readback shares the exact same outstanding-request context.
    // It does not insert a second 8-byte window into ordinary rotation.
    QByteArray beginDiscreteOutputRead(const QString &identity,QVariantMap *values){
        if(!values)return {};
        synchronize(identity,values);
        if(m_waiting)return {};
        return startRead(documentedDiscreteOutputRead(identity),identity,values);
    }
    QByteArray beginIacControlRead(const QString &identity,QVariantMap *values){
        if(!values)return {};
        synchronize(identity,values);
        if(m_waiting)return {};
        return startRead(documentedIacControlRead(identity),identity,values);
    }
    // Read-only experiment uses the same exclusive request context, including
    // 24-bit active calibration words; no automatic polling or write.
    QByteArray beginObservationRead(const QString &identity,const Ram2JRead &read,QVariantMap *values){
        if(!values)return {};
        synchronize(identity,values);
        if(m_waiting||identity.isEmpty())return {};
        return startRead(read,identity,values);
    }
    // A manual read can have no ROM identity when it carries no decoded
    // fields. The single outstanding address still owns its 63 reply.
    // Keep the existing identity requirement for interpreted measurements.
    QByteArray beginInteractiveRead(const QString &identity,const Ram2JRead &read,QVariantMap *values){
        if(!values||(!read.fields.isEmpty()&&identity.isEmpty()))return {};
        synchronize(identity,values);
        if(m_waiting)return {};
        return startRead(read,identity,values);
    }
    // Call only if the transport confirms that no bytes were submitted.
    // A write error or an incomplete write is not that confirmation.
    void releaseUnsent(){if(m_backgroundRead)clearBackgroundCoverage();m_backgroundRead=false;m_waiting=false;m_unresolved=false;m_projectionInvalidated=false;}
    // Returns true only for the terminal reply to the outstanding request.
    bool accept(const QByteArray &reply,const QString &identity,QVariantMap *values){
        if(!values||reply.isEmpty())return false;
        const bool negative=reply.size()>=3&&byte(reply,0)==0x7f&&byte(reply,1)==0x23;
        const bool pending=negative&&byte(reply,2)==0x78;
        if(!m_waiting||pending){
            // Preserve checksum-validated but nonterminal/unattributable
            // packets in the existing JSON evidence. No address or reading
            // is invented; keep the latest packet of each kind per session.
            if(byte(reply,0)==0x63||negative){
                const auto kind=pending?QStringLiteral("pending"):
                    negative?QStringLiteral("negative"):QStringLiteral("positive");
                const auto evidenceKey=QStringLiteral("_ram_unattributed");
                auto evidence=values->value(evidenceKey).toMap();
                QVariantMap record{{QStringLiteral("payload"),QString::fromLatin1(reply.toHex().toUpper())},
                    {QStringLiteral("at"),QDateTime::currentMSecsSinceEpoch()}};
                if(m_waiting)record.insert(QStringLiteral("request_context"),
                    QString::fromLatin1(ram2JReadPayload(m_read).toHex().toUpper()));
                notePacketReceipt(values);
                record.insert(QStringLiteral("sequence"),values->value(QStringLiteral("_receipt_sequence")));
                evidence.insert(kind,record);
                values->insert(evidenceKey,evidence);
                noteReceivedAt(values,evidenceKey);
            }
            return false;
        }
        const auto request=ram2JReadPayload(m_read);
        const auto key=QString::fromLatin1(request.toHex().toUpper());
        QVariantMap decoded;
        if(!negative&&!decodeRam2JRead(m_read,reply,&decoded)){
            if(byte(reply,0)==0x63){
                auto unmatched=values->value(QStringLiteral("_ram_unmatched")).toMap();
                unmatched.insert(key,QString::fromLatin1(reply.toHex().toUpper()));
                values->insert(QStringLiteral("_ram_unmatched"),unmatched);
                auto times=values->value(QStringLiteral("_ram_unmatched_at")).toMap();
                times.insert(key,QDateTime::currentMSecsSinceEpoch());
                values->insert(QStringLiteral("_ram_unmatched_at"),times);
                noteReceivedAt(values,QStringLiteral("_ram_unmatched"));
                notePacketReceipt(values);
            }
            return false;
        }
        m_waiting=false;
        m_unresolved=false;
        if(negative){
            // A correlated terminal refusal releases this address, but
            // never supplies a value or a positive RAM progress proof.
            if(m_backgroundRead){
                if(identity==m_requestedIdentity&&!identity.isEmpty()&&!m_projectionInvalidated)
                    recordBackgroundTerminal(request,false);
                else clearBackgroundCoverage();
            }
            retainReadRefusal(values,request,reply);return true;
        }
        auto packets=values->value(QStringLiteral("_ram_packets")).toMap();
        auto times=values->value(QStringLiteral("_ram_packets_at")).toMap();
        auto sequences=values->value(QStringLiteral("_ram_packets_sequence")).toMap();
        auto identities=values->value(QStringLiteral("_ram_packets_identity")).toMap();
        packets.insert(key,QString::fromLatin1(reply.toHex().toUpper()));
        times.insert(key,QDateTime::currentMSecsSinceEpoch());
        identities.insert(key,m_requestedIdentity);
        notePacketReceipt(values);
        sequences.insert(key,values->value(QStringLiteral("_receipt_sequence")));
        values->insert(QStringLiteral("_ram_packets"),packets);
        values->insert(QStringLiteral("_ram_packets_at"),times);
        values->insert(QStringLiteral("_ram_packets_sequence"),sequences);
        values->insert(QStringLiteral("_ram_packets_identity"),identities);
        // Retain a late reply even if the ROM evidence changed, but never
        // project old absolute addresses into a contradictory identity.
        if(identity.isEmpty()||identity!=m_requestedIdentity||m_projectionInvalidated){
            if(m_backgroundRead)clearBackgroundCoverage();
            return true;
        }
        // Count only an attributable terminal background reply. A
        // positive response must have actual decoded fields to establish
        // productive RAM; on-demand observations do not count.
        if(m_backgroundRead)recordBackgroundTerminal(request,!m_read.fields.isEmpty());
        auto raw=values->value(QStringLiteral("_received")).toMap();
        const auto received=decoded.value(QStringLiteral("_received")).toMap();
        auto available=values->value(QStringLiteral("_measurement_available")).toMap();
        auto fieldSequence=values->value(QStringLiteral("_measurement_field_sequence")).toMap();
        auto addresses=values->value(QStringLiteral("_ram_field_addresses")).toMap();
        // Detach each shared metadata map once per reply, not once per field.
        auto fieldTimes=values->value(QStringLiteral("_received_at")).toMap();
        const auto receiptSequence=values->value(QStringLiteral("_receipt_sequence"));
        for(const auto &field:m_read.fields){
            values->insert(field.key,decoded.value(field.key));
            raw.insert(field.key,received.value(field.key));
            addresses.insert(field.key,field.address);
            available.insert(field.key,true);
            fieldSequence.insert(field.key,receiptSequence);
            fieldTimes.insert(field.key,QDateTime::currentMSecsSinceEpoch());
        }
        if(!m_read.fields.isEmpty())values->insert(QStringLiteral("_received_at"),fieldTimes);
        values->insert(QStringLiteral("_received"),raw);
        values->insert(QStringLiteral("_measurement_available"),available);
        values->insert(QStringLiteral("_measurement_field_sequence"),fieldSequence);
        values->insert(QStringLiteral("_ram_field_addresses"),addresses);
        return true;
    }
private:
    void clearBackgroundCoverage(){
        m_backgroundCoverage.clear();
        m_backgroundHasDecodedData=false;
    }
    void recordBackgroundTerminal(const QByteArray &request,bool decodedData){
        if(m_plan.isEmpty())return;
        m_backgroundCoverage.insert(request);
        m_backgroundHasDecodedData=m_backgroundHasDecodedData||decodedData;
        int expected=0;
        for(const auto &window:m_plan)if(ramWindowNeededByScope(window,m_backgroundScope))++expected;
        if(expected>0&&m_backgroundCoverage.size()==expected){
            if(m_backgroundHasDecodedData)m_backgroundSweepComplete=true;
            clearBackgroundCoverage();
        }
    }
    QByteArray startRead(const Ram2JRead &read,const QString &identity,QVariantMap *values){
        const auto request=ram2JReadPayload(read);
        if(request.isEmpty())return {};
        m_read=read;
        m_backgroundRead=false;
        m_requestedIdentity=identity;
        m_waiting=true;
        m_unresolved=false;
        if(++m_requestGeneration==0)++m_requestGeneration;
        m_projectionInvalidated=false;
        auto available=values->value(QStringLiteral("_measurement_available")).toMap();
        for(const auto &field:m_read.fields)available.insert(field.key,false);
        values->insert(QStringLiteral("_measurement_available"),available);
        return request;
    }
    bool m_waiting=false;
    bool m_unresolved=false;
    qulonglong m_requestGeneration=0;
    bool m_projectionInvalidated=false;
    int m_next=0;
    QString m_identity,m_requestedIdentity;
    QList<Ram2JRead> m_plan;
    Ram2JRead m_read{};
    bool m_backgroundRead=false;
    int m_backgroundScope=Mems2JAcquisition::Full;
    QSet<QByteArray> m_backgroundCoverage;
    bool m_backgroundHasDecodedData=false;
    bool m_backgroundSweepComplete=false;
};
// A bounded burst, independently of the GUI's connection retry counter.
// A complete productive RAM sweep restores the limit, never stacks credits.
inline bool replenishRamRecoveryAllowance(QAtomicInteger<int> &allowance,bool fullRamSweep,int limit=1){
    if(!fullRamSweep||limit<=0)return false;
    int before=allowance.loadAcquire();
    while(before<limit){
        if(allowance.testAndSetOrdered(before,limit))return true;
        before=allowance.loadAcquire();
    }
    return false;
}
// Worker calls under the existing test admission mutex. Reconnection or
// ordinary traffic alone cannot replenish this independent budget.
inline bool consumeRamRecoveryAllowance(QAtomicInteger<int> &allowance,bool eligible){
    if(!eligible)return false;
    int before=allowance.loadAcquire();
    while(before>0){
        if(allowance.testAndSetOrdered(before,before-1))return true;
        before=allowance.loadAcquire();
    }
    return false;
}
// Consume frames that arrived BEFORE opening a new absolute RAM request.
// In particular an already buffered 7F 23 has no address and must never
// terminate a future request. Ordinary late replies are retained as
// unattributed evidence, never assigned to a future ordinary read.
inline bool consumeBeforeRam(QByteArray &buffer,const QByteArray &lastSent,
                             Ram2JTracker &tracker,const QString &identity,QVariantMap *values){
    QByteArray payload;
    while(takeFramedPayload(buffer,lastSent,&payload)){
        if(isRamReply(payload))tracker.accept(payload,identity,values);
        else retainUnattributed21(values,payload);
    }
    return buffer.isEmpty()&&!tracker.waiting();
}
// The connection handshake has no outstanding RAM address. Bytes
// already received before the next TX belong to the previous context,
// including fragments. The raw RX trace retains the acquired bytes.
// Keep complete ordinary/unsolicited RAM evidence without projecting it.
inline bool prepareConnectionRequest(QByteArray &buffer,const QByteArray &lastSent,
                                     Ram2JTracker &tracker,QVariantMap *values){
    if(tracker.waiting())return false;
    consumeBeforeRam(buffer,lastSent,tracker,MemsStructuredSample::ramIdentity2J(*values),values);
    buffer.clear();
    return true;
}
// An incomplete prefix must not survive indefinitely across unrelated
// requests. First drain all complete late frames under the OLD context.
// Only a previous read whose real receive deadline expired permits
// abandoning the remaining unframed bytes before another ordinary read.
// This is not a terminal RAM response: the single address stays reserved.
// RX bytes are already retained in the raw communications trace.
inline int prepareOrdinaryRead(QByteArray &buffer,const QByteArray &lastSent,
                               Ram2JTracker &tracker,const QString &identity,
                               QVariantMap *values,bool previousReadExpired){
    consumeBeforeRam(buffer,lastSent,tracker,identity,values);
    if(!previousReadExpired||buffer.isEmpty())return 0;
    const int abandoned=int(buffer.size());
    buffer.clear();
    return abandoned;
}


// XF3 projection: report 35_MEMS2J_PROJECTION_TRAMES_XF3_20261203.md.
inline bool decodeMeasurement(quint8 id, const QByteArray &p, QVariantMap *out)
{
    if (!out || p.size() < 2 || p.size()>255 || byte(p,0)!=0x61 || byte(p,1)!=id)
        return false;
    const bool identityPacket=id==0x0e||id==0x32||id==0x33;
    const auto priorIdentity=identityPacket?MemsStructuredSample::ramIdentity2J(*out):QString();
    beginMeasurementAttempt(out,id);
    retainMeasurementPacket(out,id,p);
    const auto identity=(identityPacket||id==0x0a||id==0x13)?
        MemsStructuredSample::ramIdentity2J(*out):QString();
    if((identityPacket&&identity!=priorIdentity)||(id==0x20&&p.size()>=6&&
       out->value(QStringLiteral("feature_two_banks")).toBool()!=((byte(p,5)&2u)!=0u))){
        // Keep the historical values and receipt times, but do not
        // present an interpretation of a previous ROM or bank configuration as current.
        auto available=out->value(QStringLiteral("_measurement_available")).toMap();
        for(const auto *k:{"lambda_bank2_feedback_percent","lambda_bank2_voltage_v",
                           "lambda_bank2_closed_loop","lambda_bank1_average_percent"}){
            const auto key=QString::fromLatin1(k);
            if(available.contains(key))available.insert(key,false);
        }
        out->insert(QStringLiteral("_measurement_available"),available);
    }
    const bool twoBankLayout=identity==QStringLiteral("KMJ7P003")||identity==QStringLiteral("KMJ7V001")||
        ((id==0x0a||id==0x13)&&MemsStructuredSample::declaresTwoBanks2J(*out));
    const bool averageLayout=identity==QStringLiteral("ADJMP002")||identity==QStringLiteral("ADJMP003")||
        identity==QStringLiteral("KSJBI009")||identity==QStringLiteral("KSJBP005")||identity==QStringLiteral("KSJBP007");
    const QString block=QStringLiteral("%1").arg(id,2,16,QLatin1Char('0')).toUpper();
    QVariantMap projections=out->value(QStringLiteral("_measurement_projection")).toMap();
    QVariantMap projected;
    // The decoder is synchronous; none of its branches reads these maps
    // while projecting fields. Accumulate metadata locally, then publish
    // each map once. Keep the original timestamps and receipt semantics.
    auto sources=out->value(QStringLiteral("_measurement_sources")).toMap();
    auto current=out->value(QStringLiteral("_measurement_available")).toMap();
    auto fieldTimes=out->value(QStringLiteral("_received_at")).toMap();
    auto sequences=out->value(QStringLiteral("_measurement_field_sequence")).toMap();
    auto receivedRaw=out->value(QStringLiteral("_received")).toMap();
    const auto receiptSequence=out->value(QStringLiteral("_receipt_sequence"));
    bool fieldsTouched=false,rawTouched=false;
    const auto markField=[&](const QString &key){
        sources.insert(key,unsigned(id));
        current.insert(key,true);
        fieldTimes.insert(key,QDateTime::currentMSecsSinceEpoch());
        sequences.insert(key,receiptSequence);
        fieldsTouched=true;
    };
    const auto set = [&](const QString &key, double n, quint32 received) {
        out->insert(key,n);
        markField(key);
        receivedRaw.insert(key,received);
        rawTouched=true;
    };
    const auto word=[&](const char *key,int offset,double factor,double bias,const char *unit,const char *symbol){
        if(p.size()<offset+2)return false;
        const quint16 raw=u16(p,offset);
        const int signedValue=raw<0x8000u?int(raw):int(raw)-65536;
        const double value=signedValue*factor+bias;
        set(QString::fromLatin1(key),value,raw);
        projected.insert(QString::number(offset),QString::fromLatin1(symbol)+QStringLiteral(" = ")+
            QString::number(value,'g',12)+QStringLiteral(" ")+QString::fromUtf8(unit));
        return true;
    };
    const auto rawWord=[&](const QString &key,int offset){
        if(p.size()<offset+2)return false;
        const quint16 raw=u16(p,offset);set(key,raw,raw);return true;
    };
    const auto longWord=[&](const QString &key,int offset,const QString &symbol){
        if(p.size()<offset+4)return false;
        const quint32 raw=(quint32(u16(p,offset))<<16)|u16(p,offset+2);
        const qint64 signedValue=raw<0x80000000u?qint64(raw):qint64(raw)-4294967296LL;
        const double value=double(signedValue)*0.001;
        set(key,value,raw);
        projected.insert(QString::number(offset),symbol+QStringLiteral(" = ")+QString::number(value,'g',12)+QStringLiteral(" ms"));
        return true;
    };
    bool decoded=false;
    switch(id){
    case 0x00: {
        const char *keys[]={"coolant_c","coolant_acquired_c","oil_c","oil_acquired_c","intake_c","intake_acquired_c",
            "ambient_c","ambient_acquired_c","fuel_temp_c","fuel_acquired_c"};
        const char *symbols[]={"ms_coolant_temp","ai_coolant_temp","ms_oil_temp","ai_oil_temp","ms_inlet_air_temp","ai_inlet_air_temp",
            "ms_ambient_temp","ai_ambient_air_temp","ms_fuel_rail_temp","ai_fuel_temp"};
        for(int i=0;i<10;++i)decoded=word(keys[i],2+2*i,0.1,-273.2,"°C",symbols[i])||decoded;
        break;
    }
    case 0x01: decoded=word("coolant_c",2,0.1,-273.2,"°C","ms_coolant_temp");break;
    case 0x02: decoded=word("oil_c",2,0.1,-273.2,"°C","ms_oil_temp");break;
    case 0x03: decoded=word("intake_c",2,0.1,-273.2,"°C","ms_inlet_air_temp");break;
    case 0x04: decoded=word("ambient_c",2,0.1,-273.2,"°C","ms_ambient_temp");break;
    case 0x05: decoded=word("fuel_temp_c",2,0.1,-273.2,"°C","ms_fuel_rail_temp");break;
    case 0x06:
        decoded=word("map_kpa",2,0.01,0,"kPa","ms_man_abs_pres_1");
        word("map_acquired_kpa",4,0.01,0,"kPa","ai_man_abs_pres_1");
        word("throttle_deg",6,0.01,0,"°","ms_throttle_angle");
        word("throttle_voltage_v",8,0.001,0,"V","ai_throttle_pot_vlt");
        word("rpm",10,1,0,"tr/min","mc_engine_speed");break;
    case 0x07: decoded=word("map_kpa",2,0.01,0,"kPa","ms_man_abs_pres_1");break;
    case 0x08: decoded=word("throttle_deg",2,0.01,0,"°","ms_throttle_angle");break;
    case 0x09: decoded=word("rpm",2,1,0,"tr/min","mc_engine_speed");break;
    case 0x0A:
        decoded=word("lambda_feedback_percent",2,0.01,0,"%","fb_pw_correction[1]");
        if(word("lambda_voltage_v",4,0.001,0,"V","fb_o2s_volts[1]")){
            rawWord(QStringLiteral("lambda_o2_raw"),4);
            const quint16 raw=u16(p,4);
            const int internalMv=raw<0x8000u?int(raw):int(raw)-65536;
            // Keep the historical internal-mV key and the original word.
            // Separate nominal sensor-side estimate (LM1964 gain, lots 166–168).
            set(QStringLiteral("lambda_mv"),internalMv,raw);
            set(QStringLiteral("lambda_sensor_estimated_mv"),MemsStructuredSample::lambdaSensorEstimate2J(internalMv),raw);
        }
        word("lambda_acquired_v",6,0.001,0,"V","ai_o2_sense_1");
        // All seven XF3s describe a percentage at 8, but the variable
        // differs: average correction on four-slot engines, bank 2 on KMJ.
        // Keep the neutral field name without assigning a bank or a mean.
        word("lambda_other_correction_percent",8,0.01,0,"%","fb_pw_avg_corr[1] / fb_pw_correction[2]");
        // Lot 99: the named projections supplement, not replace, the
        // common fields. Seven XF3 and exact descriptors prove the layouts.
        if(twoBankLayout){
            word("lambda_bank2_feedback_percent",8,0.01,0,"%","fb_pw_correction[2]");
            word("lambda_bank2_voltage_v",10,0.001,0,"V","fb_o2s_volts[2]");
        }else if(averageLayout){
            word("lambda_bank1_average_percent",8,0.01,0,"%","fb_pw_avg_corr[1]");
        }
        // Offset 10 is retained raw on other/unknown layouts.
        word("lambda2_acquired_v",12,0.001,0,"V","ai_o2_sense_2");
        word("rpm",14,1,0,"tr/min","mc_engine_speed");break;
    case 0x0B: {
        // Nine binary tables establish 13 or 19 data bytes: respectively
        // 2 or 3 charge words, 4 or 6 angle words, then one ROM byte.
        const int coils=p.size()==21?3:2;
        for(int i=0;i<coils;++i){
            const int pos=2+2*i;
            if(!rawWord(QStringLiteral("coil%1_raw").arg(i+1),pos))continue;
            decoded=true;
            // A negative signed word is not a physical charge duration.
            if(u16(p,pos)<0x8000u){
                const QByteArray key=QStringLiteral("coil%1_ms").arg(i+1).toLatin1();
                const QByteArray symbol=QStringLiteral("mc_ign_charge_time[%1]").arg(i+1).toLatin1();
                word(key.constData(),pos,0.002,0,"ms",symbol.constData());
            }else{
                projected.insert(QString::number(pos),QStringLiteral("mc_ign_charge_time[%1] = %2 (raw signed)")
                    .arg(i+1).arg(int(u16(p,pos))-65536));
            }
        }
        // Only a matching layout determines the angle offset. These are
        // calculated fire angles, not advance relative to top dead centre.
        if(p.size()==15||p.size()==21){
            const int count=coils*2;
            for(int i=0;i<count;++i){
                const QByteArray key=QStringLiteral("ignition_calculated%1_deg").arg(i+1).toLatin1();
                const QByteArray symbol=QStringLiteral("ign_comp_fire_ang[%1]").arg(i+1).toLatin1();
                word(key.constData(),2+2*coils+2*i,0.1,0,"°",symbol.constData());
            }
        }
        break;
    }
    case 0x0C:
        decoded=word("injection_interval_deg",2,0.1,0,"°","sf_inj_firing_int");
        // The archive documents four or six internal calculated duration slots.
        // On the established extended layout the terminal word follows six slots.
        for(int i=0;i<(p.size()==30?6:4);++i){
            const int pos=4+4*i;
            if(!longWord(QStringLiteral("injection_calculated%1_ms").arg(i+1),pos,
                         QStringLiteral("sf_pw_final[%1]").arg(i+1)))continue;
            const quint32 raw=(quint32(u16(p,pos))<<16)|u16(p,pos+2);
            set(QStringLiteral("injector%1_raw").arg(i+1),raw,raw);
        }
        // The known 20/28 data-byte layouts place the deadtime at the end.
        // Other lengths remain lossless, without guessing the terminal offset.
        if(p.size()==22||p.size()==30)
            word("injection_deadtime_ms",p.size()-2,0.001,0,"ms","sf_deadtime_final[1]");
        break;
    case 0x0D:
        if(p.size()>=3){
            const auto v=byte(p,2);
            set(QStringLiteral("speed_raw"),v,v);
            // Lot 100: 0D exports the low byte of mc_vehicle_speed.
            // Seven XF3s: 1 km/h per unit, documented range 0..255.
            // This is the transmitted speed, not a reconstruction of its high byte.
            set(QStringLiteral("vehicle_speed_kmh"),v,v);
            decoded=true;
        }break;
    case 0x0F:
        if(p.size()>=3){
            // ADJMP002 sub_10CFF0 copies ms_throttle_status (open=1).
            set(QStringLiteral("throttle_closed"),(byte(p,2)&1u)?0:1,byte(p,2));
            set(QStringLiteral("ignition_on"),(byte(p,2)&2u)?1:0,byte(p,2));
            set(QStringLiteral("ac_requested"),(byte(p,2)&8u)?1:0,byte(p,2));
            // Lot 98: seven XF3 and nine matching copy routines/descriptors.
            // These are switch/input states and a transmission request,
            // not immobilizer authorization or physical fan/gear feedback.
            const auto v=byte(p,2);
            set(QStringLiteral("fan_request_input"),(v&0x04u)?1:0,v);
            set(QStringLiteral("drive_neutral_input"),(v&0x10u)?1:0,v);
            set(QStringLiteral("security_input_high"),(v&0x20u)?1:0,v);
            set(QStringLiteral("kick_down_request"),(v&0x40u)?1:0,v);
            decoded=true;
        }break;
    case 0x10:
        decoded=word("battery_v",2,0.001,0,"V","ms_battery_voltage");
        word("battery_acquired_v",4,0.001,0,"V","ai_battery_voltage");break;
    case 0x11:
        if(p.size()>=3){
            set(QStringLiteral("primary_sync"),(byte(p,2)&1u)?0:1,byte(p,2));
            set(QStringLiteral("secondary_sync"),(byte(p,2)&2u)?0:1,byte(p,2));
            // Lot 61: bit 2 copies cr_sync_loss_log in all nine archived ROMs.
            // Historical evidence from 61/11, not a current fault read (61/19).
            set(QStringLiteral("sync_loss_logged"),(byte(p,2)&4u)?1:0,byte(p,2));
            decoded=true;
        }
        word("cam_position",3,1,0,"","cam_position");
        word("crank_position_deg",5,10,0,"°","cr_crank_position");break;
    case 0x12: decoded=word("idle_steps",2,0.5,0,"Steps","stp_current_position");break;
    case 0x13:
        if(p.size()>=3){
            const auto v=byte(p,2);
            set(QStringLiteral("closed_loop"),(v&1u)?1:0,v);
            // Preserve the second feedback bit independently of bank identification.
            set(QStringLiteral("lambda_feedback_bit1"),(v&2u)?1:0,v);
            if(twoBankLayout)set(QStringLiteral("lambda_bank2_closed_loop"),(v&2u)?1:0,v);
            decoded=true;
        }break;
    case 0x14:
        if(p.size()>=3){
            const auto v=byte(p,2);
            set(QStringLiteral("engine_status_raw"),v,v);
            // Lot 62, verified masks in lot 90: independent ECU flags.
            // Idle speed regulation is NOT the lambda feedback loop (61/13).
            // Engine stopped is the ECU's flag, not an inference from RPM.
            set(QStringLiteral("idle_control_closed_loop"),(v&0x01u)?1:0,v);
            set(QStringLiteral("engine_cranking"),(v&0x08u)?1:0,v);
            set(QStringLiteral("engine_started"),(v&0x10u)?1:0,v);
            set(QStringLiteral("engine_stopped"),(v&0x20u)?1:0,v);
            set(QStringLiteral("fuel_overrun_cutoff"),(v&0x40u)?1:0,v);
            // Bit 2 duplicates the throttle state; bit 1 has no named
            // source in the archived XF3s. Both remain in the raw byte.
            // Lot 83: sf_hispfco_status copied to bit 7 in all nine ROMs.
            set(QStringLiteral("fuel_high_speed_cutoff"),(v&0x80u)?1:0,v);
            decoded=true;
        }break;
    case 0x18:
        if(p.size()>=3){set(QStringLiteral("diagnostic_status_raw"),byte(p,2),byte(p,2));decoded=true;}break;
    case 0x24:
        if(p.size()>=3){set(QStringLiteral("service24_raw"),byte(p,2),byte(p,2));decoded=true;}break;
    case 0x15: {
        // Nine ROMs: 21/15 copies kp_do_status, a big-endian word.
        // Each of its eleven bits copies a request flag, not actual output
        // voltage, relay feedback, or acknowledgement of an actuator test.
        // Research 43 documents the seven XF3 and two homologous ASM paths.
        decoded=rawWord(QStringLiteral("output_status_raw"),2);
        static const char *keys[]={"output_request_extended_powerdown","output_request_fuel_pump","output_request_mil","output_request_ac","output_request_radiator_fan","output_request_auxiliary_fan","output_request_oxygen_heater1","output_request_vis1","output_request_vis2","output_request_engine_bay_fan","output_request_cruise_disable"};
        for(int bit=0;bit<11;++bit){
            const int pos=bit<8?3:2;
            if(p.size()<=pos)continue;
            const quint8 original=byte(p,pos);
            const unsigned mask=1u<<(bit%8);
            set(QString::fromLatin1(keys[bit]),(original&mask)?1:0,original);
            decoded=true;
        }
        break;
    }
    case 0x16: decoded=word("purge_requested_percent",2,0.01,0,"%","pg_req_duty_ratio");break;
    case 0x20:
        // kp_features_info is unsigned 32-bit, not a sensor or firmware ID.
        if(p.size()>=6){
            const quint32 raw=(quint32(u16(p,2))<<16)|u16(p,4);
            set(QStringLiteral("features_raw"),raw,raw);decoded=true;
            // MSB first. Bit 0 is the least significant bit of the last data byte.
            static const struct {const char *key;unsigned bit;} features[]={
                {"feature_two_banks",1},
                {"feature_bay_warning",2},
                {"feature_automatic",3},
                {"feature_vvc",4},
                {"feature_vis",5},
                {"feature_six_cylinders",6},
                {"feature_lambda_heaters",8},
                {"feature_oil_sensor",9},
                {"feature_fuel_sensor",10},
                {"feature_ambient_sensor",11},
                {"feature_full_adaptation",12},
                {"feature_purge",13},
                {"feature_bay_fan",14},
                {"feature_cruise_disable",15},
                {"feature_twin_speed_fan",16},
                {"feature_radiator_fan",17},
                {"feature_speed_sensor",19},
                {"feature_pwm_gauge",23}};
            for(const auto &feature:features){
                // All nine ROMs set bits 16 and 18 together from fan_twin_speed.
                // Keep a discordant pair raw on other layouts.
                if(feature.bit==16&&(((raw>>16)^(raw>>18))&1u)!=0u)continue;
                const quint32 state=(raw>>feature.bit)&1u;
                set(QString::fromLatin1(feature.key),state,byte(p,5-int(feature.bit/8)));
            }
            projected.insert(QStringLiteral("2"),QStringLiteral("kp_features_info = 0x%1").arg(raw,8,16,QLatin1Char('0')).toUpper());
        }break;
    case 0x21: decoded=word("rpm_error",2,1,0,"tr/min","id_error_speed");break;
    case 0x25:
        decoded=rawWord(QStringLiteral("cam_raw"),2);
        // Lot 100: the documented VVC response has four signed words.
        // Match the received layout, not a firmware whitelist. Preserve
        // shorter/other responses raw without guessing missing angles.
        if(p.size()==10){
            word("vvc_requested_period_deg",2,0.1,0,"°","vvt_reqd_period");
            word("vvc_measured_period_deg",4,0.1,0,"°","vvt_meas_period");
            word("vvc_start_angle_deg",6,0.1,0,"°","vvt_start_angle");
            word("vvc_end_angle_deg",8,0.1,0,"°","vvt_end_angle");
        }
        break;
    case 0x35:
        decoded=word("purge_diag_v",2,0.001,0,"V","ai_purge_diag");
        word("vis1_diag_v",4,0.001,0,"V","ai_vis_1_diag");break;
    case 0x3A:
        decoded=word("ignition_correction_deg",2,0.1,0,"°","dg_ign_ofst");
        word("idle_target_correction_rpm",4,1,0,"tr/min","dg_eng_spd_sp_ofst");
        word("injection_adaptation_us",6,1,0,"µs","fa_adapt_offset[1]");
        if(p.size()==10)word("injection_adaptation2_us",8,1,0,"µs","fa_adapt_offset[2]");
        break;
    default: break;
    }
    if(id==0x00||id==0x06){
        const QString key=QStringLiteral("DATA_%1_RAW").arg(block);
        out->insert(key,QString::fromLatin1(p.toHex(' ').toUpper()));
        markField(key);
        decoded=true;
    }
    if(fieldsTouched){
        out->insert(QStringLiteral("_measurement_sources"),sources);
        out->insert(QStringLiteral("_measurement_available"),current);
        out->insert(QStringLiteral("_received_at"),fieldTimes);
        out->insert(QStringLiteral("_measurement_field_sequence"),sequences);
    }
    if(rawTouched)out->insert(QStringLiteral("_received"),receivedRaw);
    projections.insert(block,projected);
    out->insert(QStringLiteral("_measurement_projection"),projections);
    return decoded;
}

// P10-IAC-P: publish the very same signed 61/12 measurement used by
// the transaction. This helper has no transport, timer or command access.
// A failed/foreign/truncated reply cannot produce a displayed sample.
inline bool publishIacPositionReadback(const QByteArray &packet,QVariantMap *values,int *raw,
    const std::function<void(int)> &positionObserved)
{
    if(!raw||packet.size()<4||!decodeMeasurement(0x12,packet,values))return false;
    const int n=u16(packet,2);
    *raw=n>=32768?n-65536:n;
    if(positionObserved)positionObserved(*raw);
    return true;
}

// Export only fields actually projected by the current ordinary 61 reply.
// Reuse the normal decoder, with no second interpretation or cached fallback.
inline bool appendFreshObservationFields(const QVariantMap &values,quint8 id,
    qulonglong prior,const QStringList &keys,const QString &suffix,QVariantMap *report)
{
    if(!report)return false;
    const auto seq=values.value(QStringLiteral("_receipt_sequence")).toULongLong();
    if(seq<=prior)return false;
    const auto sources=values.value(QStringLiteral("_measurement_sources")).toMap();
    const auto available=values.value(QStringLiteral("_measurement_available")).toMap();
    const auto sequences=values.value(QStringLiteral("_measurement_field_sequence")).toMap();
    bool copied=false;
    for(const auto &key:keys){
        if(!values.contains(key)||!sources.contains(key)||sources.value(key).toUInt()!=id||
           !available.value(key).toBool()||sequences.value(key).toULongLong()!=seq)continue;
        report->insert(QStringLiteral("_test2j_")+key+suffix,values.value(key));
        copied=true;
    }
    return copied;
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
// At most one new complete handshake, only after an actual receive
// deadline before submitting a key. Never retry a confirmed refusal,
// response pending, cancellation, write failure or key exchange.
inline bool retryConnectionBeforeKey(unsigned attempt,bool receiveDeadline,bool cancelled){
    return attempt==0&&receiveDeadline&&!cancelled;
}
// The idle interval can accumulate bytes from a previous initialization.
// Preserve host-visible RX in the trace and purge input immediately before
// beginning a new wake. A failed purge is not a clean receive boundary.
template<class Read,class Purge,class Stop>
inline bool prepareWakeInput(Read read,Purge purge,Stop stop){
    if(stop())return false;
    read();
    return !stop()&&purge()&&!stop();
}
// ACR4 traces on MEMS 2J show 100 ms after wake reply and 50 ms
// between subsequent exchanges (not a universal proven ECU limit).
// Connection pacing; passive polling has a separate policy.
inline constexpr int connectionGapMs(bool afterWake){return afterWake?100:50;}
template<class Clock,class Pause,class Stop>
inline bool waitConnectionGap(int minimumMs,Clock elapsed,Pause pause,Stop stop){
    while(!stop()){
        const qint64 remaining=qint64(minimumMs)-elapsed();
        if(remaining<=0)return !stop();
        pause(int(qMin<qint64>(10,remaining)));
    }
    return false;
}
// Initial empirical pacing for automatic read-only polling, not a
// universal ECU requirement. Extend the original receive deadline without
// retransmitting or replacing the request/response context.
inline constexpr int passiveReadGapMs(){return connectionGapMs(false);}
inline constexpr int passiveReadTimeoutMs(){return 400+passiveReadGapMs();}
// F01-D: after a real receive deadline and the existing quiet interval,
// permit at most one retry per cycle of an already scheduled ordinary
// read whose matching envelope failed checksum validation. No 23 resend,
// no retry of a refusal, pending request, partial write or silent timeout.
inline bool passiveLateReadEligible(ReplyStatus status,bool expired,bool pendingExpired,bool stopped,bool queuedRx){
    return status==ReplyStatus::Timeout&&expired&&!pendingExpired&&!stopped&&queuedRx;
}
inline bool ordinaryCorruptionRetryAllowed(ReplyStatus status,bool expired,bool corrupt,
                                          bool pendingExpired,bool ramWaiting,bool used,
                                          bool stop,bool queuedRx){
    return status==ReplyStatus::Timeout&&expired&&corrupt&&!pendingExpired&&
        !ramWaiting&&!used&&!stop&&!queuedRx;
}
// A checksum-validated pending reply is not a terminal refusal. Extend
// only this same passive request, with one absolute ceiling (not a
// deadline restarted by each additional pending reply).
inline bool responsePendingForService(const QByteArray &payload,quint8 service){
    return payload.size()>=3&&byte(payload,0)==0x7f&&byte(payload,1)==service&&byte(payload,2)==0x78;
}
// Explicit CB transaction only: Mapper waits 10 s for a pending answer,
// or uses a two-byte time advertised by the ECU. A single absolute ceiling
// prevents a permanently pending transaction from holding the worker forever.
inline int faultClearPendingWindow(const QByteArray &payload){
    return payload.size()>=5?int(u16(payload,3)):10000;
}
inline int faultClearPendingDeadline(int now,int ceiling,const QByteArray &payload){
    return qMin(ceiling,now+faultClearPendingWindow(payload));
}
// The same session/access negotiation used at connection, but repeated
// immediately before the explicit clear. No firmware whitelist, no retry.
template<class Exchange,class Pause,class Stop>
inline bool renewFaultClearSession(Exchange exchange,Pause pause,Stop stop,bool *recovery){
    using S=ReplyStatus;
    if(recovery)*recovery=false;
    bool sessionChanged=false;
    QByteArray reply;
    const auto fail=[&](){if(recovery&&sessionChanged)*recovery=true;return false;};
    const auto stage=[&](const QByteArray &request,const QByteArray &positive){
        if(stop())return fail();
        reply.clear();
        bool sent=false;
        const auto status=exchange(request,positive,&reply,&sent);
        if(status!=S::Positive||!reply.startsWith(positive)||stop()){
            const bool refused=status==S::Negative&&reply.size()==3&&
                byte(reply,0)==0x7f&&byte(reply,1)==byte(request,0)&&byte(reply,2)!=0x78;
            if(recovery&&(sessionChanged||(sent&&!refused)))*recovery=true;
            return false;
        }
        sessionChanged=true;
        return true;
    };
    if(!stage(QByteArray::fromHex("10a0"),QByteArray::fromHex("50")))return false;
    if(!pause()||stop())return fail();
    if(!stage(QByteArray::fromHex("2701"),QByteArray::fromHex("6701")))return false;
    if(reply.size()<4)return fail();
    const quint16 seed=u16(reply,2);
    if(!pause()||stop())return fail();
    if(seed!=0){
        const quint16 key=generateKey(seed);
        QByteArray request=QByteArray::fromHex("2702");
        request.append(char(key>>8));request.append(char(key&0xffu));
        if(!stage(request,QByteArray::fromHex("6702")))return false;
        if(!pause()||stop())return fail();
    }
    return true;
}
inline int passiveReceiveBudget(int normal,bool pending,bool passive){
    return pending&&passive?2*normal:normal;
}
inline bool passivePendingExpired(bool passive,bool pending,bool receiveExpired){
    return passive&&pending&&receiveExpired;
}
template<class Exchange,class Pause,class Stop>
inline ReplyStatus runPassiveRead(Exchange exchange,Pause pause,Stop stop){
    if(stop())return ReplyStatus::Timeout;
    const auto status=exchange(passiveReadTimeoutMs());
    if(status==ReplyStatus::StoppedPositive||status==ReplyStatus::StoppedNegative)return status;
    // The full receive window also covers the extra 50 ms on a timeout.
    // Allow a quiet interval after completion (including failed attempts).
    if(!stop()&&pause(passiveReadGapMs())&&!stop())return status;
    if(status==ReplyStatus::Positive||status==ReplyStatus::Negative)
        return validatedReplyStatus(status==ReplyStatus::Positive,true,false);
    return status;
}
class Session
{
public:
    bool connectTo(const QString &portName, const std::function<bool()> &cancelled,
                   QVariantMap *initialReceipt=nullptr,
                   const std::function<void(const QString&)> &report={},
                   bool authenticate=true,bool probeInitialMeasurements=true,qulonglong receiptBase=0)
    {
        for(unsigned attempt=0;;++attempt){
            bool retryableBeforeKey=false;
            if(connectOnce(portName,cancelled,initialReceipt,report,retryableBeforeKey,authenticate,probeInitialMeasurements,receiptBase))
                return true;
            if(!retryConnectionBeforeKey(attempt,retryableBeforeKey,cancelled()))
                return false;
            if(report)report(QStringLiteral("pre-key-receive-timeout-restart"));
        }
    }

private:
    bool connectOnce(const QString &portName,const std::function<bool()> &cancelled,
                     QVariantMap *initialReceipt,
                     const std::function<void(const QString&)> &report,
                     bool &retryableBeforeKey,bool authenticate,bool probeInitialMeasurements,qulonglong receiptBase)
    {
        retryableBeforeKey=false;
        if(initialReceipt)initialReceipt->clear();
        close();
        // A workshop restart remains in the same journal; seed only the
        // sequence counter, never reuse measurements from the old link.
        if(receiptBase)m_values.insert(QStringLiteral("_receipt_sequence"),QVariant::fromValue(receiptBase));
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
            m_receive.clear();m_lastSent.clear();m_readDeadlineExpired=false;
            if(!m_serial.clear(QSerialPort::AllDirections))return fail(QStringLiteral("wake-initial-purge-failed"));
            if(!m_serial.setBreakEnabled(false))return fail(QStringLiteral("break-release-failed"));
            // Idle line before each independent wake; allow recovery after
            // another protocol or failed initialisation, without ECU writes.
            for(int i=0;i<40;++i){
                if(cancelled())return fail(QStringLiteral("cancelled"));
                QThread::msleep(50);
            }
            note(QStringLiteral("fast-init attempt=%1 low=25 high=%2").arg(attempt+1).arg(wakeHighMs(attempt)));
            // Bytes arriving during idle precede the new request. Keep
            // visible residual bytes in the trace but never parse them as
            // its response. Purge any driver-side input before asserting BREAK.
            if(!prepareWakeInput([this](){traceReadAll();},
                    [this](){return m_serial.clear(QSerialPort::Input);},
                    [this,&cancelled](){return cancelled()||!transportUsable();}))
                return fail(QStringLiteral("wake-input-boundary-failed"));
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
            // As for ordinary exchanges, a write notification is not proof
            // that the whole host queue is empty; it may already be empty.
            QElapsedTimer writeTimer;
            writeTimer.start();
            const bool flushed=written==m_lastSent.size()&&drainQueuedWrite(400,
                [this](){return m_serial.bytesToWrite();},
                [this](int ms){return m_serial.waitForBytesWritten(ms);},
                [&writeTimer](){return writeTimer.elapsed();},
                [this,&cancelled](){return cancelled()||!transportUsable();});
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
        const auto pauseBeforeRequest=[this,&cancelled](bool afterWake){
            QElapsedTimer gap;gap.start();
            return waitConnectionGap(connectionGapMs(afterWake),
                [&gap](){return gap.elapsed();},
                [](int ms){QThread::msleep(static_cast<unsigned long>(ms));},
                [this,&cancelled](){return cancelled()||!transportUsable();});
        };
        if(!pauseBeforeRequest(true))return fail(QStringLiteral("connection-gap-interrupted"));
        bool receiveDeadline=false;
        if(exchange(QByteArray::fromHex("10a0"),QByteArray::fromHex("50"),900,cancelled,&reply,nullptr,&receiveDeadline)!=Status::Positive){
            retryableBeforeKey=receiveDeadline;
            return fail(QStringLiteral("diagnostic-session-not-confirmed"));
        }
        note(QStringLiteral("diagnostic-session-confirmed"));
        // Only a one-shot interactive read opts out. Normal connections
        // still require the existing authenticated handshake.
        if(!authenticate){
            if(!pauseBeforeRequest(false)||cancelled()||!transportUsable())return fail(QStringLiteral("cancelled"));
            m_ready=true;
            note(QStringLiteral("interactive-session-without-authentication-request"));
            return true;
        }
        if(!pauseBeforeRequest(false))return fail(QStringLiteral("connection-gap-interrupted"));
        if(exchange(QByteArray::fromHex("2701"),QByteArray::fromHex("6701"),900,cancelled,&reply,nullptr,&receiveDeadline)!=Status::Positive||reply.size()<4){
            retryableBeforeKey=receiveDeadline;
            return fail(QStringLiteral("seed-response-not-confirmed"));
        }
        note(QStringLiteral("seed-response-confirmed"));
        const quint16 seed = u16(reply,2);
        const quint16 key = seed ? generateKey(seed) : 0;
        QByteArray sendKey = QByteArray::fromHex("2702");
        sendKey.append(char(key>>8)); sendKey.append(char(key&0xFFu));
        if(!pauseBeforeRequest(false))return fail(QStringLiteral("connection-gap-interrupted"));
        if (exchange(sendKey,QByteArray::fromHex("6702"),900,cancelled,&reply) != Status::Positive)
            return fail(QStringLiteral("session-key-not-confirmed"));
        note(QStringLiteral("session-key-confirmed"));
        if(!probeInitialMeasurements){
            if(!pauseBeforeRequest(false)||cancelled()||!transportUsable())return fail(QStringLiteral("cancelled"));
            m_ready=true;
            note(QStringLiteral("interactive-authenticated-session"));
            return true;
        }

        // The ECU has already confirmed wake-up, session, seed and key.
        // Some 2J variants can reject an individual sensor such as 21 09;
        // it must not invalidate a successfully established ECU session.
        if(!pauseBeforeRequest(false))return fail(QStringLiteral("connection-gap-interrupted"));
        exchange(QByteArray::fromHex("3e"),QByteArray::fromHex("7e"),350,cancelled,&reply);
        if(!pauseBeforeRequest(false))return fail(QStringLiteral("connection-gap-interrupted"));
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

public:
    bool readCycle(const std::function<bool()> &cancelled,
                   bool supplementaryRamRequired=true,bool overviewPriority=false,int requestedScope=0,
                   bool permitRecoveryProbe=false)
    {
        m_ramRecoveryReady=false;
        if (!isOpen() || cancelled()) return false;
        const auto unresolvedAtStart=m_ram.unresolvedGeneration();
        const auto before=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        using namespace Mems2JAcquisition;
        const int scope=requestedScope?requestedScope:(overviewPriority||!supplementaryRamRequired?Overview:Full);
        const bool scoped=scope!=Full;
        if(scope!=m_lastAcquisitionScope){
            retireUnpolledOrdinaryOnScopeChange(&m_values,scope);
            m_lastAcquisitionScope=scope;
        }
        const auto pagePlan=scoped?scopedPollPlan(scope,m_scopeCursor.next(scope),ramIdentityMissing(),
            !m_values.value(QStringLiteral("_measurement_available")).toMap().value(QStringLiteral("features_raw")).toBool()):ScopedPollPlan{};
        const auto ids=scoped?scopedCycleIds(pagePlan,m_lastResponsiveOrdinary):pollPlan(m_primaryPosition,m_extraPosition);
        const int scheduled=scoped?pagePlan.scheduled:scheduledPollCount();
        const bool overviewOnly=scope==Overview;
        const bool temperatureGroupScheduled=ids.mid(0,scheduled).contains(0x00);
        PollCoverage coverage;
        bool rpmAttempted=false;
        bool corruptionRetryUsed=false;
        for(int index=0;index<ids.size();++index)
        {
            const quint8 id=ids.at(index);
            const bool required=scoped?scopedCycleRequired(pagePlan,index,coverage,m_values,before):
                ordinaryPollRequired(coverage,index,scheduled,overviewOnly,id,m_values,before,temperatureGroupScheduled);
            if(!required)continue;
            if(cancelled()||!transportUsable())return false;
            if(id==0x06||id==0x09||id==0x0A)rpmAttempted=true;
            QByteArray payload;
            payload.append(char(0x21)); payload.append(char(id));
            QByteArray reply;
            Status status=passiveReadExchange(payload,payloadPrefix(id),cancelled,&reply);
            if(m_passivePortFailure&&status==Status::Timeout)return false;
            if(ordinaryCorruptionRetryAllowed(status,m_readDeadlineExpired,
                    m_corruptExpectedOrdinary||incompleteExpectedOrdinary(m_receive,m_lastSent),
                    m_passivePendingExpired,m_ram.waiting(),corruptionRetryUsed,
                    cancelled()||!transportUsable(),m_serial.bytesAvailable()>0)){
                corruptionRetryUsed=true;
                reply.clear();
                status=passiveReadExchange(payload,payloadPrefix(id),cancelled,&reply);
                if(m_passivePortFailure&&status==Status::Timeout)return false;
            }
            const bool received=status==Status::Positive||status==Status::StoppedPositive;
            if(!received){
                if(id==0x19)noteFaultReadFailure(&m_values);
                else beginMeasurementAttempt(&m_values,id);
            }
            const bool refused=status==Status::Negative||status==Status::StoppedNegative;
            if(refused)retainReadRefusal(&m_values,payload,reply);
            coverage.observe(received,refused);
            if(received||(refused&&m_lastResponsiveOrdinary<0))m_lastResponsiveOrdinary=int(id);
            // Explicit processing-in-progress is not permission to submit
            // another command after the extended receive window expires.
            if(m_passivePendingExpired)return false;
            if(!received){
                // A refusal is not a transport failure or a permanent blacklist.
                if(m_passivePortFailure||status==Status::StoppedNegative||cancelled()||!transportUsable())return false;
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
                if(id==0x0e||id==0x32||id==0x33)
                    m_ram.synchronize(MemsStructuredSample::ramIdentity2J(m_values),&m_values);
            }
            if(m_passivePortFailure||status==Status::StoppedPositive||cancelled()||!transportUsable())return false;
        }
        // At most one supplementary RAM request per ordinary cycle. The
        // ordinary schedule, its refusals and connection proof are unchanged.
        const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
        m_ram.synchronize(identity,&m_values);
        if(!cancelled()&&transportUsable()){
            // A previous exchange may have returned with more RX bytes
            // queued behind its terminal response. Drain only available
            // bytes, using the previous echo/context, before starting 23.
            if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
            const bool clearContext=consumeBeforeRam(m_receive,m_lastSent,m_ram,identity,&m_values);
            if(clearContext&&supplementaryRamRequired&&!identity.isEmpty()&&!m_ramResumeHint.first.isEmpty()){
                // Freshly received identity and a freshly built address plan
                // must agree. Failure simply leaves the normal rotation.
                m_ram.resumeBackgroundAt(m_ramResumeHint);
                m_ramResumeHint=QPair<QString,QByteArray>{};
            }
            const auto request=clearContext&&!cancelled()&&transportUsable()&&m_serial.bytesAvailable()==0
                ?m_ram.beginBackground(identity,&m_values,supplementaryRamRequired,scope):QByteArray{};
            if(!request.isEmpty()){
                QByteArray reply;
                bool mayHaveSent=false;
                const auto status=passiveReadExchange(request,QByteArray::fromHex("63"),cancelled,&reply,&mayHaveSent);
                if(status==Status::Timeout)m_ram.finishTimeout(mayHaveSent,&m_values);
                if(m_passivePortFailure||m_passivePendingExpired)return false;
            }
        }
        // Give a late reply the following ordinary cycle to resolve its
        // original address. Ordinary replies do NOT authorize clearing it.
        const auto recoveryCandidate=[&](){
            return m_ram.recoveryNeeded(unresolvedAtStart,coverage.responded,
                supplementaryRamRequired,m_discreteRecoveryRequired||m_ramRecoveryUnsafeAfterActuation);
        };
        // Injection and Errors may legitimately have no RPM source in
        // their ordinary page plan. Without this bounded safety read, an
        // unresolved RAM address could never recover on those pages.
        // No probe in a normal cycle, after an RPM-source attempt, or
        // without an armed recovery budget. The address stays reserved.
        const bool candidate=recoveryCandidate();
        if(!candidate)m_ramRecoveryProbeTimer.invalidate();
        if(ramRecoveryProbeRequired(candidate,permitRecoveryProbe,rpmAttempted,
                overviewFieldReceivedThisCycle(m_values,"rpm",before),
                m_ramRecoveryProbeTimer.isValid()?m_ramRecoveryProbeTimer.elapsed():-1)
                &&!cancelled()&&transportUsable()){
            m_ramRecoveryProbeTimer.start();
            QByteArray reply;
            const auto request=QByteArray::fromHex("2109");
            const auto status=passiveReadExchange(request,payloadPrefix(0x09),cancelled,&reply);
            if(status==Status::Positive||status==Status::StoppedPositive)
                decodeMeasurement(0x09,reply,&m_values);
            else{
                beginMeasurementAttempt(&m_values,0x09);
                if(status==Status::Negative||status==Status::StoppedNegative)
                    retainReadRefusal(&m_values,request,reply);
            }
            if(m_passivePortFailure||m_passivePendingExpired||status==Status::StoppedPositive||
               status==Status::StoppedNegative||cancelled()||!transportUsable())return false;
        }
        m_ram.finishBackgroundCycle(&m_values,supplementaryRamRequired,scope);
        m_ramRecoveryBefore=before;
        m_ramRecoveryReady=recoveryCandidate()
            &&ramRecoveryEngineStopped(m_values,m_ramRecoveryBefore,QDateTime::currentMSecsSinceEpoch());
        return (coverage.responded||m_values.value(QStringLiteral("_receipt_sequence")).toULongLong()>before)
            &&!cancelled()&&transportUsable();
    }

    QStringList takePassiveTransportNotes(){
        const auto notes=m_passiveTransportNotes;
        m_passiveTransportNotes.clear();
        return notes;
    }
    // Existing latch for an ambiguous start or unconfirmed release.
    // Missing optional readback alone does not require manual reconnection.
    bool manualReconnectRequiredAfterActuation() const{return m_discreteRecoveryRequired||m_mutationRecoveryRequired;}
    bool takeRamRecoveryProgress(){return m_ram.takeBackgroundRecoveryProgress();}
    QPair<QString,QByteArray> ramRecoveryResumeHint() const{return m_ram.backgroundRecoveryResumeHint();}
    void setRamRecoveryResumeHint(const QPair<QString,QByteArray> &hint){
        if(isOpen())m_ramResumeHint=hint;
    }

    // A recommendation to close, not permission to clear or reuse the
    // outstanding RAM address in the current diagnostic session.
    bool ramRecoveryReady(){
        if(!m_ramRecoveryReady||!m_ram.unresolved()||m_discreteRecoveryRequired||
           m_ramRecoveryUnsafeAfterActuation||!transportUsable())return false;
        // Last nonblocking receive check at the transaction boundary:
        // a terminal already queued by the serial driver can still avoid
        // closure. No new request and no arbitrary clearing of a fragment.
        if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
        consumeBeforeRam(m_receive,m_lastSent,m_ram,MemsStructuredSample::ramIdentity2J(m_values),&m_values);
        return m_ram.unresolved()&&transportUsable()&&
            ramRecoveryEngineStopped(m_values,m_ramRecoveryBefore,QDateTime::currentMSecsSinceEpoch());
    }
    // Optional on-demand logical return, not part of ordinary polling.
    // A previous 23 must terminate before another address can be requested.
    // Failure leaves the result Unknown; no stale sample authorizes success.
    DiscreteOutputReadback readDiscreteOutputForcing(const std::function<bool()> &cancelled)
    {
        if(!isOpen()||cancelled()||!transportUsable())return {};
        const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
        const auto read=documentedDiscreteOutputRead(identity);
        if(read.count!=8)return {};
        if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
        if(!consumeBeforeRam(m_receive,m_lastSent,m_ram,identity,&m_values)||
           cancelled()||!transportUsable()||m_serial.bytesAvailable()!=0)return {};
        const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto request=m_ram.beginDiscreteOutputRead(identity,&m_values);
        if(request.isEmpty())return {};
        QByteArray reply;
        bool mayHaveSent=false;
        const auto status=exchange(request,QByteArray::fromHex("63"),400,cancelled,&reply,&mayHaveSent);
        if(status==Status::Timeout)m_ram.finishTimeout(mayHaveSent,&m_values);
        if(status!=Status::Positive||cancelled()||!transportUsable()||
           identity!=MemsStructuredSample::ramIdentity2J(m_values))return {};
        const auto sequence=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto fields=m_values.value(QStringLiteral("_measurement_field_sequence")).toMap();
        const auto available=m_values.value(QStringLiteral("_measurement_available")).toMap();
        if(sequence<=prior)return {};
        for(const auto &field:read.fields)
            if(!available.value(field.key).toBool()||fields.value(field.key).toULongLong()!=sequence)return {};
        return decodeDiscreteOutputReadback(reply);
    }

    // On-demand observation only. The future IAC transaction must use this
    // after release; neither an ACK nor a stale cached zero is sufficient.
    IacControlReadback readIacControlState(const std::function<bool()> &cancelled)
    {
        if(!isOpen()||cancelled()||!transportUsable())return {};
        const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
        const auto read=documentedIacControlRead(identity);
        if(read.count==0)return {};
        if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
        if(!consumeBeforeRam(m_receive,m_lastSent,m_ram,identity,&m_values)||
           cancelled()||!transportUsable()||m_serial.bytesAvailable()!=0)return {};
        const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto request=m_ram.beginIacControlRead(identity,&m_values);
        if(request.isEmpty())return {};
        QByteArray reply;
        bool mayHaveSent=false;
        const auto status=exchange(request,QByteArray::fromHex("63"),400,cancelled,&reply,&mayHaveSent);
        if(status==Status::Timeout)m_ram.finishTimeout(mayHaveSent,&m_values);
        if(status!=Status::Positive||cancelled()||!transportUsable()||
           identity!=MemsStructuredSample::ramIdentity2J(m_values))return {};
        const auto sequence=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto fields=m_values.value(QStringLiteral("_measurement_field_sequence")).toMap();
        const auto available=m_values.value(QStringLiteral("_measurement_available")).toMap();
        if(sequence<=prior)return {};
        for(const auto &field:read.fields)
            if(!available.value(field.key).toBool()||fields.value(field.key).toULongLong()!=sequence)return {};
        return decodeIacControlReadback(read,reply);
    }

    // One correlated timer word, on the same serial owner and RAM tracker.
    // Missing/stale data is not zero and never authorizes a renewal.
    bool readIacRemainingCounter(const std::function<bool()> &cancelled,int *counter)
    {
        if(!counter||!isOpen()||cancelled()||!transportUsable())return false;
        const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
        IacObservationLayout layout{};
        if(!documentedIacObservationLayout(identity,&layout))return false;
        const auto read=observationWord(QStringLiteral("_test2j_timer_raw"),layout.counter,2,false);
        if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
        if(!consumeBeforeRam(m_receive,m_lastSent,m_ram,identity,&m_values)||
           cancelled()||!transportUsable()||m_serial.bytesAvailable()!=0)return false;
        const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto request=m_ram.beginObservationRead(identity,read,&m_values);
        if(request.isEmpty())return false;
        QByteArray reply;bool sent=false;
        const auto status=exchange(request,QByteArray::fromHex("63"),400,cancelled,&reply,&sent);
        if(status==Status::Timeout)m_ram.finishTimeout(sent,&m_values);
        if(status!=Status::Positive||cancelled()||!transportUsable()||
           identity!=MemsStructuredSample::ramIdentity2J(m_values))return false;
        const auto sequence=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto key=read.fields.first().key;
        if(sequence<=prior||!m_values.value(QStringLiteral("_measurement_available")).toMap().value(key).toBool()||
           m_values.value(QStringLiteral("_measurement_field_sequence")).toMap().value(key).toULongLong()!=sequence)return false;
        QVariantMap decoded;
        if(!decodeRam2JRead(read,reply,&decoded)||!decoded.contains(key))return false;
        *counter=decoded.value(key).toInt();return true;
    }

    // T07: explicit result read on the serial owner. No 31 C8 start,
    // no firmware prerequisite, no background polling or actuator command.
    QVariantMap readEcuSelfTestResult(const std::function<bool()> &cancelled)
    {
        if(!prepareExplicitMutation(cancelled,true))return QVariantMap{};
        const auto stop=[&](){return cancelled()||!transportUsable()||manualReconnectRequiredAfterActuation();};
        return readEcuSelfTest2JResult(
            [&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *response){
                return exchange(request,positive,timeout,cancelled,response,nullptr,nullptr,nullptr,true);
            },stop);
    }

    // Independent T07 startup observations: fresh receipt of stored flags,
    // never a claim that C8 has rerun the analogue or RAM startup test.
    QVariantMap readEcuStartupObservations(const std::function<bool()> &cancelled)
    {
        QVariantMap out;
        const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
        const auto read=documentedSelfTestObservation(identity);
        if(read.fields.size()!=2||!prepareExplicitMutation(cancelled,true))return out;
        const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        const auto request=m_ram.beginObservationRead(identity,read,&m_values);
        if(request.isEmpty())return out;
        QByteArray packet;bool sent=false;
        const auto status=exchange(request,QByteArray::fromHex("63"),400,cancelled,&packet,&sent);
        if(status==Status::Timeout)m_ram.finishTimeout(sent,&m_values);
        if(status!=Status::Positive||cancelled()||!transportUsable()||
           identity!=MemsStructuredSample::ramIdentity2J(m_values))return out;
        const auto seq=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        if(seq<=prior)return out;
        const auto fields=m_values.value(QStringLiteral("_measurement_field_sequence")).toMap();
        const auto available=m_values.value(QStringLiteral("_measurement_available")).toMap();
        QVariantMap decoded;
        if(!decodeRam2JRead(read,packet,&decoded))return out;
        for(const auto &field:read.fields){
            if(!available.value(field.key).toBool()||fields.value(field.key).toULongLong()!=seq||
               !decoded.contains(field.key))return QVariantMap{};
            out.insert(field.key,decoded.value(field.key));
        }
        const auto snapshot=cachedSelfTestObservation(m_values,identity,QDateTime::currentMSecsSinceEpoch());
        if(snapshot.value(QStringLiteral("receipt_sequence")).toULongLong()!=seq)return {};
        out.insert(QStringLiteral("identity"),identity);
        out.insert(QStringLiteral("receipt_sequence"),QVariant::fromValue(seq));
        out.insert(QStringLiteral("received_at"),snapshot.value(QStringLiteral("received_at")));
        return out;
    }
    // Read-only firmware-region backup. Only the established normal-session
    // memory read transport is used; no erase, programming or ECU write.
    QVariantMap readFirmwareBackup(const std::function<bool()> &cancelled,
        const std::function<void(int,int)> &progress)
    {
        using namespace Mems2JFirmwareBackup;
        QVariantMap report;
        const auto stop=[&](){return cancelled()||!transportUsable()||manualReconnectRequiredAfterActuation();};
        if(!prepareExplicitMutation(stop,true)){
            report.insert(QStringLiteral("state"),QStringLiteral("unavailable"));return report;
        }
        const QString identity=MemsStructuredSample::ramIdentity2J(m_values);
        // Keep ordinary measurement evidence intact. The binary belongs in the
        // backup, not in the live diagnostic samples after this transaction.
        const QStringList keys{QStringLiteral("_ram_packets"),QStringLiteral("_ram_packets_at"),
            QStringLiteral("_ram_packets_sequence"),QStringLiteral("_ram_packets_identity")};
        QVariantMap original;
        for(const auto &key:keys)if(m_values.contains(key))original.insert(key,m_values.value(key));
        bool recovery=false;
        const auto read=[&](int offset,int count)->QByteArray{
            if(stop()||MemsStructuredSample::ramIdentity2J(m_values)!=identity)return {};
            // Fresh stopped-engine proof at the start of each pass and every
            // 4 KiB; the operator must also keep the ignition stable.
            if(offset%4096==0){
                QByteArray rpm;
                const int result=interactiveRead(QByteArray::fromHex("2109"),stop,&rpm);
                recovery|=result==3||result==10;
                if(result!=1||!discreteEngineStopped(rpm)||stop())return {};
            }
            const auto payload=ram2JReadPayload(Ram2JRead{regionBase()+quint32(offset),count,{}});
            QByteArray reply;
            const int result=interactiveRead(payload,stop,&reply);
            recovery|=result==3||result==10;
            // Do not retain thousands of bulk-read frames in the live cache.
            // Any pre-existing per-address record is preserved.
            for(const auto &key:keys){
                if(original.contains(key))m_values.insert(key,original.value(key));
                else m_values.remove(key);
            }
            if(result!=1||stop()||reply.size()!=count+1||byte(reply,0)!=0x63||
               MemsStructuredSample::ramIdentity2J(m_values)!=identity)return {};
            return reply.mid(1);
        };
        QByteArray image;
        QString state;
        const bool verified=readVerified(read,stop,progress,&image,&state);
        report.insert(QStringLiteral("state"),state);
        if(recovery||m_ram.unresolved()||manualReconnectRequiredAfterActuation())
            report.insert(QStringLiteral("recovery_required"),true);
        if(verified&&!report.value(QStringLiteral("recovery_required")).toBool()&&!stop()){
            report.insert(QStringLiteral("image"),image);
            report.insert(QStringLiteral("identity"),identity);
        }
        return report;
    }
    // Manual ROM integrity request. Never called by background acquisition.
    QVariantMap runEcuRomChecksum(bool confirmed,const std::function<bool()> &cancelled)
    {
        if(!confirmed||!prepareExplicitMutation(cancelled,true))return QVariantMap{};
        const auto stop=[&](){return cancelled()||!transportUsable()||manualReconnectRequiredAfterActuation();};
        const auto before=cachedSelfTestObservation(m_values,MemsStructuredSample::ramIdentity2J(m_values),QDateTime::currentMSecsSinceEpoch());
        auto report=runEcuRomChecksum2J(confirmed,
            [&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *response,bool *sent){
                return exchange(request,positive,timeout,cancelled,response,sent,nullptr,nullptr,true);
            },stop);
        if(report.value(QStringLiteral("ecu_self_test_start_uncertain")).toBool())m_mutationRecoveryRequired=true;
        if(report.value(QStringLiteral("ecu_self_test_start_acknowledged")).toBool()&&
           report.value(QStringLiteral("ecu_self_test_read_state")).toString()==QStringLiteral("received")&&!stop()){
            const auto startup=readEcuStartupObservations(stop);
            if(!startup.isEmpty())report.insert(QStringLiteral("ecu_self_test_startup_observations"),startup);
            if(!before.isEmpty())report.insert(QStringLiteral("ecu_self_test_startup_before"),before);
            report.insert(QStringLiteral("ecu_self_test_startup_comparison"),compareSelfTestObservations(before,startup));
            // A changed bit proves a changed observation, never which
            // startup routine executed or whether it has just finished.
            report.insert(QStringLiteral("ecu_self_test_startup_execution_confirmed"),false);
        }
        return report;
    }

    // Explicit status reads and ECU diagnostic signal observation on the
    // existing serial owner. No programming, session change, access
    // elevation or output control; no dependence on firmware identity.
    QVariantMap readImmobiliserStatus(const std::function<bool()> &cancelled)
    {
        QVariantMap report;
        const auto stop=[&](){return cancelled()||!transportUsable();};
        const auto finalise=[&](){
            if(stop())report.insert(QStringLiteral("interrupted"),true);
            return report;
        };
        if(!prepareExplicitMutation(cancelled,true))return finalise();
        // Track whether the existing diagnostic request was actually
        // submitted. Do not equate preflight rejection with a lost reply.
        const auto observedExchange=[&](const QByteArray &request,const QByteArray &positive,
                                       int timeout,QByteArray *response){
            bool sent=false;
            const auto result=exchange(request,positive,timeout,cancelled,response,&sent,nullptr,nullptr,true);
            if(immobiliserObservationInterrupted(result,sent,stop()))
                report.insert(QStringLiteral("interrupted"),true);
            if(immobiliserObservationUnresolved(result,sent)){
                m_mutationRecoveryRequired=true;
                report.insert(QStringLiteral("recovery_required"),true);
            }
            return result;
        };
        QByteArray reply;
        const auto status=observedExchange(QByteArray::fromHex("2124"),QByteArray::fromHex("6124"),400,&reply);
        if(status==Status::Positive&&!report.value(QStringLiteral("interrupted")).toBool()&&!stop())
            appendImmobiliserSecurityReply(reply,&report);
        if(status!=Status::Positive&&status!=Status::Negative)return finalise();
        if(report.value(QStringLiteral("interrupted")).toBool()||stop())return finalise();
        reply.clear();
        const auto inputs=observedExchange(QByteArray::fromHex("210f"),QByteArray::fromHex("610f"),400,&reply);
        if(inputs==Status::Positive&&!report.value(QStringLiteral("interrupted")).toBool()&&!stop())
            appendImmobiliserInputReply(reply,&report);
        if(inputs!=Status::Positive&&inputs!=Status::Negative)return finalise();
        if(report.value(QStringLiteral("interrupted")).toBool()||stop())return finalise();
        // The user explicitly requested ignition off. A fresh contrary
        // reading stops only this diagnostic test, never ECU connection.
        if(report.value(QStringLiteral("ignition_on")).toBool()){
            report.insert(QStringLiteral("signal_test_state"),QStringLiteral("contact_on"));
            return finalise();
        }
        // If the ECU does not export the contact state, retain it as
        // unavailable; the user has explicitly confirmed the physical step.
        QElapsedTimer timer;timer.start();
        runImmobiliserSignalTest(observedExchange,
            [&](){return timer.elapsed();},
            [&](int ms){
                QElapsedTimer gap;gap.start();
                return waitConnectionGap(ms,[&](){return gap.elapsed();},
                    [](int part){QThread::msleep(static_cast<unsigned long>(part));},stop);
            },stop,&report);
        if(report.value(QStringLiteral("signal_test_state")).toString()==QStringLiteral("interrupted"))
            report.insert(QStringLiteral("interrupted"),true);
        return finalise();
    }

    // Normal replacement-module association, on the already established
    // engine diagnostic session. The physical 5AS supplies its own EMS code.
    // A terminal result is not proof of persistence after ignition cycling.
    QVariantMap associateImmobiliser(const std::function<bool()> &cancelled)
    {
        QVariantMap report{{QStringLiteral("association"),true}};
        const auto stop=[&](){return cancelled()||!transportUsable();};
        const auto state=[&](const char *name){report.insert(QStringLiteral("signal_test_state"),QString::fromLatin1(name));};
        const auto finish=[&](){
            if(stop())report.insert(QStringLiteral("interrupted"),true);
            if(m_mutationRecoveryRequired)report.insert(QStringLiteral("recovery_required"),true);
            return report;
        };
        if(!prepareExplicitMutation(cancelled,true))return finish();
        bool learningSent=false;
        const auto observedExchange=[&](const QByteArray &request,const QByteArray &prefix,int timeout,QByteArray *response){
            bool sent=false;
            const auto result=exchange(request,prefix,timeout,cancelled,response,&sent,nullptr,nullptr,true);
            if(request==QByteArray::fromHex("31d1")){
                learningSent=sent;
                if(result==Status::Negative&&response->size()==3&&byte(*response,0)==0x7f&&byte(*response,1)==0x31)
                    learningSent=false; // terminal refusal, not accepted
            }
            if(immobiliserObservationInterrupted(result,sent,stop()))
                report.insert(QStringLiteral("interrupted"),true);
            if(immobiliserObservationUnresolved(result,sent))m_mutationRecoveryRequired=true;
            return result;
        };
        QByteArray reply;
        const auto speed=observedExchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),400,&reply);
        if(speed!=Status::Positive||!discreteEngineStopped(reply)||stop()){
            state("engine_not_confirmed_stopped");return finish();
        }
        report.insert(QStringLiteral("engine_stopped"),true);
        reply.clear();
        const auto input=observedExchange(QByteArray::fromHex("210f"),QByteArray::fromHex("610f"),400,&reply);
        if(input!=Status::Positive&&input!=Status::Negative)return finish();
        if(input==Status::Positive)appendImmobiliserInputReply(reply,&report);
        if(report.contains(QStringLiteral("ignition_on"))&&!report.value(QStringLiteral("ignition_on")).toBool()){
            state("contact_off");return finish();
        }
        if(stop())return finish();
        QElapsedTimer timer;timer.start();
        runImmobiliserSignalTest(observedExchange,[&](){return timer.elapsed();},
            [&](int ms){
                QElapsedTimer gap;gap.start();
                return waitConnectionGap(ms,[&](){return gap.elapsed();},
                    [](int part){QThread::msleep(static_cast<unsigned long>(part));},stop);
            },stop,&report,true);
        const bool terminal=report.value(QStringLiteral("signal_test_state")).toString()==QStringLiteral("completed");
        // Never repeat learning automatically or resume polling after an
        // unresolved state-changing transaction.
        if(learningSent&&(!terminal||stop()))m_mutationRecoveryRequired=true;
        if(!terminal||stop())return finish();
        reply.clear();
        const auto status=observedExchange(QByteArray::fromHex("2124"),QByteArray::fromHex("6124"),400,&reply);
        if(status==Status::Positive&&!stop())appendImmobiliserSecurityReply(reply,&report);
        report.insert(QStringLiteral("association_observed_now"),
            !stop()&&!m_mutationRecoveryRequired&&
            report.value(QStringLiteral("signal_test_result"),-1).toInt()==3&&
            report.value(QStringLiteral("security_status"),-1).toInt()==2);
        // Persistence requires the user's separate off/on cycle and
        // existing independent security observation; never claim it here.
        return finish();
    }

    // Experimental read-only transaction, isolated from normal acquisition.
    // Each field is returned only after a correlated fresh reply; the several
    // windows are sequential observations, not a simultaneous snapshot.
    QVariantMap readStoppedIacObservation(const std::function<bool()> &cancelled,bool runningWorkshop=false)
    {
        QVariantMap report;
        if(!isOpen()||cancelled()||!transportUsable())return report;
        QByteArray reply;
        const auto speed=exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),400,cancelled,&reply);
        const bool stopped=speed==Status::Positive&&discreteEngineStopped(reply);
        if(speed==Status::Positive)decodeMeasurement(0x09,reply,&m_values);
        report.insert(QStringLiteral("engine_stopped"),stopped);
        // Running-workshop preflight reads state/calibration only.
        // The default stopped-engine path and planIacMove are unchanged.
        const bool idleRunning=runningWorkshop&&speed==Status::Positive&&reply.size()>=4&&u16(reply,2)>=500&&u16(reply,2)<=1000;
        if((!stopped&&!idleRunning)||cancelled()||!transportUsable())return report;
        const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
        IacObservationLayout layout{};
        const bool mapped=documentedIacObservationLayout(identity,&layout);
        report.insert(QStringLiteral("firmware"),identity);
        report.insert(QStringLiteral("address_map_available"),mapped);
        QElapsedTimer observationTimer;observationTimer.start();
        const auto ordinary=[&](quint8 id,const QStringList &keys,const QString &suffix,QByteArray *received=nullptr){
            if(cancelled()||!transportUsable())return false;
            QByteArray request;request.append(char(0x21));request.append(char(id));
            QByteArray packet;
            const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
            const auto status=exchange(request,payloadPrefix(id),400,cancelled,&packet);
            if(status!=Status::Positive||cancelled()||!transportUsable())return false;
            if(!decodeMeasurement(id,packet,&m_values)||
               !appendFreshObservationFields(m_values,id,prior,keys,suffix,&report))return false;
            if(received)*received=packet;
            return true;
        };
        // Common observations also work with an unknown or absent RAM map.
        const auto position=[&](const QString &suffix){
            QByteArray packet;
            if(ordinary(0x12,{QStringLiteral("idle_steps")},suffix,&packet)&&packet.size()>=4){
                const quint16 raw=u16(packet,2);
                report.insert(QStringLiteral("_test2j_iac_estimated_half_steps")+suffix,raw>=0x8000?int(raw)-65536:int(raw));
                report.insert(QStringLiteral("_test2j_position_observation_offset_ms")+suffix,observationTimer.elapsed());
            }
        };
        position(QString());
        ordinary(0x14,{QStringLiteral("engine_status_raw"),QStringLiteral("idle_control_closed_loop"),
            QStringLiteral("engine_cranking"),QStringLiteral("engine_started"),QStringLiteral("engine_stopped")},QString());
        ordinary(0x15,{QStringLiteral("output_status_raw")},QString());
        ordinary(0x16,{QStringLiteral("purge_requested_percent")},QString());
        ordinary(0x18,{QStringLiteral("diagnostic_status_raw")},QString());
        if(mapped){
            // Observe the auxiliary overrides, not a physical output or DTC.
            const auto outputs=readDiscreteOutputForcing(cancelled);
            const auto auxiliary=auxiliaryOverrideObservation(outputs);
            for(auto it=auxiliary.cbegin();it!=auxiliary.cend();++it)report.insert(it.key(),it.value());
            const auto state=readIacControlState(cancelled);
            appendIacObservationState(&report,state);
            if(state.valid)report.insert(QStringLiteral("_test2j_IAC_state_offset_ms"),observationTimer.elapsed());
            const auto read=[&](const Ram2JRead &window,QVariantMap *out){
                if(!out||window.count==0||cancelled()||!transportUsable()||
                   identity!=MemsStructuredSample::ramIdentity2J(m_values))return false;
                if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
                if(!consumeBeforeRam(m_receive,m_lastSent,m_ram,identity,&m_values)||
                   cancelled()||!transportUsable()||m_serial.bytesAvailable()!=0)return false;
                const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
                const auto request=m_ram.beginObservationRead(identity,window,&m_values);
                if(request.isEmpty())return false;
                QByteArray packet;bool sent=false;
                const auto status=exchange(request,QByteArray::fromHex("63"),400,cancelled,&packet,&sent);
                if(status==Status::Timeout)m_ram.finishTimeout(sent,&m_values);
                if(status!=Status::Positive||cancelled()||!transportUsable()||identity!=MemsStructuredSample::ramIdentity2J(m_values))return false;
                const auto sequence=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
                const auto fields=m_values.value(QStringLiteral("_measurement_field_sequence")).toMap();
                const auto available=m_values.value(QStringLiteral("_measurement_available")).toMap();
                if(sequence<=prior)return false;
                for(const auto &field:window.fields)
                    if(!available.value(field.key).toBool()||fields.value(field.key).toULongLong()!=sequence)return false;
                QVariantMap decoded;
                if(!decodeRam2JRead(window,packet,&decoded))return false;
                for(const auto &field:window.fields)out->insert(field.key,decoded.value(field.key));
                return true;
            };
            // A passive C1 read can contain an old result, even if never tested
            // in this session. Keep it raw and explicitly not fresh from a test.
            report.insert(QStringLiteral("_test2j_C1_current_test_confirmed"),false);
            read(documentedStoredCoilResultRead(identity),&report);
            // Raw timer units and state bytes: no promise of physical duration.
            read(observationWord(QStringLiteral("_test2j_timer_raw"),layout.counter,2,false),&report);
            read(observationWord(QStringLiteral("_test2j_timer_command"),layout.command,1),&report);
            read(observationWord(QStringLiteral("_test2j_timer_state"),layout.state,1),&report);
            // Lot 110: selected, forced, commanded and estimated positions are distinct.
            for(const auto &window:documentedRam2JReads(identity)){
                Ram2JRead positionWindow=window;positionWindow.fields.clear();
                for(const auto &field:window.fields)
                    if(field.key==QStringLiteral("iac_forced_position_steps")||field.key==QStringLiteral("iac_selected_position_steps")||field.key==QStringLiteral("iac_commanded_position_steps"))positionWindow.fields.append(field);
                if(positionWindow.fields.size()==3){read(positionWindow,&report);break;}
            }
            read(observationWord(QStringLiteral("_test2j_iac_demanded_half_steps"),layout.demanded,2,false),&report);
            const auto pointer=observationWord(QStringLiteral("_test2j_calibration_pointer"),layout.pointer,4);
            QVariantMap before,after,calibration;
            if(read(pointer,&before)){
                const quint32 base=before.value(pointer.fields.first().key).toUInt();
                const auto word=[&](const QString &key,quint16 offset){read(activeCalibrationWord(key,base,offset),&calibration);};
                word(QStringLiteral("_test2j_course_raw_half_steps"),layout.course);
                word(QStringLiteral("_test2j_speed_raw_steps_s"),layout.speed);
                word(QStringLiteral("_test2j_calibration_force_raw"),layout.force);
                word(QStringLiteral("_test2j_timeout_calibration_raw"),layout.timeout);
                word(QStringLiteral("_test2j_C2_calibration_raw"),layout.c2);
                if(read(pointer,&after)&&before==after&&identity==MemsStructuredSample::ramIdentity2J(m_values)){
                    report.insert(QStringLiteral("calibration_pointer_stable"),true);
                    for(auto it=calibration.cbegin();it!=calibration.cend();++it)report.insert(it.key(),it.value());
                }else{
                    report.insert(QStringLiteral("calibration_pointer_stable"),false);
                    auto available=m_values.value(QStringLiteral("_measurement_available")).toMap();
                    for(auto it=calibration.cbegin();it!=calibration.cend();++it)available.insert(it.key(),false);
                    m_values.insert(QStringLiteral("_measurement_available"),available);
                }
            }
            // Compare only observations from the same established address map.
            if(identity==MemsStructuredSample::ramIdentity2J(m_values)){
                const auto finalState=readIacControlState(cancelled);
                appendIacObservationState(&report,finalState,QStringLiteral("_after"));
                if(finalState.valid)report.insert(QStringLiteral("_test2j_IAC_state_offset_ms_after"),observationTimer.elapsed());
            }
        } // documented address-dependent observations only
        position(QStringLiteral("_after"));
        reply.clear();
        if(!cancelled()&&transportUsable()&&exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),400,cancelled,&reply)==Status::Positive){
            decodeMeasurement(0x09,reply,&m_values);
            report.insert(QStringLiteral("engine_stopped_after"),discreteEngineStopped(reply));
        }
        report.insert(QStringLiteral("_test2j_observation_elapsed_ms"),observationTimer.elapsed());
        report.insert(QStringLiteral("interrupted"),cancelled()||!transportUsable());
        return report;
    }


    // DDBR5201/5203: read actual 61 replies on the exclusive serial owner.
    // These are current observations, not the result of the automatic B2 test.
    QVariantMap readIdleWorkshopSnapshot(const std::function<bool()> &stop,bool includeCorrection,bool positionFirst=false,bool includeTemperature=false)
    {
        QVariantMap out;
        const auto read=[&](quint8 id,const QStringList &keys,int minimum){
            if(stop()||!transportUsable())return false;
            QByteArray request;request.append(char(0x21));request.append(char(id));
            QByteArray reply;
            const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
            if(exchange(request,payloadPrefix(id),400,stop,&reply,nullptr,nullptr,nullptr,true)!=Status::Positive||
               stop()||reply.size()<minimum||(id==0x3a&&!fullLearnedSettings(reply)))return false;
            if(!decodeMeasurement(id,reply,&m_values))return false;
            QVariantMap fields;
            if(!appendFreshObservationFields(m_values,id,prior,keys,QString(),&fields))return false;
            for(const auto &key:keys){
                const auto tagged=QStringLiteral("_test2j_")+key;
                if(!fields.contains(tagged))return false;
                out.insert(key,fields.value(tagged));
            }
            return true;
        };
        const auto position=[&](){return read(0x12,{QStringLiteral("idle_steps")},4);};
        // For B2 the RPM measurement must follow the actual position,
        // never precede the arrival at the last target.
        bool complete=(!positionFirst||position())&&read(0x09,{QStringLiteral("rpm")},4)&&
            read(0x0f,{QStringLiteral("throttle_closed"),QStringLiteral("ac_requested")},3)&&
            read(0x15,{QStringLiteral("output_request_radiator_fan"),QStringLiteral("output_request_auxiliary_fan"),
                      QStringLiteral("output_request_engine_bay_fan"),QStringLiteral("output_request_ac")},4)&&
            (positionFirst||position());
        if(complete&&includeCorrection)complete=read(0x14,{QStringLiteral("idle_control_closed_loop")},3)&&
            read(0x21,{QStringLiteral("rpm_error")},4)&&read(0x3a,{QStringLiteral("idle_target_correction_rpm")},8);
        // Only the passive diagnostic needs additional temperature reads.
        // Leave the active B2/B5 sequence and its timing unchanged.
        if(complete&&includeTemperature)complete=read(0x01,{QStringLiteral("coolant_c")},4)&&
            read(0x02,{QStringLiteral("oil_c")},4);
        out.insert(QStringLiteral("complete"),complete&&!stop());
        return out;
    }

    QVariantMap observeIdleWorkshop(const std::function<bool()> &cancelled)
    {
        QVariantMap report;
        if(!prepareExplicitMutation(cancelled,true))return report;
        const auto stop=[&](){return cancelled()||!transportUsable();};
        report=readIdleWorkshopSnapshot(stop,true,false,true);
        // Qualify the temperature prerequisite against a new fault response,
        // never the GUI cache. Do not equate historical faults to active ones.
        if(report.value(QStringLiteral("complete")).toBool()&&!stop()){
            const QByteArray request=QByteArray::fromHex("2119");
            QByteArray reply;
            const auto prior=m_values.value(QStringLiteral("_faults_receipt_sequence")).toULongLong();
            const auto startedAt=QDateTime::currentMSecsSinceEpoch();
            const auto status=exchange(request,payloadPrefix(0x19),400,stop,&reply,nullptr,nullptr,nullptr,true);
            if((status==Status::Positive||status==Status::StoppedPositive)&&isFaultPayload(reply)){
                noteFaultReadSuccess(&m_values,reply,faultReadComplete(reply));
                m_faults=decodeFaults(reply);
                if(status==Status::Positive&&!stop()&&workshopFreshFaultRead(m_values,QDateTime::currentMSecsSinceEpoch(),prior,startedAt)){
                    report.insert(QStringLiteral("thermal_faults_current"),true);
                    report.insert(QStringLiteral("thermal_faults_raw"),QString::fromLatin1(reply.toHex()));
                }else if(stop()||status==Status::StoppedPositive)noteFaultReadFailure(&m_values);
            }else{
                noteFaultReadFailure(&m_values);
                if(status==Status::Negative||status==Status::StoppedNegative)retainReadRefusal(&m_values,request,reply);
            }
        }
        report.insert(QStringLiteral("interrupted"),stop());
        // DDBR5201 distinguishes an error >50 rpm from the 200 rpm active test.
        if(report.value(QStringLiteral("complete")).toBool()&&report.value(QStringLiteral("rpm")).toInt()>0)
            report.insert(QStringLiteral("rpm_error_outside_reference"),
                          qAbs(report.value(QStringLiteral("rpm_error")).toInt())>50);
        return report;
    }

    // DDBR5201/DAVP0058: +1 step, interval 150 ms, vehicle limit
    // 13/25/50 steps, expected rise 200 rpm, 2 s final settling.
    // Extra host guards below limit a running-engine test; they are not OEM limits.
    QVariantMap runIdleStepperWorkshop(int stepLimit,const std::function<bool()> &cancelled,
                                       const std::function<void(QVariantMap)> &observed)
    {
        QVariantMap report;
        report.insert(QStringLiteral("force_submitted"),false);
        report.insert(QStringLiteral("release_verified"),false);
        report.insert(QStringLiteral("active_samples"),0);
        const auto reason=[&](const char *why){report.insert(QStringLiteral("reason"),QString::fromLatin1(why));};
        const auto stop=[&](){return cancelled()||!transportUsable();};
        if((stepLimit!=13&&stepLimit!=25&&stepLimit!=50)||!prepareExplicitMutation(stop,true)){
            reason("preflight_unavailable");return report;
        }
        const auto safe=[&](const QVariantMap &s,int maximum){
            return s.value(QStringLiteral("complete")).toBool()&&s.value(QStringLiteral("rpm")).toInt()>=500&&
                s.value(QStringLiteral("rpm")).toInt()<=maximum&&s.value(QStringLiteral("idle_steps")).toDouble()>=0&&
                s.value(QStringLiteral("throttle_closed")).toBool()&&!s.value(QStringLiteral("ac_requested")).toBool()&&
                !s.value(QStringLiteral("output_request_ac")).toBool()&&!s.value(QStringLiteral("output_request_radiator_fan")).toBool()&&
                !s.value(QStringLiteral("output_request_auxiliary_fan")).toBool()&&!s.value(QStringLiteral("output_request_engine_bay_fan")).toBool();
        };
        auto initial=readIdleWorkshopSnapshot(stop,true);
        report.insert(QStringLiteral("initial"),initial);
        if(!safe(initial,1000)||!initial.value(QStringLiteral("idle_control_closed_loop")).toBool()||
           initial.value(QStringLiteral("idle_target_correction_rpm")).toInt()!=0){
            reason("idle_conditions_or_zero_offset_not_confirmed");return report;
        }
        const auto calibration=readStoppedIacObservation(stop,true);
        const int course=calibration.value(QStringLiteral("_test2j_course_raw_half_steps")).toInt();
        const int timeout=calibration.value(QStringLiteral("_test2j_timeout_calibration_raw")).toInt();
        if(!calibration.value(QStringLiteral("calibration_pointer_stable")).toBool()||course<=0||course>32767||
           !calibration.contains(QStringLiteral("_test2j_calibration_force_raw"))||
           calibration.value(QStringLiteral("_test2j_calibration_force_raw")).toInt()!=65535||timeout<30||timeout>100){
            reason("active_calibration_or_safe_timeout_not_confirmed");return report;
        }
        QElapsedTimer baselineClock;baselineClock.start();
        const auto baselineStop=[&](){return stop()||baselineClock.elapsed()>=8000;};
        int sum=0,low=32767,high=0;
        for(int i=0;i<10;++i){
            QElapsedTimer sampleClock;sampleClock.start();
            initial=readIdleWorkshopSnapshot(baselineStop,false);
            if(!safe(initial,1000)){reason("idle_conditions_lost");return report;}
            const int rpm=initial.value(QStringLiteral("rpm")).toInt();
            sum+=rpm;low=qMin(low,rpm);high=qMax(high,rpm);
            while(!baselineStop()&&sampleClock.elapsed()<200)QThread::msleep(10);
        }
        if(baselineStop()||high-low>50){reason("idle_baseline_unstable");return report;}
        const double baseline=sum/10.0;
        report.insert(QStringLiteral("baseline_rpm"),baseline);
        QByteArray reply;
        if(exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),400,stop,&reply,
                    nullptr,nullptr,nullptr,true)!=Status::Positive||!discreteSessionGranted(reply)){
            reason("session_not_confirmed");return report;
        }
        const auto mask=readDiscreteOutputForcing(stop);
        const auto state=readIacControlState(stop);
        initial=readIdleWorkshopSnapshot(stop,true);
        report.insert(QStringLiteral("initial"),initial);
        if(!mask.valid||mask.mask!=0||!state.normalSelectionConfirmed()||state.otherOutputForced||
           !safe(initial,1000)||!initial.value(QStringLiteral("idle_control_closed_loop")).toBool()||
           initial.value(QStringLiteral("idle_target_correction_rpm")).toInt()!=0||
           qAbs(initial.value(QStringLiteral("rpm")).toDouble()-baseline)>50||
           !prepareExplicitMutation(stop,true)){
            reason("initial_state_changed_or_unavailable");return report;
        }
        const double rawPosition=initial.value(QStringLiteral("idle_steps")).toDouble()*2.0;
        const int first=int(rawPosition);
        if(rawPosition!=double(first)||first<0||first+2>course){reason("no_calibrated_opening_available");return report;}
        const int limit=qMin(stepLimit,(course-first)/2);
        report.insert(QStringLiteral("requested_step_limit"),stepLimit);
        report.insert(QStringLiteral("calibrated_step_limit"),limit);
        report.insert(QStringLiteral("initial_half_steps"),first);
        const auto send=[&](const QByteArray &request,const std::function<bool()> &halt){
            DiscreteCommandReceipt receipt;
            QByteArray response;
            const auto status=exchange(request,QByteArray::fromHex("70b2"),400,halt,&response,
                                       &receipt.mayHaveSent,nullptr,nullptr,true);
            receipt.response=response;
            receipt.acknowledged=(status==Status::Positive||status==Status::StoppedPositive)&&iacCommandAcknowledged(response);
            receipt.refused=(status==Status::Negative||status==Status::StoppedNegative)&&
                response.size()==3&&byte(response,0)==0x7f&&byte(response,1)==0x30&&byte(response,2)!=0x78;
            return receipt;
        };
        QElapsedTimer clock;clock.start();
        const auto timedStop=[&](){return stop()||clock.elapsed()>=15000;};
        bool possibleForce=false,uncertain=false,rise=false,limitObserved=false;
        IacControlReadback active;
        double maxRpm=baseline;
        int count=0,lastPosition=first;
        QVariantList samples;
        reason("time_or_step_limit");
        for(int i=1;i<=limit&&!timedStop();++i){
            const int target=first+2*i;
            QElapsedTimer interval;interval.start();
            const auto receipt=send(iacForceRequest(target,course),timedStop);
            possibleForce=possibleForce||(receipt.mayHaveSent&&!receipt.refused);
            uncertain=uncertain||(receipt.mayHaveSent&&!receipt.acknowledged&&!receipt.refused);
            report.insert(QStringLiteral("force_submitted"),possibleForce);
            if(!receipt.acknowledged||timedStop()){reason(receipt.refused?"force_refused":"force_ack_unconfirmed");break;}
            // The final negative result requires the full native step
            // interval, actual target position and a later RPM reading.
            if(i==limit)while(!timedStop()&&interval.elapsed()<150)QThread::msleep(10);
            if(timedStop()||interval.elapsed()>=timeout*10-100){reason("native_expiry_budget");break;}
            auto sample=readIdleWorkshopSnapshot(timedStop,false,true);
            if(!safe(sample,1300)){reason("idle_conditions_or_speed_limit_lost");break;}
            const auto current=readIacControlState(timedStop);
            if(!current.exclusiveDiagnosticForce()){reason("active_override_not_confirmed");break;}
            active=current;
            const double half=sample.value(QStringLiteral("idle_steps")).toDouble()*2.0;
            if(half!=double(int(half))||half<first||half>target||half<lastPosition){
                reason("position_not_progressing_safely");break;
            }
            lastPosition=int(half);
            const double rpm=sample.value(QStringLiteral("rpm")).toDouble();
            maxRpm=qMax(maxRpm,rpm);
            sample.insert(QStringLiteral("target_half_steps"),target);
            sample.insert(QStringLiteral("elapsed_ms"),clock.elapsed());
            sample.insert(QStringLiteral("rpm_rise"),rpm-baseline);
            samples.append(sample);report.insert(QStringLiteral("last"),sample);
            ++count;report.insert(QStringLiteral("active_samples"),count);
            if(observed)observed(sample);
            if(rpm-baseline>=200&&lastPosition>first){rise=true;reason("rpm_rise_reached");break;}
            if(i==limit){limitObserved=lastPosition==target;reason(limitObserved?"step_limit_observed":"target_not_observed");break;}
            while(!timedStop()&&interval.elapsed()<150)QThread::msleep(10);
            // Do not renew after the native expiry budget, or while position
            // has not yet reached the preceding commanded step.
            if(interval.elapsed()>=timeout*10-100||lastPosition!=target){reason("native_expiry_or_position_budget");break;}
        }
        report.insert(QStringLiteral("samples"),samples);
        report.insert(QStringLiteral("peak_rpm"),maxRpm);
        report.insert(QStringLiteral("rpm_rise"),maxRpm-baseline);
        report.insert(QStringLiteral("rpm_rise_reached"),rise);
        report.insert(QStringLiteral("step_limit_observed"),limitObserved&&limit==stepLimit);
        if(cancelled())reason("operator_stop");
        // Cleanup is independent of cancellation. No repeat after ambiguity.
        if(possibleForce){
            QElapsedTimer cleanupClock;cleanupClock.start();
            const auto cleanup=[&](){return !transportUsable()||cleanupClock.elapsed()>=3500;};
            bool released=false;
            if(prepareExplicitMutation(cleanup,true)){
                const auto beforeRelease=readIacControlState(cleanup);
                if(!uncertain&&iacNaturalReleaseVerified(true,active,beforeRelease)&&!beforeRelease.otherOutputForced)released=true;
                else{
                    const auto outcome=completeIacRelease(uncertain,
                        [&](){return prepareExplicitMutation(cleanup,true);},
                        [&](const QByteArray &request){return send(request,cleanup);},
                        [&](){return readIacControlState(cleanup);});
                    report.insert(QStringLiteral("release_ack"),outcome.receipt.acknowledged);
                    released=outcome.verified&&!outcome.state.otherOutputForced;
                }
            }
            report.insert(QStringLiteral("release_verified"),released);
            if(!released){
                m_discreteRecoveryRequired=true;m_ramRecoveryUnsafeAfterActuation=true;
                report.insert(QStringLiteral("recovery_required"),true);
            }else if(!stop()){
                QElapsedTimer settle;settle.start();
                while(!stop()&&settle.elapsed()<2000)QThread::msleep(25);
                if(!stop()){
                    // DDBR5201 PERFORMTEST: 200 ms / 10 samples / 0..1000 rpm.
                    // DAVP0058 evaluates a final mean after the 2 s settling period.
                    // Keep the host safety and return-to-baseline checks separate.
                    QElapsedTimer finalClock;finalClock.start();
                    const auto finalStop=[&](){return stop()||finalClock.elapsed()>=8000;};
                    QVariantMap final;
                    QVariantList finalSamples;
                    int finalSum=0;
                    bool finalValid=true;
                    for(int i=0;i<10;++i){
                        if(finalStop()){finalValid=false;break;}
                        QElapsedTimer sampleClock;sampleClock.start();
                        final=readIdleWorkshopSnapshot(finalStop,i==9);
                        if(!safe(final,1000)){finalValid=false;break;}
                        finalSum+=final.value(QStringLiteral("rpm")).toInt();
                        finalSamples.append(final);
                        while(i<9&&!finalStop()&&sampleClock.elapsed()<200)QThread::msleep(10);
                    }
                    report.insert(QStringLiteral("final"),final);
                    report.insert(QStringLiteral("final_samples"),finalSamples);
                    report.insert(QStringLiteral("final_sample_count"),finalSamples.size());
                    finalValid=finalValid&&!finalStop()&&finalSamples.size()==10;
                    bool finalMeanWithin=false;
                    bool meanRestored=false;
                    if(finalValid){
                        const double finalMean=finalSum/10.0;
                        finalMeanWithin=finalMean>=0&&finalMean<=1000;
                        meanRestored=qAbs(finalMean-baseline)<=50;
                        report.insert(QStringLiteral("final_mean_rpm"),finalMean);
                        report.insert(QStringLiteral("final_mean_within_constructor_range"),finalMeanWithin);
                    }
                    const bool restored=finalValid&&meanRestored&&safe(final,1000)&&
                        final.value(QStringLiteral("idle_control_closed_loop")).toBool()&&
                        final.value(QStringLiteral("idle_target_correction_rpm")).toInt()==0&&
                        qAbs(final.value(QStringLiteral("rpm")).toDouble()-baseline)<=50;
                    report.insert(QStringLiteral("idle_restored"),restored);
                    report.insert(QStringLiteral("complete"),restored&&finalMeanWithin&&(rise||(limitObserved&&limit==stepLimit)));
                    if(!finalValid)reason("final_idle_sampling_incomplete");
                }
            }
        }
        report.insert(QStringLiteral("interrupted"),stop());
        return report;
    }

    // DDBR5203/DAVP0065 uses IOControl B5; the equivalent 30 B5 FF is
    // independently established by the MEMS Mapper path. Keep the existing
    // B2 stopped-engine controls separate. No write to the learned base word.
    QVariantMap runThrottleStopWorkshop(const std::function<bool()> &cancelled,
                                         const std::function<void(QVariantMap)> &observed)
    {
        QVariantMap report;
        report.insert(QStringLiteral("force_submitted"),false);
        report.insert(QStringLiteral("release_verified"),false);
        report.insert(QStringLiteral("idle_restored"),false);
        report.insert(QStringLiteral("active_samples"),0);
        const auto reason=[&](const char *why){report.insert(QStringLiteral("reason"),QString::fromLatin1(why));};
        const auto stop=[&](){return cancelled()||!transportUsable();};
        if(!prepareExplicitMutation(stop,true)){reason("preflight_unavailable");return report;}
        auto sample=readIdleWorkshopSnapshot(stop,true);
        report.insert(QStringLiteral("initial"),sample);
        const auto safe=[&](const QVariantMap &s){
            // Deliberately conservative host guard for a running-engine test.
            // Not a general ECU/firmware limit or a manufacturer pass threshold.
            return s.value(QStringLiteral("complete")).toBool()&&
                s.value(QStringLiteral("rpm")).toInt()>500&&s.value(QStringLiteral("rpm")).toInt()<=1000&&
                s.value(QStringLiteral("idle_steps")).toDouble()>=0&&
                s.value(QStringLiteral("throttle_closed")).toBool()&&
                !s.value(QStringLiteral("ac_requested")).toBool()&&
                !s.value(QStringLiteral("output_request_ac")).toBool()&&
                !s.value(QStringLiteral("output_request_radiator_fan")).toBool()&&
                !s.value(QStringLiteral("output_request_auxiliary_fan")).toBool()&&
                !s.value(QStringLiteral("output_request_engine_bay_fan")).toBool();
        };
        if(!safe(sample)||sample.value(QStringLiteral("idle_target_correction_rpm")).toInt()!=0){
            reason("idle_conditions_or_zero_offset_not_confirmed");return report;
        }
        QByteArray reply;
        if(exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),400,stop,&reply,
                    nullptr,nullptr,nullptr,true)!=Status::Positive||!discreteSessionGranted(reply)){
            reason("session_not_confirmed");return report;
        }
        const auto baseline=readDiscreteOutputForcing(stop);
        // B5 may expire globally; no other overrides may be active. A fresh
        // independent mask is required before force and again after release.
        if(!baseline.valid||baseline.mask!=0){reason("existing_force_or_unavailable");return report;}
        constexpr quint32 b5Bit=quint32(1u)<<21;
        QElapsedTimer clock;clock.start();
        const auto timedStop=[&](){return stop()||clock.elapsed()>=15000;};
        bool possibleForce=false;
        int count=0;
        reason("time_limit");
        while(!timedStop()&&count<60){
            sample=readIdleWorkshopSnapshot(timedStop,false);
            report.insert(QStringLiteral("last"),sample);
            if(!safe(sample)){reason("idle_conditions_lost");break;}
            if(timedStop())break;
            reply.clear();bool sent=false;
            const auto status=exchange(QByteArray::fromHex("30b5ff"),QByteArray::fromHex("70b5"),400,
                                        timedStop,&reply,&sent,nullptr,nullptr,true);
            const bool refused=(status==Status::Negative||status==Status::StoppedNegative)&&
                reply.size()==3&&byte(reply,0)==0x7f&&byte(reply,1)==0x30&&byte(reply,2)!=0x78;
            possibleForce=possibleForce||(sent&&!refused);
            report.insert(QStringLiteral("force_submitted"),possibleForce);
            if(status!=Status::Positive||reply!=QByteArray::fromHex("70b5")){
                reason(refused?"force_refused":"force_ack_unconfirmed");break;
            }
            // Display measurements acquired after the accepted force, not the preflight sample.
            sample=readIdleWorkshopSnapshot(timedStop,false);
            report.insert(QStringLiteral("last"),sample);
            if(!safe(sample)){reason("idle_conditions_lost_after_force");break;}
            const auto forced=readDiscreteOutputForcing(timedStop);
            if(!forced.valid||forced.mask!=b5Bit||(forced.value&b5Bit)==0){
                reason("active_override_not_confirmed");break;
            }
            ++count;report.insert(QStringLiteral("active_samples"),count);
            sample.insert(QStringLiteral("b5_override_confirmed"),true);
            sample.insert(QStringLiteral("elapsed_ms"),clock.elapsed());
            report.insert(QStringLiteral("last_confirmed"),sample);
            if(observed)observed(sample);
            if(!timedStop())QThread::msleep(25);
        }
        if(cancelled())reason("operator_stop");
        // Even after the dialog closes, the serial owner performs bounded
        // cleanup. An ACK alone cannot certify release (B5 may reject 00).
        if(possibleForce){
            QElapsedTimer cleanupClock;cleanupClock.start();
            const auto cleanup=[&](){return !transportUsable()||cleanupClock.elapsed()>=3500;};
            bool released=false;
            if(prepareExplicitMutation(cleanup,true)){
                QByteArray releaseReply;
                const auto releaseStatus=exchange(QByteArray::fromHex("30b500"),QByteArray::fromHex("70b5"),400,
                    cleanup,&releaseReply,nullptr,nullptr,nullptr,true);
                report.insert(QStringLiteral("release_ack"),releaseStatus==Status::Positive&&releaseReply==QByteArray::fromHex("70b5"));
                // Allow the separately documented natural expiry to take
                // effect; the elapsed delay itself is never release proof.
                while(!cleanup()&&cleanupClock.elapsed()<1000)QThread::msleep(25);
                if(!cleanup()&&prepareExplicitMutation(cleanup,true)){
                    const auto finalMask=readDiscreteOutputForcing(cleanup);
                    released=finalMask.valid&&finalMask.mask==0;
                    if(finalMask.valid)report.insert(QStringLiteral("final_force_mask"),qulonglong(finalMask.mask));
                }
            }
            report.insert(QStringLiteral("release_verified"),released);
            if(!released){
                m_discreteRecoveryRequired=true;m_ramRecoveryUnsafeAfterActuation=true;
                report.insert(QStringLiteral("recovery_required"),true);
            }else{
                // Finishing the adjustment requests cancellation too. Once
                // release is proved, perform a bounded read-only verification
                // independently of that request, never renew the override.
                QElapsedTimer settle;settle.start();
                const auto verifyStop=[&](){return !transportUsable()||settle.elapsed()>=6000;};
                while(!verifyStop()&&settle.elapsed()<2000)QThread::msleep(25);
                if(!verifyStop()&&prepareExplicitMutation(verifyStop,true)){
                    const auto final=readIdleWorkshopSnapshot(verifyStop,true);
                    report.insert(QStringLiteral("final"),final);
                    const bool restored=safe(final)&&final.value(QStringLiteral("idle_control_closed_loop")).toBool()&&
                        final.value(QStringLiteral("idle_target_correction_rpm")).toInt()==0;
                    report.insert(QStringLiteral("idle_restored"),restored);
                }
            }
        }
        report.insert(QStringLiteral("interrupted"),stop());
        return report;
    }

    // Dedicated B2 transaction, called by the existing IAC controls for 2J.
    // These controls must not dispatch ROSCO commands to this protocol.
    QVariantMap testIacMove(IacTargetMode mode,int requested,const std::function<bool()> &cancelled,
                            const std::function<void(int)> &positionObserved={})
    {
        QVariantMap report;
        report.insert(QStringLiteral("recovery_required"),manualReconnectRequiredAfterActuation());
        if(!prepareExplicitMutation(cancelled,true))return report;
        QByteArray reply;
        if(exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),400,cancelled,&reply,
                    nullptr,nullptr,nullptr,true)!=Status::Positive||!discreteSessionGranted(reply)){
            report.insert(QStringLiteral("reason"),QStringLiteral("session_not_confirmed"));return report;
        }
        const auto initial=readStoppedIacObservation(cancelled);
        report.insert(QStringLiteral("initial"),initial);
        const auto plan=planIacMove(initial,mode,requested);
        if(!plan.valid){
            report.insert(QStringLiteral("reason"),QStringLiteral("safe_calibrated_target_not_confirmed"));return report;
        }
        report.insert(QStringLiteral("target_half_steps"),plan.targetHalfSteps);
        // Natural timeout is global: do not disturb other existing overrides.
        const auto outputs=readDiscreteOutputForcing(cancelled);
        if(!outputs.valid||outputs.mask!=0){
            report.insert(QStringLiteral("reason"),QStringLiteral("existing_force_or_unavailable"));return report;
        }
        const auto position=[&](const std::function<bool()> &stop,int *raw){
            QByteArray packet;
            if(exchange(QByteArray::fromHex("2112"),QByteArray::fromHex("6112"),400,stop,&packet,
                        nullptr,nullptr,nullptr,true)!=Status::Positive||packet.size()<4)return false;
            return publishIacPositionReadback(packet,&m_values,raw,positionObserved);
        };
        reply.clear();
        const auto state=readIacControlState(cancelled);
        int current=0;
        if(!state.normalSelectionConfirmed()||!state.noMovementReported()||
           !position(cancelled,&current)||current!=plan.initialHalfSteps||
           exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),400,cancelled,&reply,
                    nullptr,nullptr,nullptr,true)!=Status::Positive||!discreteEngineStopped(reply)||
           !prepareExplicitMutation(cancelled,true)){
            report.insert(QStringLiteral("reason"),QStringLiteral("initial_state_changed_or_unavailable"));return report;
        }
        const auto send=[&](const QByteArray &request,const std::function<bool()> &stop){
            DiscreteCommandReceipt receipt;
            QByteArray response;
            const auto status=exchange(request,QByteArray::fromHex("70b2"),400,stop,&response,
                                       &receipt.mayHaveSent,nullptr,nullptr,true);
            receipt.response=response;
            receipt.acknowledged=(status==Status::Positive||status==Status::StoppedPositive)&&iacCommandAcknowledged(response);
            receipt.refused=(status==Status::Negative||status==Status::StoppedNegative)&&
                response.size()==3&&byte(response,0)==0x7f&&byte(response,1)==0x30&&byte(response,2)!=0x78;
            return receipt;
        };
        const auto record=[&](const QString &key,const DiscreteCommandReceipt &r){
            report.insert(key,QVariantMap{{QStringLiteral("may_have_sent"),r.mayHaveSent},
                {QStringLiteral("acknowledged"),r.acknowledged},{QStringLiteral("refused"),r.refused},
                {QStringLiteral("ack_ambiguous"),r.acknowledgementAmbiguous},
                {QStringLiteral("response_hex"),QString::fromLatin1(r.response.toHex().toUpper())}});
        };
        QElapsedTimer hold;hold.start();
        const auto forceRequest=iacForceRequest(plan.targetHalfSteps,plan.courseHalfSteps);
        const auto start=send(forceRequest,cancelled);
        record(QStringLiteral("start"),start);
        report.insert(QStringLiteral("start_exchange_end_ms"),hold.elapsed());
        bool uncertain=start.mayHaveSent&&!start.acknowledged&&!start.refused;
        IacControlReadback active,beforeRelease;
        int renewalCount=0,furthest=plan.initialHalfSteps;
        bool targetObserved=false;
        QVariantList samples;
        QString renewalReason=QStringLiteral("start_not_confirmed");
        const int timeoutRaw=initial.value(QStringLiteral("_test2j_timeout_calibration_raw")).toInt();
        const bool maintain=mode==IacTargetMode::CalibratedQuarter;
        const int deadline=maintain?iacMaintainedDeadlineMs():iacFirstHoldDeadlineMs();
        QVariantList renewalHistory;
        qint64 firstTargetMs=-1,lastTargetMs=-1;
        report.insert(QStringLiteral("maintenance_requested"),maintain);
        report.insert(QStringLiteral("host_force_deadline_ms"),deadline);
        const auto sample=[&](int observed){
            samples.append(QVariantMap{{QStringLiteral("elapsed_ms"),hold.elapsed()},
                {QStringLiteral("estimated_half_steps"),observed}});
            if(iacProgressTowardTarget(plan,furthest,observed))furthest=observed;
            if(observed==plan.targetHalfSteps){
                targetObserved=true;
                if(firstTargetMs<0)firstTargetMs=hold.elapsed();
                lastTargetMs=hold.elapsed();
            }
        };
        // This stop predicate is only for observations/renewal, never for cleanup.
        const auto observeStop=[&](){return cancelled()||!transportUsable()||hold.elapsed()>=deadline;};
        if(maintain&&start.acknowledged&&!observeStop()){
            active=readIacControlState(observeStop);
            appendIacObservationState(&report,active,QStringLiteral("_during"));
            if(active.valid)report.insert(QStringLiteral("during_state_ms"),hold.elapsed());
            int observed=0,previous=plan.initialHalfSteps,counter=0;
            bool monitor=active.exclusiveDiagnosticForce()&&!observeStop()&&position(observeStop,&observed);
            IacControlReadback snapshot=active;
            auto prior=start;
            qint64 lastTxMs=0,counterReadStartMs=0,counterReadEndMs=0;
            const auto stoppedEngine=[&](const std::function<bool()> &stop){
                QByteArray rpm;
                return !stop()&&exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),
                    400,stop,&rpm,nullptr,nullptr,nullptr,true)==Status::Positive&&discreteEngineStopped(rpm);
            };
            bool stopped=false;
            if(monitor){
                sample(observed);
                report.insert(QStringLiteral("position_during_half_steps"),observed);
                report.insert(QStringLiteral("position_during_ms"),hold.elapsed());
                stopped=stoppedEngine(observeStop);
                counterReadStartMs=hold.elapsed();
                monitor=stopped&&!observeStop()&&readIacRemainingCounter(observeStop,&counter);
                counterReadEndMs=hold.elapsed();
                renewalReason=monitor?QStringLiteral("insufficient_budget_or_state"):
                    QStringLiteral("engine_or_counter_unavailable");
            }else renewalReason=QStringLiteral("active_state_or_position_unavailable");
            while(monitor&&!observeStop()){
                const auto budget=[&](){return iacRenewalRemainingFromMs(timeoutRaw,counter,lastTxMs,
                    counterReadStartMs,hold.elapsed());};
                const auto allowed=[&](bool stop){return iacMaintainedRenewalAllowed(plan,prior,snapshot,
                    previous,observed,stopped,stop,renewalCount,hold.elapsed(),budget());};
                if(!allowed(observeStop())){
                    renewalReason=QStringLiteral("maintenance_limit_budget_or_state");break;
                }
                const qint64 expiry=hold.elapsed()+budget();
                const auto renewStop=[&](){return observeStop()||hold.elapsed()>=expiry-10;};
                if(renewStop()||!prepareExplicitMutation(renewStop)||!allowed(renewStop())){
                    renewalReason=QStringLiteral("maintenance_preflight_or_budget");break;
                }
                const qint64 tx=hold.elapsed();
                const auto remaining=budget();
                ++renewalCount;
                if(renewalCount==1){
                    report.insert(QStringLiteral("renewal_engine_stopped"),stopped);
                    report.insert(QStringLiteral("renewal_counter_before"),counter);
                    report.insert(QStringLiteral("renewal_counter_before_ms"),counterReadEndMs);
                    report.insert(QStringLiteral("renewal_budget_ms"),remaining);
                    report.insert(QStringLiteral("renewal_request_ms"),tx);
                }
                auto renewed=send(forceRequest,renewStop);
                renewed.acknowledgementAmbiguous=renewed.mayHaveSent&&!renewed.acknowledged&&!renewed.refused;
                const qint64 ackMs=hold.elapsed();
                uncertain=uncertain||renewed.acknowledgementAmbiguous;
                QVariantMap history{{QStringLiteral("attempt"),renewalCount},
                    {QStringLiteral("request_ms"),tx},{QStringLiteral("exchange_end_ms"),ackMs},
                    {QStringLiteral("counter_prior"),counter},{QStringLiteral("counter_prior_read_end_ms"),counterReadEndMs},
                    {QStringLiteral("budget_ms"),remaining},{QStringLiteral("position_half_steps"),observed},
                    {QStringLiteral("at_target"),observed==plan.targetHalfSteps},
                    {QStringLiteral("acknowledged"),renewed.acknowledged},{QStringLiteral("may_have_sent"),renewed.mayHaveSent},
                    {QStringLiteral("refused"),renewed.refused},{QStringLiteral("ack_ambiguous"),renewed.acknowledgementAmbiguous},
                    {QStringLiteral("response_hex"),QString::fromLatin1(renewed.response.toHex().toUpper())}};
                if(renewalCount==1){
                    record(QStringLiteral("renewal"),renewed);
                    report.insert(QStringLiteral("renewal_exchange_end_ms"),ackMs);
                }
                monitor=renewed.acknowledged&&!renewed.acknowledgementAmbiguous&&!observeStop();
                int afterCounter=0;
                const qint64 afterStart=hold.elapsed();
                if(monitor&&readIacRemainingCounter(observeStop,&afterCounter)){
                    const qint64 afterEnd=hold.elapsed();
                    const bool reloaded=iacCounterReloadObserved(timeoutRaw,counter,counterReadEndMs,tx,afterCounter);
                    history.insert(QStringLiteral("counter_after"),afterCounter);
                    history.insert(QStringLiteral("counter_after_ms"),afterEnd);
                    history.insert(QStringLiteral("counter_reload_observed"),reloaded);
                    if(renewalCount==1){
                        report.insert(QStringLiteral("renewal_counter_after"),afterCounter);
                        report.insert(QStringLiteral("renewal_counter_after_ms"),afterEnd);
                        report.insert(QStringLiteral("renewal_counter_increased"),afterCounter>counter);
                    }
                    monitor=reloaded;
                    if(monitor){
                        lastTxMs=tx;counter=afterCounter;counterReadStartMs=afterStart;
                        counterReadEndMs=afterEnd;prior=renewed;
                    }
                }else monitor=false;
                renewalHistory.append(history);
                renewalReason=monitor?QStringLiteral("counter_reload_observed"):
                    QStringLiteral("renewal_ack_or_reload_unconfirmed");
                if(!monitor||observeStop()||renewalCount>=iacMaintainedRenewalLimit())break;
                // Reuse only the fresh counter just read after ACK. Re-reading
                // it again would consume the budget. Every renewal still needs
                // new engine, exclusive-control and position observations.
                const auto cycleStop=[&](){return observeStop()||budget()<=0;};
                stopped=stoppedEngine(cycleStop);
                if(!stopped||cycleStop()){
                    renewalReason=QStringLiteral("engine_or_budget_unconfirmed");break;
                }
                snapshot=readIacControlState(cycleStop);
                if(snapshot.normalSelectionConfirmed()){beforeRelease=snapshot;break;}
                if(!snapshot.exclusiveDiagnosticForce()||cycleStop()){
                    renewalReason=QStringLiteral("exclusive_force_unconfirmed");break;
                }
                previous=observed;
                if(!position(cycleStop,&observed)){
                    renewalReason=QStringLiteral("position_unconfirmed");break;
                }
                sample(observed);
                // The next admission check refuses drift away from a target,
                // or no progress before target. No force is restarted.
            }
            if(!beforeRelease.valid&&!cancelled()&&transportUsable()&&!uncertain)
                beforeRelease=readIacControlState(cancelled);
            appendIacObservationState(&report,beforeRelease,QStringLiteral("_before_release"));
            if(beforeRelease.valid)report.insert(QStringLiteral("before_release_state_ms"),hold.elapsed());
        }else if(!maintain&&start.acknowledged&&!observeStop()){
            active=readIacControlState(observeStop);
            appendIacObservationState(&report,active,QStringLiteral("_during"));
            if(active.valid)report.insert(QStringLiteral("during_state_ms"),hold.elapsed());
            int observed=0;
            bool monitor=active.exclusiveDiagnosticForce()&&!observeStop()&&position(observeStop,&observed);
            if(monitor){
                sample(observed);
                report.insert(QStringLiteral("position_during_half_steps"),observed);
                report.insert(QStringLiteral("position_during_ms"),hold.elapsed());
                renewalReason=QStringLiteral("no_progress_or_target_reached");
                if(observed!=plan.targetHalfSteps&&active.moving&&iacProgressTowardTarget(plan,plan.initialHalfSteps,observed)){
                    QByteArray rpm;
                    const bool stopped=!observeStop()&&exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),
                        400,observeStop,&rpm,nullptr,nullptr,nullptr,true)==Status::Positive&&discreteEngineStopped(rpm);
                    report.insert(QStringLiteral("renewal_engine_stopped"),stopped);
                    int counter=0;
                    const qint64 counterStarted=hold.elapsed();
                    const bool gotCounter=stopped&&!observeStop()&&readIacRemainingCounter(observeStop,&counter);
                    if(gotCounter){
                        report.insert(QStringLiteral("renewal_counter_before"),counter);
                        report.insert(QStringLiteral("renewal_counter_before_ms"),hold.elapsed());
                        const qint64 now=hold.elapsed();
                        const qint64 remaining=iacRenewalRemainingMs(timeoutRaw,counter,counterStarted,now);
                        report.insert(QStringLiteral("renewal_budget_ms"),remaining);
                        renewalReason=QStringLiteral("insufficient_budget_or_state");
                        if(iacFirstRenewalAllowed(plan,start,active,observed,stopped,observeStop(),renewalCount,now,remaining)){
                            // A conservative admission cutoff and a separate
                            // response deadline, both measured from the first TX.
                            const qint64 expiry=now+remaining;
                            const auto renewStop=[&](){return observeStop()||hold.elapsed()>=expiry-10;};
                            if(!renewStop()&&prepareExplicitMutation(renewStop)&&
                               iacFirstRenewalAllowed(plan,start,active,observed,stopped,renewStop(),renewalCount,
                                   hold.elapsed(),iacRenewalRemainingMs(timeoutRaw,counter,counterStarted,hold.elapsed()))){
                                ++renewalCount; // one attempt, even if nothing is submitted
                                report.insert(QStringLiteral("renewal_request_ms"),hold.elapsed());
                                auto renewed=send(forceRequest,renewStop);
                                renewed.acknowledgementAmbiguous=renewed.mayHaveSent&&!renewed.acknowledged&&!renewed.refused;
                                record(QStringLiteral("renewal"),renewed);
                                report.insert(QStringLiteral("renewal_exchange_end_ms"),hold.elapsed());
                                uncertain=uncertain||renewed.acknowledgementAmbiguous;
                                renewalReason=renewed.acknowledged?QStringLiteral("acknowledged"):QStringLiteral("not_acknowledged");
                                monitor=renewed.acknowledged&&!observeStop();
                                int afterCounter=0;
                                if(monitor&&readIacRemainingCounter(observeStop,&afterCounter)){
                                    report.insert(QStringLiteral("renewal_counter_after"),afterCounter);
                                    report.insert(QStringLiteral("renewal_counter_after_ms"),hold.elapsed());
                                    report.insert(QStringLiteral("renewal_counter_increased"),afterCounter>counter);
                                    monitor=afterCounter>0&&afterCounter<=timeoutRaw;
                                }else if(monitor)monitor=false;
                            }
                        }
                    }else{
                        renewalReason=stopped?QStringLiteral("counter_unavailable"):QStringLiteral("engine_not_confirmed_stopped");
                        monitor=false;
                    }
                }
                // Do not continue a movement whose first observed position is
                // outside the intended segment. A stationary sample alone is
                // not proof of failure, but it never permits a new force.
                if(observed!=plan.initialHalfSteps&&observed!=plan.targetHalfSteps&&
                   !iacProgressTowardTarget(plan,plan.initialHalfSteps,observed))monitor=false;
            }else renewalReason=QStringLiteral("active_state_or_position_unavailable");
            // No further B2 start. Sample progress while still forced, bounded
            // by the original host deadline; stop when the target is observed.
            // If already released, do not issue a stop that rearms the timer.
            while(monitor&&!targetObserved&&!observeStop()){
                const auto snapshot=readIacControlState(observeStop);
                if(snapshot.normalSelectionConfirmed()){beforeRelease=snapshot;break;}
                if(!snapshot.exclusiveDiagnosticForce()){monitor=false;break;}
                int next=0;
                if(!position(observeStop,&next)){monitor=false;break;}
                const int previous=samples.isEmpty()?plan.initialHalfSteps:observed;
                sample(next);
                if(next!=previous&&!iacProgressTowardTarget(plan,previous,next)){monitor=false;break;}
                observed=next;
            }
            // Small movements retain the original natural release interval.
            // On unsafe/missing evidence, skip the wait and proceed to cleanup.
            if(monitor&&!beforeRelease.valid)
                while(!observeStop())QThread::msleep(10);
            if(!beforeRelease.valid&&!cancelled()&&transportUsable()&&!uncertain)
                beforeRelease=readIacControlState(cancelled);
            appendIacObservationState(&report,beforeRelease,QStringLiteral("_before_release"));
            if(beforeRelease.valid)report.insert(QStringLiteral("before_release_state_ms"),hold.elapsed());
        }
        report.insert(QStringLiteral("renewal_attempts"),renewalCount);
        report.insert(QStringLiteral("renewal_reason"),renewalReason);
        if(maintain)report.insert(QStringLiteral("renewal_history"),renewalHistory);
        if(firstTargetMs>=0){
            report.insert(QStringLiteral("first_target_observed_ms"),firstTargetMs);
            report.insert(QStringLiteral("last_target_observed_ms"),lastTargetMs);
            report.insert(QStringLiteral("target_observation_span_ms"),lastTargetMs-firstTargetMs);
        }
        report.insert(QStringLiteral("position_samples"),samples);
        if(!samples.isEmpty())report.insert(QStringLiteral("furthest_estimated_half_steps"),furthest);
        report.insert(QStringLiteral("target_estimated_observed"),targetObserved);
        const bool interrupted=cancelled()||!transportUsable();
        report.insert(QStringLiteral("interrupted"),interrupted);
        const auto finishAction=iacFinishAction(start,active,uncertain?IacControlReadback{}:beforeRelease);
        const bool naturalRelease=finishAction==IacFinishAction::Natural;
        report.insert(QStringLiteral("natural_release_verified"),naturalRelease);
        if(naturalRelease){
            // Already released in a fresh observation, without a host stop.
            // Neither an extra B2 nor a change of session is justified.
            appendIacObservationState(&report,beforeRelease,QStringLiteral("_final"));
            report.insert(QStringLiteral("release_verified"),true);
            int finalPosition=0;
            if(!cancelled()&&position(cancelled,&finalPosition))
                report.insert(QStringLiteral("position_final_half_steps"),finalPosition);
        }else if(finishAction==IacFinishAction::Release){
            // Cancellation can leave a submitted 23 awaiting its terminal 63.
            // Reuse the bounded RX-only wait, not the user's cancellation.
            // One long release only, no context reset or automatic global release.
            const auto cleanup=[this](){return !transportUsable();};
            report.insert(QStringLiteral("release_preflight_start_ms"),hold.elapsed());
            const auto outcome=completeIacRelease(uncertain,
                [&](){return prepareExplicitMutation(cleanup,true);},
                [&](const QByteArray &request){
                    report.insert(QStringLiteral("release_request_ms"),hold.elapsed());
                    const auto release=send(request,cleanup);
                    report.insert(QStringLiteral("release_exchange_end_ms"),hold.elapsed());
                    return release;
                },
                [&](){return readIacControlState(cleanup);});
            report.insert(QStringLiteral("release_context_ready"),outcome.contextReady);
            record(QStringLiteral("release"),outcome.receipt);
            appendIacObservationState(&report,outcome.state,QStringLiteral("_final"));
            report.insert(QStringLiteral("release_verified"),outcome.verified);
            int finalPosition=0;
            if(outcome.state.valid&&position(cleanup,&finalPosition))
                report.insert(QStringLiteral("position_final_half_steps"),finalPosition);
            if(!outcome.verified){m_discreteRecoveryRequired=true;m_ramRecoveryUnsafeAfterActuation=true;}
        }
        report.insert(QStringLiteral("interrupted"),interrupted||cancelled()||!transportUsable());
        report.insert(QStringLiteral("recovery_required"),manualReconnectRequiredAfterActuation());
        report.insert(QStringLiteral("physical_confirmed"),false);
        return report;
    }

    // Synchronous test on the existing serial owner; no polling or another
    // request may run concurrently. The caller must immobilize the vehicle
    // and satisfy the physical precautions appropriate to the selected output.
    // The one-second host hold follows the existing actuator delay test.
    // This is not a guarantee of ECU/physical duration or electrical stop.
    DiscreteOutputTestResult testDiscreteOutput(quint8 id,DiscreteOutputState forced,
                                                const std::function<bool()> &cancelled)
    {
        if(forced!=DiscreteOutputState::ForcedOn&&forced!=DiscreteOutputState::ForcedOff)return {};
        return testOutputRequest(id,discreteOutputRequest(id,forced),
            discreteOutputRequest(id,DiscreteOutputState::Normal),forced,cancelled);
    }
    // Instruments use the same timed transaction and independent release readback.
    // FF/F0 select internal output modes, not a guaranteed RPM/temperature.
    DiscreteOutputTestResult testExperimentalOutput(quint8 id,DiscreteOutputState forced,
                                                    const std::function<bool()> &cancelled)
    {
        if(forced!=DiscreteOutputState::ForcedOn&&forced!=DiscreteOutputState::ForcedOff)return {};
        return testOutputRequest(id,experimentalOutputRequest(id,forced),
            experimentalOutputRequest(id,DiscreteOutputState::Normal),forced,cancelled);
    }
    // TestBook DAVP0057: first F0, then FF. One bounded pair is a host
    // adaptation, not a TestBook-defined total duration. Keep the existing
    // explicit individual release and independent logical readback.
    DiscreteOutputTestResult testInstrumentCycle(quint8 id,int intervalMs,
                                                 const std::function<bool()> &cancelled)
    {
        if(!((id==0xb7&&intervalMs==2000)||(id==0xba&&(intervalMs==2000||intervalMs==45000))))return {};
        return testOutputRequest(id,experimentalOutputRequest(id,DiscreteOutputState::ForcedOff),
            experimentalOutputRequest(id,DiscreteOutputState::Normal),DiscreteOutputState::ForcedOff,
            cancelled,intervalMs);
    }
    // Same exclusive worker and recovery latch as discrete outputs. A mask
    // readback confirms forcing only; it does not verify the requested duty.
    DiscreteOutputTestResult testPurgeOutput(int hundredthsPercent,
                                             const std::function<bool()> &cancelled)
    {
        return testOutputRequest(0xb1,purgeForceRequest(hundredthsPercent),
            purgeReleaseRequest(),DiscreteOutputState::ForcedParameter,cancelled);
    }

    // Explicit, one-shot service tests on the same exclusive serial owner.
    QVariantMap testIgnitionInjection(quint8 id,int channel,int topology,const std::function<bool()> &cancelled)
    {
        if(!prepareExplicitMutation(cancelled,true))return {};
        const auto stop=[&](){return cancelled()||!transportUsable()||manualReconnectRequiredAfterActuation();};
        auto report=runIgnitionInjectionTest2J(id,channel,topology,
            [&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *response,bool *sent){
                return exchange(request,positive,timeout,cancelled,response,sent,nullptr,nullptr,true);
            },stop);
        if(report.value(QStringLiteral("recovery_required")).toBool())m_mutationRecoveryRequired=true;
        if(report.value(QStringLiteral("routine_return_confirmed")).toBool()&&!stop()){
            // Read only a proven result address; lack of a map does not block C1.
            const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
            const auto read=documentedStoredCoilResultRead(identity);
            if(read.count==2&&prepareExplicitMutation(cancelled,true)){
                const auto prior=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
                const auto request=m_ram.beginObservationRead(identity,read,&m_values);
                if(!request.isEmpty()){
                    QByteArray packet;bool sent=false;
                    const auto status=exchange(request,QByteArray::fromHex("63"),400,cancelled,&packet,&sent);
                    if(status==Status::Timeout)m_ram.finishTimeout(sent,&m_values);
                    const auto sequence=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
                    const auto key=read.fields.first().key;
                    QVariantMap decoded;
                    if(status==Status::Positive&&!stop()&&identity==MemsStructuredSample::ramIdentity2J(m_values)&&
                       sequence>prior&&m_values.value(QStringLiteral("_measurement_available")).toMap().value(key).toBool()&&
                       m_values.value(QStringLiteral("_measurement_field_sequence")).toMap().value(key).toULongLong()==sequence&&
                       decodeRam2JRead(read,packet,&decoded)&&decoded.contains(key))
                        report.insert(QStringLiteral("coil_charge_raw"),decoded.value(key));
                }
            }
        }
        // Preserve the established RAM result and its existing presentation.
        // TestBook adds a read-only result to the same explicit C1 receipt/log,
        // never to polling and never to C2. No firmware address is required.
        if(id==0xc1&&report.value(QStringLiteral("routine_return_confirmed")).toBool()&&!stop()){
            QVariantMap constructorResult;
            if(prepareExplicitMutation(cancelled,true)){
                constructorResult=readTestBookCoilResult(
                    [&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *response){
                        return exchange(request,positive,timeout,cancelled,response,nullptr,nullptr,nullptr,true);
                    },stop);
            }else constructorResult.insert(QStringLiteral("read_state"),QStringLiteral("unavailable"));
            report.insert(QStringLiteral("coil_testbook_result"),constructorResult);
        }
        if(cancelled()||!transportUsable())report.insert(QStringLiteral("interrupted"),true);
        return report;
    }
    QVariantMap releaseAllActuators(const std::function<bool()> &cancelled)
    {
        if(!prepareExplicitMutation(cancelled,true))return {};
        const auto stop=[&](){return cancelled()||!transportUsable()||manualReconnectRequiredAfterActuation();};
        auto report=requestGlobalActuatorRelease2J(
            [&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *response,bool *sent){
                return exchange(request,positive,timeout,cancelled,response,sent,nullptr,nullptr,true);
            },stop);
        const bool ack=report.value(QStringLiteral("start")).toMap().value(QStringLiteral("acknowledged")).toBool();
        if(ack&&!stop()){
            // 60 precedes cancellation in the ROM. Observe the actual new
            // session and mask only if the ECU still permits reads.
            QByteArray packet;
            if(exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),400,cancelled,&packet,nullptr,nullptr,nullptr,true)==Status::Positive&&
               packet.size()>=3&&packet.startsWith(QByteArray::fromHex("6118"))){
                report.insert(QStringLiteral("session_level_after"),int(byte(packet,2)));
                if(byte(packet,2)<3&&!stop()){
                    const auto outputs=readDiscreteOutputForcing(cancelled);
                    if(outputs.valid)report.insert(QStringLiteral("force_mask_after"),qulonglong(outputs.mask));
                    if(outputs.valid&&outputs.mask==0&&!stop()){
                        const auto iac=readIacControlState(cancelled);
                        report.insert(QStringLiteral("release_verified"),iac.normalSelectionConfirmed());
                    }
                }
            }
        }
        if(report.value(QStringLiteral("session_closure_required")).toBool()&&
           !report.value(QStringLiteral("release_verified")).toBool())
            report.insert(QStringLiteral("recovery_required"),true);
        if(report.value(QStringLiteral("recovery_required")).toBool())m_mutationRecoveryRequired=true;
        return report;
    }

    // Keep the entire adjustment on this serial owner, between polling cycles.
    LearnedSettingResult adjustLearnedSetting(quint8 id,int direction,const std::function<bool()> &cancelled,
                                             LearnedSettingsOperation operation=LearnedSettingsOperation::Step)
    {
        if(!prepareExplicitMutation(cancelled,true))return {};
        const auto stop=[&](){return cancelled()||!transportUsable()||manualReconnectRequiredAfterActuation();};
        const auto settingExchange=[&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *response,bool *sent){
                const bool reading=request==QByteArray::fromHex("213a");
                if(reading)beginMeasurementAttempt(&m_values,0x3A);
                const auto status=exchange(request,positive,timeout,cancelled,response,sent,nullptr,nullptr,true);
                if(reading){
                    if(status==Status::Positive||status==Status::StoppedPositive)
                        decodeMeasurement(0x3A,*response,&m_values);
                    else if(status==Status::Negative||status==Status::StoppedNegative)
                        retainReadRefusal(&m_values,request,*response);
                }else if(*sent&&!mutationRefused(status,*response)){
                    // A submitted write invalidates the old values until readback.
                    beginMeasurementAttempt(&m_values,0x3A);
                }
                return status;
            };
        const bool guidedIdle=operation==LearnedSettingsOperation::GuidedIdleTarget;
        const auto result=(operation==LearnedSettingsOperation::Step||guidedIdle)?
            adjustLearnedSetting2J(id,direction,settingExchange,stop,guidedIdle):
            manageLearnedSettings2J(operation,settingExchange,stop);
        if(result.recoveryRequired)m_mutationRecoveryRequired=true;
        return result;
    }

    // C9 resets the learned-data page (lot 122), independently of CB.
    // Explicit user request only; no firmware whitelist or automatic retry.
    ReplyStatus resetLearnedData(const std::function<bool()> &cancelled,QByteArray *reply,bool *mayHaveSent,LearnedResetReadback *readback)
    {
        if(reply)reply->clear();
        if(mayHaveSent)*mayHaveSent=false;
        if(readback)*readback=LearnedResetReadback{};
        if(!prepareExplicitMutation(cancelled,true))return Status::Timeout;
        // 61/18 exposes the ECU session level (lot 65). Observe it, never
        // use it as a new authorization gate or force another session.
        QByteArray sessionReply;
        bool sessionSent=false;
        const auto sessionStatus=exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),400,cancelled,&sessionReply,&sessionSent,nullptr,nullptr,true);
        if(sessionStatus==Status::Positive||sessionStatus==Status::StoppedPositive){
            decodeMeasurement(0x18,sessionReply,&m_values);
            if(readback&&sessionReply.size()>=3)readback->sessionLevel=byte(sessionReply,2);
        }else{
            beginMeasurementAttempt(&m_values,0x18);
            if(sessionStatus==Status::Negative||sessionStatus==Status::StoppedNegative)
                retainReadRefusal(&m_values,QByteArray::fromHex("2118"),sessionReply);
        }
        if(mutationReadInterrupted(sessionStatus,sessionSent,cancelled()||!transportUsable())){
            if(readback)readback->interrupted=true;
            return Status::Timeout;
        }
        QByteArray response;
        bool sent=false;
        const auto status=exchange(learnedDataResetRequest(),QByteArray::fromHex("71c9"),1000,cancelled,&response,&sent);
        if(mayHaveSent)*mayHaveSent=sent;
        if(reply)*reply=response;
        const bool acknowledged=(status==Status::Positive||status==Status::StoppedPositive)&&
            Mems2JProtocol::learnedDataResetAcknowledged(response);
        if(mutationUncertain(sent,acknowledged,status,response))m_mutationRecoveryRequired=true;
        if(!acknowledged)return mutationRefused(status,response)?status:Status::Timeout;
        // Only the learned adaptations and fault history are known to be
        // reset. Keep independently received sensor/identity blocks intact.
        beginMeasurementAttempt(&m_values,0x3A);
        archiveFaultReadBeforeClear(&m_values);
        m_faults.clear();
        m_ram.learnedDataResetAcknowledged(&m_values);
        // Read back before reporting completion. Use the same decoder and
        // retain real partial/refused replies; never retransmit the mutation.
        if(status==Status::Positive&&!cancelled()&&transportUsable()){
            const auto readBlock=[&](quint8 id,QByteArray *observed,bool *live){
                if(cancelled()||!transportUsable()){if(readback)readback->interrupted=true;return false;}
                QByteArray request;request.append(char(0x21));request.append(char(id));
                QByteArray actual;
                bool readSent=false;
                const auto result=exchange(request,payloadPrefix(id),400,cancelled,&actual,&readSent,nullptr,nullptr,true);
                if(result==Status::Positive||result==Status::StoppedPositive){
                    if(observed)*observed=actual;
                    if(live)*live=result==Status::Positive&&!cancelled()&&transportUsable();
                    if(id==0x19){noteFaultReadSuccess(&m_values,actual,faultReadComplete(actual));m_faults=decodeFaults(actual);}
                    else decodeMeasurement(id,actual,&m_values);
                }else{
                    if(id==0x19)noteFaultReadFailure(&m_values);
                    else beginMeasurementAttempt(&m_values,id);
                    if(result==Status::Negative||result==Status::StoppedNegative)retainReadRefusal(&m_values,request,actual);
                }
                if(readback&&mutationReadInterrupted(result,readSent,cancelled()||!transportUsable()))
                    readback->interrupted=true;
                return result==Status::Positive||result==Status::Negative;
            };
            if(readBlock(0x19,readback?&readback->faults:nullptr,readback?&readback->faultsLive:nullptr)&&(!readback||!readback->interrupted))
                readBlock(0x3A,readback?&readback->adaptations:nullptr,readback?&readback->adaptationsLive:nullptr);
        }
        if(readback&&(status==Status::StoppedPositive||cancelled()||!transportUsable()))readback->interrupted=true;
        // Next ordinary cycle also includes 19 and 3A.
        m_extraPosition=10;
        return status;
    }

    // RoverMEMS 2J routine 31 CB + 15 zero bytes; acknowledgement 71 CB.
    // Never used during connection, only on explicit clear-fault request.
    bool clearFaults(const std::function<bool()> &cancelled,QByteArray *acknowledgement=nullptr,
                     ReplyStatus *receipt=nullptr,bool *mayHaveSent=nullptr)
    {
        if(acknowledgement)acknowledgement->clear();
        if(receipt)*receipt=Status::Timeout;
        if(mayHaveSent)*mayHaveSent=false;
        if(!prepareExplicitMutation(cancelled,true))return false;
        // Match the explicit diagnostic-clear sequence observed in Mapper.
        // Each stage must terminate before another request can be submitted.
        const auto stopped=[&](){return cancelled()||!transportUsable()||
            manualReconnectRequiredAfterActuation();};
        const auto pause=[&](){
            QElapsedTimer gap;gap.start();
            return waitConnectionGap(connectionGapMs(false),[&](){return gap.elapsed();},
                [](int ms){QThread::msleep(static_cast<unsigned long>(ms));},stopped);
        };
        bool recovery=false;
        const bool renewed=renewFaultClearSession(
            [&](const QByteArray &request,const QByteArray &positive,QByteArray *response,bool *sent){
                return exchange(request,positive,900,cancelled,response,sent,nullptr,nullptr,true,true);
            },pause,stopped,&recovery);
        if(!renewed){
            if(recovery)m_mutationRecoveryRequired=true;
            return false;
        }
        QByteArray command=QByteArray::fromHex("31cb");
        command.append(QByteArray(15,char(0)));
        QByteArray reply;
        bool sent=false;
        const Status status=exchange(command,QByteArray::fromHex("71cb"),1000,cancelled,&reply,&sent,
            nullptr,nullptr,true,true);
        if(receipt)*receipt=status;
        if(mayHaveSent)*mayHaveSent=sent;
        if(acknowledgement)*acknowledgement=reply;
        const bool ok=(status==Status::Positive||status==Status::StoppedPositive)&&faultClearAcknowledged(reply);
        if(mutationUncertain(sent,ok,status,reply))m_mutationRecoveryRequired=true;
        if(ok){
            // A clear acknowledgement is not a fresh fault read. Invalidate
            // only the previous fault data, retaining all other measurements.
            m_faults.clear();
            archiveFaultReadBeforeClear(&m_values);
            m_ram.faultClearAcknowledged(&m_values);
        }
        return ok;
    }

    // Called once after an explicit CB ACK, after the ACK itself has been
    // recorded by the worker. This is the existing passive 21/19 read;
    // never resend the mutation or treat missing bytes as cleared masks.
    FaultClearReadback readFaultsAfterClear(const std::function<bool()> &cancelled,bool *interrupted=nullptr){
        if(interrupted)*interrupted=false;
        if(!isOpen()||cancelled()||!transportUsable()){
            if(interrupted)*interrupted=true;
            return FaultClearReadback::Unavailable;
        }
        const QByteArray request=QByteArray::fromHex("2119");
        QByteArray actual;
        bool readSent=false;
        const auto status=exchange(request,payloadPrefix(0x19),400,cancelled,&actual,&readSent,nullptr,nullptr,true);
        if(interrupted)*interrupted=mutationReadInterrupted(status,readSent,cancelled()||!transportUsable());
        if(status==Status::Positive||status==Status::StoppedPositive){
            noteFaultReadSuccess(&m_values,actual,faultReadComplete(actual));
            m_faults=decodeFaults(actual);
            if(status==Status::Positive&&!cancelled()&&transportUsable())return faultClearReadback(actual);
            // The final bytes are real historical evidence, but an
            // interrupted readback must not qualify as a live result.
            noteFaultReadFailure(&m_values);
        }else{
            noteFaultReadFailure(&m_values);
            if(status==Status::Negative||status==Status::StoppedNegative)retainReadRefusal(&m_values,request,actual);
        }
        return FaultClearReadback::Unavailable;
    }

    // All exchanges remain on the existing serial owner. 0: not sent,
    // 1: positive, 2: negative, 3: no terminal response, 7: unsupported.
    int interactiveRead(const QByteArray &request,const std::function<bool()> &cancelled,
                        QByteArray *reply,int confirmedTopology=0,QByteArray *cleanupReply=nullptr)
    {
        if(reply)reply->clear();
        if(cleanupReply)cleanupReply->clear();
        if(!interactiveSupportedRequest(request))return 7;
        if(interactiveRequiresConfirmation(request)&&confirmedTopology==0)return 0;
        if(!isOpen()||m_readDeadlineExpired||!prepareExplicitMutation(cancelled,true))return 0;
        // A one-shot session does not run the background identity cycle.
        // Only active actuator readback may need the identity map.
        // Raw interactive reads must not depend on these optional probes.
        if(interactiveActuatorRequest(request)&&
           MemsStructuredSample::ramIdentity2J(m_values).isEmpty()){
            for(const quint8 id:{quint8(0x0e),quint8(0x32),quint8(0x33)}){
                QByteArray identify=QByteArray(1,char(0x21))+QByteArray(1,char(id));
                QByteArray identityReply;
                bool identitySent=false;
                const auto received=exchange(identify,payloadPrefix(id),400,cancelled,
                    &identityReply,&identitySent,nullptr,nullptr,true);
                if(received==Status::Positive)decodeMeasurement(id,identityReply,&m_values);
                else if(received==Status::Negative)retainReadRefusal(&m_values,identify,identityReply);
                else return identitySent&&received==Status::Timeout?3:0;
                if(cancelled())return 0;
            }
        }
        bool sent=false;
        QByteArray actual;
        Status status=Status::Timeout;
        const auto receiptStatus=[&](const QVariantMap &receipt){
            sent=receipt.value(QStringLiteral("may_have_sent")).toBool();
            actual=QByteArray::fromHex(receipt.value(QStringLiteral("response_hex")).toString().toLatin1());
            if(receipt.value(QStringLiteral("acknowledged")).toBool())status=Status::Positive;
            else if(receipt.value(QStringLiteral("refused")).toBool())status=Status::Negative;
        };
        if(interactiveActuatorRequest(request)){
            const auto id=byte(request,1),mode=byte(request,2);
            if(mode==0){
                // Explicit release uses the same serial owner, exact ACK
                // and independent logical readback; no physical success inferred.
                QByteArray level;
                bool levelSent=false;
                const auto levelStatus=exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),
                    400,cancelled,&level,&levelSent,nullptr,nullptr,true);
                if(levelStatus!=Status::Positive||!discreteSessionGranted(level))
                    return levelSent&&levelStatus==Status::Timeout?3:0;
                if(!prepareExplicitMutation(cancelled,true))return 0;
                const auto released=sendOutputRequest(id,request,cancelled);
                sent=released.mayHaveSent;actual=released.response;
                const bool ack=id==0xb2?iacCommandAcknowledged(actual):released.acknowledged;
                status=ack?Status::Positive:released.refused?Status::Negative:Status::Timeout;
                if(sent&&!released.refused){
                    const bool verified=ack&&!cancelled()&&(id==0xb2?
                        readIacControlState(cancelled).normalSelectionConfirmed():
                        readDiscreteOutputForcing(cancelled).state(id)==DiscreteOutputState::Normal);
                    if(!verified)m_discreteRecoveryRequired=true;
                }
            }else if(id==0xb2){
                const auto report=testIacMove(IacTargetMode::AbsoluteHalfSteps,u16(request,3),cancelled);
                receiptStatus(report.value(QStringLiteral("start")).toMap());
                if(cleanupReply)*cleanupReply=QByteArray::fromHex(report.value(QStringLiteral("release")).toMap()
                    .value(QStringLiteral("response_hex")).toString().toLatin1());
            }else{
                const auto forced=mode==0xff?DiscreteOutputState::ForcedOn:DiscreteOutputState::ForcedOff;
                const auto result=id==0xb1?testPurgeOutput(u16(request,3),cancelled):
                    discreteOutputBit(id)>=0?testDiscreteOutput(id,forced,cancelled):
                    testExperimentalOutput(id,forced,cancelled);
                sent=result.start.mayHaveSent;actual=result.start.response;
                if(result.start.acknowledged)status=Status::Positive;
                else if(result.start.refused)status=Status::Negative;
                if(cleanupReply)*cleanupReply=result.release.response;
            }
        }else if(interactiveIgnitionRequest(request)){
            const auto id=byte(request,1),channel=byte(request,2);
            if(ignitionInjectionTestRequest(id,channel,confirmedTopology)!=request)return 0;
            const auto report=testIgnitionInjection(id,channel,confirmedTopology,cancelled);
            receiptStatus(report.value(QStringLiteral("start")).toMap());
        }else if(request==QByteArray::fromHex("31c8")){
            const auto report=runEcuRomChecksum(true,cancelled);
            sent=report.value(QStringLiteral("ecu_self_test_start_may_have_sent")).toBool();
            actual=QByteArray::fromHex(report.value(QStringLiteral("ecu_self_test_start_response_hex")).toString().toLatin1());
            if(report.value(QStringLiteral("ecu_self_test_start_acknowledged")).toBool())status=Status::Positive;
            else if(actual.size()==3&&byte(actual,0)==0x7f&&byte(actual,1)==0x31)status=Status::Negative;
        }else if(request==QByteArray::fromHex("31c9")){
            LearnedResetReadback readback;
            status=resetLearnedData(cancelled,&actual,&sent,&readback);
            if(readback.interrupted)m_mutationRecoveryRequired=true;
        }else if(request==QByteArray::fromHex("31cb")+QByteArray(15,char(0))){
            if(clearFaults(cancelled,&actual,&status,&sent)){
                bool interrupted=false;
                readFaultsAfterClear(cancelled,&interrupted);
                if(interrupted)m_mutationRecoveryRequired=true;
            }
        }else if(request==QByteArray::fromHex("20")){
            const auto report=releaseAllActuators(cancelled);
            const auto start=report.value(QStringLiteral("start")).toMap();
            sent=start.value(QStringLiteral("may_have_sent")).toBool();
            actual=QByteArray::fromHex(start.value(QStringLiteral("response_hex")).toString().toLatin1());
            if(start.value(QStringLiteral("acknowledged")).toBool())status=Status::Positive;
            else if(start.value(QStringLiteral("refused")).toBool())status=Status::Negative;
        }else if(byte(request,0)==0x23){
            // The address is absent from the reply. Reserve the exact
            // requested interval whether decoded or purely raw.
            const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
            const auto window=interactiveMeasurementWindow(identity,request);
            if(window.count==0)return 9;
            if(m_ram.beginInteractiveRead(identity,window,&m_values)!=request)return 0;
            status=exchange(request,interactiveReadPrefix(request),900,cancelled,&actual,&sent);
            if(status==Status::Timeout)m_ram.finishTimeout(sent,&m_values);
        }else if(interactiveExperimentalRequest(request)){
            // Send the operator's exact payload once, with the normal
            // framing and exclusive serial owner. No service catalogue
            // or firmware identity is required for this path.
            QByteArray unmatched;
            status=exchange(request,interactiveExperimentalPrefix(request),900,
                cancelled,&actual,&sent,nullptr,nullptr,true,false,&unmatched);
            if(actual.isEmpty())actual=unmatched;
            if(reply)*reply=actual;
            // A possibly state-changing experimental command must not
            // be followed automatically by normal acquisition in the
            // previous session. A terminal refusal is not such a change.
            const bool refused=status==Status::Negative||status==Status::StoppedNegative;
            if(sent&&!refused)m_mutationRecoveryRequired=true;
            if(status==Status::Positive||status==Status::StoppedPositive)return 1;
            if(refused)return 2;
            if(!actual.isEmpty())return 11; // validated, not classified
            return sent?3:0;
        }else{
            status=exchange(request,interactiveReadPrefix(request),900,
                cancelled,&actual,&sent,nullptr,nullptr,true);
            if(request.size()==2&&byte(request,0)==0x21&&status==Status::Positive){
                if(byte(request,1)==0x19){
                    noteFaultReadSuccess(&m_values,actual,faultReadComplete(actual));
                    m_faults=decodeFaults(actual);
                }else decodeMeasurement(byte(request,1),actual,&m_values);
            }else if(byte(request,0)==0x21&&status==Status::Negative)
                retainReadRefusal(&m_values,request,actual);
        }
        if(reply)*reply=actual;
        if(manualReconnectRequiredAfterActuation())return 10;
        if(status==Status::Positive||status==Status::StoppedPositive)return 1;
        if(status==Status::Negative||status==Status::StoppedNegative)return 2;
        return sent?3:0;
    }

    QVariantMap values() const { return m_values; }
    QStringList faults() const { return m_faults; }
    bool isOpen() const { return m_ready && m_serial.isOpen(); }
    // Called only by the serial owner at a complete transaction boundary.
    bool closeForSwitchWorkshop(QString &port,qulonglong &receiptBase){
        if(!isOpen()||!transportUsable()||manualReconnectRequiredAfterActuation())return false;
        port=m_serial.portName();
        if(port.isEmpty())return false;
        receiptBase=m_values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        close();return true;
    }
    void close()
    {
        m_ready = false;
        if (m_serial.isOpen()) m_serial.close();
        m_receive.clear(); m_lastSent.clear();m_readDeadlineExpired=false;
        m_values.clear(); m_faults.clear();
        m_primaryPosition=0; m_extraPosition=0; m_overviewPosition=0; m_scopeCursor.reset();m_lastAcquisitionScope=0;m_lastResponsiveOrdinary=-1;m_ram.reset();
        m_ramResumeHint=QPair<QString,QByteArray>{};
        m_ramRecoveryReady=false;
        m_ramRecoveryBefore=0;
        m_ramRecoveryProbeTimer.invalidate();
        m_passivePendingExpired=false;
        m_passivePortFailure=false;
        m_passiveTransportNotes.clear();
        m_ramRecoveryUnsafeAfterActuation=false;
        m_discreteRecoveryRequired=false;
        m_mutationRecoveryRequired=false;
    }

private:
    bool prepareExplicitMutation(const std::function<bool()> &cancelled,bool awaitRam=false){
        if(!isOpen()||cancelled()||!transportUsable()||manualReconnectRequiredAfterActuation())return false;
        const auto drain=[&](){
            if(!cancelled()&&transportUsable()&&m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
            return consumeBeforeRam(m_receive,m_lastSent,m_ram,
                MemsStructuredSample::ramIdentity2J(m_values),&m_values);
        };
        bool resolved=drain();
        if(awaitRam&&!resolved&&m_ram.unresolved()){
            // Use one existing 400 ms read window, RX only, no TX or
            // automatic reinitialization. The original 23 stays reserved.
            QElapsedTimer wait;wait.start();
            while(explicitRamWaitAllowed(m_ram.unresolved(),m_serial.bytesToWrite(),
                cancelled()||!transportUsable(),manualReconnectRequiredAfterActuation(),
                qMax(0,400-int(wait.elapsed())))){
                if(m_serial.bytesAvailable()==0)m_serial.waitForReadyRead(qMin(60,qMax(1,400-int(wait.elapsed()))));
                resolved=drain();
                if(passiveSerialFatal(m_serial.error()))return false;
                if(resolved)break;
            }
        }
        return mutationPreflightReady(resolved,m_serial.bytesAvailable(),m_serial.bytesToWrite(),
            cancelled()||!transportUsable(),manualReconnectRequiredAfterActuation());
    }
    DiscreteOutputTestResult testOutputRequest(quint8 id,const QByteArray &startRequest,
        const QByteArray &releaseRequest,DiscreteOutputState forced,const std::function<bool()> &cancelled,
        int cycleIntervalMs=0)
    {
        DiscreteOutputTestResult result;
        result.recoveryRequired=m_discreteRecoveryRequired;
        if(!isOpen()||!transportUsable()||cancelled()||m_discreteRecoveryRequired||
           startRequest.isEmpty()||releaseRequest.isEmpty())
            return result;
        // A fresh session-level measurement is required by the 30/04 mask.
        // Never elevate access, retry a refused command or depend on identity.
        QByteArray reply;
        const auto session=exchange(QByteArray::fromHex("2118"),QByteArray::fromHex("6118"),400,cancelled,&reply);
        if(session==Status::Positive){
            decodeMeasurement(0x18,reply,&m_values);
            result.sessionGranted=discreteSessionGranted(reply);
        }
        if(!result.sessionGranted||cancelled()||!transportUsable())return result;
        reply.clear();
        const auto speed=exchange(QByteArray::fromHex("2109"),QByteArray::fromHex("6109"),400,cancelled,&reply);
        if(speed==Status::Positive){
            decodeMeasurement(0x09,reply,&m_values);
            result.engineStopped=discreteEngineStopped(reply);
        }
        if(!result.engineStopped||cancelled()||!transportUsable())return result;
        // A previously submitted RAM read must be resolved before a new
        // force: otherwise its address-free response could prevent the
        // independent start/release readback. Drain already received bytes
        // under their old context, without sending or clearing anything.
        // This is a transaction interlock, not a firmware or profile gate.
        if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
        if(!consumeBeforeRam(m_receive,m_lastSent,m_ram,
                MemsStructuredSample::ramIdentity2J(m_values),&m_values)||
           cancelled()||!transportUsable()||m_serial.bytesAvailable()!=0||
           m_serial.bytesToWrite()!=0)return result;

        // DAVP0057 starts its first force on the first timer event.
        if(cycleIntervalMs>0){
            QElapsedTimer initial;initial.start();
            while(initial.elapsed()<cycleIntervalMs&&!cancelled()&&transportUsable())QThread::msleep(10);
            if(cancelled()||!transportUsable()){result.interrupted=true;return result;}
        }
        QElapsedTimer hold;
        hold.start();
        result.start=sendOutputRequest(id,startRequest,cancelled);
        if(result.start.mayHaveSent)result.hostStartExchangeEndOffsetMs=hold.elapsed();
        bool uncertainStart=result.start.mayHaveSent&&!result.start.acknowledged&&!result.start.refused;
        if(result.start.acknowledged&&!cancelled()&&transportUsable()){
            result.start.observed=readDiscreteOutputForcing(cancelled).state(id);
            if(result.start.observed!=DiscreteOutputState::Unknown)
                result.hostStartReadbackEndOffsetMs=hold.elapsed();
            if(result.start.observed==DiscreteOutputState::Unknown||
               result.start.logicallyConfirmed(forced)){
                const int interval=cycleIntervalMs>0?cycleIntervalMs:1000;
                while(hold.elapsed()<interval&&!cancelled()&&transportUsable())
                    QThread::msleep(10);
                if(cycleIntervalMs>0&&!cancelled()&&transportUsable()){
                    QElapsedTimer secondHold;secondHold.start();
                    result.cycleSecond=sendOutputRequest(id,experimentalOutputRequest(id,DiscreteOutputState::ForcedOn),cancelled);
                    uncertainStart=uncertainStart||(result.cycleSecond.mayHaveSent&&!result.cycleSecond.acknowledged&&!result.cycleSecond.refused);
                    if(result.cycleSecond.acknowledged&&!cancelled()&&transportUsable()){
                        result.cycleSecond.observed=readDiscreteOutputForcing(cancelled).state(id);
                        if(result.cycleSecond.observed==DiscreteOutputState::Unknown||
                           result.cycleSecond.logicallyConfirmed(DiscreteOutputState::ForcedOn)){
                            while(secondHold.elapsed()<cycleIntervalMs&&!cancelled()&&transportUsable())QThread::msleep(10);
                            result.cycleCompleted=!cancelled()&&transportUsable();
                        }
                    }
                }
            }
        }
        result.interrupted=cancelled()||!transportUsable();
        // An explicitly refused or definitely unsent start does not justify
        // modifying an existing force. Otherwise attempt individual release
        // even on manual stop or disconnect request, while the link survives.
        if(result.start.mayHaveSent&&!result.start.refused){
            const auto cleanupCancelled=[this](){return !transportUsable();};
            result.hostReleaseRequestOffsetMs=hold.elapsed();
            result.release=sendOutputRequest(id,releaseRequest,cleanupCancelled);
            result.hostReleaseExchangeEndOffsetMs=hold.elapsed();
            // 70/ID does not echo the parameter. A late start ACK could look
            // exactly like a release ACK: never credit it in this case.
            result.release.acknowledgementAmbiguous=uncertainStart;
            if(transportUsable()){
                result.release.observed=readDiscreteOutputForcing(cleanupCancelled).state(id);
                if(result.release.observed!=DiscreteOutputState::Unknown)
                    result.hostReadbackEndOffsetMs=hold.elapsed();
            }
            if(uncertainStart||!result.releaseAccepted()||
               (cycleIntervalMs>0&&result.release.observed!=DiscreteOutputState::Normal))
                m_discreteRecoveryRequired=true;
            // A release ACK with unavailable RAM readback is accepted by
            // the existing test policy, but it does not prove a normal
            // logical output. Do not deliberately change diagnostic session
            // for a passive RAM recovery after such an uncertain release.
            if(uncertainStart||!result.releaseAccepted()||
               result.release.observed!=DiscreteOutputState::Normal)
                m_ramRecoveryUnsafeAfterActuation=true;
        }
        // A stop can arrive while the mandatory release/readback is running.
        // Finish cleanup, but do not report the test as uninterrupted.
        result.interrupted=result.interrupted||cancelled()||!transportUsable();
        result.recoveryRequired=m_discreteRecoveryRequired;
        return result;
    }

    DiscreteCommandReceipt sendOutputRequest(quint8 id,const QByteArray &request,
                                               const std::function<bool()> &cancelled)
    {
        DiscreteCommandReceipt result;
        if(request.isEmpty()||!isOpen()||cancelled()||!transportUsable())return result;
        QByteArray prefix;prefix.append(char(0x70));prefix.append(char(id));
        QByteArray reply;
        const auto status=exchange(request,prefix,400,cancelled,&reply,&result.mayHaveSent);
        result.response=reply;
        result.acknowledged=(status==Status::Positive||status==Status::StoppedPositive)&&
            outputCommandAcknowledged(id,reply);
        result.refused=(status==Status::Negative||status==Status::StoppedNegative)&&
            reply.size()==3&&byte(reply,0)==0x7f&&byte(reply,1)==0x30;
        return result;
    }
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
    void notePassiveTransport(const QByteArray &command,const QString &detail){
        m_passiveTransportNotes.append(QStringLiteral("MEMS2J_SERIE t_ms=%1 commande=%2 %3")
            .arg(QDateTime::currentMSecsSinceEpoch())
            .arg(QString::fromLatin1(command.toHex().toUpper()),detail));
    }
    void failPassiveWrite(const QByteArray &command,const QString &stage,qint64 written,qint64 expected){
        m_passivePortFailure=true;
        notePassiveTransport(command,QStringLiteral("etape=%1 ecrits=%2 attendus=%3 tampon_tx=%4 erreur_qt=%5")
            .arg(stage).arg(written).arg(expected).arg(m_serial.bytesToWrite()).arg(int(m_serial.error())));
    }
    static QByteArray payloadPrefix(quint8 id)
    {
        QByteArray p;
        p.append(char(0x61)); p.append(char(id)); return p;
    }
    // Only automatic readCycle uses this wrapper; do not change the
    // timing of the handshake, actuator commands or on-demand readback.
    Status passiveReadExchange(const QByteArray &command,const QByteArray &positive,
                               const std::function<bool()> &cancelled,
                               QByteArray *reply,bool *mayHaveSent=nullptr){
        if(mayHaveSent)*mayHaveSent=false;
        m_passivePendingExpired=false;
        m_corruptExpectedOrdinary=false;
        m_passivePortFailure=false;
        // Observe actual driver errors at the time they occur. Normal
        // short wait timeouts are not hardware errors or extra log lines.
        QSet<int> observed;
        const auto errorConnection=QObject::connect(&m_serial,&QSerialPort::errorOccurred,&m_serial,
            [&](QSerialPort::SerialPortError error){
                if(error==QSerialPort::NoError||error==QSerialPort::TimeoutError)return;
                if(passiveSerialFatal(error))m_passivePortFailure=true;
                if(!observed.contains(int(error))){
                    observed.insert(int(error));
                    notePassiveTransport(command,QStringLiteral("erreur_qt=%1").arg(int(error)));
                }
            },Qt::DirectConnection);
        const auto stop=[this,&cancelled](){return cancelled()||m_passivePortFailure||!transportUsable();};
        auto result=runPassiveRead([&](int timeout){
            return exchange(command,positive,timeout,cancelled,reply,mayHaveSent,nullptr,&m_passivePendingExpired);
        },[&](int ms){
            QElapsedTimer gap;gap.start();
            return waitConnectionGap(ms,[&gap](){return gap.elapsed();},
                [](int part){QThread::msleep(static_cast<unsigned long>(part));},stop);
        },stop);
        // A terminal ordinary response may have arrived in the quiet
        // interval after its deadline. Consume it before another TX,
        // under the still unchanged request context. No extra wait.
        if(byte(command,0)==0x21&&passiveLateReadEligible(result,m_readDeadlineExpired,
                m_passivePendingExpired,stop(),m_serial.bytesAvailable()>0)){
            m_receive.append(traceReadAll());
            const auto late=receive(positive,0x21,0,cancelled,reply,nullptr,&m_passivePendingExpired);
            if(late!=Status::Timeout){
                result=late;
                m_readDeadlineExpired=false;
                notePassiveTransport(command,QStringLiteral("reponse-terminale-dans-intervalle"));
            }
        }
        QObject::disconnect(errorConnection);
        return result;
    }
    Status exchange(const QByteArray &command, const QByteArray &positive,
                    int timeout, const std::function<bool()> &cancelled,
                    QByteArray *reply,bool *mayHaveSent=nullptr,
                    bool *receiveDeadline=nullptr,bool *pendingExpired=nullptr,bool strictContext=false,
                    bool explicitClearPending=false,QByteArray *unmatchedInteractive=nullptr)
    {
        if(unmatchedInteractive)unmatchedInteractive->clear();
        if(receiveDeadline)*receiveDeadline=false;
        if(pendingExpired)*pendingExpired=false;
        if(mayHaveSent)*mayHaveSent=false;
        if(cancelled()||!transportUsable())return Status::Timeout;
        const auto framed=frame(command);
        if(framed.isEmpty())return Status::Timeout;
        // CB/C9 must not overwrite an unresolved transaction context.
        const bool explicitMutation=strictContext||command==learnedDataResetRequest()||command.startsWith(QByteArray::fromHex("31cb"));
        if(explicitMutation&&!prepareExplicitMutation(cancelled))return Status::Timeout;
        // The RAM request already has its own preflight before begin().
        // For ordinary reads and explicit clear, process complete bytes
        // already received BEFORE replacing the previous request context.
        // Never attribute an already buffered reply to the new request.
        if(!m_ready){
            // In particular, consume bytes received during the connection
            // pacing interval before replacing the previous echo/context.
            if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
            if(!prepareConnectionRequest(m_receive,m_lastSent,m_ram,&m_values)||
               cancelled()||!transportUsable())return Status::Timeout;
        }else if(byte(command,0)!=0x23){
            if(m_serial.bytesAvailable()>0)m_receive.append(traceReadAll());
            const auto identity=MemsStructuredSample::ramIdentity2J(m_values);
            if(byte(command,0)==0x21&&!explicitMutation)
                prepareOrdinaryRead(m_receive,m_lastSent,m_ram,identity,&m_values,m_readDeadlineExpired);
            else {
                const bool resolved=consumeBeforeRam(m_receive,m_lastSent,m_ram,identity,&m_values);
                if(explicitMutation&&!mutationPreflightReady(resolved,m_serial.bytesAvailable(),m_serial.bytesToWrite(),
                    cancelled()||!transportUsable(),manualReconnectRequiredAfterActuation()))return Status::Timeout;
            }
            if(cancelled()||!transportUsable())return Status::Timeout;
        }
        // Passive exchange must never append a new command to an
        // unfinished transmission. Do not clear the driver's TX queue
        // or guess which bytes actually reached the ECU.
        if(pendingExpired&&m_passivePortFailure)return Status::Timeout;
        if(pendingExpired&&m_serial.bytesToWrite()!=0){
            failPassiveWrite(command,QStringLiteral("tx-precedent-non-vide"),0,framed.size());
            return Status::Timeout;
        }
        m_readDeadlineExpired=false;
        m_lastSent=framed;
        const auto written=traceWrite(m_lastSent);
        // Negative/partial writes are conservatively ambiguous. Only an
        // explicit zero or an early return before write proves no submission.
        if(mayHaveSent)*mayHaveSent=written!=0;
        if(written!=m_lastSent.size()){
            if(pendingExpired)failPassiveWrite(command,QStringLiteral("ecriture-incomplete"),written,m_lastSent.size());
            return Status::Timeout;
        }
        QElapsedTimer writeTimer;
        writeTimer.start();
        const bool drained=drainQueuedWrite(400,
            [this](){return m_serial.bytesToWrite();},
            [this](int ms){return m_serial.waitForBytesWritten(ms);},
            [&writeTimer](){return writeTimer.elapsed();},
            [this,&cancelled,pendingExpired](){return cancelled()||!transportUsable()||
                (pendingExpired&&m_passivePortFailure);});
        if(pendingExpired&&!passiveWriteConfirmed(m_lastSent.size(),written,drained,m_serial.bytesToWrite())){
            if(!cancelled())failPassiveWrite(command,QStringLiteral("vidage-tx-incomplet"),written,m_lastSent.size());
            return Status::Timeout;
        }
        if(!drained)return Status::Timeout;
        return receive(positive,byte(command,0),timeout,cancelled,reply,receiveDeadline,pendingExpired,explicitClearPending,unmatchedInteractive);
    }
    Status receive(const QByteArray &positive, quint8 service, int timeout,
                   const std::function<bool()> &cancelled, QByteArray *reply,
                   bool *receiveDeadline=nullptr,bool *pendingExpired=nullptr,bool explicitClearPending=false,
                   QByteArray *unmatchedInteractive=nullptr)
    {
        if(receiveDeadline)*receiveDeadline=false;
        if(pendingExpired)*pendingExpired=false;
        QElapsedTimer timer;
        timer.start();
        bool transportFailed=false;
        bool responsePending=false;
        int clearPendingCeiling=-1,clearPendingUntil=-1;
        const auto receiveBudget=[&](){
            return explicitClearPending&&clearPendingUntil>=0?clearPendingUntil:
                passiveReceiveBudget(timeout,responsePending,pendingExpired!=nullptr);
        };
        for(;;)
        {
            // Validate bytes already acquired even if the request has stopped.
            // Never perform an additional serial read after that boundary.
            QByteArray payload;
            while(takeFramedPayload(m_receive,m_lastSent,&payload,
                    service==0x21&&pendingExpired?&m_corruptExpectedOrdinary:nullptr))
            {
                if(isRamReply(payload)){
                    if(service==0x23&&m_ram.waiting()&&responsePendingForService(payload,service))
                        responsePending=true;
                    if(m_ram.accept(payload,MemsStructuredSample::ramIdentity2J(m_values),&m_values)&&service==0x23){
                        if(reply)*reply=payload;
                        return validatedReplyStatus(byte(payload,0)==0x63,cancelled(),transportFailed||!transportUsable());
                    }
                    // A late RAM result is not the answer to an ordinary poll.
                    // Retain it as unclassified evidence only for a raw
                    // experiment; never project it into the new request.
                    if(unmatchedInteractive)*unmatchedInteractive=payload;
                    continue;
                }
                if (!positive.isEmpty()&&payload.startsWith(positive))
                { if(reply)*reply=payload; return validatedReplyStatus(true,cancelled(),transportFailed||!transportUsable()); }
                if (payload.size()>=3 && byte(payload,0)==0x7F &&
                    byte(payload,1)==service)
                {
                    if(responsePendingForService(payload,service)){
                        responsePending=true;
                        if(explicitClearPending){
                            const int now=int(timer.elapsed());
                            if(clearPendingCeiling<0)clearPendingCeiling=now+65535;
                            clearPendingUntil=faultClearPendingDeadline(now,clearPendingCeiling,payload);
                        }
                        if(unmatchedInteractive)*unmatchedInteractive=payload;
                        retainUnattributed21(&m_values,payload);
                        continue; // response pending, never terminal
                    }
                    if(reply)*reply=payload;
                    return validatedReplyStatus(false,cancelled(),transportFailed||!transportUsable());
                }
                // Retain a late ordinary read without changing current fields.
                // For an experimental transaction, preserve a validated
                // unclassified frame for display, without claiming it is
                // the correlated terminal response.
                if(unmatchedInteractive)*unmatchedInteractive=payload;
                retainUnattributed21(&m_values,payload);
            }
            const int budget=receiveBudget();
            const int remaining=budget-int(timer.elapsed());
            if(transportFailed||cancelled()||remaining<=0)break;
            // waitForBytesWritten or an earlier read can already have
            // queued RX bytes. Consume them before waiting for another event.
            const int wait=receiveWaitMs(m_serial.bytesAvailable(),remaining);
            if(wait>0)m_serial.waitForReadyRead(wait);
            m_receive.append(traceReadAll());
            if(!transportUsable()||(pendingExpired&&m_passivePortFailure))
                transportFailed=true;
        }
        // Cancellation/transport failure is not a proven receive timeout.
        // Never allow an early exit from an actuator exchange to abandon
        // its response context as though it were a completed read deadline.
        const bool expired=!cancelled()&&!transportFailed&&transportUsable()&&
            timer.elapsed()>=receiveBudget();
        m_readDeadlineExpired=(service==0x21||service==0x23)&&expired;
        if(receiveDeadline)*receiveDeadline=!responsePending&&expired;
        if(pendingExpired)*pendingExpired=passivePendingExpired(true,responsePending,expired);
        return Status::Timeout;
    }

    QSerialPort m_serial;
    QByteArray m_receive, m_lastSent;
    QVariantMap m_values;
    QStringList m_faults;
    int m_primaryPosition=0, m_extraPosition=0;
    int m_overviewPosition=0;
    ScopedPollCursor m_scopeCursor;
    int m_lastAcquisitionScope=0;
    int m_lastResponsiveOrdinary=-1;
    bool ramIdentityMissing() const{return MemsStructuredSample::ramIdentity2J(m_values).isEmpty();}
    Ram2JTracker m_ram;
    QPair<QString,QByteArray> m_ramResumeHint;
    bool m_ready=false;
    bool m_readDeadlineExpired=false;
    bool m_discreteRecoveryRequired=false;
    bool m_mutationRecoveryRequired=false;
    bool m_ramRecoveryReady=false;
    qulonglong m_ramRecoveryBefore=0;
    QElapsedTimer m_ramRecoveryProbeTimer;
    bool m_passivePendingExpired=false;
    bool m_corruptExpectedOrdinary=false;
    bool m_passivePortFailure=false;
    QStringList m_passiveTransportNotes;
    bool m_ramRecoveryUnsafeAfterActuation=false;
};
}
#endif // MEMS2JPROTOCOL_H
