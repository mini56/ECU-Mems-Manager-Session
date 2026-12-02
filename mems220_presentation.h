#pragma once
#include "mems220_measurements.h"
#include "mems16na_presentation.h"
namespace Mems220 {
inline QString ignitionOffsetText(const Mems219::IgnitionOffsetMagnitude &v){
    if(v.availability!=Mems16Na::Availability::Available)
        return Mems16Na::statusText(v.availability==Mems16Na::Availability::Missing?Mems16Na::missing():Mems16Na::unverified(v.raw));
    const QString low=QString::number(v.minHalfDegrees*0.5,'f',1);
    const QString high=QString::number(v.maxHalfDegrees*0.5,'f',1);
    return low+(low==high?QString():QStringLiteral(" – ")+high)+QStringLiteral(" °");
}
inline QString ignitionAdjustmentText(const Mems219::IgnitionAdjustmentRange &v){
    if(v.availability!=Mems16Na::Availability::Available)
        return Mems16Na::statusText(v.availability==Mems16Na::Availability::Missing?Mems16Na::missing():Mems16Na::unverified(v.raw));
    const QString low=QString::number(v.minHalfDegrees*0.5,'f',1);
    const QString high=QString::number(v.maxHalfDegrees*0.5,'f',1);
    return low+(low==high?QString():QStringLiteral(" – ")+high)+QStringLiteral(" °");
}
inline QString displayed(const Mems16Na::Value &v,const QString &interpreted){
    return v.availability==Mems16Na::Availability::Unverified
        ?Mems16Na::receivedResult(Mems16Na::rawText(v),interpreted):interpreted;
}
inline QString voltage(const Measurements &m){return Mems16Na::numeric(m.learnVoltage,1,QStringLiteral(" V"));}
inline QString idleError(const Measurements &m){return Mems16Na::numeric(m.idleError,0,QStringLiteral(" RPM"));}
inline QString reference(const Measurements &m,unsigned index=0){return Mems16Na::numeric(index<4?m.references[index]:Mems16Na::missing(),2,QStringLiteral(" ")+I18n::text(2972003));}
inline QString count(const Measurements &m){return Mems16Na::numeric(m.learnCount,0);}
inline QString inputState(const Mems16Na::Value &v){return v.availability==Mems16Na::Availability::Available?I18n::text(v.calculated?2972305:2972306):Mems16Na::statusText(v);}
inline QString ignitionOffState(const Mems16Na::Value &v){return Mems16Na::state(v,29038,29039);}
inline QString ignitionOnState(const Mems16Na::Value &v){return Mems16Na::state(v,7019,7020);}
inline QString fanTitle(const Mems16Na::SessionEvidence &s){
    return Mems19FieldFacts::fanRequestDocumented(s.firmwareName().c_str())?I18n::text(2972304):QStringLiteral("7D/20");
}
inline bool pnAcKnown(const Mems16Na::SessionEvidence &s){
    return Mems19FieldFacts::pnAcPolarityKnown(s.firmwareName().c_str());
}
inline int pnTitle(const Mems16Na::SessionEvidence &s){return pnAcKnown(s)?29022:2972301;}
inline int acTitle(const Mems16Na::SessionEvidence &s){return pnAcKnown(s)?29023:2972302;}
inline QString pnState(const Mems16Na::SessionEvidence &s,const Mems16Na::Value &v){
    if(!pnAcKnown(s)||v.availability!=Mems16Na::Availability::Available)return inputState(v);
    return v.calculated?QStringLiteral("P/N"):I18n::text(29035);
}
inline QString acState(const Mems16Na::SessionEvidence &s,const Mems16Na::Value &v){
    if(!pnAcKnown(s)||v.availability!=Mems16Na::Availability::Available)return inputState(v);
    return I18n::text(v.calculated?29036:29037);
}
// When the companion 7D/13 is absent or inconsistent, show the possible
// amplitudes encoded by the byte rather than assigning a fictitious value.
inline QString idleAmplitudeText(const Mems16Na::Value &v){
    using namespace Mems16Na;
    if(v.availability==Availability::Available)return numeric(v,0,QStringLiteral(" RPM"));
    if(v.availability!=Availability::Unverified||v.raw>255||v.raw%4u)return statusText(v);
    QStringList values;
    for(unsigned n=v.raw/4u;n<=128u;n+=64u)values<<QString::number(n*25u);
    return values.join(QStringLiteral(" / "))+QStringLiteral(" RPM");
}
}
