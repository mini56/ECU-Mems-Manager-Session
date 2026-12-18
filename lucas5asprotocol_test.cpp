#include "lucas5asprotocol.h"
#include "lucas5asconfiguration.h"
#include <QByteArray>
#include <QDebug>
#include <QStringList>
#include <QList>
#include <QTemporaryDir>
#include <QDir>
#include <QString>
#include <cstdlib>

static void require(bool ok,const char *description)
{
    if(!ok){
        qCritical().noquote()<<"LUCAS5AS_PROTOCOL_SELFTEST_FAIL"<<description;
        std::exit(1);
    }
}

int main()
{
    using namespace Lucas5AsProtocol;
    // Ordinary probe/read notifications cannot release an explicit close.
    require(acceptConnectionEvent(false,false),"Ordinary connection event outside cancellation");
    require(!acceptConnectionEvent(true,false),"Late probe result must not release pending closure");
    require(acceptConnectionEvent(true,true),"Explicit worker closure completes cancellation");
    require(!acceptConnectionEvent(false,true),"Unexpected closure acknowledgement must not reset new state");
    require(kNormalWakeAddress==0x1Cu &&
            kNormalBaud==9600 &&
            kReadStatusCommand==0x83u,
            "Lucas 5AS normal-mode constants");
    const bool slowBits[10]={
        false,false,false,true,true,true,false,false,false,true
    };
    require(kSlowBitCount==10 && kSlowBitDurationMs==200,
            "Ten slow-init bits with five-baud 200 ms periods");
    for(int i=0;i<kSlowBitCount;++i)
        require(slowBitHigh(i)==slowBits[i],
                "5AS address 0x1C must be sent LSB-first with start/stop");

    require(normalWakeReply()==QByteArray::fromHex("558376"),
            "Portman normal 5AS wake response");
    require(!hasNormalWakeReply(QByteArray::fromHex("5583")),
            "Fragmented wake must not pass");
    require(!hasNormalWakeReply(QByteArray::fromHex("5583F7")),
            "EEPROM-mode wake must NOT masquerade as normal mode");
    require(hasNormalWakeReply(QByteArray::fromHex("00558376")),
            "Normal wake must survive a leading cable zero");
    require(hasNormalWakeReply(QByteArray::fromHex("001C558376")),
            "Normal wake must survive local 0x1C echo");

    // Normal-mode output test whitelist; no implicit EEPROM or PLIP write.
    quint8 start=0,stop=0;
    require(outputTestCommands(8,&start,&stop) && start==0x38u && stop==0x28u,
            "Horn test must send documented start then stop");
    require(outputTestCommands(9,&start,&stop) && start==0x39u && stop==0x29u,
            "5AS LED test must send documented start then stop");
    require(outputTestCommands(13,&start,&stop) && start==0x3Du && stop==0x2Du,
            "Hazards test must send documented start then stop");
    // Lot 14: identified bench motor output pairs, separately from
    // 10AS branches in the two original Revill executables.
    require(outputTestCommands(int(KnownOutput::DoorLock),&start,&stop) &&
            start==0x33u && stop==0x23u,"5AS door lock output pair");
    require(outputTestCommands(int(KnownOutput::DoorUnlock),&start,&stop) &&
            start==0x31u && stop==0x21u,"5AS door unlock output pair");
    require(outputTestCommands(int(KnownOutput::Superlock),&start,&stop) &&
            start==0x37u && stop==0x27u,"5AS superlock output pair");
    for(int id=-1;id<=16;++id){
        const bool motor=id==1||id==3||id==7;
        const bool known=motor||id==8||id==9||id==13;
        require(outputTestCommands(id,&start,&stop)==known,"Only identified output tests");
    }
    require(!outputTestCommands(8,nullptr,&stop) &&
            !outputTestCommands(8,&start,nullptr),
            "Output test cannot run without both start and stop");

    // Lot 15: manual lock-output cycle. No elapsed-time trigger or
    // invented pulse duration. Explicit STOP and uncertain-state retention.
    {
        LockOutputCycle lock;
        QVector<quint8> sent;
        const auto send=[&](quint8 command){sent.append(command);return true;};
        const auto fail=[&](quint8 command){sent.append(command);return false;};
        const int outputs[]={int(KnownOutput::DoorLock),int(KnownOutput::DoorUnlock),
                             int(KnownOutput::Superlock)};
        for(int output:outputs){
            sent.clear();
            quint8 on=0,off=0;
            require(outputTestCommands(output,&on,&off),"Lock command pair");
            require(lock.begin(output,send) && lock.possiblyActiveOutput()==output &&
                    sent.size()==1 && sent.at(0)==on,"Manual START only");
            require(!lock.begin(outputs[0],send) && sent.size()==1,
                    "No simultaneous lock output");
            require(!lock.finish(fail) && lock.possiblyActiveOutput()==output &&
                    sent.size()==2 && sent.at(1)==off,"Failed STOP retains output");
            require(lock.finish(send) && lock.possiblyActiveOutput()<0 &&
                    sent.size()==3 && sent.at(2)==off,"Explicit STOP retry");
            require(!lock.finish(send) && sent.size()==3,"No duplicate STOP when idle");
        }
        sent.clear();
        require(!lock.begin(int(KnownOutput::Horn),send) && sent.isEmpty(),
                "Manual lock cycle does not change original pulse tests");
        require(!lock.begin(outputs[0],fail) && lock.possiblyActiveOutput()==outputs[0],
                "Uncertain START retains output for STOP");
        require(lock.finish(send) && lock.possiblyActiveOutput()<0,
                "Uncertain START can be stopped");
    }

    // Documented PLIP learning commands: test pure constants only, no I/O.
    require(kStartFobLearning==0x5Fu && kStopFobLearning==0x6Fu &&
            kStartFobLearning!=kReadStatusCommand &&
            kStopFobLearning!=kEndSessionCommand,
            "PLIP learning command pair must stay distinct");

    // Simulated transport failures: no physical port or ECU is required.
    // Sending may have succeeded on the wire even when the driver timed out.
    FobLearningCycle cycle;
    QByteArray sentCommands;
    const auto transmitted=[&sentCommands](quint8 code){
        sentCommands.append(char(code));
        return true;
    };
    const auto timedOut=[&sentCommands](quint8 code){
        sentCommands.append(char(code));
        return false;
    };
    require(cycle.phase()==FobLearningCycle::Phase::Idle &&
            !cycle.possiblyActive(),
            "Learning must start idle without any ECU command");
    require(!cycle.finish(transmitted) && sentCommands.isEmpty(),
            "STOP from idle must not transmit anything");
    require(cycle.begin(transmitted) &&
            cycle.phase()==FobLearningCycle::Phase::StartSent &&
            sentCommands==QByteArray(1,char(kStartFobLearning)),
            "Normal START transmits only 5F");
    require(!cycle.begin(transmitted) && sentCommands.size()==1,
            "Duplicate START is forbidden while a cycle is active");
    require(!cycle.finish(timedOut) &&
            cycle.phase()==FobLearningCycle::Phase::Uncertain &&
            cycle.possiblyActive() && sentCommands.at(sentCommands.size()-1)==char(kStopFobLearning),
            "Failed STOP stays uncertain and keeps a possible active cycle");
    require(!cycle.begin(transmitted) && sentCommands.size()==2,
            "An uncertain STOP must block new START without any transmission");
    require(cycle.finish(transmitted) && !cycle.possiblyActive() &&
            sentCommands.at(sentCommands.size()-1)==char(kStopFobLearning),
            "Retry STOP leaves learning idle only when host write succeeds");
    sentCommands.clear();
    require(!cycle.begin(timedOut) &&
            cycle.phase()==FobLearningCycle::Phase::Uncertain &&
            cycle.possiblyActive() &&
            sentCommands==QByteArray(1,char(kStartFobLearning)),
            "Failed START must retain uncertain state, even if write timed out");
    require(!cycle.begin(transmitted) && sentCommands.size()==1,
            "Uncertain START cannot silently retry and replace remote slots");
    require(!cycle.finish(timedOut) && cycle.possiblyActive(),
            "STOP timeout after uncertain START must remain uncertain");
    require(cycle.finish(transmitted) && !cycle.possiblyActive() &&
            sentCommands.at(sentCommands.size()-1)==char(kStopFobLearning),
            "STOP after uncertain START must be recoverable");
    sentCommands.clear();
    require(cycle.begin(transmitted) && cycle.possiblyActive(),
            "A fresh cycle may begin after a transmitted STOP");
    cycle.forgetAfterPortClosed();
    require(!cycle.possiblyActive() && cycle.phase()==FobLearningCycle::Phase::Idle,
            "After closing the physical port no active cycle may leak locally");

    // Synthetic example follows exactly the indices published by Portman.
    // These bytes are NOT a captured response from a vehicle.
    QByteArray raw(49,char(0));
    raw[0]=char(49); // Complete packet length including index zero.
    raw[1]=char(0x80);  // bonnet bit 7
    raw[6]=char(0x80);  // ignition bit 7
    raw[9]=char(0);     // doors bit 7
    raw[11]=char(0x80); // boot(?) remains an uncertain field
    raw[16]=char(1);
    raw[17]=char(3);
    raw[18]=char(5);
    raw[19]=char(7);
    raw[20]=char(0x12);
    raw[21]=char(0x34);
    raw[22]=char(0x56);
    const QByteArray exampleDescription("AP3.005AS-98MY");
    require(exampleDescription.size()==14,"documented ASCII length");
    raw.replace(35,exampleDescription.size(),exampleDescription);

    StatusPacket decoded;
    require(decodeStatus(raw,&decoded),
            "Valid synthetic length-framed status must decode");
    require(decoded.raw==raw,
            "Preserve all 49 raw bytes, including undocumented fields");
    require(decoded.bonnet.available && decoded.bonnet.bit7High,
            "Bonnet switch value at index 1");
    require(decoded.ignition.available && decoded.ignition.bit7High,
            "Ignition switch value at index 6");
    require(decoded.doors.available && !decoded.doors.bit7High,
            "Doors switch value at index 9");
    require(decoded.possibleBoot.available && decoded.possibleBoot.bit7High,
            "Possible boot value at index 11 must keep uncertainty");
    require(decoded.fobCountersRaw.size()==4 &&
            decoded.fobCountersRaw[0]==1 &&
            decoded.fobCountersRaw[3]==7,
            "Four momentary PLIP raw counters at 16..19");
    require(decoded.serialLittleEndian==QByteArray::fromHex("123456"),
            "Serial number bytes preserved in source order");
    require(decoded.unitDescription==QStringLiteral("AP3.005AS-98MY"),
            "14 ASCII identification characters at 35..48");

    QByteArray shortened=raw.left(19);
    shortened[0]=char(shortened.size());
    require(decodeStatus(shortened,&decoded),
            "Source fields must be processed only when present");
    require(decoded.ignition.available && decoded.doors.available,
            "Early switch fields survive shorter frame");
    require(decoded.serialLittleEndian.isEmpty() &&
            decoded.fobCountersRaw.size()==3 && decoded.fobCountersRaw.at(0)==1 &&
            decoded.unitDescription.isEmpty(),
            "Present fob octets survive; missing serial and fourth counter are not invented");
    require(!decodeStatus(raw.left(18),&decoded),
            "Never decode a truncated packet with mismatching length");
    require(!decodeStatus(QByteArray(),&decoded),
            "Do not accept empty status");
    require(!decodeStatus(raw,nullptr),
            "Do not decode to null output");
    QByteArray bad=raw;
    bad[0]=char(48);
    require(!decodeStatus(bad,&decoded),
            "Declaring the wrong length invalidates a frame");
    require(!decodeStatus(QByteArray(128,char(0)),&decoded),
            "Reject inconsistent declared length");
    for(int n=128;n<=255;++n){
        QByteArray longStatus(n,char(0));longStatus[0]=char(n);
        require(decodeStatus(longStatus,&decoded)&&decoded.raw==longStatus,
                "Every representable coherent length retains all bytes");
        require(extractStatus(longStatus,&decoded,nullptr,true)&&decoded.raw==longStatus,
                "Unambiguous long status without cable echo");
        const QByteArray echoed=QByteArray::fromHex("83")+longStatus;
        if(n==130)require(!extractStatus(echoed,&decoded,nullptr,true),"Ambiguous 131-byte receipt cannot be assigned a boundary");
        else require(extractStatus(echoed,&decoded,nullptr,true)&&decoded.raw==longStatus,
                     "Unambiguous long status with cable echo");
    }

    const QByteArray echoAndStatus=QByteArray::fromHex("0083")+raw+
                                    QByteArray::fromHex("F6");
    int offset=-1;
    require(extractStatus(echoAndStatus,&decoded,&offset) &&
            offset==2 && decoded.raw==raw,
            "Find complete status after possible 0x83 local echo");
    require(!extractStatus(QByteArray::fromHex("83")+raw.left(20),&decoded),
            "Incomplete received status must never pass");
    require(!extractStatus(QByteArray::fromHex("558376"),&decoded),
            "Handshake alone must never be decoded as a status frame");

    // Configuration lot 01: synthetic bytes only, no live ECU or secret data.
    {
        using namespace Lucas5AsConfiguration;
        Settings first,second;
        QByteArray image(256,char(0));
        require(decode5AsImage(image,&first),"5AS image length and decode");
        require(first.flashHazardsOnAlarm && !first.lowBatteryLedOnUnlock &&
                !first.lowBatteryDoublePressOnUnlock && !first.bonnetGroundedWhenOpen,
                "Correct mixed/inverted setting polarity");
        image[0x36]=char(0x02);
        image[0x38]=char(0x0c);
        image[0x3e]=char(0x01);
        require(decode5AsImage(image,&second),"Four verified configuration settings");
        require(!second.flashHazardsOnAlarm && second.lowBatteryLedOnUnlock &&
                second.lowBatteryDoublePressOnUnlock && second.bonnetGroundedWhenOpen,
                "All four settings independently decoded");
        require(differences(first,second).size()==4 &&
                differences(second,second).isEmpty(),
                "Comparison lists changed settings only");
        require(values(second).size()==6,"Only six named settings exported");
        require(!decode5AsImage(image.left(255),&second) &&
                !decode5AsImage(image+QByteArray(1,char(0)),&second) &&
                !decode5AsImage(image,nullptr),"Invalid image length or destination");
        require(values(second).size()==6 && second.lowBatteryLedOnUnlock,
                "Failed decode must not alter prior result");
        for(int mask=0;mask<256;++mask){
            const auto v=decode(quint8(mask),quint8(mask),quint8(mask));
            require(v.flashHazardsOnAlarm==((mask&2)==0) &&
                    v.lowBatteryLedOnUnlock==((mask&4)!=0) &&
                    v.lowBatteryDoublePressOnUnlock==((mask&8)!=0) &&
                    v.bonnetGroundedWhenOpen==((mask&1)!=0),
                    "All byte values and unrelated bits");
        }
    }

    // Lot 02: synthetic 5AS file fields; no serial transaction.
    {
        using namespace Lucas5AsConfiguration;
        QByteArray image(256,char(0));
        Settings initial,changed;
        require(decode5AsImage(image,&initial),"Read baseline settings");
        image[0x89]=char(0x12);
        image[0x90]=char(0x34);
        require(decode5AsImage(image,&changed),"Read LED masks");
        require(changed.ledPatternDisarmed==0x12 &&
                changed.ledPatternArmed==0x34 &&
                differences(initial,changed).size()==2,
                "Distinct LED masks are compared independently");
        require(values(changed).value(QStringLiteral("ledPatternArmed")).toInt()==0x34,
                "Named LED value");
        QVariantMap fields;
        require(identification(image,&fields) && fields.isEmpty(),
                "Erased/zero identity not reported as known");
        image.replace(0xc7,3,QByteArray::fromHex("563412"));
        image.replace(0x9c,3,QByteArray::fromHex("214365"));
        image.replace(0xcf,3,QByteArray::fromHex("482000"));
        require(identification(image,&fields) && fields.size()==4,
                "Read all informational fields");
        require(fields.value(QStringLiteral("internalSerial")).toUInt()==0x123456u &&
                fields.value(QStringLiteral("externalSerial98MyCandidate")).toUInt()==0x654321u,
                "Little endian serial fields kept independently");
        require(fields.value(QStringLiteral("manufactureWeek")).toInt()==48 &&
                fields.value(QStringLiteral("manufactureYear")).toInt()==2000,
                "Manufacture date packed BCD, not binary integer");
        image.replace(0xcf,3,QByteArray::fromHex("531998"));
        require(identification(image,&fields) &&
                fields.value(QStringLiteral("manufactureWeek")).toInt()==53 &&
                fields.value(QStringLiteral("manufactureYear")).toInt()==1998,
                "Upper week and earlier year");
        image.replace(0xcf,3,QByteArray::fromHex("5420fa"));
        require(identification(image,&fields) && fields.size()==2 &&
                !fields.contains(QStringLiteral("manufactureWeek")) &&
                !fields.contains(QStringLiteral("manufactureYear")),
                "Out of range week and invalid BCD never become a date");
        const QVariantMap before=fields;
        require(!identification(image.left(255),&fields) && fields==before &&
                !identification(image,nullptr),"Invalid image leaves previous result intact");
        require(differences(initial,changed).size()==2,
                "Identity data is excluded from configuration differences");
    }

    // Lot 03: local snapshot, LED interpretation and diagnostic count.
    {
        using namespace Lucas5AsConfiguration;
        QByteArray image(256,char(0));
        require(registeredRemoteCount(image)==-1,"Zero remote count unavailable");
        for(int n=1;n<=4;++n){
            image[0x53]=char(n);
            require(registeredRemoteCount(image)==n,"Valid count only");
        }
        image[0x53]=char(5);
        require(registeredRemoteCount(image)==-1 &&
                registeredRemoteCount(image.left(255))==-1,
                "Invalid count or file length");
        const auto off=ledTiming(0),on=ledTiming(0x80);
        require(off.value(QStringLiteral("constantOff")).toBool() &&
                on.value(QStringLiteral("constantOn")).toBool(),
                "Constant LED states");
        const auto pulse=ledTiming(0xfc);
        require(pulse.value(QStringLiteral("onMsPerCycle")).toInt()==32 &&
                pulse.value(QStringLiteral("offMsPerCycle")).toInt()==992 &&
                pulse.value(QStringLiteral("pulsesPerCycle")).toInt()==1,
                "Documented 32 ms example");
        const auto repeated=ledTiming(0x88);
        require(repeated.value(QStringLiteral("pulsesPerCycle")).toInt()==8 &&
                repeated.value(QStringLiteral("onMsPerCycle")).toInt()==512,
                "Eight equal LED pulses per cycle");
        for(int mask=0;mask<=255;++mask){
            const auto v=ledTiming(quint8(mask));
            require(v.value(QStringLiteral("onMsPerCycle")).toInt()+
                    v.value(QStringLiteral("offMsPerCycle")).toInt()==1024,
                    "Complete LED cycle for every mask");
        }
        Settings s,roundtrip;
        s.flashHazardsOnAlarm=true;s.lowBatteryLedOnUnlock=true;
        s.ledPatternDisarmed=0x12;s.ledPatternArmed=0xfc;
        const QByteArray snapshot=namedSettingsSnapshot(s);
        require(parseNamedSettingsSnapshot(snapshot,&roundtrip) &&
                differences(s,roundtrip).isEmpty(),
                "Named settings roundtrip");
        QJsonObject root=QJsonDocument::fromJson(snapshot).object();
        QJsonObject fields=root.value(QStringLiteral("settings")).toObject();
        require(fields.size()==6 && !fields.contains(QStringLiteral("identification")),
                "Snapshot contains six named settings only");
        fields.insert(QStringLiteral("ledPatternArmed"),256);
        root.insert(QStringLiteral("settings"),fields);
        require(!parseNamedSettingsSnapshot(QJsonDocument(root).toJson(),&roundtrip) &&
                differences(s,roundtrip).isEmpty(),
                "Invalid byte preserves previous result");
        fields.insert(QStringLiteral("ledPatternArmed"),1.5);
        root.insert(QStringLiteral("settings"),fields);
        require(!parseNamedSettingsSnapshot(QJsonDocument(root).toJson(),&roundtrip),
                "Fractional mask rejected");
        fields.insert(QStringLiteral("ledPatternArmed"),1);
        fields.insert(QStringLiteral("lowBatteryLedOnUnlock"),QStringLiteral("true"));
        root.insert(QStringLiteral("settings"),fields);
        require(!parseNamedSettingsSnapshot(QJsonDocument(root).toJson(),&roundtrip),
                "Wrong boolean type rejected");
        root=QJsonDocument::fromJson(snapshot).object();
        root.insert(QStringLiteral("extra"),1);
        require(!parseNamedSettingsSnapshot(QJsonDocument(root).toJson(),&roundtrip) &&
                !parseNamedSettingsSnapshot(QByteArray(4097,'x'),&roundtrip) &&
                !parseNamedSettingsSnapshot(snapshot,nullptr),
                "Unknown fields, oversized input and null output rejected");
    }

    // Lot 04: additional live-input levels from the type 0A descriptors.
    // These are synthetic frames, not a physical 5AS capture.
    {
        QByteArray frame(16,char(0));
        frame[0]=char(frame.size());
        const char *names[]={
            "ignitionSwitchInput","lockBarrelInput","driverDoorSwitchInput",
            "passengerDoorSwitchInput","driverSillUpInput","driverSillDownInput",
            "passengerSillUpInput","bonnetSwitchInput","bootSwitchInput","inertiaSwitchInput",
            "volumetricSensorInput"
        };
        const int offsets[]={14,14,14,14,15,15,15,15,14,14,15};
        const int bits[]={0,1,3,7,1,3,5,0,5,6,7};
        StatusPacket p;
        for(int i=0;i<11;++i){
            frame[14]=char(0);frame[15]=char(0);
            frame[offsets[i]]=char(1u<<bits[i]);
            require(decodeStatus(frame,&p) && p.revillInputLevels.size()==11,
                    "Eleven separate descriptor-derived input levels");
            for(int j=0;j<11;++j)
                require(p.revillInputLevels.value(QString::fromLatin1(names[j])).toBool()==(i==j),
                        "Each input bit is independent");
        }
        QByteArray partial=frame.left(15);partial[0]=char(partial.size());
        require(decodeStatus(partial,&p) && p.revillInputLevels.size()==6 &&
                !p.revillInputLevels.contains(QStringLiteral("bonnetSwitchInput")) &&
                !p.revillInputLevels.contains(QStringLiteral("volumetricSensorInput")),
                "Missing byte cannot become a false electrical level");
        partial=frame.left(14);partial[0]=char(partial.size());
        require(decodeStatus(partial,&p) && p.revillInputLevels.isEmpty(),
                "Neither candidate input byte available");
        require(decodeRevillInputLevels(frame.left(15)).isEmpty(),
                "Reject inconsistent frame length");
        frame[1]=char(0x80);frame[15]=char(0);
        require(decodeStatus(frame,&p) && p.bonnet.bit7High &&
                !p.revillInputLevels.value(QStringLiteral("bonnetSwitchInput")).toBool(),
                "Legacy and new electrical fields remain independent");
    }
    {
        using namespace Lucas5AsConfiguration;
        Settings a,b,first,second;
        b.ledPatternArmed=0xfc;
        require(parseNamedSettingsSnapshot(namedSettingsSnapshot(a),&first) &&
                parseNamedSettingsSnapshot(namedSettingsSnapshot(b),&second),
                "Read both saved named configurations");
        const auto diff=differences(first,second);
        require(diff.size()==1 && diff.contains(QStringLiteral("ledPatternArmed")),
                "File comparison reports only the changed named field");
        require(diff.value(QStringLiteral("ledPatternArmed")).toMap()
                    .value(QStringLiteral("after")).toInt()==252,
                "Preserve the comparison result value");
    }

    // Lot 05: exercise the exact named-field read sequence with synthetic
    // transport callbacks; these are not physical serial captures.
    {
        using namespace Lucas5AsConfiguration;
        const NamedField expected[]={NamedField::AlarmIndicators,NamedField::LowBattery,
            NamedField::Bonnet,NamedField::LedDisarmed,NamedField::LedArmed};
        const quint8 fixture[]={0x02,0x04,0x01,0x12,0x34};
        Settings settings;
        int calls=0;
        const NamedRead good=[&](NamedField field,quint8 *value){
            if(calls>=10 || field!=expected[calls%5] || !value)return false;
            *value=fixture[calls%5];++calls;return true;
        };
        require(readVerifiedSettings(good,&settings) && calls==10,
                "Two complete named-field reads in the same order");
        require(!settings.flashHazardsOnAlarm && settings.lowBatteryLedOnUnlock &&
                !settings.lowBatteryDoublePressOnUnlock && settings.bonnetGroundedWhenOpen &&
                settings.ledPatternDisarmed==0x12 && settings.ledPatternArmed==0x34,
                "Decode only a verified pair of reads");
        const auto original=values(settings);
        for(int failure=0;failure<10;++failure){
            calls=0;
            const NamedRead truncated=[&](NamedField field,quint8 *value){
                if(calls==failure)return false;
                return good(field,value);
            };
            require(!readVerifiedSettings(truncated,&settings) && values(settings)==original,
                    "Every possible failed read leaves prior result untouched");
        }
        for(int changed=0;changed<5;++changed){
            calls=0;
            const NamedRead mismatch=[&](NamedField field,quint8 *value){
                if(!good(field,value))return false;
                if(calls==6+changed)*value^=1;
                return true;
            };
            require(!readVerifiedSettings(mismatch,&settings) && values(settings)==original,
                    "Every differing byte rejects the snapshot");
        }
        require(!readVerifiedSettings(NamedRead(),&settings) &&
                !readVerifiedSettings(good,nullptr),"Invalid callback or destination");
    }

    // Live, read-only 5AS diagnostics: same decoded values as a known local
    // image, independent verification, no writes or changes to the backup.
    {
        using namespace Lucas5AsConfiguration;
        using D=DiagnosticField;
        const D order[]={D::RemoteCount,D::NoIgnitionTimer,D::IgnitionOnlyTimer,
            D::IgnitionAndDoorTimer,D::SuperlockingFirst,D::SuperlockingSecond};
        const unsigned addresses[]={0x153u,0x121u,0x1adu,0x120u,0x136u,0x19au};
        unsigned address=0;
        for(int i=0;i<6;++i)
            require(diagnosticAddress(order[i],&address) && address==addresses[i],
                    "5AS live diagnostic address must match the named image field");
        require(!diagnosticAddress(static_cast<D>(99),&address) &&
                !diagnosticAddress(D::RemoteCount,nullptr),
                "Unknown live diagnostic fields do not resolve to an address");
        quint8 fixture[]={3,11,22,33,4,0};
        int calls=0;
        const DiagnosticRead good=[&](D field,quint8 *value){
            if(calls>=12 || field!=order[calls/2] || !value)return false;
            *value=fixture[calls/2];++calls;return true;
        };
        auto details=readLiveDiagnostics(good);
        require(calls==12 &&
                details.value(QStringLiteral("identification")).toMap()
                       .value(QStringLiteral("registeredRemoteCount")).toInt()==3,
                "Two independent reads of each diagnostic field");
        QByteArray image(256,char(0));
        for(int i=0;i<6;++i)image[int(addresses[i]-0x100u)]=char(fixture[i]);
        require(details.value(QStringLiteral("timerDiagnostics")).toMap()==timerDiagnostics(image) &&
                details.value(QStringLiteral("superlockingDiagnostics")).toMap()==superlockingDiagnostics(image),
                "Live diagnostic units and superlocking interpretation match local decoder");
        for(int changed=0;changed<6;++changed){
            calls=0;
            const auto result=readLiveDiagnostics([&](D field,quint8 *value){
                if(!good(field,value))return false;
                if(calls==2*(changed+1))*value^=1;
                return true;
            });
            const auto timers=result.value(QStringLiteral("timerDiagnostics")).toMap();
            require(calls==12 &&
                    result.contains(QStringLiteral("identification"))==(changed!=0) &&
                    timers.contains(QStringLiteral("noIgnitionSeconds"))==(changed!=1) &&
                    timers.contains(QStringLiteral("ignitionOnlySeconds"))==(changed!=2) &&
                    timers.contains(QStringLiteral("ignitionAndDoorSeconds"))==(changed!=3) &&
                    result.contains(QStringLiteral("superlockingDiagnostics"))==(changed<4),
                    "A differing byte omits only its affected diagnostic value");
        }
        for(int failure=0;failure<12;++failure){
            calls=0;
            const auto result=readLiveDiagnostics([&](D field,quint8 *value){
                if(calls==failure)return false;
                return good(field,value);
            });
            const int complete=failure/2;
            const auto timers=result.value(QStringLiteral("timerDiagnostics")).toMap();
            require(calls==failure && !result.contains(QStringLiteral("superlockingDiagnostics")) &&
                    result.contains(QStringLiteral("identification"))==(complete>=1) &&
                    timers.contains(QStringLiteral("noIgnitionSeconds"))==(complete>=2) &&
                    timers.contains(QStringLiteral("ignitionOnlySeconds"))==(complete>=3) &&
                    timers.contains(QStringLiteral("ignitionAndDoorSeconds"))==(complete>=4),
                    "Stop after transport failure; never expose an unverified value");
        }
        for(int n=0;n<256;++n){
            fixture[0]=quint8(n);calls=0;
            const auto result=readLiveDiagnostics(good);
            require(result.contains(QStringLiteral("identification"))==(n>=1 && n<=4),
                    "Registered remote count is available only in the documented range");
        }
        require(readLiveDiagnostics(DiagnosticRead()).isEmpty(),
                "No diagnostic callback produces no readings");
        require(values(Settings()).size()==6,
                "Live diagnostic fields must not enlarge the editable settings schema");
    }

    // Lot 06: local informational timer and locking consistency checks.
    {
        using namespace Lucas5AsConfiguration;
        QByteArray image(256,char(0));
        auto timers=timerDiagnostics(image);
        require(timers.size()==3 &&
                timers.value(QStringLiteral("noIgnitionSeconds")).toInt()==0 &&
                timers.value(QStringLiteral("ignitionOnlySeconds")).toInt()==0 &&
                timers.value(QStringLiteral("ignitionAndDoorSeconds")).toInt()==0,
                "Zero timer is a literal zero, not a wraparound or default");
        for(int n=0;n<256;++n){
            image[0x21]=char(n);image[0xad]=char(n);image[0x20]=char(n);
            timers=timerDiagnostics(image);
            require(timers.value(QStringLiteral("noIgnitionSeconds")).toInt()==n &&
                    timers.value(QStringLiteral("ignitionOnlySeconds")).toInt()==n*8 &&
                    timers.value(QStringLiteral("ignitionAndDoorSeconds")).toInt()==n,
                    "Timer scaling over the entire byte range");
        }
        image[0x21]=char(11);image[0xad]=char(22);image[0x20]=char(33);
        timers=timerDiagnostics(image);
        require(timers.value(QStringLiteral("noIgnitionSeconds")).toInt()==11 &&
                timers.value(QStringLiteral("ignitionOnlySeconds")).toInt()==176 &&
                timers.value(QStringLiteral("ignitionAndDoorSeconds")).toInt()==33,
                "Three independently decoded timers");
        for(int a=0;a<2;++a)for(int b=0;b<2;++b){
            image[0x36]=char(0xfb|(a<<2));
            image[0x9a]=char(0xfb|(b<<2));
            const auto v=superlockingDiagnostics(image);
            require(v.size()==2 &&
                    v.value(QStringLiteral("complementaryFields")).toBool()==(a!=b) &&
                    !v.value(QStringLiteral("enabledStateConfirmed")).toBool(),
                    "Check both flags without guessing enabled polarity");
        }
        require(timerDiagnostics(image.left(255)).isEmpty() &&
                superlockingDiagnostics(image.left(255)).isEmpty() &&
                timerDiagnostics(image+QByteArray(1,char(0))).isEmpty(),
                "Reject incorrect local image size");
        Settings settings;
        require(decode5AsImage(image,&settings) && values(settings).size()==6,
                "Informational fields do not change six-setting snapshot schema");
    }

    // Lot 08: local JSON proposals, no controller write path.
    {
        using namespace Lucas5AsConfiguration;
        Settings original,edited;
        original.ledPatternArmed=17;
        const auto initial=values(original);
        QVariantMap changes;
        QJsonObject patch{{QStringLiteral("lowBatteryLedOnUnlock"),true},
                          {QStringLiteral("ledPatternArmed"),255}};
        require(previewLocalSettingsEdit(original,patch,&edited,&changes),
                "Valid named settings proposal");
        require(values(original)==initial && changes.size()==2 &&
                edited.lowBatteryLedOnUnlock && edited.ledPatternArmed==255,
                "Preview leaves original immutable and changes only requested fields");
        Settings restored;
        require(parseNamedSettingsSnapshot(namedSettingsSnapshot(edited),&restored) &&
                differences(edited,restored).isEmpty(),
                "Proposed local copy survives serialization and re-reading");
        const auto previous=values(edited);
        const auto previousChanges=changes;
        for(const auto &invalid : QList<QJsonObject>{
            QJsonObject{{QStringLiteral("unknownField"),true}},
            QJsonObject{{QStringLiteral("ledPatternArmed"),256}},
            QJsonObject{{QStringLiteral("ledPatternArmed"),-1}},
            QJsonObject{{QStringLiteral("ledPatternArmed"),1.5}},
            QJsonObject{{QStringLiteral("lowBatteryLedOnUnlock"),1}},
            QJsonObject{{QStringLiteral("lowBatteryLedOnUnlock"),QStringLiteral("true")}},
            QJsonObject{{QStringLiteral("lowBatteryLedOnUnlock"),QJsonValue(QJsonValue::Null)}},
            QJsonObject{{QStringLiteral("ledPatternArmed"),1},{QStringLiteral("unknownField"),2}},
            QJsonObject{}
        }){
            require(!previewLocalSettingsEdit(original,invalid,&edited,&changes) &&
                    values(edited)==previous && changes==previousChanges,
                    "Reject invalid proposal without changing previous result");
        }
        require(previewLocalSettingsEdit(original,
                    QJsonObject{{QStringLiteral("ledPatternArmed"),17}},&edited,&changes) &&
                changes.isEmpty() && differences(original,edited).isEmpty(),
                "Unchanged proposal produces no differences");
        require(!previewLocalSettingsEdit(original,patch,nullptr,&changes) &&
                !previewLocalSettingsEdit(original,patch,&edited,nullptr),
                "Require both output destinations");
    }

    // Lot 09: verification distinguishes failed acquisition, mismatch
    // and match. All inputs are synthetic; no serial transaction here.
    {
        using namespace Lucas5AsConfiguration;
        Settings expected;
        expected.ledPatternArmed=42;
        int reads=0;
        auto good=verifyReference(expected,[&](Settings *out){
            ++reads;*out=expected;return true;
        });
        require(reads==1 && good.status==VerificationStatus::Match &&
                good.changes.isEmpty(),"Fresh matching reference");
        Settings actual=expected;
        actual.ledPatternArmed=43;
        actual.lowBatteryLedOnUnlock=true;
        const auto bad=verifyReference(expected,[&](Settings *out){
            ++reads;*out=actual;return true;
        });
        require(reads==2 && bad.status==VerificationStatus::Different &&
                bad.changes.size()==2 &&
                bad.changes.value(QStringLiteral("ledPatternArmed")).toMap()
                    .value(QStringLiteral("before")).toInt()==42 &&
                bad.changes.value(QStringLiteral("ledPatternArmed")).toMap()
                    .value(QStringLiteral("after")).toInt()==43,
                "Mismatch reports expected and received values");
        const auto failed=verifyReference(expected,[&](Settings *out){
            ++reads;*out=actual;return false;
        });
        require(reads==3 && failed.status==VerificationStatus::Unavailable &&
                failed.changes.isEmpty(),"Failed acquisition never publishes partial values");
        const auto missing=verifyReference(expected,SettingsRead());
        require(missing.status==VerificationStatus::Unavailable &&
                missing.changes.isEmpty(),"Missing acquisition never passes");
        const auto sameAsDefault=verifyReference(Settings(),[](Settings *){return false;});
        require(sameAsDefault.status==VerificationStatus::Unavailable,
                "Default-valued failed acquisition cannot be called a match");
    }

    // Lot 11: a malformed worker result cannot replace a loaded project.
    {
        using namespace Lucas5AsConfiguration;
        Settings original,received;
        original.lowBatteryLedOnUnlock=true;
        original.ledPatternDisarmed=42;
        QVariantMap fields=values(original);
        fields.insert(QStringLiteral("identification"),QVariantMap());
        require(settingsFromFields(fields,&received) &&
                differences(original,received).isEmpty(),
                "Extract named fields while ignoring diagnostic metadata");
        const auto before=values(received);
        const auto good=fields;
        const QStringList keys=values(original).keys();
        for(const auto &key:keys){
            fields=good;fields.remove(key);
            require(!settingsFromFields(fields,&received) && values(received)==before,
                    "Every missing named field preserves the previous result");
        }
        fields=good;fields.insert(QStringLiteral("lowBatteryLedOnUnlock"),QStringLiteral("true"));
        require(!settingsFromFields(fields,&received) && values(received)==before,
                "No coercion of a string to boolean");
        fields=good;fields.insert(QStringLiteral("ledPatternArmed"),256);
        require(!settingsFromFields(fields,&received) && values(received)==before,
                "No clamping of an invalid mask");
        fields=good;fields.insert(QStringLiteral("ledPatternArmed"),1.5);
        require(!settingsFromFields(fields,&received) && values(received)==before,
                "No truncation of fractional mask");
        require(!settingsFromFields(good,nullptr),"Invalid result destination");
    }

    // Lot 12: classify the freshly acquired named settings without
    // treating a failed transfer as an original/target match.
    {
        using namespace Lucas5AsConfiguration;
        Settings a,b,c;
        a.ledPatternArmed=42;b=a;b.ledPatternArmed=43;
        b.lowBatteryLedOnUnlock=true;
        int reads=0;
        const auto read=[&](Settings *out){++reads;*out=c;return true;};
        c=a;
        auto result=inspectRecovery(a,b,read);
        require(result.state==RecoveryState::Original && result.fields.size()==6,
                "Recovery comparison matches original");
        c=b;
        result=inspectRecovery(a,b,read);
        require(result.state==RecoveryState::Target,"Recovery comparison matches target");
        c=a;c.lowBatteryLedOnUnlock=true;
        result=inspectRecovery(a,b,read);
        require(result.state==RecoveryState::Mixed,"Partial match is not successful recovery");
        const auto field=result.fields.value(QStringLiteral("ledPatternArmed")).toMap();
        require(field.value(QStringLiteral("original")).toInt()==42 &&
                field.value(QStringLiteral("target")).toInt()==43 &&
                field.value(QStringLiteral("actual")).toInt()==42,
                "Report all three named reference values");
        c=b;c.ledPatternArmed=44;
        require(inspectRecovery(a,b,read).state==RecoveryState::Unexpected,
                "Value outside both references is unexpected");
        c=b;c.bonnetGroundedWhenOpen=true;
        require(inspectRecovery(a,b,read).state==RecoveryState::Unexpected,
                "Unexpected change to an unchanged setting is detected");
        c=a;
        require(inspectRecovery(a,a,read).state==RecoveryState::IdenticalReferences,
                "Identical references cannot establish progress");
        require(reads==6,"One fresh acquisition per assessment");
        const auto failed=inspectRecovery(a,b,[](Settings *out){*out=Settings();return false;});
        require(failed.state==RecoveryState::Unavailable && failed.fields.isEmpty(),
                "Failed acquisition publishes no comparison");
        require(inspectRecovery(a,b,SettingsRead()).state==RecoveryState::Unavailable,
                "Missing acquisition is unavailable");
    }

    // Lot 13: synthetic named-field write transaction; never opens a port.
    {
        using namespace Lucas5AsConfiguration;
        const NamedBytes base{{0xff,0xf3,0xfe,0x33,0x44}};
        Settings expected=decodeNamedBytes(base),target=expected;
        target.flashHazardsOnAlarm=true;
        target.lowBatteryLedOnUnlock=true;
        target.lowBatteryDoublePressOnUnlock=true;
        target.bonnetGroundedWhenOpen=true;
        target.ledPatternDisarmed=0x55;target.ledPatternArmed=0x66;
        const NamedBytes desired=withNamedSettings(base,target);
        require((base[0]^desired[0])==2 && (base[1]^desired[1])==12 &&
                (base[2]^desired[2])==1 &&
                differences(target,decodeNamedBytes(desired)).isEmpty(),
                "Preserve unrelated bits in all three shared bytes");
        for(int n=0;n<256;++n){
            const NamedBytes sample{{quint8(n),quint8(n),quint8(n),0,0}};
            const auto b=withNamedSettings(sample,target);
            require(((sample[0]^b[0])&0xfd)==0 &&
                    ((sample[1]^b[1])&0xf3)==0 &&
                    ((sample[2]^b[2])&0xfe)==0,
                    "Unrelated bits survive every input byte");
        }
        NamedBytes memory=base;
        int reads=0,writes=0,failWrite=-1,failRead=-1;
        const auto index=[](NamedField field){
            const auto &fields=namedFields();
            for(size_t i=0;i<fields.size();++i)
                if(fields[i]==field)return int(i);
            return -1;
        };
        const NamedRead read=[&](NamedField field,quint8 *out){
            const int i=index(field);
            if(i<0 || !out || reads++==failRead)return false;
            *out=memory[size_t(i)];return true;
        };
        const NamedWrite write=[&](NamedField field,quint8 value){
            const int i=index(field);
            if(i<0 || writes++==failWrite)return false;
            memory[size_t(i)]=value;return true;
        };
        auto result=applyNamedSettings(expected,target,read,write);
        require(result.state==ApplyState::Verified && result.writeAttempted &&
                writes==5 && memory==desired,"Verified synthetic forward transaction");
        reads=writes=0;
        result=applyNamedSettings(target,expected,read,write);
        require(result.state==ApplyState::Verified && memory==base && writes==5,
                "Same verified named transaction can restore original settings");
        reads=writes=0;
        result=applyNamedSettings(expected,expected,read,write);
        require(result.state==ApplyState::Unchanged && !result.writeAttempted && writes==0,
                "Unchanged target sends no write");
        result=applyNamedSettings(target,expected,read,write);
        require(result.state==ApplyState::OriginalMismatch && !result.writeAttempted && writes==0,
                "Stale original sends no write");
        for(int n=0;n<5;++n){
            memory=base;reads=writes=0;failWrite=n;
            result=applyNamedSettings(expected,target,read,write);
            require(result.state==ApplyState::Unverified && result.writeAttempted &&
                    writes==n+1,"Stop on first uncertain write; never retry");
        }
        failWrite=-1;
        for(int n=0;n<40;++n){
            memory=base;reads=writes=0;failRead=n;
            result=applyNamedSettings(expected,target,read,write);
            require(result.state!=ApplyState::Verified,
                    "Every possible failed read rejects verification");
            if(n<12)require(!result.writeAttempted && writes==0,
                            "Initial or first pre-write read failure sends no write");
        }
        failRead=-1;
        memory=base;reads=writes=0;
        const NamedWrite falseEcho=[&](NamedField,quint8){++writes;return true;};
        result=applyNamedSettings(expected,target,read,falseEcho);
        require(result.state==ApplyState::Unverified && writes==1 && memory==base,
                "Echo without changed readback is not success");
    }

    // Lot 18: every named-file save uses the same non-overwriting helper.
    {
        using namespace Lucas5AsConfiguration;
        QTemporaryDir dir;
        require(dir.isValid(),"Temporary directory for named snapshot test");
        const QString path=dir.filePath(QStringLiteral("configuration.json"));
        Settings original,edited,readback;
        original.ledPatternArmed=42;
        edited=original;edited.ledPatternArmed=43;
        require(saveNewNamedSettingsFile(path,original),"Save new verified snapshot");
        require(loadNamedSettingsFile(path,&readback) &&
                differences(original,readback).isEmpty(),"Reopen complete snapshot");
        require(!saveNewNamedSettingsFile(path,edited),"Existing file never overwritten");
        require(loadNamedSettingsFile(path,&readback) &&
                differences(original,readback).isEmpty(),"Original contents retained");
        require(!saveNewNamedSettingsFile(QString(),edited) &&
                !saveNewNamedSettingsFile(dir.filePath(QStringLiteral("missing/other.json")),edited),
                "Invalid destination fails");
        require(QDir(dir.path()).entryList(QDir::Files|QDir::Hidden).size()==1,
                "No abandoned temporary file on ordinary failure");
        ApplyResult result;
        for(int state=0;state<=6;++state){
            result.state=static_cast<ApplyState>(state);
            const auto fields=verifiedAppliedFields(result,edited);
            if(result.state==ApplyState::Verified || result.state==ApplyState::Unchanged)
                require(fields==values(edited),"Verified values become the displayed reference");
            else require(fields.isEmpty(),"Unverified operation cannot publish target as actual");
        }
    }

    qInfo().noquote()
       <<"LUCAS5AS_PROTOCOL_SELFTEST_PASS 0x1C wake, normal-mode filtering,"
       <<" 0x83 length frame, partial/echo, raw 5AS data and unknown fields";
    return 0;
}
