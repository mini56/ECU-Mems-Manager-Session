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
inline QString displayed(const Mems16Na::Value &v,const QString &interpreted){
    return v.availability==Mems16Na::Availability::Unverified
        ?Mems16Na::receivedResult(Mems16Na::rawText(v),interpreted):interpreted;
}
inline QString voltage(const Measurements &m){return Mems16Na::numeric(m.learnVoltage,1,QStringLiteral(" V"));}
inline QString idleError(const Measurements &m){return Mems16Na::numeric(m.idleError,0,QStringLiteral(" RPM"));}
inline QString reference(const Measurements &m,unsigned index=0){return Mems16Na::numeric(index<4?m.references[index]:Mems16Na::missing(),2,QStringLiteral(" ")+I18n::text(2972003));}
inline QString count(const Measurements &m){return Mems16Na::numeric(m.learnCount,0);}
inline QString inputState(const Mems16Na::Value &v){return v.availability==Mems16Na::Availability::Available?I18n::text(v.calculated?2972305:2972306):Mems16Na::statusText(v);}
}
