#pragma once
// Read-only adapter for the exact same qualified decoder and diagnostic table.
// No serial I/O, profile guessing, duplicate conversion or legacy rule reuse.
#include "../mems16na_presentation.h"
#include "../mems16na_received.h"
#include "../mems16na_analysis.h"
#include "../mems219_units.h"
#include "../mems_structured_sample.h"
#include "../rosco.h"
#include "ExpertTypes.h"
#include "IaResponseLogic.h"
#include <QRegularExpression>
#include <QDateTime>
#include <QVariantMap>

namespace IaMemsNa {
inline ExpertObservation additionalObservation(const Mems16Na::SessionEvidence &na,
                                                const mems_data *data,qint64 timestamp)
{
    using namespace Mems16Na;
    if(na.incompleteReceipt())data=nullptr;
    ExpertObservation out;
    out.timestampMs=timestamp;
    const auto m=receivedMeasurements(na,data);
    auto &v=out.values;
    auto insert=[&](const char *key,const Value &value) {
        const QString name=QString::fromLatin1(key);
        if(value.availability!=Availability::Missing)
            v.insert(name+QStringLiteral("_raw"),value.raw);
        if(value.availability==Availability::Available)
            v.insert(name,value.calculated);
    };
    // Full and short receipts share these already established conversions.
    const auto common=ordinaryCommonMeasurements(na,data);
    insert("air_fuel_ratio",common.airFuelRatio);
    insert("lambda_frequency",common.lambdaFrequency);
    insert("lambda_duty_percent",common.lambdaDuty);
    insert("canister_duty_percent",common.canisterDuty);
    insert("idle_deviation_rpm",common.idleDeviation);
    insert("crank_signal",common.crankSignal);
    insert("idle_contact",common.idleContact);
    insert("ignition_on",common.ignitionOn);
    const auto b=Mems217::frame7d(na);
    const int shortRaw=Mems217::present(b,12)?int(b.bytes[12]):data?int(data->short_term_fuel_trim):-1;
    const auto shortTrim=Mems219::correctionReading(na,true,shortRaw);
    if(shortRaw>=0)v.insert(QStringLiteral("short_term_trim_raw"),shortRaw);
    if(shortTrim.kind==Mems219::CorrectionKind::Qualified)
        v.insert(QStringLiteral("short_term_trim_pct"),shortTrim.value);
    insert("ambient_c",m.ambient);insert("fuel_c",m.fuel);
    insert("pn_active",m.pn);insert("ac_active",m.ac);
    insert("idle_amplitude_rpm",m.idleAmplitude);insert("idle_signed_rpm",qualifiedIdleSigned(m));
    insert("idle_hot_steps",m.idleHot);insert("learn_voltage_v",m.learnVoltage);
    insert("throttle_voltage_v",m.throttleVoltage);insert("ignition_off",m.ignitionOff);
    insert("injection_time_us",m.injectionTime);insert("idle_base_steps",m.idleBase);
    insert("idle_error_rpm",m.idleError);insert("learn_count",m.learnCount);
    insert("throttle_angle_deg",m.throttleAngle);insert("lambda_mv",m.lambdaMv);
    insert("lambda_fault_active",m.lambdaFault);insert("closed_loop",m.closedLoop);
    for(int i=0;i<4;++i){
        const QByteArray key=QStringLiteral("tps_ref%1_tps").arg(i+1).toLatin1();
        insert(key.constData(),m.throttleReference[i]);
    }
    const Group groups[]={Group::Dtc0,Group::Dtc1,Group::Dtc2,Group::Dtc3,Group::Dtc4,Group::Dtc5,Group::Indirect7D10};
    for(int i=0;i<7;++i){
        const auto d=receivedDtc(na,groups[i],data);
        const QString k=i<6?QStringLiteral("na_dtc%1").arg(i):QStringLiteral("na_7d10");
        v.insert(k+QStringLiteral("_availability"),int(d.availability));
        if(d.availability!=Availability::Missing)v.insert(k+QStringLiteral("_raw"),d.raw);
        if(d.availability==Availability::Available||d.faultBits)
            v.insert(k+QStringLiteral("_fault"),d.faultBits);
        if(d.availability==Availability::Available||d.stateBits)
            v.insert(k+QStringLiteral("_state"),d.stateBits);
        if(d.availability==Availability::Available||d.availability==Availability::Unverified)
            v.insert(k+QStringLiteral("_unknown"),d.unknownBits);
    }
    return out;
}
inline ExpertObservation additionalObservation(const Mems16Na::SessionEvidence &na,
                                                const mems_data &data,qint64 timestamp)
{
    return additionalObservation(na,&data,timestamp);
}
// Enrich the IA's own partial sample, not the existing CSV or GUI schema.
// The separate DTC route already retains every DTC group.
inline QVariantMap partialObservationValues(const QVariantMap &base,const Mems16Na::SessionEvidence &na)
{
    if(!na.incompleteReceipt())return base;
    QVariantMap result=base;
    QVariantMap times=result.value(QStringLiteral("_received_at")).toMap();
    const auto extra=additionalObservation(na,nullptr,na.rawPairReceivedAt());
    for(auto it=extra.values.cbegin();it!=extra.values.cend();++it){
        if(it.key().startsWith(QStringLiteral("na_"))||result.contains(it.key()))continue;
        result.insert(it.key(),it.value());times.insert(it.key(),extra.timestampMs);
    }
    result.insert(QStringLiteral("_received_at"),times);
    return result;
}
inline ExpertObservation observation(const Mems16Na::SessionEvidence &na,
                                      const mems_data &data,qint64 timestamp)
{
    auto out=additionalObservation(na,data,timestamp);
    auto &v=out.values;
    // Independent measurements retained in the Diagnostic page.
    v.insert(QStringLiteral("rpm"),data.engine_rpm);
    v.insert(QStringLiteral("coolant_c"),int(data.coolant_temp)-55.0);
    v.insert(QStringLiteral("intake_air_c"),int(data.intake_air_temp)-55.0);
    v.insert(QStringLiteral("map_kpa"),data.map_kpa);
    v.insert(QStringLiteral("battery_v"),data.battery_voltage/10.0);
    v.insert(QStringLiteral("coil_time_ms"),data.coil_time*0.002);
    v.insert(QStringLiteral("ignition_advance_deg"),data.ignition_advance*0.5-24.0);
    v.insert(QStringLiteral("iac_position"),data.iac_position);
    return out;
}
// The ordinary diagnostic engine keeps its existing inputs. Append the
// additional actual bytes and independently qualified readings from the
// shared decoder, without replacing an existing historical value or routing
// an ordinary ECU through the specialised NA diagnostic rules.
inline void appendOrdinaryReceivedEvidence(ExpertObservation &target,const Mems16Na::SessionEvidence &s,const mems_data &data) {
    const auto extra=additionalObservation(s,s.incompleteReceipt()?nullptr:&data,target.timestampMs);
    // The shared decoder itself determines field presence and qualification.
    // No second list may discard a qualified field; existing engine inputs
    // are never overwritten and ordinary baseline ownership stays unchanged.
    for(auto it=extra.values.constBegin();it!=extra.values.constEnd();++it)
        if(!target.values.contains(it.key()))target.values.insert(it.key(),it.value());
}
inline QString measurementDetails(const Mems16Na::SessionEvidence &na,const mems_data *received=nullptr)
{
    using namespace Mems16Na;
    const auto m=receivedMeasurements(na,received);
    QStringList out;
    auto add=[&](int key,const QString &value){out<<I18n::text(key)+QStringLiteral(" : ")+value;};
    add(29046,numeric(m.ambient,0,QStringLiteral(" °C")));
    add(29047,numeric(m.fuel,0,QStringLiteral(" °C")));
    add(29022,m.pn.availability==Availability::Available?
        (m.pn.calculated?QStringLiteral("P/N"):I18n::text(29035)):statusText(m.pn));
    add(29023,state(m.ac,29036,29037));
    add(29024,idleCorrection(m));
    add(29025,steps(m.idleHot));
    add(29026,numeric(m.learnVoltage,1,QStringLiteral(" V")));
    add(29027,numeric(m.throttleVoltage,2,QStringLiteral(" V")));
    add(29028,state(m.ignitionOff,29038,29039));
    add(29029,numeric(m.injectionTime,0,QStringLiteral(" µs")));
    out<<I18n::text(29044);
    add(29030,steps(m.idleBase));
    add(29031,numeric(m.idleError,0,QStringLiteral(" RPM")));
    out<<I18n::text(29043);
    for(int i=0;i<4;++i)out<<I18n::text(29032).arg(i+1)+QStringLiteral(" : ")+numeric(m.throttleReference[i],2,QStringLiteral(" TPS"));
    out<<I18n::text(29041);
    if(na.identifiedProfile()&&na.identifiedProfile()->repeatedThrottleReference)out<<I18n::text(29042);
    add(29033,numeric(m.learnCount,0));
    add(6627,numeric(m.throttleAngle,1,QStringLiteral(" °")));
    add(29057,numeric(m.lambdaMv,0,QStringLiteral(" mV")));
    add(29058,state(m.lambdaFault,29038,29039));
    add(29059,state(m.closedLoop,29038,29039));
    out<<I18n::text(29054);
    return out.join(QLatin1Char('\n'));
}
// Use the exact labels and units already present on the ordinary data
// pages. Raw counts have no physical unit.
inline QString commonReceivedFieldLabel(const QString &key,QString *unit) {
    const bool raw=key.endsWith(QStringLiteral("_raw"));
    const QString base=raw?key.chopped(4):key;
    const struct {const char *key;int label;const char *unit;} fields[]={
        {"air_fuel_ratio",6629,"AFR"},{"lambda_frequency",6632,""},
        {"lambda_duty_percent",6633,"%"},{"canister_duty_percent",6638,"%"},
        {"idle_deviation_rpm",6619,"RPM"},{"crank_signal",5198,""},
        {"idle_contact",6611,""},{"ignition_on",6626,""}};
    for(const auto &field:fields)if(base==QString::fromLatin1(field.key)){
        if(!raw&&unit)*unit=QString::fromUtf8(field.unit);
        const QString label=I18n::text(field.label);
        return raw?I18n::text(29063).arg(label):label;
    }
    return key;
}
// Use the existing analysis catalogue for the supplementary IA history.
// The catalogue describes field labels and units, not eligible firmwares.
// Preserve the original eight lines and their order; include every other
// received channel separately, without mixing raw values and physical units.
inline QStringList supplementaryHistory(const QList<ExpertObservation> &history,bool ordinary=false)
{
    QStringList lines;
    QStringList seen;
    const auto append=[&](const QString &key,const QString &label,const QString &unit){
        if(seen.contains(key))return;
        seen<<key;
        for(bool raw:{false,true}){
            if(ordinary&&!raw&&key==QStringLiteral("lambda_mv"))continue; // already in ordinary history
            double lo=0,hi=0,last=0;
            int count=0;
            const QString selected=raw?key+QStringLiteral("_raw"):key;
            for(const auto &sample:history){
                if(!sample.values.contains(selected))continue;
                const double value=sample.values.value(selected);
                if(!std::isfinite(value))continue;
                if(!count)lo=hi=value;else {lo=qMin(lo,value);hi=qMax(hi,value);}
                last=value;++count;
            }
            if(!count)continue;
            if(raw)lines<<I18n::text(29063).arg(label)+QStringLiteral(" : min %1 / max %2 / %3")
                .arg(lo,0,'f',0).arg(hi,0,'f',0).arg(last,0,'f',0);
            else lines<<label+QStringLiteral(" : min %1 / max %2 / %3 %4")
                .arg(lo,0,'f',2).arg(hi,0,'f',2).arg(last,0,'f',2).arg(unit);
        }
    };
    const struct Metric {const char *key;int label;const char *unit;} prior[]={
        {"injection_time_us",29029," µs"},{"idle_error_rpm",29031," RPM"},
        {"idle_signed_rpm",29024," RPM"},{"throttle_voltage_v",29027," V"},
        {"lambda_mv",29057," mV"},{"learn_count",29033,""},
        {"idle_hot_steps",29025,""},{"idle_base_steps",29030,""}};
    for(const auto &metric:prior)
        append(QString::fromLatin1(metric.key),I18n::text(metric.label),QString::fromUtf8(metric.unit));
    std::size_t n=0;
    const auto *channels=Mems16Na::Analysis::channels(n);
    for(std::size_t i=0;i<n;++i){
        const auto &c=channels[i];
        QString key=QString::fromLatin1(c.value);
        // Keep the existing observation adapter's keys.
        if(key==QStringLiteral("ac_request"))key=QStringLiteral("ac_active");
        if(key==QStringLiteral("lambda_fault"))key=QStringLiteral("lambda_fault_active");
        QString unit=QString::fromUtf8(c.unit);
        if(unit==QStringLiteral("steps"))unit=I18n::text(29065);
        if(!unit.isEmpty())unit.prepend(QLatin1Char(' '));
        append(key,Mems16Na::Analysis::channelLabel(c),unit);
    }
    const QStringList paired=seen;
    // Base metrics already have their own presentation in the ordinary route.
    // Other received series must not be discarded by the label catalogue.
    if(ordinary)for(const char *key:{"rpm","map_kpa","coolant_c","battery_v","lambda_mv",
                                    "ignition_advance_deg","coil_time_ms"})
        if(!seen.contains(QString::fromLatin1(key)))seen<<QString::fromLatin1(key);
    QStringList extra;
    for(const auto &sample:history)for(auto it=sample.values.cbegin();it!=sample.values.cend();++it){
        const QString key=it.key();
        if(key.startsWith(QLatin1Char('_'))||key.endsWith(QStringLiteral("_availability"))||
           key==QStringLiteral("fault_interpretation_complete")||!std::isfinite(it.value()))continue;
        if(seen.contains(key)||(key.endsWith(QStringLiteral("_raw"))&&paired.contains(key.chopped(4))))continue;
        if(!extra.contains(key))extra<<key;
    }
    extra.sort();
    for(const QString &key:extra){
        double lo=0,hi=0,last=0;int count=0;
        for(const auto &sample:history){
            if(!sample.values.contains(key))continue;
            const double n=sample.values.value(key);
            if(!std::isfinite(n))continue;
            if(!count)lo=hi=n;else {lo=qMin(lo,n);hi=qMax(hi,n);}
            last=n;++count;
        }
        if(count){
            QString unit;
            const QString label=commonReceivedFieldLabel(key,&unit);
            lines<<label+QStringLiteral(" : min %1 / max %2 / %3")
                .arg(QString::number(lo,'g',15),QString::number(hi,'g',15),QString::number(last,'g',15))+
                (unit.isEmpty()?QString():QStringLiteral(" ")+unit);
        }
    }
    return lines;
}
// Direct lookup of an acquired field. The key is evidence, while this
// catalogue supplies only existing labels and documented units.
inline QString receivedFieldLabel(const QString &key,QString *unit)
{
    const bool raw=key.endsWith(QStringLiteral("_raw"));
    const QString base=raw?key.chopped(4):key;
    std::size_t count=0;const auto *channels=Mems16Na::Analysis::channels(count);
    for(std::size_t j=0;j<count;++j){
        const auto &channel=channels[j];
        QString candidate=QString::fromLatin1(channel.value);
        if(candidate==QStringLiteral("ac_request"))candidate=QStringLiteral("ac_active");
        if(candidate==QStringLiteral("lambda_fault"))candidate=QStringLiteral("lambda_fault_active");
        if(candidate!=base)continue;
        if(!raw){
            *unit=QString::fromUtf8(channel.unit);
            if(*unit==QStringLiteral("steps"))*unit=I18n::text(29065);
        }
        const QString label=Mems16Na::Analysis::channelLabel(channel);
        return raw?I18n::text(29063).arg(label):label;
    }
    const struct {const char *key;int label;const char *unit;} baseFields[]={
        {"rpm",29120,"tr/min"},{"coolant_c",29121,"°C"},{"intake_air_c",29122,"°C"},
        {"map_kpa",29124,"kPa"},{"battery_v",29126,"V"},{"short_term_trim_pct",29055,"%"},
        {"ignition_advance_deg",6621,"°"},{"coil_time_ms",6857,"ms"},
        {"iac_position",29130,""}};
    for(const auto &field:baseFields)if(base==QString::fromLatin1(field.key)){
        if(!raw)*unit=QString::fromUtf8(field.unit);
        const QString label=I18n::text(field.label);
        return raw?I18n::text(29063).arg(label):label;
    }
    return commonReceivedFieldLabel(key,unit);
}
inline QStringList receivedFieldLines(const ExpertObservation &sample,const QString &question=QString(),
                                     const QStringList &excluded=QStringList())
{
    QStringList lines,keys=sample.values.keys();keys.sort();
    for(const QString &key:keys){
        const double value=sample.values.value(key);
        if(key.startsWith(QLatin1Char('_'))||key.endsWith(QStringLiteral("_availability"))||
           key==QStringLiteral("fault_interpretation_complete")||excluded.contains(key)||!std::isfinite(value))continue;
        QString unit;const QString label=receivedFieldLabel(key,&unit);
        if(!question.isEmpty()){
            // Explicit field keys retain priority. A supplementary label may
            // also identify a measurement when no established intent applies.
            const QString matchLabel=IaResponseLogic::classify(question)==IaResponseLogic::Intent::None?label:QString();
            if(!IaResponseLogic::structuredFieldMentioned(question,key,matchLabel))continue;
        }
        QString line=label+QStringLiteral(" : ")+QString::number(value,'g',15);
        if(!unit.isEmpty())line+=QStringLiteral(" ")+unit;
        lines<<line;
    }
    return lines;
}
// The labels catalogue is not an eligibility list. Keep the existing raw
// response route, and also expose any other actually received numeric field
// with its original key when no dedicated label exists. Metadata is excluded.
inline bool structuredExtraField(const QString &key,const QVariant &value,qint64 received)
{
    if(key.startsWith(QLatin1Char('_')))return false;
    if(key.endsWith(QStringLiteral("_raw"),Qt::CaseInsensitive))return true;
    if(received<=0||!MemsStructuredSample::plotColumn(key.toStdString()))return false;
    bool ok=false;const double number=value.toDouble(&ok);
    return ok&&std::isfinite(number);
}
inline QString structuredHistorySuffix(const QList<ExpertObservation> &history,const QString &key,int decimals)
{
    double lo=0,hi=0;int n=0;
    for(const auto &sample:history){
        if(!sample.values.contains(key))continue;
        const double x=sample.values.value(key);
        if(!std::isfinite(x))continue;
        if(!n)lo=hi=x;else {lo=qMin(lo,x);hi=qMax(hi,x);}++n;
    }
    if(!n)return QString();
    const auto format=[&](double value){return decimals<0?QString::number(value,'g',15):QString::number(value,'f',decimals);};
    return QStringLiteral(" | min %1 / max %2 (n=%3)").arg(format(lo),format(hi)).arg(n);
}
inline bool historyRequested(const QString &question)
{
    return IaResponseLogic::hasAny(IaResponseLogic::normalize(question),
        {"historique","history","historico","verlauf","evolution","tendance","trend"});
}
// Match the existing focused injection-correction request independently
// of the identity or transport of the acquired ordinary sample.
inline bool asksInjectionCorrection(const QString &question)
{
    const QString t=IaResponseLogic::normalize(question);
    return IaResponseLogic::classify(question)==IaResponseLogic::Intent::None&&
        IaResponseLogic::hasAny(t,{"injection","injectie","inyeccion","einspritz","iniezion","injecao"})&&
        IaResponseLogic::hasAny(t,{"correction","corrige","trim","correccion","correcao","korrektur","correzion"});
}
inline int requestedDtc(const QString &question)
{
    const QRegularExpression re(QStringLiteral("\\bdtc\\s*([0-5])\\b"),QRegularExpression::CaseInsensitiveOption);
    const auto match=re.match(question);
    if(match.hasMatch())return match.captured(1).toInt();
    if(QRegularExpression(QStringLiteral("\\b7d\\s*/\\s*(?:0x)?10\\b"),QRegularExpression::CaseInsensitiveOption).match(question).hasMatch())return 6;
    return -1;
}
inline QString groupName(int i){return i<6?QStringLiteral("DTC %1").arg(i):QStringLiteral("7D/10");}
inline QString dtcAnswer(int i,const Mems16Na::SessionEvidence &na,bool referenceOnly,int received=-1)
{
    using namespace Mems16Na;
    const Group g=static_cast<Group>(i);
    if(referenceOnly)return groupName(i)+QStringLiteral("\n")+dtcDocumentation(g);
    const auto *p=na.identifiedProfile();
    auto d=na.dtc(g);
    if(d.availability==Availability::Missing&&received>=0&&received<=255){
        d=decodeDtcByte(p,g,static_cast<std::uint8_t>(received));
    }
    const QString raw=d.availability==Availability::Unverified
        ?I18n::text(29063).arg(d.raw)+QStringLiteral("\n"):QString();
    return groupName(i)+QStringLiteral("\n")+I18n::text(29049)+QStringLiteral(" : ")+
        QString::fromLatin1(p->firmware)+QStringLiteral("\n")+raw+dtcText(p,g,d)+
        QStringLiteral("\n")+dtcHelp(p,g);
}
inline const Mems16Na::Profile *requestedProfile(const QString &question)
{
    std::size_t n=0;const auto *p=Mems16Na::catalog(n);
    const QString text=question.toUpper();
    for(std::size_t i=0;i<n;++i)
        if(IaMemsConversationRouting::containsWord(text,QString::fromLatin1(p[i].firmware)))return &p[i];
    return nullptr;
}
// Match an explicitly named firmware to the actual D1 receipt, without
// consulting the NA catalogue. A general question requires no identity.
inline bool firmwareQuestionMatchesReceipt(const QString &question,const QString &receivedFirmware)
{
    // Same firmware-token syntax as the existing documentary context.
    // The part-number prefixes are not software identifiers.
    static const QRegularExpression token(QStringLiteral("\\b([A-Z]{4,}[A-Z0-9]*[0-9]{3,})\\b"));
    auto matches=token.globalMatch(question.toUpper());
    while(matches.hasNext()){
        const QString candidate=matches.next().captured(1);
        if(candidate.startsWith(QStringLiteral("MNE"))||candidate.startsWith(QStringLiteral("MKC")))continue;
        if(receivedFirmware.compare(candidate,Qt::CaseInsensitive)!=0)return false;
    }
    return true;
}
inline bool explicitReference(const QString &question)
{
    const QString t=IaResponseLogic::normalize(question);
    if(t.contains(QStringLiteral("1.6"))&&IaResponseLogic::hasAny(t,{"atmospher","naturally aspirated","atmosfer","saugmotor","aspirato"}))return true;
    return requestedProfile(question)!=nullptr;
}
// Explicit workshop operations and software help retain the historical route.
inline bool otherRoute(const QString &question)
{
    const QString t=IaResponseLogic::normalize(question);
    if(IaMemsConversationRouting::isDocumentationQuestion(question))return true;
    if(IaResponseLogic::hasAny(t,{"onglet","logiciel","cadran","software","tab ","depose","deposer","repose","reposer","demontage","demonter","remontage","remonter","remplacement","remplacer","serrage","reparation","remove ","removal","refit","replace ","ausbau","einbau","sostituz","sustitucion","desmontagem"}))return true;
    return false;
}
inline QString referenceAnswer(const QString &question)
{
    using namespace Mems16Na;
    const auto *p=requestedProfile(question);
    const int dtc=requestedDtc(question);
    QStringList lines{I18n::text(29074)};
    if(p)lines<<QString::fromLatin1(p->firmware);
    if(dtc>=0){
        const auto group=static_cast<Group>(dtc);
        lines<<groupName(dtc)<<dtcDocumentation(group);
        // An explicitly requested firmware may have a documented constant field.
        // Add that fact separately, never filter the cross-family reference.
        if(p&&definition(p,group).constant)
            lines<<QString::fromLatin1(p->firmware)+QStringLiteral(" : ")+I18n::text(29001);
        lines.removeDuplicates();
        return lines.join(QLatin1Char('\n'));
    }
    lines<<I18n::text(29044)<<I18n::text(29043)<<I18n::text(29041);
    if(p&&p->repeatedThrottleReference)lines<<I18n::text(29042);
    lines<<I18n::text(29027)+QStringLiteral(" : 80/09 × 5/255 V")
         <<I18n::text(29024)+QStringLiteral(" : 80/0F × 6.25 RPM ; (7D/13 − 128) × 25 RPM")
         <<I18n::text(29025)+QStringLiteral(" : 80/10")
         <<I18n::text(29030)+QStringLiteral(" : 7D/0F")
         <<I18n::text(29026)+QStringLiteral(" : 80/11 × 0.1 V")
         <<I18n::text(29033)+QStringLiteral(" : 7D/1F")
         <<I18n::text(6627)+QStringLiteral(" : 7D/02 × 0.5°")
         <<I18n::text(29057)+QStringLiteral(" : 7D/06 × 5 mV")
         <<I18n::text(29058)+QStringLiteral(" : 7D/09")
         <<I18n::text(29059)+QStringLiteral(" : 7D/0A")
         <<I18n::text(29045)<<I18n::text(29054);
    return lines.join(QLatin1Char('\n'));
}
inline bool relevant(const QString &question)
{
    const auto intent=IaResponseLogic::classify(question);
    if(intent!=IaResponseLogic::Intent::None && intent!=IaResponseLogic::Intent::Captures)return true;
    const QString t=IaResponseLogic::normalize(question);
    if(requestedDtc(question)>=0||IaResponseLogic::hasAny(t,{"dtc","defaut","historique","history","historico","verlauf","valeurs","mesures","measurement","current values","messwerte","medidas","misure","injection","apprentissage","learning","aprendizaje","lern","tps","papillon","throttle","ralenti","idle","lambda","diagnostic","hypothese","oscill","instable"}))return true;
    for(int k:{29022,29023,29024,29025,29026,29027,29028,29029,29030,29031,29033,29046,29047,29057,29058,29059})
        if(t.contains(IaResponseLogic::normalize(I18n::text(k))))return true;
    return false;
}
}
