#include "mems16na_analysis.h"
#include "mems_structured_sample.h"
#include "mems_partial_values.h"
#include <QApplication>
#include <iostream>
using namespace Mems16Na;
using namespace Mems16Na::Analysis;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(0)
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    CHECK(I18n::load(QStringLiteral("fr")));
    auto id=identity(QStringLiteral("AANMP002"),QStringLiteral("98000202"));
    CHECK(id.identifiedProfile());
    CHECK(!identity(QStringLiteral("AANMP002"),QStringLiteral("90000202")).identifiedProfile());
    QByteArray a(28,0),b(32,0);a[0]=28;b[0]=32;
    a[4]=char(255);a[6]=char(255);a[8]=char(138);a[9]=char(128);
    a[16]=32;a[17]=char(134);b[5]=0x40;b[6]=char(168);
    b[11]=char(129);b[14]=char(255);b[16]=char(255);b[17]=char(255);b[22]=char(255);
    b[20]=0x7f;b[21]=char(255);
    b[23]=27;b[24]=0;b[25]=31;b[26]=char(192);b[27]=39;b[28]=char(192);b[29]=55;b[30]=char(128);
    const QString stamp=QStringLiteral("2026-11-24T21:00:00.123+01:00");
    auto s=replay(id,QStringLiteral("1"),QString::fromLatin1(a.toHex()),QString::fromLatin1(b.toHex()));
    CHECK(s.ready());
    auto anonymous=replay(SessionEvidence(),QStringLiteral("1"),QString::fromLatin1(a.toHex()),QString::fromLatin1(b.toHex()));
    CHECK(anonymous.ready()&&!anonymous.qualifiedPair()&&anonymous.extended80().size()==28&&anonymous.extended7d().size()==32);
    // A wall-clock correction must not make an otherwise valid receipt
    // disappear. Preserve the actual offsets, including a negative one.
    {
        const auto origin=QDateTime::fromString(stamp,Qt::ISODateWithMs);
        const auto later=origin.addMSecs(4000),earlier=origin.addMSecs(-3000);
        const QVector<double> recorded{0.0,origin.msecsTo(later)/1000.0,
            origin.msecsTo(earlier)/1000.0,1.0};
        const auto bounds=MemsStructuredSample::replayTimeRange(recorded);
        CHECK(bounds.minimum==-3.0&&bounds.maximum==4.0);
        CHECK(MemsStructuredSample::replayTimeDiscontinuity(recorded[1],recorded[2]));
        CHECK(!MemsStructuredSample::replayTimeDiscontinuity(recorded[2],recorded[3]));
        const auto earlierText=earlier.toString(Qt::ISODateWithMs);
        const auto afterClockChange=row(s,earlierText);
        CHECK(afterClockChange.texts.first()==earlierText);
        CHECK(afterClockChange.numbers.at(keys().indexOf(QStringLiteral("80x08_battery_voltage")))==13.8);
    }
    auto r=row(s,stamp);auto k=keys();
    CHECK(r.numbers.size()==k.size()&&r.texts.size()==k.size());
    auto col=[&](const char *name){return k.indexOf(QString::fromLatin1(name));};
    CHECK(r.numbers.at(col("80x08_battery_voltage"))==13.8);
    const auto rawOnly=row(anonymous,stamp);
    CHECK(rawOnly.numbers.at(col("na_throttle_voltage_raw"))==128);
    CHECK(qIsNaN(rawOnly.numbers.at(col("na_throttle_voltage_v_value"))));
    auto legacyTransport=anonymous;
    legacyTransport.setOrdinary19Transport(false);
    const auto legacyDecoded=row(legacyTransport,stamp);
    CHECK(qAbs(legacyDecoded.numbers.at(col("na_throttle_voltage_v_value"))-2.56)<1e-9);
    CHECK(legacyDecoded.numbers.at(col("na_idle_base_steps_value"))==0);
    CHECK(!legacyTransport.identifiedProfile()&&legacyTransport.firmwareName().empty());
    CHECK(rawOnly.numbers.at(col("na_dtc2_raw"))==64);
    CHECK(rawOnly.numbers.at(col("na_lambda_mv_value"))==840);
    QByteArray shortA=a.left(15),shortB=b.left(14);shortA[0]=15;shortB[0]=14;
    const auto shortSample=replay(SessionEvidence(),QStringLiteral("1"),QString::fromLatin1(shortA.toHex()),QString::fromLatin1(shortB.toHex()));
    const auto shortRow=row(shortSample,stamp);
    CHECK(shortSample.partialPair());
    CHECK(shortRow.numbers.at(col("na_sample_valid"))==1);
    CHECK(shortRow.numbers.at(col("na_throttle_voltage_raw"))==128);
    CHECK(qIsNaN(shortRow.numbers.at(col("na_idle_hot_raw"))));
    CHECK(qIsNaN(shortRow.numbers.at(col("na_dtc5_raw"))));
    CHECK(shortRow.numbers.at(col("na_lambda_mv_value"))==840);
    CHECK(qIsNaN(shortRow.numbers.at(col("na_idle_signed_rpm_value"))));
    CHECK(r.numbers.at(col("na_lambda_mv_value"))==840);
    CHECK(r.numbers.at(col("na_idle_error_rpm_value"))==-1);
    CHECK(r.numbers.at(col("na_injection_time_us_value"))==8);
    CHECK(r.numbers.at(col("na_tps_ref4_tps_value"))==55.5);
    QByteArray signedA=a,signedB=b;signedA[15]=8;signedB[19]=126;
    auto coherent=row(replay(id,QStringLiteral("1"),QString::fromLatin1(signedA.toHex()),QString::fromLatin1(signedB.toHex())),stamp);
    CHECK(coherent.numbers.at(col("na_idle_signed_rpm_value"))==-50);
    signedA[15]=9;
    auto inconsistent=row(replay(id,QStringLiteral("1"),QString::fromLatin1(signedA.toHex()),QString::fromLatin1(signedB.toHex())),stamp);
    CHECK(inconsistent.numbers.at(col("na_idle_signed_rpm_value"))==-50);
    CHECK(inconsistent.numbers.at(col("na_idle_signed_raw"))==126);
    CHECK(qIsNaN(r.numbers.at(col("na_ambient_c_value"))));
    CHECK(r.texts.at(col("na_ambient_c_value"))==I18n::text(29001));
    CHECK(r.texts.at(col("na_dtc2_raw")).contains(I18n::text(29019)));
    CHECK(r.numbers.at(col("na_dtc2_fault_bits"))==0);
    CHECK(r.numbers.at(col("na_dtc2_state_bits"))==64);
    CHECK(qIsNaN(r.numbers.at(col("na_dtc3_fault_bits"))));
    const auto isolated=replay(id,QStringLiteral("0"),QStringLiteral("040BB84B"),QString());
    CHECK(isolated.incompleteReceipt()&&!isolated.ready()&&isolated.frame80().size==4);
    const auto isolatedRow=row(isolated,stamp);
    CHECK(isolatedRow.numbers.at(col("na_sample_valid"))==0);
    CHECK(isolatedRow.numbers.at(col("80x01-02_engine-rpm"))==3000);
    CHECK(isolatedRow.numbers.at(col("80x03_coolant_temp"))==20);
    CHECK(qIsNaN(isolatedRow.numbers.at(col("7dx01_ignition_switch"))));
    CHECK(!replay(id,QStringLiteral("0"),QStringLiteral("040BB84B"),QStringLiteral("0200")).hasReceivedFrame());
    CHECK(!replay(id,QStringLiteral("0"),QStringLiteral("050BB84B"),QString()).hasReceivedFrame());
    auto invalid=row(replay(id,QStringLiteral("1"),QStringLiteral("1C"),QString::fromLatin1(b.toHex())),stamp);
    CHECK(invalid.numbers.at(col("na_sample_valid"))==0);
    CHECK(invalid.numbers.at(col("na_lambda_mv_value"))==840);
    CHECK(qIsNaN(invalid.numbers.at(col("80x01-02_engine-rpm"))));
    for(const auto &flag:{QStringLiteral("0"),QStringLiteral("1")}){
        for(const auto &bad:{QString(),QStringLiteral("050BB84B"),QStringLiteral("ZZ"),QStringLiteral("00")}){
            const auto one=replay(id,flag,QStringLiteral("040BB84B"),bad);
            CHECK(one.incompleteReceipt()&&!one.ready()&&one.frame80().size==4&&!one.frame7d().bytes);
            CHECK(row(one,stamp).numbers.at(col("80x01-02_engine-rpm"))==3000);
            const auto other=replay(id,flag,bad,QString::fromLatin1(b.toHex()));
            CHECK(other.incompleteReceipt()&&!other.ready()&&!other.frame80().bytes&&other.frame7d().size==32);
            CHECK(row(other,stamp).numbers.at(col("na_lambda_mv_value"))==840);
            CHECK(!replay(id,flag,bad,bad).hasReceivedFrame());
        }
    }
    {
        const auto ha=QStringLiteral("040BB84B"),hb=QString::fromLatin1(b.toHex());
        const auto together=replayTimedReceipts(id,ha,100,hb,100);
        CHECK(together.size()==1&&together[0].ready()&&together[0].rawPairReceivedAt()==100);
        const auto apart=replayTimedReceipts(id,ha,100,hb,200);
        CHECK(apart.size()==2&&!apart[0].ready()&&!apart[1].ready());
        CHECK(apart[0].frame80().size==4&&!apart[0].frame7d().bytes&&apart[0].rawPairReceivedAt()==100);
        CHECK(apart[1].frame7d().size==32&&!apart[1].frame80().bytes&&apart[1].rawPairReceivedAt()==200);
        const auto aOnly=replayTimedReceipts(id,ha,100,QStringLiteral("GG"),200);
        CHECK(aOnly.size()==1&&aOnly[0].frame80().size==4&&!aOnly[0].ready());
        const auto bOnly=replayTimedReceipts(id,ha,0,hb,200);
        CHECK(bOnly.size()==1&&bOnly[0].frame7d().size==32&&!bOnly[0].ready());
        CHECK(replayTimedReceipts(id,ha,0,hb,0).empty());
        CHECK(replayTimedReceipts(id,QStringLiteral("02"),100,QStringLiteral("GG"),200).empty());
    }
    // Complete sample without the optional trace: retain values and raw DTC,
    // without synthesizing packet hex or a confirmed interpretation.
    mems_data complete{};complete.engine_rpm=900;complete.battery_voltage=138;
    complete.dtc2=64;complete.throttle_pot=128;complete.lambda_voltage=168;complete.idle_speed_offset=126;
    auto noCapture=id;noCapture.discardPair();
    const auto fallback=row(noCapture,stamp,&complete);
    CHECK(fallback.numbers.at(col("80x01-02_engine-rpm"))==900);
    CHECK(fallback.numbers.at(col("na_throttle_voltage_raw"))==128);
    CHECK(fallback.numbers.at(col("na_dtc2_raw"))==64);
    CHECK(fallback.numbers.at(col("na_dtc2_fault_bits"))==0);
    CHECK(fallback.numbers.at(col("na_dtc2_state_bits"))==64);
    CHECK(qAbs(fallback.numbers.at(col("na_throttle_voltage_v_value"))-128*5.0/255.0)<1e-9);
    CHECK(fallback.numbers.at(col("na_lambda_mv_value"))==840);
    CHECK(fallback.numbers.at(col("na_idle_signed_rpm_value"))==-50);
    QStringList stored;
    for(const auto &f:LogV2::fields(noCapture,stamp.toStdString(),&complete))
        stored<<QString::fromStdString(f.value);
    const auto reread=rowFromRecordedComplete(noCapture,stamp,stored);
    CHECK(reread.numbers.at(col("80x01-02_engine-rpm"))==900);
    CHECK(reread.numbers.at(col("na_dtc2_raw"))==64);
    CHECK(reread.texts.at(col("na_dtc2_availability"))==I18n::text(29069));
    CHECK(reread.numbers.at(col("na_dtc2_fault_bits"))==0);
    CHECK(reread.numbers.at(col("na_dtc2_state_bits"))==64);
    CHECK(reread.numbers.at(col("na_lambda_mv_value"))==840);
    CHECK(reread.numbers.at(col("na_idle_signed_rpm_value"))==-50);
    CHECK(qAbs(reread.numbers.at(col("na_throttle_voltage_v_value"))-128*5.0/255.0)<1e-9);
    CHECK(reread.numbers.at(col("na_idle_error_rpm_value"))==-32768);
    stored[col("na_throttle_voltage_availability")]=QStringLiteral("unverified");
    CHECK(qIsNaN(rowFromRecordedComplete(noCapture,stamp,stored).numbers.at(col("na_throttle_voltage_v_value"))));
    stored[col("na_dtc2_availability")]=QStringLiteral("unverified");
    const auto historical=rowFromRecordedComplete(noCapture,stamp,stored);
    CHECK(historical.numbers.at(col("na_dtc2_raw"))==64);
    CHECK(qIsNaN(historical.numbers.at(col("na_dtc2_fault_bits"))));
    // Ordinary schema preserves every existing V2 column and adds legacy channels.
    const auto genericKeys=keys(true);
    // Qt 5.15.2 QList::operator== instantiates the removed MSVC stdext
    // checked iterator on newer toolsets. Compare every prefix entry
    // directly, preserving the original size, order and equality contract.
    CHECK(genericKeys.size()>=k.size());
    for(int i=0;i<k.size();++i)CHECK(genericKeys.at(i)==k.at(i));
    const auto minimal=replay(SessionEvidence{},QStringLiteral("1"),QStringLiteral("030384"),QStringLiteral("060000000004"));
    CHECK(minimal.ready()&&minimal.partialPair()&&!minimal.qualifiedPair());
    const auto minimalRow=row(minimal,stamp,nullptr,true);
    CHECK(minimalRow.numbers.at(genericKeys.indexOf(QStringLiteral("80x01-02_engine-rpm")))==900);
    CHECK(qIsNaN(minimalRow.numbers.at(genericKeys.indexOf(QStringLiteral("80x08_battery_voltage")))));
    CHECK(minimalRow.numbers.at(genericKeys.indexOf(QStringLiteral("na_dtc2_raw")))==4);
    CHECK(qIsNaN(minimalRow.numbers.at(genericKeys.indexOf(QStringLiteral("na_dtc3_raw")))));
    CHECK(genericKeys.indexOf(QStringLiteral("7dx1F_uk1C"))>=0);
    CHECK(genericKeys.indexOf(QStringLiteral("80x09_throttle_pot"))>=0);
    // The known decoder schema is not an exact header-order requirement.
    // Reordered metadata, omitted optional fields and additive columns do
    // not hide an intact original packet. Duplicate identities are rejected.
    for(bool legacy:{false,true}){
        const QStringList header{QStringLiteral("extra"),QStringLiteral("na_frame7d_hex"),
            QStringLiteral("na_timestamp"),QStringLiteral("time"),QStringLiteral("na_sample_valid"),
            QStringLiteral("na_frame80_hex")};
        const auto order=replayColumnOrder(header,legacy);
        CHECK(order.size()==keys(legacy).size()+1);
        const auto ordered=replayOrderedFields({QStringLiteral("42"),QStringLiteral("060000000004"),
            stamp,stamp,QStringLiteral("1"),QStringLiteral("030384")},order);
        CHECK(ordered.size()==order.size()&&ordered.at(2)==QStringLiteral("1"));
        const auto restored=row(replay(SessionEvidence{},ordered.at(2),ordered.at(3),ordered.at(4)),stamp,nullptr,legacy);
        CHECK(restored.numbers.at(keys(legacy).indexOf(QStringLiteral("80x01-02_engine-rpm")))==900);
        CHECK(restored.numbers.at(keys(legacy).indexOf(QStringLiteral("na_dtc2_raw")))==4);
        QStringList duplicate=header;duplicate<<QStringLiteral("na_timestamp");
        CHECK(replayColumnOrder(duplicate,legacy).isEmpty());
        QStringList missing=header;missing.removeLast();
        CHECK(replayColumnOrder(missing,legacy).isEmpty());
        CHECK(replayOrderedFields({QStringLiteral("42"),QStringLiteral("060000000004"),stamp,stamp,QStringLiteral("1")},order).isEmpty());
    }
    const auto genericRow=row(anonymous,stamp,nullptr,true);
    CHECK(genericRow.numbers.size()==genericKeys.size());
    CHECK(genericRow.numbers.at(genericKeys.indexOf(QStringLiteral("7dx06_lambda_voltage")))==840);
    complete.dtc0=0x23;complete.dtc1=0xA6;
    QStringList ordinaryStored;
    for(const auto &f:LogV2::fields(SessionEvidence{},stamp.toStdString(),&complete,true))
        ordinaryStored<<QString::fromStdString(f.value);
    const auto ordinaryReplay=rowFromRecordedComplete(SessionEvidence{},stamp,ordinaryStored,true);
    CHECK(ordinaryReplay.numbers.at(genericKeys.indexOf(QStringLiteral("80x01-02_engine-rpm")))==900);
    CHECK(ordinaryReplay.numbers.at(genericKeys.indexOf(QStringLiteral("7dx06_lambda_voltage")))==840);
    CHECK(qIsNaN(ordinaryReplay.numbers.at(genericKeys.indexOf(QStringLiteral("na_dtc2_fault_bits")))));
    CHECK(ordinaryReplay.numbers.at(genericKeys.indexOf(QStringLiteral("na_dtc0_fault_bits")))==3);
    CHECK(ordinaryReplay.numbers.at(genericKeys.indexOf(QStringLiteral("na_dtc1_fault_bits")))==0xA2);
    CHECK(ordinaryReplay.numbers.at(genericKeys.indexOf(QStringLiteral("na_dtc1_unknown_bits")))==4);
    const auto ordinary19=identity(QStringLiteral("KBHBG009"),QStringLiteral("90000901"));
    complete.dtc2=4;complete.dtc3=5;complete.dtc4=0;complete.dtc5=6;
    complete.ambient_temp=255;complete.fuel_temp=255;
    complete.throttle_angle=10;complete.uk1=128;complete.idle_switch=16;
    complete.closed_loop=2;complete.short_term_fuel_trim=103;
    complete.long_term_fuel_trim=129;complete.uk2=143;complete.idle_hot=32;
    complete.ignition_advance2=48;complete.ignition_advance_offset=0;
    complete.uk5=0;complete.ignition_switch=64;
    complete.idle_set_point=0;complete.idle_speed_offset=64;
    complete.idle_error2=0x7f;complete.uk10=0xff;complete.uk1C=7;
    complete.uk11=complete.uk13=complete.uk15=complete.uk1A=42;
    complete.uk12=complete.uk14=complete.uk16=complete.uk1B=128;
    const auto live19=row(ordinary19,stamp,&complete,true);
    auto col19=[&](const char *name){return genericKeys.indexOf(QString::fromLatin1(name));};
    CHECK(live19.numbers.at(col19("na_dtc2_fault_bits"))==4);
    CHECK(live19.numbers.at(col19("na_dtc3_fault_bits"))==1);
    CHECK(live19.numbers.at(col19("na_dtc3_state_bits"))==4);
    CHECK(live19.numbers.at(col19("na_dtc5_fault_bits"))==6);
    CHECK(live19.numbers.at(col19("na_injection_time_us_value"))==8);
    CHECK(live19.numbers.at(col19("na_idle_error_rpm_value"))==-1);
    CHECK(qAbs(live19.numbers.at(col19("na_learn_voltage_v_value"))-14.3)<1e-9);
    CHECK(live19.numbers.at(col19("na_tps_ref4_tps_value"))==42.5);
    QStringList stored19;
    for(const auto &f:LogV2::fields(ordinary19,stamp.toStdString(),&complete,true))
        stored19<<QString::fromStdString(f.value);
    const auto replay19=rowFromRecordedComplete(ordinary19,stamp,stored19,true);
    CHECK(replay19.numbers.at(col19("na_dtc2_fault_bits"))==4);
    CHECK(replay19.numbers.at(col19("na_dtc3_state_bits"))==4);
    CHECK(replay19.numbers.at(col19("na_dtc5_fault_bits"))==6);
    CHECK(replay19.numbers.at(col19("na_injection_time_us_value"))==8);
    CHECK(replay19.numbers.at(col19("na_idle_error_rpm_value"))==-1);
    CHECK(replay19.numbers.at(col19("na_tps_ref4_tps_value"))==42.5);
    for(const char *key:{"na_ignition_adjustment_deg_value","na_ignition_adjustment_min_deg_value","na_ignition_adjustment_max_deg_value",
                        "na_ignition_on_value","na_ignition_off_value","na_idle_amplitude_rpm_value","7dx14-15_idle_error_hot_corrected"})
        CHECK(replay19.numbers.at(col19(key))==live19.numbers.at(col19(key)));
    CHECK(replay19.numbers.at(col19("na_ignition_adjustment_deg_value"))==0);
    CHECK(replay19.numbers.at(col19("na_ignition_on_value"))==1);
    CHECK(replay19.numbers.at(col19("na_idle_amplitude_rpm_value"))==1600);
    for(const auto *key:{"80x04_ambient_temp","80x06_fuel_temp"}){
        CHECK(qIsNaN(live19.numbers.at(col19(key))));
        CHECK(qIsNaN(replay19.numbers.at(col19(key))));
    }
    CHECK(replay19.numbers.at(col19("na_ambient_raw"))==255);
    CHECK(replay19.numbers.at(col19("na_fuel_raw"))==255);
    CHECK(replay19.numbers.at(col19("7dx02_throttle_angle"))==10); // raw channel
    CHECK(replay19.numbers.at(col19("na_throttle_angle_deg_value"))==5);
    CHECK(replay19.numbers.at(col19("na_pn_input_value"))==1);
    CHECK(replay19.numbers.at(col19("na_idle_contact_value"))==0);
    CHECK(replay19.numbers.at(col19("na_closed_loop_value"))==1);
    CHECK(replay19.numbers.at(col19("na_lambda_correction_percent_value"))==3);
    SessionEvidence partial19;partial19.setOrdinary19Transport(true);
    std::uint8_t partial80[12]={12,0,0,74,255,76,255,101,120,10,16,128};
    std::uint8_t partial7d[13]={13,64,10,255,145,0,87,255,255,1,2,129,103};
    CHECK(partial19.observeRawPair(partial80,12,partial7d,13,1));
    const auto partialValues=MemsPartial::values(partial19);
    CHECK(partialValues.value(QStringLiteral("ambient_raw")).toUInt()==255);
    CHECK(partialValues.value(QStringLiteral("fuel_temp_raw")).toUInt()==255);
    CHECK(!partialValues.contains(QStringLiteral("ambient_c"))&&!partialValues.contains(QStringLiteral("fuel_temp_c")));
    CHECK(partialValues.value(QStringLiteral("throttle_deg")).toDouble()==5);
    CHECK(partialValues.value(QStringLiteral("closed_loop")).toBool());
    CHECK(partialValues.contains(QStringLiteral("throttle_closed"))&&!partialValues.value(QStringLiteral("throttle_closed")).toBool());
    CHECK(partialValues.value(QStringLiteral("pn_input")).toBool());
    CHECK(partialValues.value(QStringLiteral("injection_time_us")).toInt()==8);
    CHECK(partialValues.value(QStringLiteral("lambda_correction_percent")).toInt()==3);
    for(const auto &key:{"ambient_raw","fuel_temp_raw","throttle_angle_raw","closed_loop","throttle_closed","pn_input","injection_time_us","lambda_correction_percent"})
        CHECK(MemsPartial::keys().contains(QString::fromLatin1(key)));
    CHECK(replay19.numbers.at(col19("7dx14-15_idle_error_hot_corrected"))==-1);
    CHECK(qIsNaN(replay19.numbers.at(col19("na_fan_request_raw"))));
    // Older files may not have the additive columns. Rebuild them from
    // the original raw fields; do not use the historical incorrect error.
    auto old19=stored19;
    for(int i=0;i<genericKeys.size();++i)
        if(genericKeys[i].startsWith(QStringLiteral("na_ignition_adjustment"))||genericKeys[i].startsWith(QStringLiteral("na_ignition_on"))||
           genericKeys[i].startsWith(QStringLiteral("na_fan_request")))old19[i].clear();
    old19[col19("7dx14-15_idle_error_hot_corrected")]=QStringLiteral("999");
    old19[col19("80x04_ambient_temp")]=QStringLiteral("200");
    old19[col19("80x06_fuel_temp")]=QStringLiteral("200");
    const auto oldReplay=rowFromRecordedComplete(ordinary19,stamp,old19,true);
    CHECK(oldReplay.numbers.at(col19("na_ignition_adjustment_deg_value"))==0);
    CHECK(oldReplay.numbers.at(col19("7dx14-15_idle_error_hot_corrected"))==-1);
    CHECK(qIsNaN(oldReplay.numbers.at(col19("80x04_ambient_temp"))));
    CHECK(qIsNaN(oldReplay.numbers.at(col19("80x06_fuel_temp"))));
    CHECK(qIsNaN(oldReplay.numbers.at(col19("na_fan_request_raw"))));
    complete.uk1B=0;
    CHECK(row(ordinary19,stamp,&complete,true).numbers.at(col19("na_tps_ref4_tps_value"))==42.0);
    SessionEvidence live19Anonymous;live19Anonymous.setOrdinary19Transport(true);
    const auto anonymousLive=row(live19Anonymous,stamp,&complete,true);
    auto collision=identity(QStringLiteral("ACNMP001"),QStringLiteral("9A000102"));
    CHECK(collision.identifiedProfile());
    collision.setOrdinary19Transport(true);
    CHECK(!collision.identifiedProfile()&&collision.readingProfile().generic());
    const auto collisionRow=row(collision,stamp,&complete,true);
    CHECK(collisionRow.numbers.at(col19("na_injection_time_us_value"))==anonymousLive.numbers.at(col19("na_injection_time_us_value")));
    CHECK(collisionRow.numbers.at(col19("na_idle_error_rpm_value"))==anonymousLive.numbers.at(col19("na_idle_error_rpm_value")));
    CHECK(anonymousLive.numbers.at(col19("na_injection_time_us_value"))==8);
    CHECK(anonymousLive.numbers.at(col19("na_idle_error_rpm_value"))==-1);
    CHECK(anonymousLive.numbers.at(col19("na_tps_ref4_tps_value"))==42.0);
    const auto fieldOnly=identity(QStringLiteral("KBHBG010"),QStringLiteral("90001001"));
    const auto fieldRow=row(fieldOnly,stamp,&complete,true);
    CHECK(fieldRow.numbers.at(col19("na_injection_time_us_value"))==8);
    CHECK(qIsNaN(fieldRow.numbers.at(col19("na_idle_error_rpm_value"))));
    CHECK(qIsNaN(row(SessionEvidence{},stamp,&complete,true).numbers.at(col19("na_injection_time_us_value"))));
    for(const QString &key:k)if(key.startsWith(QStringLiteral("na_")))CHECK(!label(key).isEmpty());
    CHECK(label(QStringLiteral("na_tps_ref4_tps_value")).contains(QStringLiteral("TPS")));
    // A localized label already containing its unit must not duplicate it.
    CHECK(label(QStringLiteral("na_learn_voltage_v_value")).count(QStringLiteral("(V)"))==1);
    CHECK(label(QStringLiteral("na_injection_time_us_value")).count(QStringLiteral("(µs)"))==1);
    CHECK(label(QStringLiteral("na_tps_ref4_tps_value")).endsWith(QStringLiteral(" (TPS)")));
    CHECK(label(QStringLiteral("na_idle_hot_steps_value")).endsWith(QStringLiteral(" (")+I18n::text(29065)+QLatin1Char(')')));
    CHECK(label(QStringLiteral("na_ambient_c_value")).endsWith(QStringLiteral(" (°C)")));
    std::cout<<"MEMS16NA_ANALYSIS_QT_OK: V2 replay, identity, 13.8 V, 840 mV, TPS, gaps, DTC state, labels\n";
}
