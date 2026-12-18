#ifndef LUCAS5ASCONFIGURATION_H
#define LUCAS5ASCONFIGURATION_H

// Lucas 5AS (not 10AS), configuration diagnostics, lot 01.
// Evidence: matching parameter tables in Lucas5asTools.64.exe and
// MemsMapper.EU2.64.exe. Lots 02–03 add LED patterns, identification,
// count of registered remotes and named-settings backup. Lot 05 adds
// a double-reading contract for the existing six named settings.
// Bonnet polarity is documented by Revill for 5AS and its descriptor is
// type 0A in both executables (lot 14 verified the actual record indexing).
// This module operates on named settings only and never exports a raw image.
// Lot 13 restricts the transport callbacks to the same named fields.
#include <QByteArray>
#include <QVariantMap>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryFile>
#include <functional>
#include <array>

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

// The physical reader supplies named, fixed fields only. Two complete
// reads must agree; no partial or stale Settings result is published.
// No addresses or raw memory interface are exposed to callers.
enum class NamedField { AlarmIndicators, LowBattery, Bonnet, LedDisarmed, LedArmed };
using NamedRead=std::function<bool(NamedField,quint8*)>;

inline bool readVerifiedSettings(const NamedRead &read,Settings *out)
{
    if(!read || !out)return false;
    const NamedField fields[]={NamedField::AlarmIndicators,NamedField::LowBattery,
        NamedField::Bonnet,NamedField::LedDisarmed,NamedField::LedArmed};
    quint8 first[5]={},second[5]={};
    for(int i=0;i<5;++i)
        if(!read(fields[i],&first[i]))return false;
    for(int i=0;i<5;++i)
        if(!read(fields[i],&second[i]) || second[i]!=first[i])return false;
    Settings s=decode(first[0],first[1],first[2]);
    s.ledPatternDisarmed=first[3];
    s.ledPatternArmed=first[4];
    *out=s;
    return true;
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
// Diagnostic count only, not remote identities or credentials.
// Source: Number of Fobs, type 0A; documented valid range 1..4.
// A zero or out-of-range count is reported as unavailable.
inline int registeredRemoteCount(const QByteArray &image)
{
    if(image.size()!=256)return -1;
    const int count=quint8(image.at(0x53));
    return count>=1 && count<=4 ? count : -1;
}

// Lot 06: descriptive checks on a locally supplied, identified 5AS image.
// The three timer descriptors occur in both binaries, with scaling
// independently documented by Revill. These values are informational:
// they are not included in the editable named-settings snapshot.
inline QVariantMap timerDiagnostics(const QByteArray &image)
{
    if(image.size()!=256)return {};
    return {
        {QStringLiteral("noIgnitionSeconds"),int(quint8(image.at(0x21)))},
        {QStringLiteral("ignitionOnlySeconds"),8*int(quint8(image.at(0xad)))},
        {QStringLiteral("ignitionAndDoorSeconds"),int(quint8(image.at(0x20)))}
    };
}

// The source describes complementary superlocking flags but contradicts
// itself about their enabled polarity. Check consistency only; do not
// infer the enabled state, or generate a correction or a write.
inline QVariantMap superlockingDiagnostics(const QByteArray &image)
{
    if(image.size()!=256)return {};
    const bool first=(quint8(image.at(0x36))&4u)!=0;
    const bool second=(quint8(image.at(0x9a))&4u)!=0;
    return {
        {QStringLiteral("complementaryFields"),first!=second},
        {QStringLiteral("enabledStateConfirmed"),false}
    };
}

// Read-only live diagnostics, separate from NamedField/NamedWrite.
// Existing 5AS image offsets (lots 03 and 06) and the Portman EEPROM
// address mapping (image offset + 0x100). No key codes or security
// settings are requested. These fields are never included in a backup.
enum class DiagnosticField {
    RemoteCount, NoIgnitionTimer, IgnitionOnlyTimer, IgnitionAndDoorTimer,
    SuperlockingFirst, SuperlockingSecond
};
using DiagnosticRead=std::function<bool(DiagnosticField,quint8*)>;

inline bool diagnosticAddress(DiagnosticField field,unsigned *address)
{
    if(!address)return false;
    switch(field){
    case DiagnosticField::RemoteCount:*address=0x153;return true;
    case DiagnosticField::NoIgnitionTimer:*address=0x121;return true;
    case DiagnosticField::IgnitionOnlyTimer:*address=0x1ad;return true;
    case DiagnosticField::IgnitionAndDoorTimer:*address=0x120;return true;
    case DiagnosticField::SuperlockingFirst:*address=0x136;return true;
    case DiagnosticField::SuperlockingSecond:*address=0x19a;return true;
    }
    return false;
}

// Verify each informational value twice. A mismatch does not invalidate
// independent, confirmed fields. Stop on transport failure because the
// configuration exchange may no longer be synchronised. The caller must
// additionally recover the normal diagnostic session before publishing.
inline QVariantMap readLiveDiagnostics(const DiagnosticRead &read)
{
    if(!read)return {};
    const std::array<DiagnosticField,6> fields{{
        DiagnosticField::RemoteCount,DiagnosticField::NoIgnitionTimer,
        DiagnosticField::IgnitionOnlyTimer,DiagnosticField::IgnitionAndDoorTimer,
        DiagnosticField::SuperlockingFirst,DiagnosticField::SuperlockingSecond}};
    std::array<quint8,6> bytes{};
    std::array<bool,6> confirmed{};
    for(size_t i=0;i<fields.size();++i){
        quint8 a=0,b=0;
        if(!read(fields[i],&a) || !read(fields[i],&b))break;
        if(a==b){bytes[i]=a;confirmed[i]=true;}
    }
    QVariantMap result,timers;
    if(confirmed[0] && bytes[0]>=1 && bytes[0]<=4)
        result.insert(QStringLiteral("identification"),QVariantMap{
            {QStringLiteral("registeredRemoteCount"),int(bytes[0])}});
    if(confirmed[1])timers.insert(QStringLiteral("noIgnitionSeconds"),int(bytes[1]));
    if(confirmed[2])timers.insert(QStringLiteral("ignitionOnlySeconds"),8*int(bytes[2]));
    if(confirmed[3])timers.insert(QStringLiteral("ignitionAndDoorSeconds"),int(bytes[3]));
    if(!timers.isEmpty())result.insert(QStringLiteral("timerDiagnostics"),timers);
    if(confirmed[4] && confirmed[5])
        result.insert(QStringLiteral("superlockingDiagnostics"),QVariantMap{
            {QStringLiteral("complementaryFields"),(bytes[4]&4u)!=(bytes[5]&4u)},
            {QStringLiteral("enabledStateConfirmed"),false}});
    return result;
}

// Interpret the LED pattern using Revill's documented 128-step cycle.
// This is descriptive only; no physical output or settings change.
inline QVariantMap ledTiming(quint8 mask)
{
    int on=0,transitions=0;
    const auto state=[mask](int tick){
        const bool zero=(tick & (mask&0x7fu))==0;
        return zero ? (mask&0x80u)!=0 : (mask&0x80u)==0;
    };
    bool previous=state(127);
    for(int tick=0;tick<128;++tick){
        const bool current=state(tick);
        if(current)++on;
        if(current!=previous)++transitions;
        previous=current;
    }
    return {
        {QStringLiteral("cycleMs"),1024},
        {QStringLiteral("onMsPerCycle"),on*8},
        {QStringLiteral("offMsPerCycle"),(128-on)*8},
        {QStringLiteral("pulsesPerCycle"),transitions/2},
        {QStringLiteral("constantOn"),on==128},
        {QStringLiteral("constantOff"),on==0}
    };
}

// A portable, named-settings snapshot, not an EEPROM image. No identity,
// security data, raw memory or arbitrary keys are serialized.
inline QByteArray namedSettingsSnapshot(const Settings &s)
{
    const QJsonObject root{
        {QStringLiteral("format"),QStringLiteral("lucas5as-named-settings")},
        {QStringLiteral("schema"),1},
        {QStringLiteral("settings"),QJsonObject::fromVariantMap(values(s))}
    };
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

// Strict local parsing: no write to a controller, no family inference.
inline bool parseNamedSettingsSnapshot(const QByteArray &data,Settings *out)
{
    if(!out || data.isEmpty() || data.size()>4096)return false;
    QJsonParseError error;
    const QJsonDocument doc=QJsonDocument::fromJson(data,&error);
    if(error.error!=QJsonParseError::NoError || !doc.isObject())return false;
    const QJsonObject root=doc.object();
    if(root.size()!=3 ||
       root.value(QStringLiteral("format")).toString()!=QStringLiteral("lucas5as-named-settings") ||
       root.value(QStringLiteral("schema")).toDouble(-1)!=1.0 ||
       !root.value(QStringLiteral("settings")).isObject())return false;
    const QJsonObject fields=root.value(QStringLiteral("settings")).toObject();
    if(fields.size()!=6)return false;
    Settings s;
    const auto readBool=[&](const QString &name,bool &value){
        const QJsonValue v=fields.value(name);
        if(!v.isBool())return false;
        value=v.toBool();return true;
    };
    const auto readByte=[&](const QString &name,quint8 &value){
        const QJsonValue v=fields.value(name);
        if(!v.isDouble())return false;
        const double n=v.toDouble();
        if(n<0 || n>255 || n!=int(n))return false;
        value=quint8(n);return true;
    };
    if(!readBool(QStringLiteral("flashHazardsOnAlarm"),s.flashHazardsOnAlarm) ||
       !readBool(QStringLiteral("lowBatteryLedOnUnlock"),s.lowBatteryLedOnUnlock) ||
       !readBool(QStringLiteral("lowBatteryDoublePressOnUnlock"),s.lowBatteryDoublePressOnUnlock) ||
       !readBool(QStringLiteral("bonnetGroundedWhenOpen"),s.bonnetGroundedWhenOpen) ||
       !readByte(QStringLiteral("ledPatternDisarmed"),s.ledPatternDisarmed) ||
       !readByte(QStringLiteral("ledPatternArmed"),s.ledPatternArmed))return false;
    *out=s;return true;
}

// Extract the six named settings from a diagnostic result without
// coercing missing or malformed values. Other diagnostic information
// (identification, timing, etc.) is not part of the editable project.
inline bool settingsFromFields(const QVariantMap &fields,Settings *out)
{
    if(!out)return false;
    QJsonObject selected;
    const QVariantMap schema=values(Settings());
    for(auto it=schema.cbegin();it!=schema.cend();++it){
        if(!fields.contains(it.key()))return false;
        selected.insert(it.key(),QJsonValue::fromVariant(fields.value(it.key())));
    }
    const QJsonObject root{
        {QStringLiteral("format"),QStringLiteral("lucas5as-named-settings")},
        {QStringLiteral("schema"),1},
        {QStringLiteral("settings"),selected}
    };
    return parseNamedSettingsSnapshot(QJsonDocument(root).toJson(QJsonDocument::Compact),out);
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

// A named snapshot is published only after the temporary file was fully
// written and parsed again. Keep it beside the destination so rename stays
// on the same filesystem; QTemporaryFile::rename does not replace an
// existing file. Never remove the destination on failure.
inline bool loadNamedSettingsFile(const QString &path,Settings *out)
{
    QFile file(path);
    return out && file.open(QIODevice::ReadOnly) && file.size()>0 &&
           file.size()<=4096 && parseNamedSettingsSnapshot(file.read(4097),out);
}

inline bool saveNewNamedSettingsFile(const QString &path,const Settings &settings)
{
    if(path.isEmpty())return false;
    const QFileInfo target(path);
    if(target.exists() || target.isSymLink())return false;
    const QString destination=target.absoluteFilePath();
    QTemporaryFile temporary(destination+QStringLiteral(".XXXXXX"));
    if(!temporary.open())return false;
    const QByteArray data=namedSettingsSnapshot(settings);
    Settings check;
    if(temporary.write(data)!=data.size() || !temporary.flush() ||
       !temporary.seek(0) ||
       !parseNamedSettingsSnapshot(temporary.read(4097),&check) ||
       !differences(settings,check).isEmpty())return false;
    temporary.close();
    if(QFileInfo(destination).exists() || QFileInfo(destination).isSymLink() ||
       !temporary.rename(destination))return false;
    temporary.setAutoRemove(false);
    return true;
}

// Lot 08: preview edits to a local named-settings document only.
// The original is immutable. No serial operations, memory addresses,
// controller write payloads or changes to identities are produced.
// Reuse the exact schema validator instead of coercing input types.
inline bool previewLocalSettingsEdit(const Settings &original,
                                     const QJsonObject &patch,
                                     Settings *edited,QVariantMap *changes)
{
    if(!edited || !changes || patch.isEmpty())return false;
    QJsonObject root=QJsonDocument::fromJson(namedSettingsSnapshot(original)).object();
    QJsonObject fields=root.value(QStringLiteral("settings")).toObject();
    for(auto it=patch.constBegin();it!=patch.constEnd();++it){
        if(!fields.contains(it.key()))return false;
        fields.insert(it.key(),it.value());
    }
    root.insert(QStringLiteral("settings"),fields);
    Settings candidate;
    if(!parseNamedSettingsSnapshot(QJsonDocument(root).toJson(QJsonDocument::Compact),&candidate))
        return false;
    const QVariantMap diff=differences(original,candidate);
    *edited=candidate;
    *changes=diff;
    return true;
}

// Lot 09: compare a named reference against a fresh verified acquisition.
// A failed read is not a mismatch and is never reported as a match.
enum class VerificationStatus { Unavailable, Different, Match };
struct VerificationResult {
    VerificationStatus status=VerificationStatus::Unavailable;
    QVariantMap changes;
};
using SettingsRead=std::function<bool(Settings*)>;
inline VerificationResult verifyReference(const Settings &expected,
                                           const SettingsRead &acquire)
{
    VerificationResult result;
    Settings actual;
    if(!acquire || !acquire(&actual))return result;
    result.changes=differences(expected,actual);
    result.status=result.changes.isEmpty()?VerificationStatus::Match:
                                          VerificationStatus::Different;
    return result;
}

// Lot 12: diagnose a possible interrupted configuration operation from
// fresh settings, not from a last transmitted byte or a progress count.
// The comparison covers the six named values only, not module identity.
enum class RecoveryState {
    Unavailable=0, Original=1, Target=2, Mixed=3, Unexpected=4, IdenticalReferences=5
};
struct RecoveryResult {
    RecoveryState state=RecoveryState::Unavailable;
    QVariantMap fields;
};
inline RecoveryResult inspectRecovery(const Settings &original,const Settings &target,
                                      const SettingsRead &acquire)
{
    RecoveryResult result;
    Settings actual;
    if(!acquire || !acquire(&actual))return result;
    const auto a=values(original),b=values(target),c=values(actual);
    bool originalSeen=false,targetSeen=false,unexpected=false,changed=false;
    for(auto it=a.cbegin();it!=a.cend();++it){
        const auto key=it.key();
        const auto before=it.value(),after=b.value(key),read=c.value(key);
        if(before!=after)changed=true;
        if(read!=before && read!=after)unexpected=true;
        else if(before!=after){
            if(read==before)originalSeen=true;
            else targetSeen=true;
        }
        result.fields.insert(key,QVariantMap{
            {QStringLiteral("original"),before},
            {QStringLiteral("target"),after},
            {QStringLiteral("actual"),read}});
    }
    if(unexpected)result.state=RecoveryState::Unexpected;
    else if(!changed)result.state=RecoveryState::IdenticalReferences;
    else if(originalSeen && targetSeen)result.state=RecoveryState::Mixed;
    else if(targetSeen)result.state=RecoveryState::Target;
    else result.state=RecoveryState::Original;
    return result;
}

// Lot 13: read/modify/verify transaction for the existing named settings.
// No address or arbitrary image is accepted. The transport must implement
// these fixed fields, serialize exchanges and stop on a failed response.
enum class ApplyState {
    Unavailable=0, OriginalMismatch=1, Unchanged=2,
    Unverified=3, Verified=4, NormalModeNotRecovered=5, InvalidReferences=6
};
struct ApplyResult {
    ApplyState state=ApplyState::Unavailable;
    bool writeAttempted=false;
};
// Only a confirmed final comparison (including normal-mode recovery in
// Session) can publish the target as the verified physical configuration.
inline QVariantMap verifiedAppliedFields(const ApplyResult &result,const Settings &target)
{
    return (result.state==ApplyState::Verified || result.state==ApplyState::Unchanged)
            ?values(target):QVariantMap();
}

using NamedWrite=std::function<bool(NamedField,quint8)>;
using NamedBytes=std::array<quint8,5>;

inline Settings decodeNamedBytes(const NamedBytes &b)
{
    Settings s=decode(b[0],b[1],b[2]);
    s.ledPatternDisarmed=b[3];s.ledPatternArmed=b[4];
    return s;
}

inline const std::array<NamedField,5> &namedFields()
{
    static const std::array<NamedField,5> fields{{
        NamedField::AlarmIndicators,NamedField::LowBattery,
        NamedField::Bonnet,NamedField::LedDisarmed,NamedField::LedArmed}};
    return fields;
}

inline bool readNamedBytesTwice(const NamedRead &read,NamedBytes *out)
{
    if(!read || !out)return false;
    NamedBytes a{},b{};
    const auto &fields=namedFields();
    for(size_t i=0;i<fields.size();++i)
        if(!read(fields[i],&a[i]))return false;
    for(size_t i=0;i<fields.size();++i)
        if(!read(fields[i],&b[i]) || a[i]!=b[i])return false;
    *out=a;
    return true;
}

inline NamedBytes withNamedSettings(const NamedBytes &original,const Settings &target)
{
    NamedBytes result=original;
    // Preserve all unrelated bits in each shared byte.
    result[0]=quint8((original[0]&0xfdu)|(target.flashHazardsOnAlarm?0u:2u));
    result[1]=quint8((original[1]&0xf3u)|(target.lowBatteryLedOnUnlock?4u:0u)|
                     (target.lowBatteryDoublePressOnUnlock?8u:0u));
    result[2]=quint8((original[2]&0xfeu)|(target.bonnetGroundedWhenOpen?1u:0u));
    result[3]=target.ledPatternDisarmed;
    result[4]=target.ledPatternArmed;
    return result;
}

inline ApplyResult applyNamedSettings(const Settings &expected,const Settings &target,
                                      const NamedRead &read,const NamedWrite &write)
{
    ApplyResult result;
    if(!read || !write)return result;
    NamedBytes original{};
    if(!readNamedBytesTwice(read,&original))return result;
    if(!differences(expected,decodeNamedBytes(original)).isEmpty()){
        result.state=ApplyState::OriginalMismatch;
        return result;
    }
    const NamedBytes desired=withNamedSettings(original,target);
    if(desired==original){
        result.state=ApplyState::Unchanged;
        return result;
    }
    const auto &fields=namedFields();
    for(size_t i=0;i<fields.size();++i){
        if(original[i]==desired[i])continue;
        quint8 a=0,b=0;
        // A fresh check immediately before the write prevents using a stale
        // read/modify/write byte. Do not retry an uncertain write.
        if(!read(fields[i],&a) || !read(fields[i],&b) ||
           a!=original[i] || b!=original[i]){
            result.state=result.writeAttempted?ApplyState::Unverified:ApplyState::Unavailable;
            return result;
        }
        result.writeAttempted=true;
        result.state=ApplyState::Unverified;
        if(!write(fields[i],desired[i]))return result;
        if(!read(fields[i],&a) || !read(fields[i],&b) ||
           a!=desired[i] || b!=desired[i])return result;
    }
    NamedBytes finalRead{};
    if(!readNamedBytesTwice(read,&finalRead) || finalRead!=desired)return result;
    result.state=ApplyState::Verified;
    return result;
}

} // namespace Lucas5AsConfiguration
#endif
