#ifndef LUCAS5ASCONFIGURATION_H
#define LUCAS5ASCONFIGURATION_H

// Lucas 5AS (not 10AS), configuration diagnostics, lot 01.
// Evidence: matching parameter tables in Lucas5asTools.64.exe and
// MemsMapper.EU2.64.exe. Only the four individually decoded settings below
// are returned. This module never writes the ECU or exports a raw image.
#include <QByteArray>
#include <QVariantMap>
#include <functional>

namespace Lucas5AsConfiguration {

struct Settings {
    bool flashHazardsOnAlarm=false;
    bool lowBatteryLedOnUnlock=false;
    bool lowBatteryDoublePressOnUnlock=false;
    bool bonnetGroundedWhenOpen=false;
};

inline Settings decode(quint8 alarm, quint8 battery, quint8 bonnet)
{
    Settings s;
    s.flashHazardsOnAlarm=(alarm&0x02u)==0; // source uses inverted polarity
    s.lowBatteryLedOnUnlock=(battery&0x04u)!=0;
    s.lowBatteryDoublePressOnUnlock=(battery&0x08u)!=0;
    s.bonnetGroundedWhenOpen=(bonnet&0x01u)!=0;
    return s;
}

inline QVariantMap values(const Settings &s)
{
    return {
        {QStringLiteral("flashHazardsOnAlarm"),s.flashHazardsOnAlarm},
        {QStringLiteral("lowBatteryLedOnUnlock"),s.lowBatteryLedOnUnlock},
        {QStringLiteral("lowBatteryDoublePressOnUnlock"),s.lowBatteryDoublePressOnUnlock},
        {QStringLiteral("bonnetGroundedWhenOpen"),s.bonnetGroundedWhenOpen}
    };
}

// Caller must identify the file as a Lucas 5AS EEPROM image, not a 10AS or
// engine ECU image. Size alone is not proof of family or data integrity.
inline bool decode5AsImage(const QByteArray &image, Settings *out)
{
    if(!out || image.size()!=256)return false;
    *out=decode(quint8(image.at(0x36)),quint8(image.at(0x38)),
                quint8(image.at(0x3e)));
    return true;
}

inline QVariantMap differences(const Settings &before,const Settings &after)
{
    const QVariantMap a=values(before),b=values(after);
    QVariantMap diff;
    for(auto it=b.cbegin();it!=b.cend();++it)
        if(a.value(it.key())!=it.value())
            diff.insert(it.key(),QVariantMap{
                {QStringLiteral("before"),a.value(it.key())},
                {QStringLiteral("after"),it.value()}});
    return diff;
}

} // namespace Lucas5AsConfiguration
#endif
