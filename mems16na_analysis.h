#pragma once
// Read-only presentation of the V2 measurement schema, shared by live and replay.
#include "mems16na_log_schema.h"
#include "mems16na_presentation.h"
#include "memsextendeddtc_presentation.h"
#include <QByteArray>
#include <QDateTime>
#include <QMap>
#include <QVector>
#include <QtMath>
#include <limits>
#include <utility>

namespace Mems16Na { namespace Analysis {
struct Channel { const char *stem; const char *value; int label; const char *unit; };
inline const Channel *channels(std::size_t &n) {
    static const Channel c[]={
        {"ambient","ambient_c",29046,"°C"},{"fuel","fuel_c",29047,"°C"},
        {"pn","pn_active",29022,""},{"ac","ac_request",29023,""},
        {"idle_amplitude","idle_amplitude_rpm",29056,"RPM"},
        {"idle_signed","idle_signed_rpm",29024,"RPM"},
        {"idle_hot","idle_hot_steps",29025,"steps"},
        {"learn_voltage","learn_voltage_v",29026,"V"},
        {"throttle_voltage","throttle_voltage_v",29027,"V"},
        {"ignition_off","ignition_off",29028,""},
        {"injection_time","injection_time_us",29029,"µs"},
        {"idle_base","idle_base_steps",29030,"steps"},
        {"idle_error","idle_error_rpm",29031,"RPM"},
        {"tps_ref1","tps_ref1_tps",29032,"TPS"},{"tps_ref2","tps_ref2_tps",29032,"TPS"},
        {"tps_ref3","tps_ref3_tps",29032,"TPS"},{"tps_ref4","tps_ref4_tps",29032,"TPS"},
        {"learn_count","learn_count",29033,""},{"throttle_angle","throttle_angle_deg",6627,"°"},
        {"lambda","lambda_mv",29057,"mV"},{"lambda_fault","lambda_fault",29058,""},
        {"closed_loop","closed_loop",29059,""},
        {"ignition_on","ignition_on",2972303,""},
        {"fan_request","fan_request",2972304,""},
        {"ignition_adjustment","ignition_adjustment_deg",6643,"°"},
        {"ignition_adjustment_min","ignition_adjustment_min_deg",6643,"°"},
        {"ignition_adjustment_max","ignition_adjustment_max_deg",6643,"°"},
        {"idle_contact","idle_contact",6408,""},
        {"lambda_correction","lambda_correction_percent",6429,"%"},
        {"pn_input","pn_input",2972301,""}
    };
    n=sizeof(c)/sizeof(c[0]);return c;
}
inline QString channelLabel(const Channel &c) {
    QString t=I18n::text(c.label);
    if(c.label==29032)t=t.arg(QString::fromLatin1(c.stem).right(1));
    if(QString::fromLatin1(c.stem).endsWith(QStringLiteral("_min")))t+=QStringLiteral(" (min)");
    if(QString::fromLatin1(c.stem).endsWith(QStringLiteral("_max")))t+=QStringLiteral(" (max)");
    return t;
}
inline DtcResult recordedDtc(const SessionEvidence &s,Group group,std::uint8_t raw,const QString &recorded) {
    // Never promote historical unverified specialised NA data to a qualified
    // interpretation. Ordinary extended decoding already has per-bit evidence.
    if(s.readingProfile().documented&&recorded==QStringLiteral("unverified"))
        return decodeDtcByte(nullptr,group,raw);
    return s.receivedDtcByte(group,raw);
}
inline QString dtcName(int i) {return i<6?QStringLiteral("DTC %1").arg(i):QStringLiteral("7D/10");}
inline QString dtcStem(int i) {return i<6?QStringLiteral("na_dtc%1").arg(i):QStringLiteral("na_7d10");}
inline Group dtcGroup(int i) {
    static const Group g[]={Group::Dtc0,Group::Dtc1,Group::Dtc2,Group::Dtc3,Group::Dtc4,Group::Dtc5,Group::Indirect7D10};
    return g[i];
}
inline QString label(const QString &key) {
    if(key==QStringLiteral("na_timestamp"))return I18n::text(29060);
    if(key==QStringLiteral("na_sample_valid"))return I18n::text(29061);
    if(key==QStringLiteral("na_frame80_hex"))return I18n::text(29062).arg(QStringLiteral("80"));
    if(key==QStringLiteral("na_frame7d_hex"))return I18n::text(29062).arg(QStringLiteral("7D"));
    std::size_t n=0;const auto *c=channels(n);
    for(std::size_t i=0;i<n;++i) {
        const QString prefix=QStringLiteral("na_")+QString::fromLatin1(c[i].stem);
        const QString name=channelLabel(c[i]);
        if(key==prefix+QStringLiteral("_raw"))return I18n::text(29063).arg(prefix==QStringLiteral("na_fan_request")?QStringLiteral("7D/20"):name);
        if(key==prefix+QStringLiteral("_availability"))return I18n::text(29064).arg(name);
        if(key==QStringLiteral("na_")+QString::fromLatin1(c[i].value)+QStringLiteral("_value")) {
            QString unit=QString::fromUtf8(c[i].unit);
            if(unit==QStringLiteral("steps"))unit=I18n::text(29065);
            const QString suffix=QStringLiteral(" (")+unit+QLatin1Char(')');
            if(!unit.isEmpty()&&!name.contains(suffix.trimmed()))return name+suffix;
            return name;
        }
    }
    for(int i=0;i<7;++i) {
        const QString stem=dtcStem(i),name=dtcName(i);
        if(key==stem+QStringLiteral("_raw"))return I18n::text(29063).arg(name);
        if(key==stem+QStringLiteral("_availability"))return I18n::text(29064).arg(name);
        if(key==stem+QStringLiteral("_fault_bits"))return I18n::text(29066).arg(name);
        if(key==stem+QStringLiteral("_state_bits"))return I18n::text(29067).arg(name);
        if(key==stem+QStringLiteral("_unknown_bits"))return I18n::text(29068).arg(name);
    }
    return QString();
}
inline QString status(const QString &v) {
    if(v==QStringLiteral("available"))return I18n::text(29069);
    if(v==QStringLiteral("not_used"))return I18n::text(29001);
    if(v==QStringLiteral("unverified"))return I18n::text(29002);
    return I18n::text(29048);
}
inline QStringList keys(bool legacyChannels=false) {
    QStringList result;
    for(const auto &f:LogV2::fields(SessionEvidence{}, "",nullptr,legacyChannels))result<<QString::fromStdString(f.name);
    return result;
}
// Match recorded columns by their actual identifiers. The schema version
// identifies the decoder, not a compulsory order or exact field count.
inline QVector<int> replayColumnOrder(const QStringList &headers,bool legacyChannels)
{
    QMap<QString,int> positions;
    for(int i=0;i<headers.size();++i){
        const QString key=headers.at(i);
        if(key.isEmpty()||positions.contains(key))return {};
        positions.insert(key,i);
    }
    const QStringList expected=QStringList()<<QStringLiteral("time")<<keys(legacyChannels);
    // These are the integrity/receipt metadata needed to distinguish a
    // valid raw pair from a recorded complete DLL sample without capture.
    for(int i=0;i<5;++i)if(!positions.contains(expected.at(i)))return {};
    QVector<int> order;order.reserve(expected.size());
    for(const auto &key:expected)order<<positions.value(key,-1);
    return order;
}
inline QStringList replayOrderedFields(const QStringList &fields,const QVector<int> &order)
{
    QStringList result;
    for(int i=0;i<order.size();++i){
        const int position=order.at(i);
        if(i<5&&(position<0||position>=fields.size()))return {};
        result<<fields.value(position);
    }
    return result;
}
inline double gap(){return std::numeric_limits<double>::quiet_NaN();}
struct Row { QVector<double> numbers; QStringList texts; };
inline Row rowFromFields(const SessionEvidence &s,const std::vector<LogV2::Field> &fields) {
    Row out;
    QMap<QString,QString> data;
    for(const auto &f:fields)data.insert(QString::fromStdString(f.name),QString::fromStdString(f.value));
    for(const auto &f:fields) {
        const QString key=QString::fromStdString(f.name);
        const QString value=QString::fromStdString(f.value);
        bool ok=false;const double number=value.toDouble(&ok);
        const bool textual=key==QStringLiteral("na_timestamp")||key==QStringLiteral("na_frame80_hex")||key==QStringLiteral("na_frame7d_hex")||key.endsWith(QStringLiteral("_availability"));
        out.numbers<<((!textual&&ok&&qIsFinite(number))?number:gap());
        QString text=value;
        if(key.endsWith(QStringLiteral("_availability")))text=status(value);
        else if(value.isEmpty()) {
            text=I18n::text(29000);
            std::size_t n=0;const auto *c=channels(n);
            for(std::size_t i=0;i<n;++i)if(key==QStringLiteral("na_")+QString::fromLatin1(c[i].value)+QStringLiteral("_value"))
                text=status(data.value(QStringLiteral("na_")+QString::fromLatin1(c[i].stem)+QStringLiteral("_availability")));
        }
        // Keep the raw byte/mask as the plotted value and show all circuits in Columns.
        for(int i=0;i<7;++i)if(key==dtcStem(i)+QStringLiteral("_raw")){
            auto d=s.dtc(dtcGroup(i));
            if(d.availability==Availability::Missing&&!value.isEmpty()){
                bool rawOk=false;const unsigned raw=value.toUInt(&rawOk);
                if(rawOk&&raw<=255){
                    const auto r=static_cast<std::uint8_t>(raw);
                    const auto stored=data.value(dtcStem(i)+QStringLiteral("_availability"));
                    d=recordedDtc(s,dtcGroup(i),r,stored);
                }
            }
            const auto *reading=s.readingProfile().documented;
            const auto detail=!reading&&i>=2&&d.availability!=Availability::Missing?
                MemsExtendedDtc::text(&s,i,d.raw):dtcText(reading,dtcGroup(i),d,s.firmwareName().c_str());
            text=(value.isEmpty()?QString():value+QStringLiteral(" — "))+detail;
        }
        out.texts<<text;
    }
    return out;
}
inline Row row(const SessionEvidence &s,const QString &timestamp,const mems_data *complete=nullptr,bool legacyChannels=false) {
    return rowFromFields(s,LogV2::fields(s,timestamp.toStdString(),complete,legacyChannels));
}
// Replay a complete DLL measurement logged without the auxiliary raw capture.
// Recompute documented conversions from recorded raw fields and availability.
// Never invent the original packet or treat an unverified field as qualified.
inline Row rowFromRecordedComplete(const SessionEvidence &s,const QString &timestamp,const QStringList &stored,bool legacyChannels=false) {
    auto fields=LogV2::fields(s,timestamp.toStdString(),nullptr,legacyChannels);
    if(stored.size()!=int(fields.size())||stored.value(1)!=QStringLiteral("0")||
       !stored.value(2).isEmpty()||!stored.value(3).isEmpty())return rowFromFields(s,fields);
    QMap<QString,QString> raw;
    for(int i=0;i<int(fields.size());++i){
        auto &f=fields[std::size_t(i)];
        const QString key=QString::fromStdString(f.name),value=stored.at(i);
        if(key.startsWith(QStringLiteral("80x"))||key.startsWith(QStringLiteral("7dx"))){
            bool ok=false;const double v=value.toDouble(&ok);
            if(ok&&qIsFinite(v))f.value=value.toStdString();
        }else if(key.startsWith(QStringLiteral("na_"))&&key.endsWith(QStringLiteral("_raw"))){
            bool ok=false;const unsigned v=value.toUInt(&ok);
            if(ok&&v<=65535){f.value=value.toStdString();raw.insert(key.chopped(4),value);}
        }
    }
    for(auto &f:fields){
        const QString key=QString::fromStdString(f.name);
        if(key.endsWith(QStringLiteral("_availability"))&&raw.contains(key.chopped(13)))
            f.value="unverified";
        else if(key.endsWith(QStringLiteral("_unknown_bits"))&&raw.contains(key.chopped(13)))
            f.value=raw.value(key.chopped(13)).toStdString();
    }
    // Restore only the shared ordinary-frame conversions from actual recorded
    // octets. No catalogue or reconstructed packet is needed.
    for(const auto &spec: {std::pair<const char*,const char*>{"na_lambda","na_lambda_mv_value"},
                           std::pair<const char*,const char*>{"na_idle_signed","na_idle_signed_rpm_value"},
                           std::pair<const char*,const char*>{"na_closed_loop","na_closed_loop_value"}}) {
        const QString stem=QString::fromLatin1(spec.first);
        bool ok=false;const unsigned v=raw.value(stem).toUInt(&ok);
        if(!ok||v>255)continue;
        const auto decoded=stem==QStringLiteral("na_lambda")?ordinaryLambdaMv(v):
            stem==QStringLiteral("na_closed_loop")?ordinaryClosedLoop(v):ordinaryIdleSigned(v);
        for(auto &field:fields){
            const auto key=QString::fromStdString(field.name);
            if(key==stem+QStringLiteral("_availability"))field.value=LogV2::availability(decoded.availability);
            else if(key==QString::fromLatin1(spec.second))field.value=LogV2::number(decoded.calculated);
        }
    }
    // Restore only recorded, qualified physical channels, recomputing from
    // raw values with the same decoder as live data. Old unverified fields
    // remain unverified; no synthetic packet or trust in recorded arithmetic.
    Measurements rm{};
    auto load=[&](const char *stem,Value &v,unsigned max=255u){
        bool ok=false;const unsigned r=raw.value(QStringLiteral("na_")+QString::fromLatin1(stem)).toUInt(&ok);
        if(ok&&r<=max)v=unverified(r);
    };
    load("ambient",rm.ambient);
    load("fuel",rm.fuel);
    load("pn",rm.pn);
    load("ac",rm.ac);
    load("idle_amplitude",rm.idleAmplitude);
    load("idle_signed",rm.idleSigned);
    load("idle_hot",rm.idleHot);
    load("learn_voltage",rm.learnVoltage);
    load("throttle_voltage",rm.throttleVoltage);
    load("ignition_off",rm.ignitionOff);
    load("injection_time",rm.injectionTime);
    load("idle_base",rm.idleBase);
    load("idle_error",rm.idleError,65535u);
    load("tps_ref1",rm.throttleReference[0],65535u);
    load("tps_ref2",rm.throttleReference[1],65535u);
    load("tps_ref3",rm.throttleReference[2],65535u);
    load("tps_ref4",rm.throttleReference[3],65535u);
    load("learn_count",rm.learnCount);
    load("throttle_angle",rm.throttleAngle);
    load("lambda",rm.lambdaMv);
    load("lambda_fault",rm.lambdaFault);
    load("closed_loop",rm.closedLoop);
    auto qm=qualifyReceivedMeasurements(s,rm);
    // 7D/01 was recorded in the historical schema as a received byte.
    // Recheck the complementary 80/1B state without reconstructing a packet.
    QMap<QString,QString> original;
    for(const auto &f:fields)original.insert(QString::fromStdString(f.name),QString::fromStdString(f.value));
    const auto wire=[&](const char *key){
        bool ok=false;const unsigned v=original.value(QString::fromLatin1(key)).toUInt(&ok);
        return ok&&v<=255?unverified(v):missing();
    };
    auto on=wire("7dx01_ignition_switch");
    if(Mems217::ordinary19(s)||s.identifiedProfile())
        Mems220::qualifyIgnition(qm.ignitionOff,on,Mems217::ordinary19(s)?0:s.identifiedProfile()->ignitionSourceMask);
    const Value decoded[]={qm.ambient,qm.fuel,qm.pn,qm.ac,qm.idleAmplitude,qm.idleSigned,qm.idleHot,qm.learnVoltage,qm.throttleVoltage,qm.ignitionOff,qm.injectionTime,qm.idleBase,qm.idleError,qm.throttleReference[0],qm.throttleReference[1],qm.throttleReference[2],qm.throttleReference[3],qm.learnCount,qm.throttleAngle,qm.lambdaMv,qm.lambdaFault,qm.closedLoop};
    std::size_t channelCount=0;const auto *channelList=channels(channelCount);
    for(std::size_t i=0;i<channelCount&&i<sizeof(decoded)/sizeof(decoded[0]);++i){
        const QString ak=QStringLiteral("na_")+QString::fromLatin1(channelList[i].stem)+QStringLiteral("_availability");
        const QString vk=QStringLiteral("na_")+QString::fromLatin1(channelList[i].value)+QStringLiteral("_value");
        int index=-1;
        for(int j=0;j<int(fields.size());++j)if(QString::fromStdString(fields[std::size_t(j)].name)==ak)index=j;
        if(index<0)continue;
        const auto &v=decoded[i];
        if(v.availability==Availability::Missing)continue;
        // A proven ordinary 1.9 wire mapping may be reapplied to older raw
        // samples; specialized historical NA qualification stays unchanged.
        const QString stem=QString::fromLatin1(channelList[i].stem);
        const bool ordinaryLegacy=s.ordinaryTransportKnown()&&!s.ordinary19Transport()&&!s.identifiedProfile();
        const bool shared=legacyChannels&&(i==0||i==1||i==18||
            (ordinaryLegacy&&(stem==QStringLiteral("throttle_voltage")||stem==QStringLiteral("idle_base"))));
        if(!shared&&!Mems217::ordinary19(s)&&stored.at(index)!=QString::fromLatin1(LogV2::availability(v.availability)))continue;
        fields[std::size_t(index)].value=LogV2::availability(v.availability);
        if(v.availability==Availability::Available)for(auto &f:fields)
            if(QString::fromStdString(f.name)==vk)f.value=LogV2::number(v.calculated);
    }
    if(legacyChannels){
        // Recreate additive channels from existing raw receipts, not from
        // previously rounded physical values. Old files need no new columns.
        auto update=[&](const char *stem,const char *unit,const Value &v){
            std::vector<LogV2::Field> decodedFields;
            LogV2::value(decodedFields,stem,unit,v);
            for(auto &field:fields)for(const auto &replacement:decodedFields)
                if(field.name==replacement.name)field.value=replacement.value;
        };
        update("ignition_on","ignition_on",on);
        auto idle=wire("80x0A_idle_switch");
        if(idle.availability!=Availability::Missing&&Mems217::ordinaryIdleSwitchKnown(s,idle.raw))
            idle=available(idle.raw,idle.raw==0);
        update("idle_contact","idle_contact",idle);
        auto pn=qm.pn;
        if(Mems217::ordinary19(s))pn=Mems220::ordinaryPnInput(pn);
        update("pn_input","pn_input",pn);
        const auto lambdaRaw=wire("7dx0C_short_term_fuel_trim");
        auto lambda=lambdaRaw;
        if(lambdaRaw.availability!=Availability::Missing){
            const auto v=Mems219::correctionReading(s,true,int(lambdaRaw.raw));
            if(v.kind==Mems219::CorrectionKind::Qualified)lambda=available(lambdaRaw.raw,v.value);
        }
        update("lambda_correction","lambda_correction_percent",lambda);
        // Recompute physical legacy temperatures from recorded raw bytes.
        // Do not preserve an erroneous 200 C from an old CSV.
        for(auto &f:fields){
            const Value *v=f.name=="80x04_ambient_temp"?&qm.ambient:f.name=="80x06_fuel_temp"?&qm.fuel:nullptr;
            if(v&&v->availability!=Availability::Missing)
                f.value=v->availability==Availability::Available?LogV2::number(v->calculated):"";
        }
        // Old raw angle column remains readable. The physical channel is
        // re-established even when a historical file did not qualify it.
        const auto angle=wire("7dx02_throttle_angle");
        if(angle.availability!=Availability::Missing&&qm.throttleAngle.availability==Availability::Missing)
            update("throttle_angle","throttle_angle_deg",available(angle.raw,Mems219::ordinaryThrottleDeg(s,angle.raw)));
        // A DLL-only sample cannot provide an unrecorded extension byte.
        // If a later recorder supplied its raw value, decode only that receipt.
        const auto fanRaw=wire("na_fan_request_raw");
        auto fan=fanRaw;
        if(fanRaw.availability!=Availability::Missing&&Mems217::ordinary19(s)&&
           Mems19FieldFacts::fanRequestDocumented(s.firmwareName().c_str())&&(fanRaw.raw==0||fanRaw.raw==8))
            fan=available(fanRaw.raw,fanRaw.raw!=0);
        update("fan_request","fan_request",fan);
        const auto rawAdjustment=wire("7dx12_ignition_advance2");
        const auto rawMagnitude=wire("80x15_ignition_advance_offset");
        Mems219::IgnitionAdjustmentRange adjustment{Availability::Missing,0,0,0};
        if(rawAdjustment.availability!=Availability::Missing){
            if(Mems217::ordinary19(s)){
                const auto magnitude=rawMagnitude.availability==Availability::Missing?
                    Mems219::IgnitionOffsetMagnitude{Availability::Missing,0,0,0}:
                    Mems219::ignitionMagnitudeFromRaw19(rawMagnitude.raw);
                adjustment=Mems219::ignitionAdjustmentFromRaw19(rawAdjustment.raw,magnitude);
            }else{
                const int v=int(rawAdjustment.raw)-48;
                adjustment={Availability::Available,rawAdjustment.raw,v,v};
            }
        }
        update("ignition_adjustment","ignition_adjustment_deg",LogV2::adjustmentValue(adjustment));
        update("ignition_adjustment_min","ignition_adjustment_min_deg",LogV2::adjustmentValue(adjustment,-1));
        update("ignition_adjustment_max","ignition_adjustment_max_deg",LogV2::adjustmentValue(adjustment,1));
        if(Mems217::ordinary19(s)){
            bool ok=false;const unsigned error=original.value(QStringLiteral("7dx14-15_raw")).toUInt(&ok);
            if(ok&&error<=65535)for(auto &f:fields)
                if(f.name=="7dx14-15_idle_error_hot_corrected")f.value=LogV2::number(int(error)-32768);
        }
    }
    // Preserve an interpretation already established and recorded from the
    // complete sample, rechecking it against the current decoder. Older
    // logs that marked the same byte unverified remain unverified.
    for(int group=0;group<7;++group){
        const auto stem=dtcStem(group);
        bool ok=false;const unsigned v=raw.value(stem).toUInt(&ok);
        if(!ok||v>255)continue;
        int availabilityIndex=-1;
        for(int i=0;i<int(fields.size());++i)
            if(QString::fromStdString(fields[std::size_t(i)].name)==stem+QStringLiteral("_availability"))
                availabilityIndex=i;
        if(availabilityIndex<0)continue;
        const QString recorded=stored.at(availabilityIndex);
        if(recorded!=QStringLiteral("available")&&recorded!=QStringLiteral("not_used")&&recorded!=QStringLiteral("unverified"))continue;
        const auto d=recordedDtc(s,dtcGroup(group),static_cast<std::uint8_t>(v),recorded);
        if(!Mems217::ordinary19(s)&&QString::fromLatin1(LogV2::availability(d.availability))!=recorded)continue;
        for(auto &field:fields){
            const auto key=QString::fromStdString(field.name);
            if(key==stem+QStringLiteral("_availability"))field.value=LogV2::availability(d.availability);
            else if(key==stem+QStringLiteral("_fault_bits")&&(d.availability==Availability::Available||d.faultBits))
                field.value=LogV2::number(d.faultBits);
            else if(key==stem+QStringLiteral("_state_bits")&&(d.availability==Availability::Available||d.stateBits))
                field.value=LogV2::number(d.stateBits);
            else if(key==stem+QStringLiteral("_unknown_bits"))
                field.value=d.availability==Availability::NotUsed?"":LogV2::number(d.unknownBits);
        }
    }
    return rowFromFields(s,fields);
}
inline QByteArray exactHex(const QString &text,int bytes) {
    if(text.size()!=bytes*2)return {};
    const QByteArray ascii=text.toLatin1();
    const QByteArray raw=QByteArray::fromHex(ascii);
    if(raw.size()!=bytes||raw.toHex().toUpper()!=ascii.toUpper())return {};
    return raw;
}
inline std::vector<std::uint8_t> bytes(const QByteArray &b) {return {b.begin(),b.end()};}
inline void observe(SessionEvidence &s,std::uint8_t cmd,const QByteArray &payload) {
    s.tx({cmd});auto v=bytes(payload);v.insert(v.begin(),cmd);s.rx(v);s.finish();
}
inline SessionEvidence identity(const QString &firmware,const QString &ecuId) {
    SessionEvidence s;
    const QByteArray id=exactHex(ecuId,4),name=firmware.toLatin1();
    if(id.size()!=4)return s;
    // Header stores the verified D0 identity and D1 name from the original
    // logger. This reconstructs local evidence, not an ECU transaction.
    observe(s,0xd0,id);if(name.size()==8)observe(s,0xd1,name+id);
    return s;
}
inline QByteArray recordedPacket(const QString &hex) {
    if(hex.size()<2||hex.size()>510||hex.size()%2!=0)return {};
    const auto packet=exactHex(hex,hex.size()/2);
    return !packet.isEmpty()&&quint8(packet.at(0))==packet.size()?packet:QByteArray();
}
inline SessionEvidence replayPackets(const SessionEvidence &identified,const QByteArray &a,
                                     const QByteArray &b,std::int64_t receivedAt=0) {
    SessionEvidence s=identified;
    s.observeRawPair(reinterpret_cast<const std::uint8_t*>(a.constData()),std::size_t(a.size()),
                     reinterpret_cast<const std::uint8_t*>(b.constData()),std::size_t(b.size()),receivedAt);
    return s;
}
inline SessionEvidence replay(const SessionEvidence &identified,const QString &sampleValid,
                              const QString &frame80,const QString &frame7d) {
    SessionEvidence s=identified;s.discardPair();
    const bool paired=sampleValid==QStringLiteral("1");
    if(!paired&&sampleValid!=QStringLiteral("0"))return s;
    const auto a=recordedPacket(frame80),b=recordedPacket(frame7d);
    // A damaged or absent companion cannot invalidate the independent
    // receipt. An explicitly incomplete row with two valid packets cannot
    // establish their association, so never promote it to a valid pair.
    if(!paired&&!a.isEmpty()&&!b.isEmpty())return s;
    return replayPackets(s,a,b);
}
// Structured logs record the acquisition time for each raw packet. Recover
// each valid receipt at its own time; never combine different acquisitions.
inline std::vector<SessionEvidence> replayTimedReceipts(const SessionEvidence &identified,
        const QString &frame80,std::int64_t at80,const QString &frame7d,std::int64_t at7d) {
    const auto a=at80>0?recordedPacket(frame80):QByteArray();
    const auto b=at7d>0?recordedPacket(frame7d):QByteArray();
    std::vector<SessionEvidence> receipts;
    if(!a.isEmpty()&&!b.isEmpty()&&at80==at7d){
        receipts.push_back(replayPackets(identified,a,b,at80));
    }else{
        if(!a.isEmpty())receipts.push_back(replayPackets(identified,a,QByteArray(),at80));
        if(!b.isEmpty())receipts.push_back(replayPackets(identified,QByteArray(),b,at7d));
    }
    return receipts;
}
} }
