#include <QCoreApplication>
#include <QDebug>
#include "mems3protocol.h"
#include "mems_structured_sample_qt.h"

// Synthetic protocol vectors: this test does not claim to have an actual ECU.
int main(int argc,char **argv)
{
    QCoreApplication app(argc,argv);
    using namespace Mems3Protocol;
    auto check=[](bool ok,const char *label)->bool {
        if(!ok)qCritical()<<"FAIL MEMS 3:"<<label;
        return ok;
    };
    bool ok=true;
    using Mems2JProtocol::ReplyStatus;
    ok&=check(Mems2JProtocol::validatedReplyStatus(true,false,false)==ReplyStatus::Positive&&
        Mems2JProtocol::validatedReplyStatus(false,false,false)==ReplyStatus::Negative&&
        Mems2JProtocol::validatedReplyStatus(true,true,false)==ReplyStatus::StoppedPositive&&
        Mems2JProtocol::validatedReplyStatus(false,false,true)==ReplyStatus::StoppedNegative,
        "shared validated reply classification preserves integrity and cancellation");
    ok&=check(frame(QByteArray::fromHex("1a9a"))==
              QByteArray::fromHex("b813f7021a9ade"),"8E1 MEMS3 wake frame");
    ok&=check(frame(QByteArray::fromHex("140000"))==
              QByteArray::fromHex("b813f7031400004b"),"clear faults frame");
    {
        const auto packet=QByteArray::fromHex("5a87")+QByteArray("SAXXNNAZEAD",11)+QByteArray::fromHex("123456");
        QString vin;
        ok&=check(decodeVin(packet,&vin)&&vin==QStringLiteral("SAXXNNAZEAD123456"),"TestBook MEMS3 packed VIN exact layout");
        QVariantMap identity;
        ok&=check(retainVinReply(packet,&identity)&&identity.value("VIN").toString()==vin&&
            !identity.value("VIN_raw").toString().isEmpty()&&MemsStructuredSample::receivedAt(identity,"VIN")>0,
            "VIN and raw receipt retained");
        ok&=check(!retainVinReply(packet.left(15),&identity)&&!identity.contains("VIN")&&identity.contains("VIN_raw"),
            "partial VIN retained as raw only");
        ok&=check(decodeVin(packet.left(13)+QByteArray::fromHex("abcdef"),&vin)&&vin==QStringLiteral("SAXXNNAZEADABCDEF"),
            "constructor uppercase hex conversion retained without certifying VIN validity");
        ok&=check(!decodeVin(QByteArray::fromHex("5a87")+QByteArray("SAXXNNAZ?OQ",11)+QByteArray::fromHex("123456"),&vin),
            "unrecognised VIN characters retained as raw only");
        ok&=check(!decodeVin(QByteArray::fromHex("5a86")+packet.mid(2),&vin),"different identification cannot be VIN");
    }
    QByteArray payload;
    ok&=check(unpack(QByteArray::fromHex("000000025a9ac2"),&payload) &&
              payload==QByteArray::fromHex("5a9a"),"response framing and XOR");
    ok&=check(!unpack(QByteArray::fromHex("000000025a9ac3"),&payload),
              "incorrect XOR rejected");
    ok&=check(!unpack(QByteArray::fromHex("000000025a9a"),&payload),
              "truncated reply rejected");
    ok&=check(!unpack(QByteArray::fromHex("000000ff"),&payload),
              "absurd frame length rejected");
    for(int n=1;n<=255;++n){
        const QByteArray source(n,char(0x61));
        const auto packet=frame(source);
        ok&=check(packet.size()==n+5&&unpack(packet,&payload)&&payload==source,"all valid unsigned payload lengths");
    }
    ok&=check(frame(QByteArray(256,char(0))).isEmpty(),"length overflow rejected");
    // Every valid positive payload is retained byte-for-byte, even if a
    // partial or undocumented block produces no numeric measurement.
    for(int n=2;n<=255;++n){
        QVariantMap captured;
        QByteArray payload(n,char(0xA5));payload[0]=char(0x61);payload[1]=char(0x0A);
        const bool decoded=decodeMeasurement(0x0A,payload,&captured);
        ok&=check(decoded==(n>=4),"numeric qualification unchanged");
        ok&=check(captured.value("_measurement_packets").toMap().value("0A").toByteArray()==payload&&
            captured.value("_measurement_packets_at").toMap().value("0A").toLongLong()>0,
            "entire payload retained independently of decoded length");
        const auto previous=captured.value("_measurement_packets");
        ok&=check(!decodeMeasurement(0x09,payload,&captured)&&
            captured.value("_measurement_packets")==previous,"mismatched reply cannot replace evidence");
        ok&=check(!decodeMeasurement(0x0A,payload+QByteArray(256,char(0)),&captured)&&
            captured.value("_measurement_packets")==previous,"oversize payload cannot replace evidence");
        const auto logged=QJsonDocument::fromJson(MemsStructuredSample::receivedEvidenceJson(captured)).toVariant().toMap();
        ok&=check(QByteArray::fromHex(logged.value("_measurement_packets").toMap().value("0A").toByteArray())==payload&&
            logged.value("_measurement_packets_at").toMap().value("0A").toLongLong()==
                captured.value("_measurement_packets_at").toMap().value("0A").toLongLong()&&
            MemsStructuredSample::latestPacketReceived(captured)>0,"lossless logged packet and receipt");
        ok&=check(MemsStructuredSample::latestEvidenceReceived(captured)>=
            MemsStructuredSample::latestPacketReceived(captured),"raw-only receipt participates in session freshness");
        if(n<4)ok&=check(!captured.contains("lambda_feedback_percent")&&
            !captured.value("_received_at").toMap().contains("lambda_feedback_percent"),
            "packet receipt never fabricates a numeric receipt");
    }
    QVariantMap unlisted;
    unlisted.insert(QStringLiteral("additional_received_value"),0);
    unlisted.insert(QStringLiteral("_received_at"),QVariantMap{{QStringLiteral("additional_received_value"),qint64(1234)}});
    const auto stored=QJsonDocument::fromJson(MemsStructuredSample::receivedEvidenceJson(unlisted)).toVariant().toMap();
    ok&=check(stored.contains("additional_received_value")&&stored.value("additional_received_value").toInt()==0&&
        stored.value("_received_at").toMap().value("additional_received_value").toLongLong()==1234,
        "unlisted received zero preserved with receipt");
    // Same-row fallback restores an existing column and its actual receipt,
    // including zero, without changing conflicting CSV data or adding columns.
    {
        const QStringList header{QStringLiteral("time"),QStringLiteral("additional_received_value"),
            QStringLiteral("additional_received_value_received_at")};
        const auto evidence=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(unlisted));
        const auto restored=MemsStructuredSample::restoreRecordedFields(header,{QStringLiteral("12:00:00"),QString(),QString()},evidence);
        ok&=check(restored.size()==3&&restored.at(1)==QStringLiteral("0")&&restored.at(2)==QStringLiteral("1234"),"restore actual recorded zero and timestamp");
        const auto conflict=MemsStructuredSample::restoreRecordedFields(header,{QStringLiteral("12:00:00"),QStringLiteral("9"),QString()},evidence);
        ok&=check(conflict.at(1)==QStringLiteral("9")&&conflict.at(2).isEmpty(),"conflicting original value preserved");
        ok&=check(MemsStructuredSample::readReceivedEvidenceJson(QByteArray("{invalid")).isEmpty(),"invalid evidence not replayed");
    }
    QVariantMap partial;
    ok&=check(decodeMeasurement(0x00,QByteArray::fromHex("61000b72"),&partial)&&
        partial.value("coolant_c").toDouble()==20&&!partial.contains("oil_c")&&!partial.contains("intake_c"),"partial temperature block");
    ok&=check(decodeMeasurement(0x06,QByteArray::fromHex("61062710000000001388"),&partial)&&
        partial.value("map_kpa").toDouble()==100&&partial.value("throttle_mv").toInt()==5000&&!partial.contains("rpm"),"partial MAP/TPS block");
    ok&=check(decodeMeasurement(0x0A,QByteArray::fromHex("610a2710"),&partial)&&
        partial.value("lambda_feedback_percent").toDouble()==100&&!partial.contains("lambda_mv"),"partial lambda block");
    ok&=check(decodeMeasurement(0x0B,QByteArray::fromHex("610b00fa"),&partial)&&
        partial.value("coil1_us").toInt()==250&&!partial.contains("coil2_us"),"partial coil block");
    ok&=check(!decodeMeasurement(0x06,QByteArray::fromHex("610627"),&partial),"incomplete word never decoded");
    QVariantMap values;
    ok&=check(decodeMeasurement(0x00,QByteArray::fromHex("61000b7200000b7200000b72"),&values)
              && values.value("coolant_c").toDouble()==20 &&
                 values.value("oil_c").toDouble()==20 &&
                 values.value("intake_c").toDouble()==20,
              "coolant oil air 20C");
    ok&=check(decodeMeasurement(0x06,QByteArray::fromHex("610627100000000013880bb8"),&values)
              && values.value("map_kpa").toDouble()==100 &&
                 values.value("throttle_mv").toInt()==5000 &&
                 values.value("rpm").toInt()==3000 && values.value("_received").toMap().value("map_kpa").toUInt()==10000,"MAP TPS RPM");
    ok&=check(decodeMeasurement(0x0A,QByteArray::fromHex("6100271001f4"),&values)==false,
              "reject wrong response ID");
    ok&=check(decodeMeasurement(0x0A,QByteArray::fromHex("610a271001f4"),&values)
              && values.value("lambda_feedback_percent").toDouble()==100 &&
                 values.value("lambda_mv").toInt()==500,"lambda");
    ok&=check(decodeMeasurement(0x0B,QByteArray::fromHex("610b00fa0104"),&values)
              && values.value("coil1_us").toInt()==250 &&
                 values.value("coil2_us").toInt()==260,"coil times");
    ok&=check(decodeMeasurement(0x21,QByteArray::fromHex("6121ffff"),&values)
              && values.value("rpm_deviation_raw").toInt()==65535,
              "unknown sign preserves raw RPM deviation");
    // A shorter block refreshes MAP only, not the previously received TPS/RPM.
    auto stamps=values.value("_received_at").toMap();
    stamps.insert("rpm",12345);stamps.insert("throttle_mv",12345);
    values.insert("_received_at",stamps);
    ok&=check(decodeMeasurement(0x06,QByteArray::fromHex("61061388"),&values)&&
        values.value("map_kpa").toDouble()==50&&values.value("rpm").toInt()==3000&&
        values.value("_received_at").toMap().value("rpm").toLongLong()==12345&&
        values.value("_received_at").toMap().value("throttle_mv").toLongLong()==12345,
        "short MAP refresh does not refresh absent fields");
    ok&=check(!MemsStructuredSample::fieldAvailableForDisplay(values,"rpm",12345)&&
        !MemsStructuredSample::fieldFresh(values,"throttle_mv",12345)&&
        MemsStructuredSample::fieldAvailableForDisplay(values,"map_kpa",QDateTime::currentMSecsSinceEpoch()+20000),
        "short MAP packet invalidates omitted live fields without erasing last receipt");
    const auto oldRpmSequence=MemsStructuredSample::fieldReceiptSequence(values,"rpm");
    const auto oldMapSequence=MemsStructuredSample::fieldReceiptSequence(values,"map_kpa");
    ok&=check(oldRpmSequence>0&&oldMapSequence>oldRpmSequence,
        "short MAP packet cannot refresh the RPM receipt sequence");
    const auto sameMapTime=MemsStructuredSample::receivedAt(values,"map_kpa");
    ok&=check(decodeMeasurement(0x06,QByteArray::fromHex("61061388"),&values)&&
        MemsStructuredSample::newFieldReceipt(sameMapTime,sameMapTime,false,
            MemsStructuredSample::fieldReceiptSequence(values,"map_kpa"),oldMapSequence)&&
        MemsStructuredSample::fieldReceiptSequence(values,"rpm")==oldRpmSequence,
        "second identical MAP receipt retained without duplicating RPM");
    const auto unchangedSequence=values.value("_receipt_sequence");
    Mems2JProtocol::beginMeasurementAttempt(&values,0x06);
    ok&=check(!MemsStructuredSample::fieldAvailableForDisplay(values,"map_kpa",QDateTime::currentMSecsSinceEpoch())&&
        MemsStructuredSample::fieldAvailableForDisplay(values,"coolant_c",QDateTime::currentMSecsSinceEpoch()+20000)&&
        values.value("_receipt_sequence")==unchangedSequence,
        "failure invalidates only its source block, no fabricated packet");
    QStringList faults=decodeFaults(QByteArray::fromHex("5800123261011820"));
    ok&=check(faults.size()==2 && faults[0].contains("1232") &&
              faults[1].contains("0118"),"MEMS3 16-bit DTC codes and state");
    // The Overview's passive coil gauge follows the accepted block, not
    // an arbitrary three-second expiry during a slow polling rotation.
    {
        QVariantMap coil;
        ok&=check(decodeMeasurement(0x0B,QByteArray::fromHex("610b00fa0104"),&coil),"coil receipt");
        const auto stamp=MemsStructuredSample::receivedAt(coil,"coil1_us");
        ok&=check(MemsStructuredSample::fieldAvailableForDisplay(coil,"coil1_us",stamp+20000)&&
            !MemsStructuredSample::fieldFresh(coil,"coil1_us",stamp+20000),"passive coil available independently of diagnostic freshness");
        ok&=check(!decodeMeasurement(0x0B,QByteArray::fromHex("610b00"),&coil)&&
            !MemsStructuredSample::fieldAvailableForDisplay(coil,"coil1_us",stamp+20000)&&
            coil.value("coil1_us").toInt()==250,"missing coil word invalidates display but preserves prior receipt");
        ok&=check(decodeMeasurement(0x0B,QByteArray::fromHex("610b0000"),&coil)&&
            MemsStructuredSample::fieldAvailableForDisplay(coil,"coil1_us",stamp+20000)&&
            coil.value("coil1_us").toInt()==0,"received zero is available");
    }
    ok&=check(Mems2JProtocol::generateKey(0x1234)==0x8247,"shared seed/key vector");
    Mems2JProtocol::noteFaultReadSuccess(&values,QByteArray::fromHex("5800"),true);
    Mems2JProtocol::noteFaultReadFailure(&values);
    ok&=check(!values.value("_faults_current").toBool()&&!values.value("_faults_complete").toBool()
       &&values.value("faults_raw").toString()==QStringLiteral("58 00"),"failed DTC read retains previous bytes only");
    Mems2JProtocol::noteFaultReadSuccess(&values,QByteArray::fromHex("580012"),false);
    ok&=check(values.value("_faults_current").toBool()&&!values.value("_faults_complete").toBool(),"partial DTC read after failure");
    const auto faultAt=MemsStructuredSample::receivedAt(values,"faults_raw");
    ok&=check(MemsStructuredSample::currentFaultRead(values,faultAt+20000)&&
        !MemsStructuredSample::fieldFresh(values,"faults_raw",faultAt+20000),
        "partial DTC receipt remains usable across slow polling without becoming complete");
    auto failedFault=values;Mems2JProtocol::noteFaultReadFailure(&failedFault);
    ok&=check(!MemsStructuredSample::currentFaultRead(failedFault,faultAt+20000)&&
        failedFault.value("faults_raw")==values.value("faults_raw"),
        "failed later request still invalidates current status and keeps history");
    // The shared positive packet sequence also covers MEMS 3 DTC and sensor replies.
    const auto beforeRepeatedFault=values;
    Mems2JProtocol::noteFaultReadSuccess(&values,QByteArray::fromHex("580012"),false);
    values.insert("_received_at",beforeRepeatedFault.value("_received_at"));
    ok&=check(MemsStructuredSample::hasNewEvidence(values,beforeRepeatedFault),
        "repeated identical DTC reply with identical timestamp is retained");
    const auto beforeUnknown=values;
    decodeMeasurement(0xFE,QByteArray::fromHex("61fe"),&values);
    ok&=check(MemsStructuredSample::hasNewEvidence(values,beforeUnknown),
        "positive unknown block is transport evidence without a decoded measurement");
    QVariantMap refused;
    Mems2JProtocol::PollCoverage coverage;
    const bool captured=Mems2JProtocol::retainReadRefusal(&refused,QByteArray::fromHex("18000000"),QByteArray::fromHex("7f1831"));
    coverage.observe(false,captured);
    ok&=check(coverage.responded&&MemsStructuredSample::latestEvidenceReceived(refused)==0&&
        MemsStructuredSample::latestJournalEvidence(refused)>0&&!refused.contains("faults_raw"),
        "MEMS3 refusal proves transport but not DTC content");
    if(ok)qInfo()<<"PASS MEMS 3 XOR, K-Line responses, measurements and DTC catalog";
    return ok?0:1;
}
