#include "rc5protocol.h"
#include <QCoreApplication>
#include <QDebug>
#include <QSet>

int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    bool ok=true;
    const auto check=[&ok](bool condition,const char *name){
        if(!condition){
            qCritical().noquote()<<"RC5_PROTOCOL_SELFTEST_FAIL"<<name;
            ok=false;
        }
    };

    check(Rc5Protocol::request(0x00)==QByteArray::fromHex("82007d"),
          "Ping command must match RoverMEMS");
    check(Rc5Protocol::request(0x33)==QByteArray::fromHex("82334a"),
          "Fault read command must match RoverMEMS");
    check(Rc5Protocol::request(0xc3)==QByteArray::fromHex("82c3ba"),
          "Clear must be available only as user request");
    for(const QByteArray &packet:{
            QByteArray::fromHex("82007d"),
            QByteArray::fromHex("c2003d"),
            QByteArray::fromHex("82334a"),
            QByteArray::fromHex("82c3ba"),
            QByteArray::fromHex("c2c37a"),
            QByteArray::fromHex("c2330a")
        }){
        check(Rc5Protocol::validPacket(packet),"Valid RC5 checksummed packet");
    }
    check(!Rc5Protocol::validPacket(QByteArray::fromHex("c2003e")),
          "Corrupt additive checksum must be rejected");
    check(!Rc5Protocol::validPacket(QByteArray::fromHex("c200")),
          "Truncated frame must be rejected");
    check(!Rc5Protocol::validPacket(QByteArray::fromHex("55063b")),
          "Wake bytes are not a regular RC5 packet");
    check(Rc5Protocol::packetLength(0xc6)==7,
          "RC5 variable length must include header and checksum");

    const auto makeReply=[](quint8 cmd,const QByteArray &payload){
        QByteArray reply;
        reply.append(char(0xC0u|quint8(payload.size()+2)));
        reply.append(char(cmd));
        reply.append(payload);
        unsigned int sum=0;
        for(char c:reply)sum+=quint8(static_cast<unsigned char>(c));
        reply.append(char((0xFFu-sum)&0xFFu));
        return reply;
    };
    check(Rc5Protocol::request(0xEE)==QByteArray::fromHex("82ee8f"),"TestBook identification request");
    check(Rc5Protocol::request(0x3C)==QByteArray::fromHex("823c41"),"TestBook supplementary fault request");
    QByteArray ident=QByteArray::fromHex("0102030405060713f91234abcd0e0f");
    QVariantMap identity;
    check(Rc5Protocol::decodeIdentification(makeReply(0xEE,ident),&identity)
          && identity.value("payload").toByteArray()==ident
          && identity.value("barcode").toString()==QStringLiteral("1234ABCD")
          && identity.value("configuration").toInt()==0xF9
          && identity.value("circuits").toInt()==0x19
          && identity.value("variant").toInt()==2,
          "Full TestBook identification: correct barcode offsets and masked circuits");
    ident[7]=char(0x12);ident[8]=char(1);
    check(Rc5Protocol::decodeIdentification(makeReply(0xEE,ident),&identity)
          && identity.value("variant").toInt()==1 && identity.value("circuits").toInt()==0x19,
          "EC5 and legacy driver plus both pretensioners");
    ident[7]=char(0x23);ident[8]=char(0xE0);
    check(Rc5Protocol::decodeIdentification(makeReply(0xEE,ident),&identity)
          && identity.value("variant").toInt()==2 && identity.value("circuits").toInt()==0,
          "RC5 alternative type and explicit zero mask");
    ident[7]=char(0);ident[8]=char(2);
    check(Rc5Protocol::decodeIdentification(makeReply(0xEE,ident),&identity)
          && identity.value("variant").toInt()==0 && identity.value("circuits").toInt()==0x1F,
          "Unknown vehicle-dependent type; legacy all-squibs interpretation");
    check(Rc5Protocol::decodeIdentification(makeReply(0xEE,ident.left(12)),&identity)
          && !identity.contains("barcode") && identity.contains("configuration"),
          "Partial identity preserves available fields without fabricating barcode");
    check(Rc5Protocol::decodeIdentification(makeReply(0xEE,ident.left(7)),&identity)
          && !identity.contains("variant") && !identity.contains("configuration"),
          "Short valid reply retains only available bytes");
    QByteArray corrupted=makeReply(0xEE,ident);
    corrupted[corrupted.size()-1]=char(Rc5Protocol::byte(corrupted,corrupted.size()-1)^1);
    check(!Rc5Protocol::decodeIdentification(corrupted,&identity)
          && !Rc5Protocol::decodeIdentification(Rc5Protocol::request(0xEE),&identity),
          "Reject corrupt reply and local echo");
    check(Rc5Protocol::isReply(makeReply(0x3C,QByteArray::fromHex("abcd")),0x3C)
          && !Rc5Protocol::isFaultReceipt(makeReply(0x3C,QByteArray::fromHex("abcd"))),
          "Supplementary data must not be decoded as primary fault codes");
    QVariantList faults;
    check(Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c2330a"),&faults)
          && faults.isEmpty(),"Zero-fault response");

    // C4 33 15 0A E9: driver airbag short to positive, 16-bit code.
    check(Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c433150ae9"),&faults)
          && faults.size()==1 &&
          faults.at(0).toMap().value("code").toInt()==0x150A &&
          faults.at(0).toMap().value("descriptionKey").toInt()==16840 &&
          !faults.at(0).toMap().value("historical").toBool(),
          "Single present 16-bit airbag fault");

    // C6 33 15 0C 25 0C B4: a present/historic pair of the SAME type.
    check(Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c633150c250cb4"),&faults)
          && faults.size()==2 &&
          faults.at(0).toMap().value("code").toInt()==0x150C &&
          faults.at(1).toMap().value("code").toInt()==0x250C &&
          faults.at(0).toMap().value("descriptionKey").toInt()==16842 &&
          faults.at(1).toMap().value("descriptionKey").toInt()==16842 &&
          !faults.at(0).toMap().value("historical").toBool() &&
          faults.at(1).toMap().value("historical").toBool(),
          "Present/historic DTC decoding without consuming trailing checksum");

    check(!Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c3330009"),&faults),
          "Strict API rejects a dangling data byte");
    bool complete=true;
    check(Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c3330009"),&faults,&complete)&&!complete&&faults.isEmpty(),
          "Validated raw receipt with incomplete records is not a complete zero-fault result");
    QByteArray partial=QByteArray::fromHex("c533150a00e8");
    check(Rc5Protocol::decodeFaultPacket(partial,&faults,&complete)&&!complete&&faults.size()==1&&faults.at(0).toMap().value("code").toInt()==0x150a,
          "Retain complete fault pair preceding an incomplete record");
    check(!Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("82334a"),&faults),
          "Never decode local cable echo as ECU faults");
    check(!Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c433150ae8"),&faults),
          "Reject malformed fault checksum");
    check(!Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c433150a"),&faults),
          "Reject incomplete DTC response");

    check(Rc5Protocol::decodeFaultPacket(QByteArray::fromHex("c433dead7d"),&faults)
          && faults.size()==1 &&
          faults.at(0).toMap().value("descriptionKey").toInt()==16880 &&
          !faults.at(0).toMap().value("known").toBool(),
          "Unknown DTC must retain its raw 16-bit code");

    const quint16 standardCodes[]={
        0x150A,0x150B,0x150C,0x150D,0x150E,
        0x1512,0x1513,0x1514,0x1515,0x1516,
        0x151A,0x151B,0x151C,0x151D,0x151E,
        0x1524,0x1525,0x1526,
        0x152C,0x152D,0x152E,0x160C,0x160D,0x160E
    };
    const quint16 additionalCodes[]={0x1D13,0x1D14,0x1D09,0x1D1E,0x1109,0x110A,0x110B,0x1209,0x130A,0x1A0C,0x1A09,0x190A,0x1909,0x1A0A,0x1A0B,0x120A,0x190C};
    for(int i=0;i<17;++i){
        check(Rc5Protocol::descriptionKey(additionalCodes[i])==297763100+i,
              "Additional TestBook fault description");
        check(Rc5Protocol::descriptionKey(quint16(additionalCodes[i]+0x1000u))==297763100+i,
              "Additional historic fault description");
    }
    check(Rc5Protocol::decodeFaultPacket(makeReply(0x33,QByteArray::fromHex("1d132d13")),&faults)
          && faults.size()==2 && faults.at(0).toMap().value("descriptionKey").toInt()==297763100
          && !faults.at(0).toMap().value("historical").toBool()
          && faults.at(1).toMap().value("historical").toBool(),
          "New permanent/intermittent pair");
    check(Rc5Protocol::descriptionKey(0x1109,1)==297763118
          && Rc5Protocol::descriptionKey(0x1109,2)==297763119
          && Rc5Protocol::descriptionKey(0x110B,1)==297763120
          && Rc5Protocol::descriptionKey(0x110B,2)==297763121,
          "Variant-dependent TestBook accelerometer/configuration descriptions");
    check(Rc5Protocol::descriptionKey(0x1008)==16880,
          "Ambiguous collision record must remain unknown");
    // Positional supplementary words, including zero and the full unsigned range.
    QVariantList supplemented;
    check(Rc5Protocol::decodeFaultPacket(makeReply(0x33,QByteArray::fromHex("150a250adead")),&supplemented),
          "Primary DTCs for supplementary association");
    const QVariantList primary=supplemented;
    check(!Rc5Protocol::attachSupplementaryFaultValues(makeReply(0x3C,QByteArray::fromHex("00001234")),&supplemented)
          && supplemented==primary,"Mismatched 3C count must not modify DTCs");
    check(!Rc5Protocol::attachSupplementaryFaultValues(makeReply(0x3C,QByteArray::fromHex("00001234ff")),&supplemented)
          && supplemented==primary,"Incomplete 3C word must not modify DTCs");
    QByteArray bad3c=makeReply(0x3C,QByteArray::fromHex("00001234ffff"));
    bad3c[bad3c.size()-1]=char(Rc5Protocol::byte(bad3c,bad3c.size()-1)^1);
    check(!Rc5Protocol::attachSupplementaryFaultValues(bad3c,&supplemented)
          && !Rc5Protocol::attachSupplementaryFaultValues(makeReply(0x33,QByteArray::fromHex("00001234ffff")),&supplemented)
          && !Rc5Protocol::attachSupplementaryFaultValues(Rc5Protocol::request(0x3C),&supplemented)
          && supplemented==primary,"Reject corrupt, unrelated and echoed 3C replies");
    check(Rc5Protocol::attachSupplementaryFaultValues(makeReply(0x3C,QByteArray::fromHex("00001234ffff")),&supplemented)
          && supplemented.at(0).toMap().contains("supplementaryValue")
          && supplemented.at(0).toMap().value("supplementaryValue").toInt()==0
          && supplemented.at(1).toMap().value("supplementaryValue").toInt()==0x1234
          && supplemented.at(2).toMap().value("supplementaryValue").toInt()==65535
          && supplemented.at(2).toMap().value("code").toInt()==0xDEAD
          && !supplemented.at(2).toMap().value("known").toBool(),
          "3C words in original order, including unknown fault, zero and 65535");
    check(Rc5Protocol::descriptionKey(0x2008)==16880,
          "Collision table alias must not be presented as a proven historical collision");
    QSet<int> descriptions;
    for(quint16 code:standardCodes){
        const int key=Rc5Protocol::descriptionKey(code);
        descriptions.insert(key);
        check(key>=16840 && key<=16863,"Known DTC description key in catalog");
        check(key==Rc5Protocol::descriptionKey(quint16(code+0x1000u)),
              "Historical DTC must use same description");
    }
    check(descriptions.size()==24,"24 distinct faults and 24 historic variants");

    if(ok)qInfo().noquote()
       <<"RC5_PROTOCOL_SELFTEST_PASS ping, wake classification, additive checksum,"
       <<" present/historic DTCs, 24 descriptions, clear and malformed frames";
    return ok?0:1;
}
