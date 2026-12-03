#pragma once
#include "mems16na_session_evidence.h"
#include "i18n.h"
#include <QStringList>
namespace Mems16Na {
inline int circuitKey(Circuit c) {
    switch(c) {
    case Circuit::CoolantSensor:return 29006;
    case Circuit::IntakeSensor:return 29007;
    case Circuit::FuelTemperatureSensor:return 29008;
    case Circuit::FuelPump:return 29009;
    case Circuit::PtcHeater:return 29010;
    case Circuit::AirConditioning:return 29011;
    case Circuit::CoolingFans:return 29012;
    case Circuit::AuxiliaryPtc:return 29013;
    case Circuit::Canister:return 29014;
    case Circuit::MapSensor:return 29015;
    case Circuit::ThrottlePot:return 29016;
    case Circuit::LambdaHeater:return 29017;
    case Circuit::EngineSync:return 29018;
    case Circuit::ThrottleSwitch:return 29019;
    case Circuit::UnidentifiedFault:return 29005;
    default:return 29004;
    }
}
// Internal raw formatter remains available to non-UI consumers.
inline QString maskText(unsigned mask) {
    return QStringLiteral("0x%1").arg(mask,2,16,QLatin1Char('0')).toUpper();
}
// Display labels only; the decoder and raw data remain unchanged.
inline QString describe(Circuit c,unsigned) {
    return I18n::text(circuitKey(c));
}
inline QString dtcDocumentation(Group g)
{
    // One complete cross-family reference, independent of the connected ECU.
    // Include both the original 24 fault indicators and the extended catalog.
    QStringList lines;
    auto append=[&](int key){
        QString name=I18n::text(key).trimmed();
        // Historical fault labels have a two-digit row prefix; the group
        // reference lists circuit names rather than UI row numbers.
        if(((key>=3003&&key<=3026)||key==29253)&&name.size()>=4&&name.at(2)==QLatin1Char(' ')&&name.at(3)==QLatin1Char('-'))
            name=name.mid(4).trimmed();
        if(!name.isEmpty()&&!lines.contains(name))lines<<name;
    };
    switch(static_cast<unsigned>(g)){
    case 0:
        for(int key:{29006,29007,29253,3006,3007,29008,3009})append(key);
        break;
    case 1:
        for(int key:{3011,29009,29010,29011,29012,29013,29014,29015,3017,29016})append(key);
        break;
    case 2:
        for(int key:{2972401,2972402,29017,3022,29018,29251,29252,3025,29019})append(key);
        break;
    case 3:
        for(int key:{29018,29240,29241})append(key);
        break;
    case 4:
        for(int key:{29242,29243,29244})append(key);
        break;
    case 5:
        for(int key=29245;key<=29250;++key)append(key);
        break;
    case 6:append(5063);append(29004);break;
    default:break;
    }
    lines<<I18n::text(29021);
    return lines.join(QLatin1Char('\n'));
}

// The live interpretation is supplied separately by dtcText(). The help is
// the same cross-family reference even when an ECU is identified.
inline QString dtcHelp(const Profile *,Group g) { return dtcDocumentation(g); }
inline bool documentedUnusedDtc(Group g) {
    std::size_t n=0;const auto *profiles=catalog(n);
    if(!n)return false;
    for(std::size_t i=0;i<n;++i)if(!definition(&profiles[i],g).constant)return false;
    return true;
}
inline QString documentation(const QString &detail) {
    // The DTC reference is already complete and not scoped to MEMS 1.6 NA.
    for(unsigned group=0;group<=6;++group)
        if(detail==dtcDocumentation(static_cast<Group>(group)))return detail;
    const QString scope=I18n::text(29074);
    return detail.startsWith(scope)?detail:scope+QStringLiteral("\n")+detail;
}
inline QString dtcText(const Profile *p,Group g,const DtcResult &d,const char *firmware=nullptr) {
    if(d.availability==Availability::Missing)return I18n::text(29048);
    if(d.availability==Availability::NotUsed)return I18n::text(29001);
    if(d.availability==Availability::Unverified && !d.unknownBits&&!d.faultBits&&!d.stateBits)return I18n::text(29002);
    QStringList lines;
    if(d.noFault())lines<<I18n::text(29003);
    for(unsigned mask=1;mask<=128;mask<<=1)
        if(d.faultBits&mask){
            if(!p&&g==Group::Dtc0&&mask==4&&MemsExtendedDtc::pressurePipeFaultKnown(firmware))
                lines<<I18n::text(29253);
            else lines<<describe(circuit(p,g,mask),mask);
        }
    for(unsigned mask=1;mask<=128;mask<<=1)
        if(d.unknownBits&mask)lines<<describe(Circuit::UnidentifiedIndicator,mask);
    for(unsigned mask=1;mask<=128;mask<<=1)
        if(d.stateBits&mask)lines<<describe(circuit(p,g,mask),mask);
    if(lines.isEmpty())lines<<I18n::text(29002);
    lines.removeDuplicates();
    return lines.join(QStringLiteral(" ; "));
}
inline QString statusText(const Value &v) {
    if(v.availability==Availability::NotUsed)return I18n::text(29001);
    if(v.availability==Availability::Missing)return I18n::text(29048);
    // Keep an actual received value in reports and other consumers that do
    // not have a separate raw column. No unit or physical meaning is guessed.
    return I18n::text(29063).arg(v.raw);
}
// Display only: keep detailed availability in the decoder, diagnostics and help.
inline QString measurementCellText(const QString &value) {
    const QString trimmed=value.trimmed();
    if(trimmed.isEmpty()||trimmed==QStringLiteral("--"))return QStringLiteral("--");
    for(int key:{29000,29002,29048,29082,2972741,2972742}) {
        const QString status=I18n::text(key);
        if(!status.isEmpty()&&(trimmed==status||trimmed==status+QStringLiteral(" (LSB)")))
            return QStringLiteral("--");
    }
    return value;
}
// A received octet remains displayable even when its physical unit is not
// established. Keep the existing localized raw-value convention.
inline QString receivedResult(const QString &raw,const QString &interpreted) {
    const QString result=measurementCellText(interpreted);
    if(result!=QStringLiteral("--"))return result;
    bool ok=false;raw.toUInt(&ok);
    return ok?I18n::text(29063).arg(raw):result;
}
inline QString rawText(const Value &v) {
    return v.availability==Availability::Missing?QStringLiteral("--"):QString::number(v.raw);
}
inline QString numeric(const Value &v,int precision,const QString &unit=QString()) {
    if(v.availability!=Availability::Available)return statusText(v);
    return QString::number(v.calculated,'f',precision)+unit;
}
inline QString steps(const Value &v) {
    return v.availability==Availability::Available?I18n::text(29034).arg(v.calculated):statusText(v);
}
inline QString state(const Value &v,int yes,int no) {
    return v.availability==Availability::Available?I18n::text(v.calculated?yes:no):statusText(v);
}
inline QString idleCorrection(const Measurements &m) {
    if(m.idleSigned.availability==Availability::Available)
        return numeric(m.idleSigned,2,QStringLiteral(" RPM"));
    if(m.idleAmplitude.availability==Availability::Available)
        return I18n::text(29040).arg(QString::number(m.idleAmplitude.calculated,'f',2));
    return statusText(m.idleSigned.availability!=Availability::Missing?m.idleSigned:m.idleAmplitude);
}
inline QString rawDtc(const DtcResult &d) {
    return d.availability==Availability::Missing?QStringLiteral("--"):QString::number(d.raw);
}
inline QString throttleWord(const Value &v) {
    if(v.availability==Availability::Missing)return QStringLiteral("--");
    return QStringLiteral("%1 %2").arg(v.raw>>8,2,16,QLatin1Char('0')).arg(v.raw&255,2,16,QLatin1Char('0')).toUpper();
}
}
