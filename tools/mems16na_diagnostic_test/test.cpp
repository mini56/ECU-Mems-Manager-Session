#include "diagnosticpanel.h"
#include "diagnosticreportfile.h"
#include <QTemporaryDir>
#include <QFile>
#include "memsinterface.h"
#include "summarytab.h"
#include "ecuidentification.h"
#include "mems_partial_values.h"
#include "mems16na_presentation.h"
#include "expert/IaMemsNaContext.h"
#include <QPushButton>
#include "i18n.h"
#include <QApplication>
#include <QDateTime>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QLabel>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QStyleOptionGroupBox>
#include <iostream>
using namespace Mems16Na;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
static void tx(SessionEvidence &s,unsigned c,const std::vector<std::uint8_t> &b) {
    s.tx({static_cast<std::uint8_t>(c)});s.rx(b);s.finish();
}
static SessionEvidence evidence(const char *name,std::uint8_t p0,std::uint8_t p1,std::uint8_t p2,
                               unsigned f1,unsigned f2,bool ready=true,std::uint8_t suffix=2) {
    SessionEvidence s;
    tx(s,0xd0,{0xd0,p0,p1,p2,suffix});
    std::vector<std::uint8_t> reply{0xd1};
    for(int i=0;i<8;++i)reply.push_back(name[i]);
    reply.insert(reply.end(),{p0,p1,p2,suffix});tx(s,0xd1,reply);
    if(!ready)return s;
    std::vector<std::uint8_t> a(29,0),b(33,0);
    a[0]=0x80;a[1]=28;a[5]=255;a[7]=255;a[14]=0;a[15]=f1;a[17]=32;
    b[0]=0x7d;b[1]=32;b[6]=f2;b[10]=1;b[12]=129;b[15]=255;b[17]=255;b[18]=255;b[21]=0x7f;b[22]=0xff;b[23]=255;
    a[16]=8;b[20]=126;b[7]=168;b[11]=4;b[13]=103;
    tx(s,0x80,a);tx(s,0x7d,b);
    return s;
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    CHECK(I18n::load(QStringLiteral("fr")));
    // Real file I/O, UTF-8/CRLF, collision handling and failure preservation.
    {
        QTemporaryDir directory;CHECK(directory.isValid());
        const QString content=QStringLiteral("Diagnostic — électricité\nDeuxième ligne");
        QString first,second,error;
        CHECK(DiagnosticReportFile::save(directory.path(),QStringLiteral("rapport.txt"),content,&first,&error));
        CHECK(DiagnosticReportFile::save(directory.path(),QStringLiteral("rapport.txt"),content+QStringLiteral(" 2"),&second,&error));
        CHECK(first!=second&&QFileInfo(first).fileName()==QStringLiteral("rapport.txt")&&
              QFileInfo(second).fileName()==QStringLiteral("rapport_1.txt"));
        QFile original(first);CHECK(original.open(QIODevice::ReadOnly));
        CHECK(original.readAll()==QStringLiteral("Diagnostic — électricité\r\nDeuxième ligne").toUtf8());
        CHECK(!DiagnosticReportFile::save(directory.path(),QStringLiteral("../ailleurs.txt"),content,nullptr,&error));
        CHECK(!DiagnosticReportFile::save(directory.filePath(QStringLiteral("absent")),QStringLiteral("rapport.txt"),content,nullptr,&error));
    }
    // Same D1 repetition acceptance in the Qt identification adapter.
    const QByteArray idRecord=QByteArray::fromHex("D14142434445464798000202");
    const bool stress=qgetenv("MEMS_D1_POST_BUILD_STRESS")==QByteArray("1");
    for(int count:{1,2,3,4,6,32,1024}){
        if(count==1024&&!stress)continue;
        const QByteArray records=idRecord.repeated(count);
        const QString expected=QString::fromLatin1(idRecord.constData(),8);
        CHECK(EcuIdentification::extendedIdentifierFromReply(records)==expected);
        CHECK(EcuIdentification::extendedIdentifierFromReply(QByteArray(1,char(0xD1))+records)==expected);
        QByteArray truncated=records;truncated.chop(1);
        CHECK(EcuIdentification::extendedIdentifierFromReply(truncated).isEmpty());
        if(count>1){
            QByteArray conflicting=records;conflicting[conflicting.size()-1]=char(3);
            CHECK(EcuIdentification::extendedIdentifierFromReply(conflicting).isEmpty());
        }
    }
    // Exercise the real worker without opening a serial port or commanding an ECU.
    MEMSInterface worker(QStringLiteral(""),nullptr);
    CHECK(!worker.isConnected());
    CHECK(worker.ecuFamily()==MemsEcuFamily::Unknown);
    CHECK(worker.diagnosticMode()==MemsDiagnosticMode::Unknown);
    CHECK(worker.request2JRomChecksum(true)==0);
    CHECK(worker.request2JIdleCorrection(850,false,true)==0);
    CHECK(worker.request2JIdleWorkshop(false,true,13)==0);
    CHECK(worker.request2JMaintenanceActuator(0xc1,1,0,true)==0);
    DiagnosticPanel panel;
    panel.setTestBookWorker(&worker);
    auto *table=panel.findChild<QTableWidget*>();
    auto *report=panel.findChild<QPlainTextEdit*>();
    CHECK(table&&report);
    mems_data d{};d.battery_voltage=138;d.coolant_temp=100;d.engine_rpm=900;
    d.map_kpa=40;d.short_term_fuel_trim=100;d.coil_time=1250;d.dtc2=0x40;
    auto na=evidence("AANMP002",0x98,0,2,0,0x40);
    CHECK(na.ready());
    // The existing ordinary idle-switch interpretation must survive short
    // packets, without interpreting a masked state for an unknown profile.
    for(const bool documented:{false,true}){
        auto switchEvidence=documented?na:SessionEvidence{};
        std::vector<std::uint8_t> switchFrame(11,0),otherFrame(1,1);
        switchFrame[0]=11;
        for(unsigned raw=0;raw<=255;++raw){
            switchFrame[10]=static_cast<std::uint8_t>(raw);
            CHECK(switchEvidence.observeRawPair(switchFrame.data(),switchFrame.size(),otherFrame.data(),otherFrame.size(),12345));
            const auto v=MemsPartial::values(switchEvidence);
            const bool known=raw<=1||(documented&&(raw&(raw-1u))==0);
            CHECK(v.contains(QStringLiteral("idle_switch_raw")));
            CHECK(v.value(QStringLiteral("idle_switch_raw")).toUInt()==raw);
            CHECK(v.contains(QStringLiteral("throttle_closed"))==known);
            if(known){
                CHECK(v.value(QStringLiteral("throttle_closed")).toInt()==int(raw==0));
                CHECK(v.value(QStringLiteral("_received_at")).toMap().value(QStringLiteral("throttle_closed")).toLongLong()==12345);
            }
        }
        switchFrame.resize(10);switchFrame[0]=10;
        CHECK(switchEvidence.observeRawPair(switchFrame.data(),switchFrame.size(),otherFrame.data(),otherFrame.size(),12346));
        const auto missingSwitch=MemsPartial::values(switchEvidence);
        CHECK(!missingSwitch.contains(QStringLiteral("idle_switch_raw")));
        CHECK(!missingSwitch.contains(QStringLiteral("throttle_closed")));
    }
    // The presence of an independently decoded fault byte, not the
    // total length of the pair, determines its documented lamp state.
    {
        auto shortNa=na;
        std::vector<std::uint8_t> a(15,0),b(6,0);
        a[0]=15;b[0]=6;a[14]=0x14;b[5]=0x14;
        CHECK(shortNa.observeRawPair(a.data(),a.size(),b.data(),b.size(),12349));
        CHECK(shortNa.partialPair());
        CHECK(MemsPartial::documentedFaultLamp(shortNa,1,0x04)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::documentedFaultLamp(shortNa,1,0x10)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::documentedFaultLamp(shortNa,1,0x20)==MemsPartial::Lamp::Off);
        CHECK(MemsPartial::documentedFaultLamp(shortNa,2,0x04)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::synchronizationFaultLamp(shortNa)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::documentedFaultLamp(shortNa,2,0x40)==MemsPartial::Lamp::Unknown);
        CHECK(MemsPartial::systemLamp(shortNa)==MemsPartial::Lamp::On);
        auto unknown=SessionEvidence{};
        CHECK(unknown.observeRawPair(a.data(),a.size(),b.data(),b.size(),12349));
        CHECK(MemsPartial::documentedFaultLamp(unknown,1,0x04)==MemsPartial::Lamp::Unknown);
        CHECK(MemsPartial::documentedFaultLamp(unknown,1,0x20)==MemsPartial::Lamp::Off);
        a[14]=0;b[5]=0;
        b.resize(23,0);b[0]=23;
        CHECK(unknown.observeRawPair(a.data(),a.size(),b.data(),b.size(),12350));
        CHECK(MemsPartial::systemLamp(unknown)==MemsPartial::Lamp::Off);
        CHECK(MemsPartial::values(unknown).value(QStringLiteral("_faults_complete")).toBool());
        a[13]=1;
        CHECK(unknown.observeRawPair(a.data(),a.size(),b.data(),b.size(),12350));
        CHECK(MemsPartial::systemLamp(unknown)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::values(unknown).value(QStringLiteral("_faults_complete")).toBool());
        CHECK(!MemsPartial::values(unknown).value(QStringLiteral("_confirmed_faults")).toStringList().isEmpty());
        a[13]=0x80;
        CHECK(unknown.observeRawPair(a.data(),a.size(),b.data(),b.size(),12350));
        CHECK(MemsPartial::systemLamp(unknown)==MemsPartial::Lamp::Unknown);
        CHECK(!MemsPartial::values(unknown).value(QStringLiteral("_faults_complete")).toBool());
        a[13]=0;
        b.resize(5);b[0]=5;
        CHECK(unknown.observeRawPair(a.data(),a.size(),b.data(),b.size(),12351));
        CHECK(MemsPartial::systemLamp(unknown)==MemsPartial::Lamp::Unknown);
        CHECK(!MemsPartial::values(unknown).value(QStringLiteral("_faults_complete")).toBool());
        CHECK(MemsPartial::documentedFaultLamp(unknown,2,0x04)==MemsPartial::Lamp::Unknown);
        auto known19=evidence("KBHBG009",0xc2,0,1,0,0,false);
        a[13]=4;
        CHECK(!known19.observeRawPair(a.data(),a.size(),nullptr,0,12352));
        CHECK(MemsPartial::documentedFaultLamp(known19,0,4)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::systemLamp(known19)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::faultGroup(known19,0).confirmed==4);
        const auto pressure=MemsPartial::values(known19);
        CHECK(pressure.value(QStringLiteral("_confirmed_faults")).toStringList().join(QLatin1Char(' ')).contains(I18n::text(29253)));
        CHECK(dtcText(nullptr,Group::Dtc0,known19.dtc(Group::Dtc0),known19.firmwareName().c_str()).contains(I18n::text(29253)));
        CHECK(!unknown.observeRawPair(a.data(),a.size(),nullptr,0,12352));
        CHECK(MemsPartial::documentedFaultLamp(unknown,0,4)==MemsPartial::Lamp::Unknown);
        CHECK(MemsPartial::faultGroup(unknown,0).confirmed==0);
        a[13]=0;
        b.resize(15,0);b[0]=15;b[14]=1;
        CHECK(known19.observeRawPair(a.data(),a.size(),b.data(),b.size(),12352));
        CHECK(MemsPartial::synchronizationFaultLamp(known19)==MemsPartial::Lamp::On);
        b[14]=0;
        CHECK(known19.observeRawPair(a.data(),a.size(),b.data(),b.size(),12353));
        CHECK(MemsPartial::synchronizationFaultLamp(known19)==MemsPartial::Lamp::Off);
        b[5]=255;
        CHECK(known19.observeRawPair(a.data(),a.size(),b.data(),b.size(),12354));
        CHECK(MemsPartial::documentedFaultLamp(known19,2,0x04)==MemsPartial::Lamp::Unknown);
        CHECK(MemsPartial::synchronizationFaultLamp(known19)==MemsPartial::Lamp::Unknown);
    }
    panel.updateData(&d,&na);
    QString t=report->toPlainText();
    CHECK(t.contains(QStringLiteral("AANMP002")));
    CHECK(t.contains(I18n::text(29019))&&t.contains(I18n::text(29003)));
    CHECK(!t.contains(I18n::text(6884).section('%',0,0)));
    CHECK(t.contains(QStringLiteral("-1 RPM"))&&t.contains(QStringLiteral("8 µs")));
    CHECK(table->item(3,2)->text()==I18n::text(6841));
    CHECK(panel.naDiagnosticReport().contains(I18n::text(29019)));
    auto observed=na;
    observed.observeCoolantFault(true,1000);
    panel.updateData(&d,&observed);
    CHECK(report->toPlainText().contains(I18n::text(2972904)));
    CHECK(!report->toPlainText().contains(I18n::text(2972901)));
    observed.observeCoolantFault(false,2000);
    observed.observeCoolantFault(true,3000);
    panel.updateData(&d,&observed);
    CHECK(report->toPlainText().contains(I18n::text(2972901)));
    CHECK(!table->findItems(I18n::text(2972901),Qt::MatchExactly).isEmpty());
    panel.endNaSession();
    panel.updateData(&d,&na);
    CHECK(!report->toPlainText().contains(I18n::text(2972901)));
    const auto ai=IaMemsNa::observation(na,d,1000);
    CHECK(ai.values.value(QStringLiteral("injection_time_us"))==8);
    CHECK(ai.values.value(QStringLiteral("short_term_trim_pct"))==3);
    CHECK(ai.values.value(QStringLiteral("idle_error_rpm"))==-1);
    CHECK(ai.values.value(QStringLiteral("idle_signed_rpm"))==-50);
    CHECK(ai.values.value(QStringLiteral("na_dtc2_fault"))==0);
    CHECK(ai.values.value(QStringLiteral("na_dtc2_state"))==64);
    CHECK(!ai.values.contains(QStringLiteral("long_term_trim_pct")));
    CHECK(!ai.values.contains(QStringLiteral("idle_error_hot_corrected")));
    CHECK(!ai.values.contains(QStringLiteral("ambient_c")));
    CHECK(!ai.values.contains(QStringLiteral("fuel_c")));
    // The shared history catalogue includes every received supplementary
    // field, not just the former eight metrics.
    ExpertObservation historical;
    historical.values.insert(QStringLiteral("learn_voltage_v"),14.3);
    historical.values.insert(QStringLiteral("throttle_angle_deg"),0.0);
    historical.values.insert(QStringLiteral("tps_ref4_tps"),31.75);
    historical.values.insert(QStringLiteral("fuel_c_raw"),255);
    historical.values.insert(QStringLiteral("lambda_mv"),800);
    ExpertObservation later=historical;
    later.values.insert(QStringLiteral("learn_voltage_v"),14.4);
    later.values.remove(QStringLiteral("tps_ref4_tps"));
    later.values.insert(QStringLiteral("tps_ref4_tps_raw"),8192);
    const QList<ExpertObservation> series{historical,later};
    const auto all=IaMemsNa::supplementaryHistory(series).join(QLatin1Char('\n'));
    CHECK(all.contains(I18n::text(29026)+QStringLiteral(" : min 14.30 / max 14.40")));
    CHECK(all.contains(I18n::text(6627)+QStringLiteral(" : min 0.00")));
    CHECK(all.contains(I18n::text(29032).arg(4)+QStringLiteral(" : min 31.75")));
    CHECK(all.contains(I18n::text(29063).arg(I18n::text(29032).arg(4))+QStringLiteral(" : min 8192")));
    CHECK(all.contains(I18n::text(29063).arg(I18n::text(29047))+QStringLiteral(" : min 255")));
    CHECK(!all.contains(I18n::text(29046)));
    CHECK(!IaMemsNa::supplementaryHistory(series,true).join(QLatin1Char('\n')).contains(I18n::text(29057)));
    CHECK(IaMemsNa::historyRequested(QStringLiteral("historique lambda MEMS 1.9")));
    ExpertObservation extraHistory;
    extraHistory.values.insert(QStringLiteral("rpm"),900);
    extraHistory.values.insert(QStringLiteral("short_term_trim_pct"),0);
    extraHistory.values.insert(QStringLiteral("short_term_trim_raw"),100);
    extraHistory.values.insert(QStringLiteral("na_dtc2_raw"),64);
    extraHistory.values.insert(QStringLiteral("na_dtc2_availability"),1);
    extraHistory.values.insert(QStringLiteral("lambda_mv_raw"),160);
    extraHistory.values.insert(QStringLiteral("lambda_mv"),800);
    extraHistory.values.insert(QStringLiteral("intake_air_c"),20);
    const auto fullHistory=IaMemsNa::supplementaryHistory({extraHistory}).join(QLatin1Char('\n'));
    CHECK(fullHistory.contains(QStringLiteral("rpm : min 900")));
    CHECK(fullHistory.contains(QStringLiteral("short_term_trim_pct : min 0")));
    CHECK(fullHistory.contains(QStringLiteral("short_term_trim_raw : min 100")));
    CHECK(fullHistory.contains(QStringLiteral("na_dtc2_raw : min 64")));
    CHECK(!fullHistory.contains(QStringLiteral("na_dtc2_availability")));
    CHECK(fullHistory.contains(QStringLiteral("intake_air_c : min 20")));
    CHECK(fullHistory.contains(I18n::text(29057)+QStringLiteral(" : min 800.00")));
    CHECK(fullHistory.contains(I18n::text(29063).arg(I18n::text(29057))+QStringLiteral(" : min 160")));
    const auto ordinaryHistory=IaMemsNa::supplementaryHistory({extraHistory},true).join(QLatin1Char('\n'));
    CHECK(!ordinaryHistory.contains(QStringLiteral("rpm : min 900")));
    CHECK(ordinaryHistory.contains(I18n::text(29063).arg(I18n::text(29057))+QStringLiteral(" : min 160")));
    // Unlisted received numeric values must not disappear behind the label
    // catalogue, and raw series must retain their own statistics.
    CHECK(IaMemsNa::structuredExtraField(QStringLiteral("short_term_trim_pct"),QVariant(0.0),100));
    CHECK(IaMemsNa::structuredExtraField(QStringLiteral("pn_active"),QVariant(0),100));
    CHECK(IaMemsNa::structuredExtraField(QStringLiteral("lambda_fault_active"),QVariant(1),100));
    CHECK(!IaMemsNa::structuredExtraField(QStringLiteral("pn_active"),QVariant(0),0));
    CHECK(!IaMemsNa::structuredExtraField(QStringLiteral("_received_at"),QVariant(1),100));
    CHECK(!IaMemsNa::structuredExtraField(QStringLiteral("_measurement_packets"),QVariant(1),100));
    CHECK(IaMemsNa::structuredExtraField(QStringLiteral("frame80_raw"),QVariant(QStringLiteral("80 FF")),100));
    CHECK(!IaMemsNa::structuredExtraField(QStringLiteral("numeric"),QVariant(std::numeric_limits<double>::quiet_NaN()),100));
    CHECK(IaMemsNa::structuredHistorySuffix(series,QStringLiteral("tps_ref4_tps_raw"),0)==QStringLiteral(" | min 8192 / max 8192 (n=1)"));
    CHECK(IaMemsNa::structuredHistorySuffix(series,QStringLiteral("tps_ref4_tps"),2)==QStringLiteral(" | min 31.75 / max 31.75 (n=1)"));
    CHECK(IaMemsNa::structuredHistorySuffix(series,QStringLiteral("missing"),0).isEmpty());
    // Valid extended frame of a known identity: preserve raw values and
    // independent channels without claiming the exact NA layout is verified.
    auto extendedShape=na;
    auto frameA=na.extended80(),frameB=na.extended7d();
    frameA.push_back(0);frameA[0]=static_cast<std::uint8_t>(frameA.size());
    frameB.push_back(0);frameB[0]=static_cast<std::uint8_t>(frameB.size());
    CHECK(extendedShape.observeRawPair(frameA.data(),frameA.size(),frameB.data(),frameB.size()));
    CHECK(extendedShape.rawPairValid()&&extendedShape.ready()&&extendedShape.qualifiedPair());
    const auto extendedAi=IaMemsNa::observation(extendedShape,d,1001);
    CHECK(extendedAi.values.contains(QStringLiteral("rpm")));
    CHECK(extendedAi.values.contains(QStringLiteral("idle_error_rpm_raw")));
    CHECK(extendedAi.values.contains(QStringLiteral("idle_error_rpm")));
    CHECK(extendedAi.values.value(QStringLiteral("idle_error_rpm"))==int(extendedShape.measurements().idleError.raw)-32768);
    CHECK(extendedAi.values.contains(QStringLiteral("na_dtc2_raw")));
    CHECK(numeric(extendedShape.measurements().idleError,0,QStringLiteral(" RPM"))==
        QString::number(int(extendedShape.measurements().idleError.raw)-32768)+QStringLiteral(" RPM"));
    CHECK(numeric(unverified(0),0)==I18n::text(29063).arg(0));
    CHECK(!numeric(unverified(0),0).isEmpty());
    CHECK(numeric(missing(),0)==I18n::text(29048));
    extendedShape.discardPair();
    CHECK(!extendedShape.rawPairValid());
    const auto dllOnly=IaMemsNa::observation(extendedShape,d,1002);
    CHECK(dllOnly.values.value(QStringLiteral("rpm"))==d.engine_rpm);
    CHECK(dllOnly.values.value(QStringLiteral("na_dtc2_raw"))==d.dtc2);
    CHECK(dllOnly.values.contains(QStringLiteral("idle_error_rpm_raw")));
    CHECK(dllOnly.values.contains(QStringLiteral("idle_error_rpm")));
    CHECK(dllOnly.values.value(QStringLiteral("idle_error_rpm"))==int(unsigned(d.idle_error2)*256u+d.uk10)-32768);
    CHECK(dllOnly.values.contains(QStringLiteral("na_dtc2_fault")));
    CHECK(dllOnly.values.value(QStringLiteral("na_dtc2_fault"))==0);
    CHECK(dllOnly.values.value(QStringLiteral("na_dtc2_state"))==64);
    CHECK(dllOnly.values.value(QStringLiteral("lambda_mv"))==d.lambda_voltage*5);
    CHECK(dllOnly.values.value(QStringLiteral("idle_signed_rpm"))==(int(d.idle_speed_offset)-128)*25);
    CHECK(IaMemsNa::measurementDetails(extendedShape,&d).contains(QString::number(d.lambda_voltage*5)+QStringLiteral(" mV")));
    const auto unknownDll=IaMemsNa::observation(Mems16Na::SessionEvidence{},d,1002);
    CHECK(unknownDll.values.value(QStringLiteral("na_dtc2_raw"))==64);
    CHECK(!unknownDll.values.contains(QStringLiteral("na_dtc2_fault")));
    ExpertObservation ordinary;ordinary.timestampMs=1002;
    ordinary.values.insert(QStringLiteral("lambda_mv"),123.0);
    IaMemsNa::appendOrdinaryReceivedEvidence(ordinary,SessionEvidence{},d);
    CHECK(ordinary.values.value(QStringLiteral("lambda_mv"))==123.0);
    CHECK(ordinary.values.contains(QStringLiteral("idle_signed_rpm")));
    CHECK(ordinary.values.value(QStringLiteral("na_dtc2_raw"))==64);
    CHECK(!ordinary.values.contains(QStringLiteral("na_dtc2_fault")));
    CHECK(!ordinary.values.contains(QStringLiteral("coolant_c")));
    CHECK(!ordinary.values.contains(QStringLiteral("injection_time_us")));
    // All additional fields the shared decoder actually qualifies must
    // survive the adapter, not just its former hand-maintained key list.
    for(const auto &sample:{SessionEvidence{},na}){
        ExpertObservation forwarded;forwarded.timestampMs=1002;
        forwarded.values.insert(QStringLiteral("lambda_mv"),123.0);
        const auto expected=IaMemsNa::additionalObservation(sample,d,1002);
        IaMemsNa::appendOrdinaryReceivedEvidence(forwarded,sample,d);
        for(auto it=expected.values.constBegin();it!=expected.values.constEnd();++it){
            CHECK(forwarded.values.contains(it.key()));
            CHECK(forwarded.values.value(it.key())==(it.key()==QStringLiteral("lambda_mv")?123.0:it.value()));
        }
        CHECK(!forwarded.values.contains(QStringLiteral("coolant_c")));
    }
    ExpertObservation extraQualified;extraQualified.timestampMs=1002;
    IaMemsNa::appendOrdinaryReceivedEvidence(extraQualified,na,d);
    CHECK(extraQualified.values.contains(QStringLiteral("throttle_voltage_v")));
    CHECK(extraQualified.values.contains(QStringLiteral("idle_amplitude_rpm")));
    CHECK(extraQualified.values.contains(QStringLiteral("idle_base_steps")));
    CHECK(extraQualified.values.contains(QStringLiteral("throttle_angle_deg")));
    // Short valid frames must carry the same qualified supplementary fields
    // into the IA, without using a padded structure or extending CSV columns.
    auto shortEvidence=na;
    auto shortA=na.extended80(),shortB=na.extended7d();
    shortA.resize(18);shortA[0]=18;shortB.resize(12);shortB[0]=12;
    CHECK(shortEvidence.observeRawPair(shortA.data(),shortA.size(),shortB.data(),shortB.size(),12345));
    const auto partialBase=MemsPartial::values(shortEvidence);
    const auto enriched=IaMemsNa::partialObservationValues(partialBase,shortEvidence);
    CHECK(enriched.value(QStringLiteral("injection_time_us")).toInt()==8);
    CHECK(enriched.contains(QStringLiteral("idle_hot_steps"))&&enriched.contains(QStringLiteral("learn_voltage_v")));
    CHECK(!enriched.contains(QStringLiteral("short_term_trim_raw"))&&!enriched.contains(QStringLiteral("idle_error_rpm")));
    CHECK(enriched.value(QStringLiteral("_received_at")).toMap().value(QStringLiteral("injection_time_us")).toLongLong()==12345);
    // The ordinary partial reader now carries the qualified physical value
    // itself; IA enrichment must preserve its value, raw octet and timestamp.
    CHECK(partialBase.contains(QStringLiteral("injection_time_us")));
    CHECK(partialBase.value(QStringLiteral("injection_time_us")).toInt()==8);
    CHECK(partialBase.value(QStringLiteral("_received")).toMap().value(QStringLiteral("injection_time_us")).toUInt()==129);
    CHECK(partialBase.value(QStringLiteral("_received_at")).toMap().value(QStringLiteral("injection_time_us")).toLongLong()==12345);
    CHECK(enriched.value(QStringLiteral("injection_time_us_raw")).toUInt()==129);
    SessionEvidence unlisted;
    CHECK(unlisted.observeRawPair(shortA.data(),shortA.size(),shortB.data(),shortB.size(),12345));
    const auto rawExtra=IaMemsNa::partialObservationValues(MemsPartial::values(unlisted),unlisted);
    CHECK(rawExtra.value(QStringLiteral("injection_time_us_raw")).toInt()==129);
    CHECK(!rawExtra.contains(QStringLiteral("injection_time_us")));
    // A negotiated 1.9 transport is sufficient even with no firmware identity.
    SessionEvidence transport19;
    transport19.setOrdinary19Transport(true);
    CHECK(transport19.observeRawPair(shortA.data(),shortA.size(),shortB.data(),shortB.size(),12346));
    const auto transportBase=MemsPartial::values(transport19);
    CHECK(transportBase.contains(QStringLiteral("injection_time_us")));
    CHECK(transportBase.value(QStringLiteral("injection_time_us")).toInt()==8);
    const auto transportExtra=IaMemsNa::partialObservationValues(transportBase,transport19);
    CHECK(transportExtra.value(QStringLiteral("injection_time_us")).toInt()==8);
    CHECK(transportExtra.value(QStringLiteral("injection_time_us_raw")).toUInt()==129);
    CHECK(transportExtra.value(QStringLiteral("_received_at")).toMap().value(QStringLiteral("injection_time_us")).toLongLong()==12346);
    // Removing the actual 7D/0B byte must remove both raw and physical readings.
    auto missingInjection=shortB;missingInjection.resize(11);missingInjection[0]=11;
    CHECK(transport19.observeRawPair(shortA.data(),shortA.size(),missingInjection.data(),missingInjection.size(),12347));
    const auto missingBase=MemsPartial::values(transport19);
    const auto missingExtra=IaMemsNa::partialObservationValues(missingBase,transport19);
    CHECK(!missingBase.contains(QStringLiteral("injection_time_us")));
    CHECK(!missingExtra.contains(QStringLiteral("injection_time_us")));
    CHECK(!missingExtra.contains(QStringLiteral("injection_time_us_raw")));
    // Unidentified ECUs: every common measurement remains decodable
    // independently of the other frame and of the firmware catalogue.
    for(bool kline:{false,true}){
        SessionEvidence generic;
        generic.setOrdinary19Transport(kline);
        std::vector<std::uint8_t> a(26,0),b(14,0);
        a[0]=26;a[9]=128;a[10]=0;a[13]=1;a[14]=0x20;
        a[19]=0;a[20]=37;a[25]=16;
        b[0]=14;b[1]=1;b[4]=147;b[7]=19;b[8]=42;b[13]=0;
        CHECK(generic.observeRawPair(a.data(),a.size(),b.data(),b.size(),12348));
        const auto m=ordinaryCommonMeasurements(generic);
        CHECK(m.airFuelRatio.availability==Availability::Available&&qAbs(m.airFuelRatio.calculated-14.7)<1e-9);
        CHECK(m.lambdaDuty.calculated==42&&m.canisterDuty.availability==Availability::Available&&m.canisterDuty.calculated==0);
        CHECK(m.lambdaFrequency.availability==Availability::Unverified&&m.lambdaFrequency.raw==19);
        CHECK(m.idleDeviation.calculated==37&&m.crankSignal.calculated==1&&m.idleContact.calculated==1);
        CHECK(MemsPartial::commonFaultLamp(generic,0,1)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::commonFaultLamp(generic,0,2)==MemsPartial::Lamp::Off);
        CHECK(MemsPartial::commonFaultLamp(generic,1,0x20)==MemsPartial::Lamp::On);
        CHECK(MemsPartial::commonFaultLamp(generic,1,4)==MemsPartial::Lamp::Unknown);
        const auto receipt=MemsPartial::values(generic);
        const auto supplemental=receipt.value("_ordinary_received_fields").toMap();
        CHECK(supplemental.value("air_fuel_ratio").toMap().value("value").toDouble()==m.airFuelRatio.calculated);
        CHECK(supplemental.value("lambda_duty_percent").toMap().value("received_at").toLongLong()==12348);
        CHECK(supplemental.value("throttle_voltage_v").toMap().value("value").toDouble()==2.56);
        CHECK(!supplemental.value("lambda_frequency").toMap().contains("value"));
        const auto expert=IaMemsNa::partialObservationValues(receipt,generic);
        CHECK(expert.value("idle_deviation_rpm").toInt()==37&&expert.value("canister_duty_percent").toInt()==0);
        CHECK(!expert.contains("lambda_frequency")&&expert.value("lambda_frequency_raw").toInt()==19);
        QString unit;
        CHECK(IaMemsNa::receivedFieldLabel(QStringLiteral("air_fuel_ratio"),&unit)==I18n::text(6629)&&unit==QStringLiteral("AFR"));
        unit.clear();
        CHECK(IaMemsNa::receivedFieldLabel(QStringLiteral("lambda_duty_percent"),&unit)==I18n::text(6633)&&unit==QStringLiteral("%"));
        unit.clear();
        CHECK(IaMemsNa::receivedFieldLabel(QStringLiteral("lambda_frequency_raw"),&unit)==I18n::text(29063).arg(I18n::text(6632))&&unit.isEmpty());
        b[8]=255;b.resize(9);b[0]=9;
        a.resize(13);a[0]=13;
        CHECK(generic.observeRawPair(a.data(),a.size(),b.data(),b.size(),12349));
        const auto shortened=ordinaryCommonMeasurements(generic,&d);
        CHECK(shortened.airFuelRatio.availability==Availability::Available);
        CHECK(shortened.lambdaDuty.availability==Availability::Unverified&&shortened.lambdaDuty.raw==255);
        CHECK(shortened.canisterDuty.availability==Availability::Missing&&shortened.idleDeviation.availability==Availability::Missing);
        CHECK(MemsPartial::commonFaultLamp(generic,0,1)==MemsPartial::Lamp::Unknown);
    }
    auto commonData=d;commonData.dtc0=3;commonData.dtc1=0xA6;
    ExpertObservation commonObs;commonObs.timestampMs=1003;
    IaMemsNa::appendOrdinaryReceivedEvidence(commonObs,SessionEvidence{},commonData);
    CHECK(commonObs.values.value(QStringLiteral("na_dtc0_fault"))==3);
    CHECK(commonObs.values.value(QStringLiteral("na_dtc1_fault"))==0xA2);
    CHECK(commonObs.values.value(QStringLiteral("na_dtc1_unknown"))==4);
    auto identified19=evidence("KBHBG009",0x90,0,9,0,0,false);
    commonData.dtc2=4;commonData.dtc3=5;commonData.dtc5=6;
    commonData.long_term_fuel_trim=129;commonData.idle_error2=0x7f;commonData.uk10=0xff;
    ExpertObservation ordinary19;ordinary19.timestampMs=1004;
    IaMemsNa::appendOrdinaryReceivedEvidence(ordinary19,identified19,commonData);
    CHECK(ordinary19.values.value(QStringLiteral("na_dtc2_fault"))==4);
    CHECK(ordinary19.values.value(QStringLiteral("na_dtc3_fault"))==1);
    CHECK(ordinary19.values.value(QStringLiteral("na_dtc3_state"))==4);
    CHECK(ordinary19.values.value(QStringLiteral("na_dtc5_fault"))==6);
    CHECK(ordinary19.values.contains(QStringLiteral("injection_time_us")));
    CHECK(ordinary19.values.value(QStringLiteral("injection_time_us"))==8);
    CHECK(ordinary19.values.value(QStringLiteral("idle_error_rpm"))==-1);
    CHECK(IaMemsNa::dtcAnswer(4,na,false).contains(I18n::text(29001)));
    CHECK(IaMemsNa::dtcAnswer(2,na,false).contains(I18n::text(29019)));
    CHECK(IaMemsNa::requestedDtc(QStringLiteral("DTC 4"))==4);
    CHECK(IaMemsNa::requestedDtc(QStringLiteral("7D/10"))==6);
    CHECK(IaMemsNa::otherRoute(QStringLiteral("dépose du papillon")));
    // A partial ordinary transport supplies the same received values even
    // when the question explicitly mentions its generation.
    // Both existing physical fields and related raw fields must reach a
    // focused structured answer, regardless of which ECU supplied them.
    using IaResponseLogic::Intent;
    using IaResponseLogic::structuredFieldSelected;
    CHECK(structuredFieldSelected(Intent::Lambda,QStringLiteral("lambda_mv")));
    CHECK(structuredFieldSelected(Intent::Lambda,QStringLiteral("closed_loop")));
    CHECK(structuredFieldSelected(Intent::Lambda,QStringLiteral("lambda_status_raw")));
    CHECK(structuredFieldSelected(Intent::Lambda,QStringLiteral("loop_status_raw")));
    CHECK(structuredFieldSelected(Intent::Lambda,QStringLiteral("lambda_o2_raw")));
    CHECK(!structuredFieldSelected(Intent::Lambda,QStringLiteral("rpm")));
    CHECK(structuredFieldSelected(Intent::Coolant,QStringLiteral("coolant_c")));
    CHECK(structuredFieldSelected(Intent::Coolant,QStringLiteral("coolant_raw")));
    CHECK(!structuredFieldSelected(Intent::Coolant,QStringLiteral("intake_raw")));
    CHECK(structuredFieldSelected(Intent::Throttle,QStringLiteral("throttle_pot_raw")));
    CHECK(structuredFieldSelected(Intent::Throttle,QStringLiteral("idle_switch_raw")));
    CHECK(structuredFieldSelected(Intent::Idle,QStringLiteral("hot_idle_raw")));
    CHECK(structuredFieldSelected(Intent::Idle,QStringLiteral("idle_correction_raw")));
    CHECK(!structuredFieldSelected(Intent::Idle,QStringLiteral("lambda_status_raw")));
    CHECK(structuredFieldSelected(Intent::None,QStringLiteral("dtc2_raw")));
    CHECK(structuredFieldSelected(Intent::EngineState,QStringLiteral("frame80_raw")));
    CHECK(structuredFieldSelected(Intent::Lambda,QStringLiteral("rpm"),true));
    CHECK(!structuredFieldSelected(Intent::Diagnostic,QStringLiteral("rpm")));
    CHECK(IaResponseLogic::structuredFieldMentioned(QStringLiteral("température huile"),QStringLiteral("oil_c"),QStringLiteral("Température huile")));
    CHECK(IaResponseLogic::structuredFieldMentioned(QStringLiteral("cam_raw"),QStringLiteral("cam_raw"),QString()));
    CHECK(IaResponseLogic::structuredFieldMentioned(QStringLiteral("injector3_raw MEMS 2J"),QStringLiteral("injector3_raw"),QString()));
    CHECK(!IaResponseLogic::structuredFieldMentioned(QStringLiteral("injector30_raw"),QStringLiteral("injector3_raw"),QString()));
    CHECK(!IaResponseLogic::structuredFieldMentioned(QStringLiteral("Brochage MAP"),QStringLiteral("map_kpa"),QStringLiteral("MAP")));
    CHECK(IaResponseLogic::structuredPacketId(QStringLiteral("Trame 61/0a"))==QStringLiteral("0A"));
    CHECK(IaResponseLogic::structuredPacketId(QStringLiteral("61:06"))==QStringLiteral("06"));
    CHECK(IaResponseLogic::structuredPacketId(QStringLiteral("61/000")).isEmpty());
    CHECK(IaResponseLogic::structuredPacketId(QStringLiteral("MEMS 1.9")).isEmpty());
    using IaMemsConversationRouting::structuredGenerationCompatible;
    const QString rosco=QStringLiteral("ROSCO 80/7D"),kline=QStringLiteral("MEMS 1.9 80/7D");
    CHECK(structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.9"),kline));
    CHECK(structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.3"),rosco));
    CHECK(structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.6"),rosco));
    CHECK(structuredGenerationCompatible(QStringLiteral("Valeur MAP"),rosco));
    CHECK(!structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.9"),rosco));
    CHECK(!structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.3"),kline));
    CHECK(!structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.2"),rosco));
    CHECK(!structuredGenerationCompatible(QStringLiteral("Brochage MAP MEMS 1.9"),kline));
    CHECK(!structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.9 et MEMS 2J"),kline));
    CHECK(structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 2J"),QStringLiteral("MEMS 2J")));
    CHECK(structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 3"),QStringLiteral("MEMS 3")));
    CHECK(!structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 3"),QStringLiteral("MEMS 2J")));
    CHECK(!structuredGenerationCompatible(QStringLiteral("Valeur MAP MEMS 1.9"),QStringLiteral("MEMS 3")));
    // Decimal readings must not be interpreted as firmware generations.
    CHECK(structuredGenerationCompatible(QStringLiteral("Sonde lambda 1.9 V"),rosco));
    CHECK(structuredGenerationCompatible(QStringLiteral("ECU tension lambda 1.6 V"),kline));
    CHECK(structuredGenerationCompatible(QStringLiteral("MEMS 2J lambda 1.9 V"),QStringLiteral("MEMS 2J")));
    CHECK(structuredGenerationCompatible(QStringLiteral("MEMS19 lambda 1.6 V"),kline));
    CHECK(!structuredGenerationCompatible(QStringLiteral("MEMS 2J et MEMS 3"),QStringLiteral("MEMS 2J")));
    CHECK(!structuredGenerationCompatible(QStringLiteral("MEMS 1.3 et MEMS 1.6"),rosco));
    CHECK(!structuredGenerationCompatible(QStringLiteral("ECU 1.6 MAP"),kline));
    CHECK(!structuredGenerationCompatible(QStringLiteral("MEMS 3 MAP"),kline));
    CHECK(IaMemsConversationRouting::liveGenerations(QStringLiteral("ECU 1.9 et MEMS19")).size()==1);
    CHECK(IaMemsConversationRouting::liveGenerations(QStringLiteral("MEMS 3.5 V")).isEmpty());
    CHECK(IaMemsConversationRouting::liveGenerations(QStringLiteral("MEMS 3,5 V")).isEmpty());
    CHECK(IaMemsConversationRouting::requestedGeneration(QStringLiteral("documentation 1.9"))==QStringLiteral("1.9"));
    CHECK(IaMemsNa::requestedProfile(QStringLiteral("AANMP002 DTC 1"))==na.identifiedProfile());
    // The live identity match is independent of the documentary catalogue.
    CHECK(IaMemsNa::firmwareQuestionMatchesReceipt(QStringLiteral("DTC 0"),QString()));
    CHECK(IaMemsNa::firmwareQuestionMatchesReceipt(QStringLiteral("DTC 0"),QStringLiteral("ZZZZZ001")));
    CHECK(IaMemsNa::firmwareQuestionMatchesReceipt(QStringLiteral("DTC 0 ZZZZZ001"),QStringLiteral("ZZZZZ001")));
    CHECK(!IaMemsNa::firmwareQuestionMatchesReceipt(QStringLiteral("DTC 0 ZZZZZ002"),QStringLiteral("ZZZZZ001")));
    CHECK(IaMemsNa::firmwareQuestionMatchesReceipt(QStringLiteral("DTC 0 ACNMP001"),QStringLiteral("ACNMP001")));
    CHECK(!IaMemsNa::firmwareQuestionMatchesReceipt(QStringLiteral("DTC 0 ACNMP003"),QStringLiteral("ACNMP001")));
    CHECK(IaMemsNa::firmwareQuestionMatchesReceipt(QStringLiteral("DTC 0 MKC104393"),QString()));
    const auto specificDtc4=IaMemsNa::referenceAnswer(QStringLiteral("AANMP002 DTC 4"));
    CHECK(specificDtc4.contains(I18n::text(29001)));
    CHECK(specificDtc4.contains(dtcDocumentation(Group::Dtc4)));
    CHECK(dtcHelp(na.identifiedProfile(),Group::Dtc4)==dtcDocumentation(Group::Dtc4));
    CHECK(dtcDocumentation(Group::Dtc4).contains(I18n::text(29242)));
    CHECK(IaMemsNa::measurementDetails(na).contains(QStringLiteral("8 µs")));
    CHECK(!IaMemsNa::measurementDetails(na).contains(QStringLiteral("255 °C")));
    CHECK(documentedUnusedDtc(Group::Dtc3)&&documentedUnusedDtc(Group::Dtc4)&&documentedUnusedDtc(Group::Dtc5)&&documentedUnusedDtc(Group::Indirect7D10));
    CHECK(!documentedUnusedDtc(Group::Dtc0)&&!documentedUnusedDtc(Group::Dtc1)&&!documentedUnusedDtc(Group::Dtc2));
    CHECK(documentation(dtcDocumentation(Group::Dtc1))==dtcDocumentation(Group::Dtc1));
    const QByteArray sameId=QByteArray::fromHex("98000202");
    panel.setEcuId(sameId);panel.updateData(&d,&na);
    const auto buttons=panel.findChildren<QPushButton*>();
    CHECK(buttons.size()==2);
    auto *testBookButton=panel.findChild<QPushButton*>(QStringLiteral("testBook2JSensors"));
    CHECK(testBookButton&&testBookButton->isHidden()&&!testBookButton->isEnabled());
    auto *reportBox=qobject_cast<QGroupBox*>(report->parentWidget());
    CHECK(reportBox);
    const auto reportButtons=reportBox->findChildren<QPushButton*>(QString(),Qt::FindDirectChildrenOnly);
    CHECK(reportButtons.size()==1);
    auto *exportButton=reportButtons.first();
    CHECK(exportButton!=testBookButton&&exportButton->text()==I18n::text(6807)&&exportButton->isEnabled());
    CHECK(exportButton->parentWidget()==reportBox);
    auto *reportLayout=qobject_cast<QVBoxLayout*>(reportBox->layout());
    CHECK(reportLayout&&reportLayout->count()==1&&reportLayout->itemAt(0)->widget()==report);
    CHECK(reportBox->title()==I18n::text(6812));
    // Exercise the native title and button placement with the production
    // group-box title styling in both themes, without changing the live UI.
    for(bool dark:{true,false}){
        reportBox->setStyleSheet(dark
            ?QStringLiteral("QGroupBox{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #141d24,stop:1 #0a1116);color:#e7edf0;border:1px solid #2d3943;border-radius:7px;margin-top:15px;font-weight:700;}QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 6px;color:#ffa149;}")
            :QStringLiteral("QGroupBox{background:#f7f9fb;color:#202936;border:1px solid #d9e1e9;border-radius:6px;margin-top:15px;font-weight:700;}QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 6px;color:#a95800;}"));
        exportButton->setStyleSheet(QStringLiteral("QPushButton{padding:5px 10px;font-weight:650;}"));
        exportButton->setMinimumHeight(qMax(27,exportButton->fontMetrics().height()+12));
        for(int width:{960,1128,1682}){
            panel.resize(width,650);panel.show();app.processEvents();
            QStyleOptionGroupBox option;option.initFrom(reportBox);
            option.text=reportBox->title();option.textAlignment=reportBox->alignment();
            option.subControls=QStyle::SC_GroupBoxLabel|QStyle::SC_GroupBoxFrame;
            const QRect titleRect=reportBox->style()->subControlRect(QStyle::CC_GroupBox,&option,QStyle::SC_GroupBoxLabel,reportBox);
            CHECK(reportBox->title()==I18n::text(6812));
            CHECK(!titleRect.isEmpty()&&exportButton->isVisibleTo(&panel));
            CHECK(reportBox->rect().contains(exportButton->geometry()));
            CHECK(exportButton->geometry().left()>titleRect.right());
            CHECK(exportButton->geometry().top()<=titleRect.bottom());
            CHECK(exportButton->geometry().bottom()<report->geometry().top());
            CHECK(qAbs(exportButton->geometry().right()-report->geometry().right())<=1);
        }
    }
    panel.hide();
    reportBox->setStyleSheet(QString());exportButton->setStyleSheet(QString());
    const QString referencePrefix=I18n::text(6889).section('%',0,0).trimmed();
    CHECK(!referencePrefix.isEmpty()&&!report->toPlainText().contains(referencePrefix));
    panel.setEcuId(sameId);
    CHECK(table->rowCount()>8&&!report->toPlainText().contains(referencePrefix));
    auto different=evidence("AANMP002",0x98,0,2,0,0x40,true,3);
    panel.updateData(&d,&different);
    CHECK(!report->toPlainText().contains(referencePrefix));
    app.setProperty("ecuDarkTheme",false);panel.updateData(&d,&na);
    CHECK(table->styleSheet().contains(QStringLiteral("#202936")));
    app.setProperty("ecuDarkTheme",true);panel.updateData(&d,&na);
    CHECK(!table->styleSheet().contains(QStringLiteral("#202936")));
    auto ek=evidence("EKDMF002",0x90,0,2,0x0c,0);
    CHECK(ek.ready());
    panel.updateData(&d,&ek);
    CHECK(table->item(2,3)->text().contains(I18n::text(29010)));
    CHECK(table->item(2,3)->text().contains(I18n::text(29011)));
    CHECK(table->item(2,2)->text()==I18n::text(29051));
    na.discardPair();panel.updateData(&d,&na);
    const auto dllObservation=IaMemsNa::observation(na,d,1001);
    CHECK(dllObservation.values.value(QStringLiteral("battery_v"))==13.8);
    CHECK(dllObservation.values.contains(QStringLiteral("na_dtc2_fault")));
    CHECK(dllObservation.values.value(QStringLiteral("na_dtc2_fault"))==0);
    CHECK(table->rowCount()>14);
    CHECK(report->toPlainText().contains(I18n::text(6820).arg(13.8,0,'f',1)));
    CHECK(report->toPlainText().contains(I18n::text(29002)));
    CHECK(!report->toPlainText().contains(QStringLiteral("-1 RPM")));
    panel.endNaSession();CHECK(table->rowCount()==0&&report->toPlainText().isEmpty());
    panel.updateData(&d);CHECK(table->item(0,0)->text()==I18n::text(6813));
    CHECK(!panel.findChild<QWidget*>(QStringLiteral("coolantTestCard")));
    CHECK(!panel.findChild<QPushButton*>(QStringLiteral("coolantTestStart")));
    CHECK(!panel.findChild<QPushButton*>(QStringLiteral("coolantTestStop")));
    auto extended=evidence("KBHBG009",0x90,0,9,0,0,false);
    std::vector<std::uint8_t> a19(28),b19(33);
    a19[0]=28;a19[16]=32;a19[17]=143;
    b19[0]=33;b19[19]=126;b19[20]=0x7f;b19[21]=0xff;b19[31]=7;
    for(unsigned j=0;j<4;++j){b19[23+2*j]=42;b19[24+2*j]=128;}
    extended.setExtended80(a19);extended.setExtended7d(b19);
    panel.updateData(&d,&extended);
    CHECK(report->toPlainText().contains(QStringLiteral("14.3 V")));
    CHECK(report->toPlainText().contains(QStringLiteral("-1 RPM")));
    CHECK(report->toPlainText().contains(QStringLiteral("42.50 ")+I18n::text(2972003)));
    extended.discardPair();panel.updateData(&d,&extended);
    CHECK(!report->toPlainText().contains(QStringLiteral("14.3 V")));
    CHECK(!report->toPlainText().contains(QStringLiteral("42.50 ")+I18n::text(2972003)));
    extended.setExtended80(a19);extended.setExtended7d(b19);
    panel.endNaSession();
    // Multi-ECU: retain diagnostic, identity and freshness checks without manual references.
    auto generic19=evidence("KBHBG009",0x90,0,9,0,0,false);
    generic19.setExtended80(a19);generic19.setExtended7d(b19);
    auto other19=evidence("KBHBV001",0xc2,0,1,0,0,false);
    other19.setExtended80(a19);other19.setExtended7d(b19);
    d.dtc0=0;d.dtc1=0;d.dtc2=0;
    for(auto observed19:{generic19,other19}){
        auto frame=a19;frame[13]=0;observed19.setExtended80(frame);observed19.observeOrdinaryCoolantFault(0,1000);
        frame[13]=1;observed19.setExtended80(frame);observed19.observeOrdinaryCoolantFault(1,2000);
        panel.updateData(&d,&observed19);
        const bool qualified=observed19.coolantFaultMappingQualified();
        CHECK(qualified);
        const int key=qualified?2972901:2974101;
        CHECK(report->toPlainText().contains(I18n::text(key)));
        CHECK(!table->findItems(I18n::text(key),Qt::MatchExactly).isEmpty());
        if(!qualified)CHECK(!report->toPlainText().contains(I18n::text(2972901)));
        panel.endNaSession();
    }
    panel.setEcuId(QByteArray::fromHex("90000902"));
    panel.updateData(&d,&generic19);
    CHECK(!report->toPlainText().contains(referencePrefix));
    CHECK(report->toPlainText().contains(I18n::text(2973301)));
    panel.updateData(&d,&generic19);
    CHECK(!report->toPlainText().contains(referencePrefix));
    panel.invalidateCoolantTest(false);
    CHECK(report->toPlainText().startsWith(I18n::text(2974001))&&table->rowCount()==0);
    const QString expiredSameId=report->toPlainText();
    panel.setEcuId(QByteArray::fromHex("90000902"));
    CHECK(report->toPlainText()==expiredSameId&&table->rowCount()==0);
    panel.updateData(&d,&generic19);
    CHECK(!report->toPlainText().contains(referencePrefix));
    panel.updateData(&d,&other19);
    CHECK(!report->toPlainText().contains(referencePrefix));
    CHECK(!report->toPlainText().contains(referencePrefix));
    panel.endNaSession();CHECK(report->toPlainText().isEmpty());
    panel.updateData(&d,&other19);CHECK(!report->toPlainText().contains(referencePrefix));
    panel.setEcuId(QByteArray::fromHex("90000102"));
    panel.updateData(&d,&other19);
    panel.setEcuId(QByteArray::fromHex("90000902"));
    CHECK(report->toPlainText().isEmpty());
    panel.updateData(&d,&generic19);CHECK(!report->toPlainText().contains(referencePrefix));
    panel.updateData(&d);CHECK(!report->toPlainText().contains(referencePrefix));
    panel.endNaSession();panel.updateData(&d);CHECK(!report->toPlainText().contains(referencePrefix));
    auto structured=[](){
        QVariantMap values,times;
        values.insert(QStringLiteral("rpm"),900);
        times.insert(QStringLiteral("rpm"),QDateTime::currentMSecsSinceEpoch());
        values.insert(QStringLiteral("_received_at"),times);
        return values;
    };
    panel.showOfflinePresentation(QStringLiteral("MEMS 2J"));
    CHECK(!testBookButton->isHidden()&&!testBookButton->isEnabled());
    // Guided tests are now available for all supported generations.
    // Offline presentation exposes the button without permitting a command.
    for(const QString &family:{QStringLiteral("MEMS 1.3"),QStringLiteral("MEMS 1.6"),
                               QStringLiteral("MEMS 1.9"),QStringLiteral("MEMS 3")}){
        panel.showOfflinePresentation(family);
        CHECK(!testBookButton->isHidden()&&!testBookButton->isEnabled());
    }
    panel.update2JData(structured(),QStringList(),QStringLiteral("MEMS 2J"));
    CHECK(!testBookButton->isHidden()&&testBookButton->isEnabled());
    CHECK(!report->toPlainText().contains(QStringLiteral("Référence enregistrée le")));
    {
        const QStringList languages{QStringLiteral("fr"),QStringLiteral("en"),QStringLiteral("de"),QStringLiteral("it"),
            QStringLiteral("es"),QStringLiteral("pt"),QStringLiteral("nl"),QStringLiteral("ja")};
        const QStringList titles{QStringLiteral("RAPPORT DE DIAGNOSTIC AUTOMOBILE"),QStringLiteral("VEHICLE DIAGNOSTIC REPORT"),
            QStringLiteral("FAHRZEUGDIAGNOSEBERICHT"),QStringLiteral("RAPPORTO DI DIAGNOSI AUTO"),
            QStringLiteral("INFORME DE DIAGNÓSTICO DEL VEHÍCULO"),QStringLiteral("RELATÓRIO DE DIAGNÓSTICO AUTOMÓVEL"),
            QStringLiteral("VOERTUIGDIAGNOSERAPPORT"),QStringLiteral("車両診断レポート")};
        const QStringList appendices{QStringLiteral("ANNEXE TECHNIQUE"),QStringLiteral("TECHNICAL APPENDIX"),
            QStringLiteral("TECHNISCHER ANHANG"),QStringLiteral("APPENDICE TECNICA"),QStringLiteral("ANEXO TÉCNICO"),
            QStringLiteral("ANEXO TÉCNICO"),QStringLiteral("TECHNISCHE BIJLAGE"),QStringLiteral("技術付録")};
        for(int i=0;i<languages.size();++i){
            CHECK(I18n::load(languages.at(i)));
            panel.update2JData(structured(),QStringList(),QStringLiteral("MEMS 2J"));
            QString raw=panel.structuredDiagnosticReport();
            CHECK(!raw.isEmpty());
            raw.replace(QStringLiteral(" — ")+I18n::text(2974001),QStringLiteral(" *"));
            const auto formatted=panel.formattedDiagnosticReport();
            const int annex=formatted.indexOf(appendices.at(i));
            CHECK(annex>0&&formatted.startsWith(titles.at(i)));
            CHECK(formatted.left(annex).contains(QStringLiteral("900 tr/min")));
            CHECK(formatted.mid(annex).endsWith(raw));
            CHECK(formatted==report->toPlainText());
            if(i==0){
                const int startSection=formatted.indexOf(QStringLiteral("Démarrage et synchronisation"));
                CHECK(startSection>0&&startSection<annex);
            }
        }
        CHECK(I18n::load(QStringLiteral("fr")));
        panel.update2JData(structured(),QStringList(),QStringLiteral("MEMS 2J"));
    }
    panel.invalidateCoolantTest(false);
    CHECK(panel.formattedDiagnosticReport().startsWith(I18n::text(2974001)));
    CHECK(!testBookButton->isEnabled());
    panel.update2JData(structured(),QStringList(),QStringLiteral("MEMS 2J"));
    CHECK(!testBookButton->isHidden()&&testBookButton->isEnabled());
    CHECK(!report->toPlainText().contains(QStringLiteral("Référence enregistrée le")));
    panel.update2JData(structured(),QStringList(),QStringLiteral("MEMS 3"));
    CHECK(!testBookButton->isHidden()&&testBookButton->isEnabled());
    panel.invalidateCoolantTest(false);
    CHECK(!testBookButton->isEnabled());
    panel.update2JData(structured(),QStringList(),QStringLiteral("MEMS 3"));
    CHECK(!testBookButton->isHidden()&&testBookButton->isEnabled());
    CHECK(!report->toPlainText().contains(QStringLiteral("Référence enregistrée le")));
    panel.endNaSession();
    panel.update2JData(structured(),QStringList(),QStringLiteral("MEMS 3"));
    CHECK(!report->toPlainText().contains(QStringLiteral("Référence enregistrée le")));
    panel.endNaSession();
    // The last report is not a live diagnosis after loss of communications.
    CHECK(!exportButton->isEnabled());
    CHECK(testBookButton->isHidden()&&!testBookButton->isEnabled());
    // Undated and expired data must not appear as a live diagnosis.
    QVariantMap undated;undated.insert(QStringLiteral("rpm"),900);
    panel.update2JData(undated,QStringList(),QStringLiteral("MEMS 2J"));
    CHECK(table->rowCount()==0&&report->toPlainText().startsWith(I18n::text(2974001)));
    panel.endNaSession();
    QVariantMap expired=structured(),expiredTimes;
    expiredTimes.insert(QStringLiteral("rpm"),QDateTime::currentMSecsSinceEpoch()-4000);
    expired.insert(QStringLiteral("_received_at"),expiredTimes);
    panel.update2JData(expired,QStringList(),QStringLiteral("MEMS 2J"));
    CHECK(table->rowCount()==0&&report->toPlainText().startsWith(I18n::text(2974001)));
    panel.endNaSession();
    for(const QString &family:{QStringLiteral("MEMS 2J"),QStringLiteral("MEMS 3")}){
        QVariantMap packetOnly;
        const qint64 now=QDateTime::currentMSecsSinceEpoch();
        packetOnly.insert(QStringLiteral("_measurement_packets"),QVariantMap{{QStringLiteral("0A"),QByteArray::fromHex("610A27")}});
        packetOnly.insert(QStringLiteral("_measurement_packets_at"),QVariantMap{{QStringLiteral("0A"),now}});
        panel.update2JData(packetOnly,QStringList(),family);
        CHECK(exportButton->isEnabled()&&table->rowCount()>0);
        CHECK(panel.structuredDiagnosticReport().contains(QStringLiteral("61 0A 27")));
        CHECK(!panel.structuredDiagnosticReport().startsWith(I18n::text(2974001)));
        panel.endNaSession();
        packetOnly.remove(QStringLiteral("_measurement_packets_at"));
        panel.update2JData(packetOnly,QStringList(),family);
        CHECK(table->rowCount()==0&&panel.structuredDiagnosticReport().isEmpty());
        panel.endNaSession();
    }
    // Exercise the existing report across a full/partial/full transition.
    // The running-engine throttle test remains unevaluated, but its recorded
    // DTC and independently received raw min/max must survive the transition.
    {
        DiagnosticPanel transitionPanel;
        SessionEvidence sameEcu;
        mems_data initial{};initial.engine_rpm=900;initial.intake_air_temp=75;
        initial.throttle_pot=20;initial.map_kpa=100;initial.dtc1=0x80;
        transitionPanel.updateData(&initial,&sameEcu);
        std::vector<std::uint8_t> partial80(15,0),partial7d(1,1);
        partial80[0]=15;partial80[1]=3;partial80[2]=132;partial80[5]=255;
        partial80[7]=90;partial80[9]=120;
        CHECK(sameEcu.observeRawPair(partial80.data(),partial80.size(),partial7d.data(),partial7d.size(),QDateTime::currentMSecsSinceEpoch()));
        transitionPanel.update2JData(MemsPartial::values(sameEcu),QStringList(),MemsPartial::name(true),&sameEcu);
        const auto partialReport=transitionPanel.structuredDiagnosticReport();
        CHECK(partialReport.contains(I18n::text(29063).arg(QStringLiteral("120 | 20 – 120"))));
        CHECK(partialReport.contains(I18n::text(2972207)+QStringLiteral(" | ")+I18n::text(29063).arg(QStringLiteral("120 | 20 – 120"))+QStringLiteral(" | ")+I18n::text(29051)));
        sameEcu.discardPair();initial.throttle_pot=30;initial.dtc1=0;
        transitionPanel.updateData(&initial,&sameEcu);
        CHECK(transitionPanel.receivedDiagnosticReport().contains(I18n::text(29063).arg(QStringLiteral("30 | 20 – 120"))));
        CHECK(transitionPanel.clearRecordedAnomalies());
        transitionPanel.updateData(&initial,&sameEcu);
        CHECK(!transitionPanel.clearRecordedAnomalies());
    }
    // A missing supplementary identity observation does not reset
    // raw sensor history within the same transport session.
    {
        DiagnosticPanel anonymousTransition;
        auto identified=evidence("ZZZZZ001",0x90,0,9,0,0,false);
        mems_data sample{};sample.engine_rpm=900;sample.intake_air_temp=75;sample.map_kpa=100;
        sample.throttle_pot=20;
        anonymousTransition.updateData(&sample,&identified);
        sample.throttle_pot=120;anonymousTransition.updateData(&sample,nullptr);
        sample.throttle_pot=30;anonymousTransition.updateData(&sample,&identified);
        CHECK(anonymousTransition.receivedDiagnosticReport().contains(
            I18n::text(29063).arg(QStringLiteral("30 | 20 – 120"))));
        anonymousTransition.endNaSession();
        anonymousTransition.updateData(&sample,&identified);
        CHECK(!anonymousTransition.receivedDiagnosticReport().contains(QStringLiteral("20 – 120")));
    }
    for(const QString &family:{QStringLiteral("MEMS 2J"),QStringLiteral("MEMS 3")}){
        panel.update2JData(structured(),QStringList(),family);CHECK(exportButton->isEnabled()&&table->rowCount()>0);
        CHECK(!report->toPlainText().contains(QStringLiteral("Référence enregistrée le")));
        panel.invalidateCoolantTest(false);
        CHECK(exportButton->isEnabled()&&table->rowCount()==0);
        panel.update2JData(structured(),QStringList(),family);
        CHECK(!report->toPlainText().contains(QStringLiteral("Référence enregistrée le")));
        panel.invalidateCoolantTest();
        CHECK(exportButton->isEnabled()&&table->rowCount()==0);
        CHECK(report->toPlainText().startsWith(I18n::text(2974001)));
        const auto staleReport=report->toPlainText();
        panel.invalidateCoolantTest();CHECK(report->toPlainText()==staleReport);
        panel.update2JData(structured(),QStringList(),family);CHECK(exportButton->isEnabled()&&table->rowCount()>0);
        CHECK(!report->toPlainText().startsWith(I18n::text(2974001)));
        CHECK(!report->toPlainText().contains(QStringLiteral("Référence enregistrée le")));
        panel.endNaSession();
    }
    panel.updateData(&d,&generic19);CHECK(exportButton->isEnabled()&&table->rowCount()>0);
    panel.invalidateCoolantTest();CHECK(exportButton->isEnabled()&&table->rowCount()==0);
    CHECK(report->toPlainText().startsWith(I18n::text(2974001)));
    panel.updateData(&d,&generic19);CHECK(exportButton->isEnabled()&&table->rowCount()>0);
    panel.endNaSession();
    // Non-NA unknown DTC2 must not be presented as a proven TPS or lambda fault.
    auto unknown=evidence("KBHBV001",0xc2,0,1,0,0,false);
    auto rawUnknown=b19;rawUnknown[5]=255;unknown.setExtended80(a19);unknown.setExtended7d(rawUnknown);
    d.dtc0=0;d.dtc1=0;d.dtc2=255;
    panel.updateData(&d,&unknown);
    auto stateOf=[&](int id)->QString{
        for(int row=0;row<table->rowCount();++row)
            if(table->item(row,0)->text()==I18n::text(id))return table->item(row,2)->text();
        return QString();
    };
    CHECK(stateOf(6835)==I18n::text(6849)&&stateOf(6838)==I18n::text(6841));
    CHECK(!report->toPlainText().contains(I18n::text(2974301)));
    CHECK(report->toPlainText().contains(I18n::text(6845)));
    auto field010=evidence("KBHBG010",0x90,0,0x10,0,0,false);
    auto f010=b19;f010[11]=129;f010[10]=2;field010.setExtended80(a19);field010.setExtended7d(f010);
    panel.updateData(&d,&field010);
    CHECK(report->toPlainText().contains(QStringLiteral("8 µs")));
    CHECK(!report->toPlainText().contains(I18n::text(2974301)));
    CHECK(report->toPlainText().contains(I18n::text(6843)));
    panel.updateData(&d,&unknown);
    CHECK(report->toPlainText().contains(I18n::text(2972310))&&report->toPlainText().contains(QStringLiteral("0xFF")));
    auto known=generic19;auto rawKnown=b19;rawKnown[5]=4;known.setExtended80(a19);known.setExtended7d(rawKnown);
    d.dtc2=4;panel.updateData(&d,&known);CHECK(stateOf(6838)==I18n::text(6840));
    known.discardPair();panel.updateData(&d,&known);CHECK(stateOf(6838)==I18n::text(6840));
    CHECK(report->toPlainText().contains(I18n::text(29048)));
    for(int row=0;row<table->rowCount();++row)
        if(table->item(row,0)->text()==QStringLiteral("DTC 2"))
            CHECK(table->item(row,1)->text()==QString::number(d.dtc2)); // full DLL sample still supplied
    d.dtc2=0;panel.endNaSession();
    // A single stored TPS fault is counted only once, even though its sensor
    // check explains that same fault. Every diagnostic check is exported.
    {
        DiagnosticPanel p;
        auto *tbl=p.findChild<QTableWidget*>();
        auto *report=p.findChild<QPlainTextEdit*>();
        mems_data sample{};
        sample.battery_voltage=138;sample.coolant_temp=100;sample.map_kpa=100;
        sample.short_term_fuel_trim=100;sample.long_term_fuel_trim=128;
        sample.dtc1=0x80;sample.lambda_sensor_status=1;
        sample.lambda_sensor_frequency=255;sample.lambda_sensor_dutycycle=255;
        auto s=evidence("KLH4V010",0xc8,0,0x10,0,0,false);
        s.setOrdinary19Transport(true);
        p.updateData(&sample,&s);
        CHECK(tbl&&report);
        bool dtc0Row=false,dtc1Row=false;
        for(int row=0;row<tbl->rowCount();++row){
            const auto title=tbl->item(row,0)->text();
            if(title==QStringLiteral("DTC 0"))dtc0Row=true;
            if(title==QStringLiteral("DTC 1"))dtc1Row=true;
        }
        CHECK(dtc0Row&&dtc1Row);
        bool single=false;
        for(const auto *label:p.findChildren<QLabel*>())
            if(label->text()==I18n::text(6874).arg(I18n::text(6873)+QStringLiteral(" — ")+I18n::text(2973301)).arg(1).arg(0))single=true;
        CHECK(single);
        const auto lines=report->toPlainText().split(QLatin1Char('\n'));
        for(int row=0;row<tbl->rowCount();++row){
            QStringList fields;
            for(int col=0;col<4;++col)fields<<tbl->item(row,col)->text();
            CHECK(lines.contains(fields.join(QStringLiteral(" | "))));
        }
        CHECK(lines.contains(I18n::text(6883).arg(0.0,0,'f',2).trimmed()));
        CHECK(report->toPlainText().contains(I18n::text(29001)));
        for(unsigned i=1;i<=4;++i){
            bool found=false;for(int row=0;row<tbl->rowCount();++row)
                if(tbl->item(row,0)->text()==I18n::text(29032).arg(i))found=true;
            CHECK(found);
        }
        // A stored fault exclusively in DTC5 must change the global result.
        auto extendedOnly=evidence("KBHBG009",0x90,0,9,0,0,false);
        extendedOnly.setOrdinary19Transport(true);
        sample.dtc1=0;sample.dtc5=2;sample.engine_rpm=0;sample.uk3=1;sample.idle_error=1250;
        p.updateData(&sample,&extendedOnly);
        bool aggregate=false,iac=false;
        for(int row=0;row<tbl->rowCount();++row){
            if(tbl->item(row,0)->text()==I18n::text(6813))
                aggregate=tbl->item(row,2)->text()==I18n::text(6815)&&tbl->item(row,1)->text().contains(QStringLiteral("DTC5="));
            if(tbl->item(row,0)->text()==I18n::text(6861))iac=tbl->item(row,2)->text()==I18n::text(6849);
        }
        CHECK(aggregate&&iac);
    }
    // Anonymous ordinary frames: raw evidence wins over the historical DLL fallback.
    SessionEvidence anonymous;
    auto anonFrame=b19;anonFrame[14]=37;
    anonymous.setExtended80(a19);anonymous.setExtended7d(anonFrame);
    d.dtc3=99;
    auto checkDtc3=[&](const QString &raw,int explanation){
        for(int row=0;row<table->rowCount();++row)
            if(table->item(row,0)->text()==QStringLiteral("DTC 3"))
                return table->item(row,1)->text()==raw &&
                    table->item(row,2)->text()==I18n::text(6849) &&
                    table->item(row,3)->text()==I18n::text(explanation) &&
                    report->toPlainText().contains(QStringLiteral("DTC 3 | ")+raw+
                        QStringLiteral(" | ")+I18n::text(6849)+QStringLiteral(" | ")+I18n::text(explanation));
        return false;
    };
    panel.updateData(&d,&anonymous);CHECK(checkDtc3(QStringLiteral("37"),29002));
    anonymous.discardPair();
    panel.updateData(&d,&anonymous);CHECK(checkDtc3(QStringLiteral("99"),29002));
    d.dtc3=0;panel.endNaSession();
    // Real SummaryTab widget: both themes, all six languages, target widths.
    for(const char *lang:{"fr","en","de","es","it","pt"}) {
        CHECK(I18n::load(QString::fromLatin1(lang)));
        SummaryTab summary;
        auto good=evidence("AANMP002",0x98,0,2,0xA0,0x40);
        auto find=[&](int id)->QTableWidgetItem* {
            for(auto *tbl:summary.findChildren<QTableWidget*>())
                for(int i=0;i<tbl->rowCount();++i)
                    if(tbl->item(i,0)&&tbl->item(i,0)->text()==I18n::text(id))
                        return tbl->item(i,0);
            return nullptr;
        };
        auto value=[&](int id,int column)->QString {
            auto *it=find(id);return it?it->tableWidget()->item(it->row(),column)->text():QString();
        };
        // Regression: initial disconnected view must show the documented
        // fields and all permanent DTC bubbles, with no fake measurements.
        auto checkOffline=[&]()->bool {
            for(int id:{29022,29023,29024,29025,29026,29027,29028,29029,29030,29031,29033}) {
                auto *it=find(id);if(!it||value(id,2)!=QStringLiteral("--")||value(id,3)!=QStringLiteral("--"))return false;
            }
            for(int i=1;i<=4;++i) {
                bool found=false;
                for(auto *tbl:summary.findChildren<QTableWidget*>())
                    for(int row=0;row<tbl->rowCount();++row)
                        if(tbl->item(row,0)->text()==I18n::text(29032).arg(i)&&!tbl->isRowHidden(row)
                           &&!tbl->item(row,1)->icon().isNull())found=true;
                if(!found)return false;
            }
            for(int id:{6657,6658,6630,6639,6642,6647,29081,5198,29079,29080,6632,6633}) {
                auto *it=find(id);if(!it)return false;
                auto *bubble=it->tableWidget()->item(it->row(),1);
                if(bubble->icon().isNull()||bubble->toolTip().isEmpty())return false;
            }
            for(int id:{6639,6642,6647,29081})
                if(value(id,2)!=QStringLiteral("--")||value(id,3)!=QStringLiteral("--"))return false;
            auto *dtc=find(6658);
            return dtc&&dtc->toolTip().contains(I18n::text(29010))&&dtc->toolTip().contains(I18n::text(29012))
                &&dtc->toolTip().contains(I18n::text(29013))&&dtc->toolTip().contains(I18n::text(29015));
        };
        CHECK(checkOffline());
        // Every ordinary row stays visible even on a short or unknown frame.
        QVariantMap partialRows;
        partialRows.insert(QStringLiteral("m_80_11"),QStringList()<<QStringLiteral("135")<<QStringLiteral("--"));
        partialRows.insert(QStringLiteral("m_7D_1F"),QStringList()<<QStringLiteral("0")<<QStringLiteral("--"));
        summary.updatePartialOrdinaryRows(partialRows);
        CHECK(value(29026,2)==QStringLiteral("135")&&value(29026,3)==I18n::text(29063).arg(135));
        CHECK(value(29033,2)==QStringLiteral("0")&&value(29033,3)==I18n::text(29063).arg(0));
        CHECK(value(29031,2)==QStringLiteral("--")&&value(29031,3)==QStringLiteral("--"));
        for(auto *table:summary.findChildren<QTableWidget*>())
            for(int row=0;row<table->rowCount();++row)CHECK(!table->isRowHidden(row));
        summary.showNaDocumentation();CHECK(checkOffline());
        auto historical=evidence("UNKNOWN0",0x90,0,1,0,0,false);
        auto rawHistorical=b19;rawHistorical[11]=129;rawHistorical[12]=103;
        historical.setExtended80(a19);historical.setExtended7d(rawHistorical);
        summary.updateData(&d,&historical);
        // The permanent reference title is 29029 (showNaDocumentation stores
        // it in UserRole+32). The older ordinary title 2971701 is not the
        // displayed row identifier; retain the exact raw and historical values.
        CHECK(find(29029)&&!find(2971701));
        CHECK(value(29029,2)==QStringLiteral("129"));
        CHECK(value(29029,3)==QStringLiteral("1 ")+I18n::text(2973901));
        CHECK(value(6637,2)==QStringLiteral("103"));
        CHECK(value(6637,3)==QStringLiteral("3 ")+I18n::text(2973901));
        CHECK(!value(6637,3).contains(QStringLiteral("%")));
        historical.discardPair();summary.updateData(&d,&historical);
        CHECK(value(29029,2)==QString::number(d.long_term_fuel_trim));
        CHECK(value(29029,3)==QString::number(int(d.long_term_fuel_trim)-128)+QStringLiteral(" ")+I18n::text(2973901));
        CHECK(!value(29029,3).contains(QStringLiteral("µs")));
        auto lost19=extended;lost19.discardPair();
        d.dtc2=0;
        summary.updateData(&d,&lost19);
        CHECK(value(6630,2)==QStringLiteral("0"));
        CHECK(value(6630,3)==I18n::text(29003));
        summary.updateData(&d,&extended);
        CHECK(value(29026,3)==QStringLiteral("14.3 V"));
        CHECK(value(29031,3)==QStringLiteral("-1 RPM"));
        bool referenceFound=false;
        for(auto *table:summary.findChildren<QTableWidget*>())
            for(int row=0;row<table->rowCount();++row)
                if(table->item(row,0)->text()==I18n::text(29032).arg(1)){
                    CHECK(table->item(row,2)->text()==QStringLiteral("42"));
                    CHECK(table->item(row,3)->text()==QStringLiteral("42.50 ")+I18n::text(2972003));
                    referenceFound=true;
                }
        CHECK(referenceFound);
        CHECK(value(29033,3)==QStringLiteral("7"));
        summary.updateData(&d,&good);
        CHECK(!find(2972001));
        summary.showNaDocumentation();CHECK(checkOffline());
        for(bool dark:{false,true}) {
            summary.applyVisualTheme(dark);
            for(int width:{1200,1366,1920}) {
                summary.resize(width,600);summary.show();app.processEvents();
                for(auto *tbl:summary.findChildren<QTableWidget*>())CHECK(tbl->iconSize()==QSize(14,14));
                summary.updateData(&d,&good);
                CHECK(value(6644,3)==QStringLiteral("-50 RPM"));
                CHECK(value(6631,3)==QStringLiteral("840 mV"));
                CHECK(value(6635,3)==I18n::text(6673));
                for(int id:{6657,6658,6630,6639,6642,6647,29081}) {
                    auto *it=find(id);CHECK(it);
                    auto *bubble=it->tableWidget()->item(it->row(),1);
                    CHECK(!bubble->icon().isNull()&&!bubble->toolTip().isEmpty());
                }
                auto *dtc=find(6658);CHECK(dtc);
                CHECK(dtc->toolTip().contains(I18n::text(29015))&&dtc->toolTip().contains(I18n::text(29016)));
                CHECK(value(6658,2)==QStringLiteral("160"));
                CHECK(value(6658,3)==I18n::text(29015)+QStringLiteral(" ; ")+I18n::text(29016));
                CHECK(!dtc->toolTip().contains(QStringLiteral("0x"),Qt::CaseInsensitive));
                CHECK(!dtcDocumentation(Group::Dtc1).contains(QStringLiteral("0x"),Qt::CaseInsensitive));
                auto simple=evidence("AANMP002",0x98,0,2,0x20,0);
                summary.updateData(&d,&simple);
                CHECK(value(6658,2)==QStringLiteral("32")&&value(6658,3)==I18n::text(29015));
                auto none=evidence("AANMP002",0x98,0,2,0,0);
                summary.updateData(&d,&none);
                CHECK(value(6658,3)==I18n::text(29003));
                // The four received 0xFF fields are documented constants for this profile.
                // They are not missing samples; preserve the explicit NotUsed presentation.
                for(int id:{6639,6642,6647,29081}) {
                    CHECK(value(id,2)==QStringLiteral("255"));
                    CHECK(value(id,3)==I18n::text(29001));
                }
                summary.updateData(&d,&good);
                for(int id:{5198,29079,29080,6632,6633,6639,29081,6642,6647})CHECK(find(id));
                auto missing=good;missing.discardPair();summary.updateData(&d,&missing);
                CHECK(value(6603,2)==QString::number(d.engine_rpm)&&value(6603,3)==QString::number(d.engine_rpm)+QStringLiteral(" RPM"));
                CHECK(value(6631,2)==QString::number(d.lambda_voltage));
                CHECK(value(6631,3)==QString::number(d.lambda_voltage*5)+QStringLiteral(" mV"));
                CHECK(value(6644,2)==QString::number(d.idle_speed_offset));
                CHECK(value(6644,3)==QString::number((int(d.idle_speed_offset)-128)*25)+QStringLiteral(" RPM"));
                // The complete DLL sample contains DTC0 even without a trace.
                // A known profile qualifies zero; a real positive bit must
                // also survive the fallback, while an offline view is empty.
                CHECK(value(6657,2)==QString::number(d.dtc0));
                CHECK(value(6657,3)==I18n::text(29003));
                auto receivedFault=d;receivedFault.dtc0=1;
                summary.updateData(&receivedFault,&missing);
                CHECK(value(6657,2)==QStringLiteral("1"));
                CHECK(value(6657,3)==I18n::text(29006));
                summary.updateData(&d);CHECK(value(6603,2)==QStringLiteral("900"));
                summary.showNaDocumentation();CHECK(checkOffline());
            }
        }
    }
    std::cout<<"MEMS16NA_SUMMARY_QT_OK: six languages, two themes, three widths, seven permanent DTC icons, invalid and legacy transitions\n";
    std::cout<<"MEMS16NA_DIAGNOSTIC_QT_OK: profile-specific faults, state 40, units, invalid frames, disconnect and legacy fallback\n";
}
