#ifndef LUCAS5ASCONFIGURATION_H
#define LUCAS5ASCONFIGURATION_H

// Lucas 5AS (not 10AS), configuration diagnostics, lot 01.
// Evidence: matching parameter tables in Lucas5asTools.64.exe and
// MemsMapper.EU2.64.exe. Lot 02 adds two LED patterns and identification.
// This module never writes the ECU or exports a raw image.
#include <QByteArray>
#include <QVariantMap>
#include <functional>

namespace Lucas5AsConfiguration {

struct Settings {
    bool flashHazardsOnAlarm=false;
    bool lowBatteryLedOnUnlock=false;
    bool lowBatteryDoublePressOnUnlock=false;
    bool bonnetGroundedWhenOpen=false;
    quint8 ledPatternDisarmed=0;
    quint8 ledPatternArmed=0;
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
        {QStringLiteral("bonnetGroundedWhenOpen"),s.bonnetGroundedWhenOpen},
        {QStringLiteral("ledPatternDisarmed"),int(s.ledPatternDisarmed)},
        {QStringLiteral("ledPatternArmed"),int(s.ledPatternArmed)}
    };
}

// Caller must identify the file as a Lucas 5AS EEPROM image, not a 10AS or
// engine ECU image. Size alone is not proof of family or data integrity.
inline bool decode5AsImage(const QByteArray &image, Settings *out)
{
    if(!out || image.size()!=256)return false;
    *out=decode(quint8(image.at(0x36)),quint8(image.at(0x38)),
                quint8(image.at(0x3e)));
    out->ledPatternDisarmed=quint8(image.at(0x89));
    out->ledPatternArmed=quint8(image.at(0x90));
    return true;
}

// Informational fields, separate from configuration differences.
// External serial is documented from 98MY onwards; a file alone does not
// prove its model year. Return that field as a candidate.
inline quint32 serial24(const QByteArray &image,int offset)
{
    return quint32(quint8(image.at(offset))) |
          (quint32(quint8(image.at(offset+1)))<<8) |
          (quint32(quint8(image.at(offset+2)))<<16);
}
inline int decimalBcdByte(quint8 byte)
{
    const int hi=byte>>4,lo=byte&15;
    return hi<=9 && lo<=9 ? hi*10+lo : -1;
}
inline bool identification(const QByteArray &image,QVariantMap *out)
{
    if(!out || image.size()!=256)return false;
    QVariantMap fields;
    const quint32 internal=serial24(image,0xc7);
    const quint32 external=serial24(image,0x9c);
    // Erased/all-zero storage is ambiguous, not a confirmed identity.
    if(internal!=0 && internal!=0xffffffu)
        fields.insert(QStringLiteral("internalSerial"),internal);
    if(external!=0 && external!=0xffffffu)
        fields.insert(QStringLiteral("externalSerial98MyCandidate"),external);
    const int week=decimalBcdByte(quint8(image.at(0xcf)));
    const int century=decimalBcdByte(quint8(image.at(0xd0)));
    const int yearWithinCentury=decimalBcdByte(quint8(image.at(0xd1)));
    if(week>=1 && week<=53)
        fields.insert(QStringLiteral("manufactureWeek"),week);
    if(century>=0 && yearWithinCentury>=0){
        const int year=century*100+yearWithinCentury;
        if(year>0)fields.insert(QStringLiteral("manufactureYear"),year);
    }
    *out=fields;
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
