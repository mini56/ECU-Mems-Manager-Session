#include <QCoreApplication>
#include <QDebug>
#include <QSet>
#include <algorithm>
#include <cstdio>
#include "mems2jprotocol.h"
#include "testbook2jsensors.h"
#include "mems2jworkshop.h"
#include "ecureconnectpolicy.h"
#include "mems_structured_sample_qt.h"

// No hardware required. These are synthetic vectors, not captured ECU replies.
int main(int argc, char **argv)
{
    QCoreApplication app(argc,argv);
    auto require=[](bool ok, const char *name) -> bool {
        if (!ok) {
            std::fprintf(stderr, "FAIL MEMS 2J: %s\n", name);
            std::fflush(stderr);
        }
        return ok;
    };
    using namespace Mems2JProtocol;
    bool ok=true;
    // Interactive 2J: parsing, dispatch and reply correlation are separate.
    for(int service:{0x21,0x33})for(int id=0;id<256;++id){
        const QByteArray command=QByteArray(1,char(service))+QByteArray(1,char(id));
        ok&=require(parseInteractiveRequest(QString::fromLatin1(command.toHex(' ')))==command&&
            interactiveReadPrefix(command)==QByteArray(1,char(service+0x40))+command.mid(1),
            "interactive read or result identifier and reply prefix preserved");
    }
    for(const char *bad:{"","2","21 gg","0x2106","210"})
        ok&=require(parseInteractiveRequest(QString::fromLatin1(bad)).isEmpty(),
                    "interactive malformed syntax rejected");
    for(const char *unsupported:{"30 b2","23 00"})
        ok&=require(!interactiveSupportedRequest(parseInteractiveRequest(QString::fromLatin1(unsupported))),
                    "interactive established actuator and memory structure safeguards preserved");
    // All service bytes without a dedicated route can be examined on the
    // exclusive raw path, rather than being refused by a service list.
    for(int service=0;service<256;++service){
        const QByteArray request(1,char(service));
        if(service==0x23)continue; // address/length must be present
        ok&=require(interactiveSupportedRequest(request),"interactive arbitrary service identifier accepted");
        if(interactiveReadPrefix(request).isEmpty()&&!interactiveMaintenanceRequest(request))
            ok&=require(interactiveExperimentalRequest(request)&&!interactiveRequiresConfirmation(request),
                "interactive raw path has no per-command actuator confirmation");
    }
    for(const auto &request:{QByteArray::fromHex("31e50102"),QByteArray::fromHex("30e701"),
        QByteArray::fromHex("32f9"),QByteArray::fromHex("2ef10102"),
        QByteArray::fromHex("21"),QByteArray::fromHex("33")})
        ok&=require(interactiveSupportedRequest(request)&&interactiveExperimentalRequest(request)&&
            !interactiveRequiresConfirmation(request),
            "interactive experimental payload has a raw route without the actuator dialog");
    ok&=require(interactiveExperimentalPrefix(QByteArray::fromHex("31e50102"))==QByteArray::fromHex("71")&&
        interactiveExperimentalPrefix(QByteArray::fromHex("3f")).isEmpty()&&
        interactiveExperimentalPrefix(QByteArray::fromHex("fe")).isEmpty()&&
        interactiveSupportedRequest(QByteArray(255,char(0xfe)))&&
        !interactiveSupportedRequest(QByteArray(256,char(0xfe)))&&
        !interactiveSupportedRequest(QByteArray()),
        "interactive raw correlation and physical frame-size bounds");
    ok&=require(interactiveReadPrefix(QByteArray::fromHex("3e"))==QByteArray::fromHex("7e")&&
        interactiveReadPrefix(QByteArray::fromHex("2300000001"))==QByteArray::fromHex("63")&&
        interactiveMaintenanceRequest(QByteArray::fromHex("31c9"))&&
        interactiveMaintenanceRequest(QByteArray::fromHex("31cb")+QByteArray(15,char(0)))&&
        interactiveMaintenanceRequest(QByteArray::fromHex("20"))&&
        parseInteractiveRequest(QString(510,QLatin1Char('a'))).size()==255&&
        parseInteractiveRequest(QString(512,QLatin1Char('a'))).isEmpty(),
        "interactive variable payloads and dedicated diagnostic routes");
    ok&=require(frame(parseInteractiveRequest(QStringLiteral("21 06")))==QByteArray::fromHex("02210629"),
                "interactive example uses real 2J framing");
    // Manual measurement reads are not restricted to the automatic
    // acquisition packet shapes; partial fields must not be decoded.
    for(const auto *name:{"ADJMP002","ADJMP003","KMJ7P003","KMJ7V001","KSJBI009",
                          "KSJBP005","KSJBP007","KSJ3P008","KSJ3P010"}){
        const auto identity=QString::fromLatin1(name);
        auto windows=documentedRam2JReads(identity);
        windows.append(documentedDiscreteOutputRead(identity));
        windows.append(documentedIacControlRead(identity));
        windows.append(documentedStoredCoilResultRead(identity));
        for(const auto &window:windows){
            const auto full=ram2JReadPayload(window);
            if(full.isEmpty())continue;
            ok&=require(ram2JReadPayload(interactiveMeasurementWindow(identity,full))==full,
                "interactive exact observation window");
            for(int offset=0;offset<window.count;++offset){
                const auto part=ram2JReadPayload(Ram2JRead{window.address+quint32(offset),1,{}});
                const auto selected=interactiveMeasurementWindow(identity,part);
                ok&=require(ram2JReadPayload(selected)==part,
                    "interactive individual byte inside validated window");
                QVariantMap decoded;
                ok&=require(decodeRam2JRead(selected,QByteArray::fromHex("6300"),&decoded),
                    "interactive partial read preserves actual byte");
                for(const auto &field:selected.fields)
                    ok&=require(field.width==1&&field.address==selected.address,
                        "interactive partial read cannot invent a complete field");
            }
        }
    }
    // Valid raw read intervals do not depend on firmware identity or
    // a measurement definition. An unlabelled byte remains unlabelled.
    const auto rawRequest=QByteArray::fromHex("2300010001");
    const auto unmapped=interactiveMeasurementWindow(QStringLiteral("UNKNOWN"),rawRequest);
    ok&=require(unmapped.count==1&&unmapped.fields.isEmpty()&&ram2JReadPayload(unmapped)==rawRequest,
        "interactive unmapped memory interval accepted without projection");
    {
        Ram2JTracker tracker;
        QVariantMap values;
        ok&=require(tracker.beginInteractiveRead(QString(),unmapped,&values)==rawRequest&&tracker.waiting(),
            "interactive raw read requires no known ECU identity");
        ok&=require(tracker.beginInteractiveRead(QString(),unmapped,&values).isEmpty(),
            "interactive second request cannot replace outstanding address");
        ok&=require(!tracker.accept(QByteArray::fromHex("630102"),QString(),&values)&&tracker.waiting(),
            "wrong length does not complete raw read");
        ok&=require(!tracker.accept(QByteArray::fromHex("7f2378"),QString(),&values)&&tracker.waiting(),
            "pending response does not release raw read context");
        ok&=require(tracker.accept(QByteArray::fromHex("63ab"),QString(),&values)&&!tracker.waiting()&&
            values.value(QStringLiteral("_ram_packets")).toMap().value(QStringLiteral("2300010001")).toString()==QStringLiteral("63AB")&&
            values.value(QStringLiteral("_measurement_available")).toMap().isEmpty(),
            "actual raw bytes retained without invented measurements");
        ok&=require(tracker.beginInteractiveRead(QString(),unmapped,&values)==rawRequest&&
            tracker.accept(QByteArray::fromHex("7f2331"),QString(),&values)&&!tracker.waiting(),
            "ECU refusal is the actual terminal result of raw read");
        ok&=require(tracker.beginInteractiveRead(QString(),unmapped,&values)==rawRequest,
            "raw request can follow correlated terminal refusal");
        tracker.finishTimeout(true,&values);
        ok&=require(tracker.unresolved()&&tracker.beginInteractiveRead(QString(),unmapped,&values).isEmpty(),
            "raw timeout cannot authorize a second outstanding memory request");
    }
    for(const auto &pair:{qMakePair(QByteArray::fromHex("21e50102"),QByteArray::fromHex("61e5")),
        qMakePair(QByteArray::fromHex("33a001"),QByteArray::fromHex("73a0")),
        qMakePair(QByteArray::fromHex("1a9f"),QByteArray::fromHex("5a9f")),
        qMakePair(QByteArray::fromHex("22f190"),QByteArray::fromHex("62f190")),
        qMakePair(QByteArray::fromHex("1700"),QByteArray::fromHex("57")),
        qMakePair(QByteArray::fromHex("1800"),QByteArray::fromHex("58")),
        qMakePair(QByteArray::fromHex("1901"),QByteArray::fromHex("59"))})
        ok&=require(interactiveSupportedRequest(pair.first)&&interactiveReadPrefix(pair.first)==pair.second,
            "experimental diagnostic read accepts new identifier and correlates response");
    for(int id=0;id<256;++id){
        const QByteArray request=QByteArray(1,char(0x21))+QByteArray(1,char(id));
        ok&=require(interactiveSupportedRequest(request)&&
            interactiveReadPrefix(request)==QByteArray(1,char(0x61))+request.mid(1),
            "interactive ordinary diagnostic request needs no firmware identity");
    }
    for(const auto &request:{QByteArray::fromHex("2300000000"),
        QByteArray::fromHex("2300000023"),QByteArray::fromHex("23")})
        ok&=require(interactiveMeasurementWindow(QStringLiteral("ADJMP002"),request).count==0,
            "interactive invalid measurement window rejected before transport");
    // Interactive actuator requests must use the existing bounded tests.
    for(const auto &request:{discreteOutputRequest(0xa1,DiscreteOutputState::ForcedOn),
        discreteOutputRequest(0xa1,DiscreteOutputState::Normal),
        experimentalOutputRequest(0xb7,DiscreteOutputState::ForcedOff),
        purgeForceRequest(5000),purgeReleaseRequest(),iacForceRequest(100,200),iacReleaseRequest(),
        ignitionInjectionTestRequest(0xc1,2,4),ignitionInjectionTestRequest(0xc2,4,4),
        QByteArray::fromHex("31c8")})
        ok&=require(interactiveSupportedRequest(request)&&interactiveMaintenanceRequest(request)&&
            interactiveRequiresConfirmation(request),
            "interactive existing active function retains dedicated physical confirmation");
    for(const auto &request:{QByteArray::fromHex("30b1ff2711"),QByteArray::fromHex("30b2ffff00"),
        QByteArray::fromHex("30a101"),QByteArray::fromHex("31c100"),QByteArray::fromHex("31c207")})
        ok&=require(!interactiveSupportedRequest(request),"interactive invalid active parameter rejected");
    // T08-H: fresh reply parsing, no inference from a missing or unknown value.
    {
        for(int i=0;i<256;++i){
            QByteArray packet=QByteArray::fromHex("612400");packet[2]=char(i);
            QVariantMap report;
            ok&=require(appendImmobiliserSecurityReply(packet,&report)&&
                report.value("security_status_raw").toInt()==i&&
                report.contains("security_status")== (i<=2)&&
                (i>2||report.value("security_status").toInt()==i),
                "immobiliser security state preserves every received byte");
        }
        for(const auto &packet:{QByteArray(),QByteArray::fromHex("6124"),QByteArray::fromHex("61240100"),
                QByteArray::fromHex("610f01"),QByteArray::fromHex("7f2110")}){
            QVariantMap report;
            ok&=require(!appendImmobiliserSecurityReply(packet,&report)&&report.isEmpty(),
                "invalid or absent security reply is not insecure");
        }
        for(int i=0;i<256;++i){
            QByteArray packet=QByteArray::fromHex("610f00");packet[2]=char(i);
            QVariantMap report;
            ok&=require(appendImmobiliserInputReply(packet,&report)&&
                report.value("ignition_on").toBool()==bool(i&2)&&
                report.value("security_input_high").toBool()==bool(i&0x20)&&
                !report.contains("security_status"),"contact and line distinct from ECU security");
        }
        QVariantMap empty;
        ok&=require(!appendImmobiliserInputReply(QByteArray::fromHex("610f"),&empty)&&empty.isEmpty(),
            "absent contact and line not inferred");
        // A missing terminal reply after possible TX is ambiguous; an
        // unsent request and correlated terminal replies are not.
        for(const auto status:{ReplyStatus::Positive,ReplyStatus::Negative,
                              ReplyStatus::StoppedPositive,ReplyStatus::StoppedNegative,
                              ReplyStatus::Timeout}){
            for(bool sent:{false,true})
                ok&=require(immobiliserObservationUnresolved(status,sent)==
                    (sent&&status==ReplyStatus::Timeout),
                    "immobiliser observation reserves unresolved sent requests only");
        }
        // A terminal response received during cancellation is not a valid
        // observation. A refusal with a healthy transport is not an interruption.
        for(const auto status:{ReplyStatus::Positive,ReplyStatus::Negative,
                              ReplyStatus::StoppedPositive,ReplyStatus::StoppedNegative,
                              ReplyStatus::Timeout})
            for(bool sent:{false,true})
                for(bool stopped:{false,true})
                    ok&=require(immobiliserObservationInterrupted(status,sent,stopped)==
                        (stopped||status==ReplyStatus::StoppedPositive||
                         status==ReplyStatus::StoppedNegative||(sent&&status==ReplyStatus::Timeout)),
                        "immobiliser observation interruption classification");
        ok&=require(discreteOutputBit(immobiliserStatusObservationId())<0&&
            experimentalOutputBit(immobiliserStatusObservationId())<0,
            "immobiliser status host token is not an output command");
    }
    // T08: verification of protection after an authorised repair; no write.
    {
        const QVariantMap valid{{"security_status",2},{"security_status_raw",2},
            {"ignition_on",false},{"signal_test_acknowledged",true},
            {"signal_test_state",QStringLiteral("completed")},
            {"signal_test_result",3},{"signal_test_result_raw",3}};
        ok&=require(immobiliserProtectionObserved(valid),"secure ECU with confirmed valid signal");
        for(auto it=valid.cbegin();it!=valid.cend();++it){
            QVariantMap incomplete=valid;incomplete.remove(it.key());
            ok&=require(!immobiliserProtectionObserved(incomplete),"missing observation cannot confirm protection");
        }
        for(int state=0;state<256;++state){
            QVariantMap report=valid;
            report["security_status"]=state;report["security_status_raw"]=state;
            ok&=require(immobiliserProtectionObserved(report)==(state==2),"security state must be explicit Secure");
        }
        for(int result=0;result<256;++result){
            QVariantMap report=valid;
            report["signal_test_result"]=result;report["signal_test_result_raw"]=result;
            ok&=require(immobiliserProtectionObserved(report)==(result==3),"signal result must be explicit correct code");
        }
        for(const auto &key:{QStringLiteral("ignition_on"),QStringLiteral("interrupted"),QStringLiteral("recovery_required")}){
            QVariantMap report=valid;report[key]=true;
            ok&=require(!immobiliserProtectionObserved(report),"contact on or interrupted diagnostic cannot confirm protection");
        }
        QVariantMap noAck=valid;noAck["signal_test_acknowledged"]=false;
        ok&=require(!immobiliserProtectionObserved(noAck),"no acknowledgement cannot confirm protection");
        QVariantMap pending=valid;pending["signal_test_state"]=QStringLiteral("deadline");
        ok&=require(!immobiliserProtectionObserved(pending),"no final result cannot confirm protection");
        QVariantMap contradictory=valid;contradictory["security_status_raw"]=1;
        ok&=require(!immobiliserProtectionObserved(contradictory),"contradictory security report cannot confirm protection");
        contradictory=valid;contradictory["signal_test_result_raw"]=4;
        ok&=require(!immobiliserProtectionObserved(contradictory),"contradictory signal report cannot confirm protection");
    }
    // T07: all result bytes, unknown bits, exact selector/length and refusal.
    {
        for(int raw=0;raw<256;++raw){
            QByteArray packet=QByteArray::fromHex("73c800");packet[2]=char(raw);
            QVariantMap report;
            ok&=require(appendEcuSelfTest2JReply(packet,&report)&&
                report.value("ecu_self_test_raw").toInt()==raw&&
                report.value("ecu_self_test_rom_failure_flag").toBool()==bool(raw&1)&&
                report.value("ecu_self_test_analog_failure_flag").toBool()==bool(raw&4)&&
                report.value("ecu_self_test_unknown_bits").toInt()==(raw&0xfa)&&
                !report.contains("ecu_self_test_pass"),"C8 flags and unknown bits without success inference");
        }
        for(const auto &packet:{QByteArray::fromHex("73c8"),QByteArray::fromHex("73c000"),
                               QByteArray::fromHex("73c80000"),QByteArray::fromHex("7f3310")}){
            QVariantMap report;
            ok&=require(!appendEcuSelfTest2JReply(packet,&report)&&report.isEmpty(),"C8 malformed payload has no result");
        }
        const auto run=[&](ReplyStatus status,const char *hex,bool cancelled){
            int calls=0;
            auto report=readEcuSelfTest2JResult([&](const QByteArray &request,const QByteArray &prefix,int timeout,QByteArray *reply){
                ++calls;
                ok&=require(request==QByteArray::fromHex("33c8")&&prefix==QByteArray::fromHex("73c8")&&timeout==400,
                    "C8 result only; no active start");
                *reply=QByteArray::fromHex(hex);return status;
            },[&](){return cancelled;});
            ok&=require(calls==(cancelled?0:1),"C8 one request at most");
            return report;
        };
        const auto zero=run(ReplyStatus::Positive,"73c800",false);
        ok&=require(zero.value("ecu_self_test_read_state").toString()=="received"&&zero.contains("ecu_self_test_raw"),
            "C8 received zero is not a completion verdict");
        const auto refusal=run(ReplyStatus::Negative,"7f3310",false);
        ok&=require(refusal.value("ecu_self_test_read_state").toString()=="refused"&&
            refusal.value("ecu_self_test_nrc").toInt()==0x10&&!refusal.contains("ecu_self_test_raw"),"C8 refusal is not a test result");
        for(const auto &report:{run(ReplyStatus::Positive,"73c8",false),
                                run(ReplyStatus::Timeout,"",false),
                                run(ReplyStatus::StoppedPositive,"73c805",false),
                                run(ReplyStatus::Positive,"73c805",true)})
            ok&=require(!report.contains("ecu_self_test_raw"),"C8 no result on malformed, timeout or interruption");
    }
    // T07: manual checksum sequencing; no start on stale/missing RPM,
    // refusal, cancellation or absent confirmation. No retry on ambiguity.
    {
        struct Step{const char *request;ReplyStatus status;const char *reply;bool sent;};
        const Step stopped={"2109",ReplyStatus::Positive,"61090000",true};
        const Step running={"2109",ReplyStatus::Positive,"61090001",true};
        const Step ack={"31c8",ReplyStatus::Positive,"71c8",true};
        const Step result={"33c8",ReplyStatus::Positive,"73c805",true};
        const auto run=[&](bool confirmed,QList<Step> script){
            int calls=0;
            auto report=runEcuRomChecksum2J(confirmed,
                [&](const QByteArray &request,const QByteArray &prefix,int timeout,QByteArray *reply,bool *sent){
                    if(calls>=script.size()){ok&=require(false,"T07 unexpected extra request");return ReplyStatus::Timeout;}
                    const auto step=script.at(calls++);
                    ok&=require(request==QByteArray::fromHex(step.request)&&
                        prefix==QByteArray::fromHex(request==QByteArray::fromHex("2109")?"6109":
                            request==QByteArray::fromHex("31c8")?"71c8":"73c8")&&timeout>0,"T07 ordered request");
                    *reply=QByteArray::fromHex(step.reply);if(sent)*sent=step.sent;return step.status;
                },[](){return false;});
            ok&=require(calls==script.size(),"T07 no missing or repeated request");
            return report;
        };
        ok&=require(run(false,{}).value("ecu_self_test_start_state").toString()=="not_confirmed","T07 explicit confirmation required");
        for(const auto &speed:{running,Step{"2109",ReplyStatus::Timeout,"",true},Step{"2109",ReplyStatus::Positive,"610900",true}})
            ok&=require(run(true,{speed}).value("ecu_self_test_start_state").toString()=="engine_stop_not_confirmed","T07 fresh zero RPM required");
        const auto complete=run(true,{stopped,ack,result});
        ok&=require(complete.value("ecu_self_test_start_acknowledged").toBool()&&
            complete.value("ecu_self_test_raw").toInt()==5&&!complete.contains("ecu_self_test_pass"),
            "T07 receipt and result distinct, no success verdict");
        const auto refused=run(true,{stopped,{"31c8",ReplyStatus::Negative,"7f3110",true}});
        ok&=require(refused.value("ecu_self_test_start_state").toString()=="refused"&&
            !refused.value("ecu_self_test_start_uncertain").toBool()&&!refused.contains("ecu_self_test_raw"),"T07 refusal terminal");
        const auto ambiguous=run(true,{stopped,{"31c8",ReplyStatus::Timeout,"",true}});
        ok&=require(ambiguous.value("ecu_self_test_start_uncertain").toBool()&&!ambiguous.contains("ecu_self_test_raw"),"T07 ambiguous start no further request");
        const auto interrupted=run(true,{stopped,{"31c8",ReplyStatus::StoppedPositive,"71c8",true}});
        ok&=require(interrupted.value("ecu_self_test_start_state").toString()=="interrupted"&&
            !interrupted.contains("ecu_self_test_raw"),"T07 interruption no result request");
    }
    static_assert(immobiliserAssociationId()!=globalActuatorReleaseId()&&
        immobiliserAssociationId()!=immobiliserStatusObservationId(),"Distinct host transaction selectors");
    // Normal 5AS association uses the ECU learning routine and C0 result,
    // not the diagnostic-only C0 start. Verify no second learning request.
    {
        for(int mode=0;mode<5;++mode){
            qint64 clock=0;int calls=0;QVariantMap report;
            runImmobiliserSignalTest([&](const QByteArray &request,const QByteArray &prefix,int timeout,QByteArray *reply){
                const int step=calls++;
                ok&=require(request==QByteArray::fromHex(step==0?"31d1":"33c0")&&
                    prefix==QByteArray::fromHex(step==0?"71d1":"73c0")&&timeout>0&&timeout<=400,
                    "5AS association sends one normal learn start then correlated result reads");
                clock+=10;
                if(step==0){
                    if(mode==1){*reply=QByteArray::fromHex("7f3110");return ReplyStatus::Negative;}
                    if(mode==2)return ReplyStatus::Timeout;
                    *reply=QByteArray::fromHex("71d1");return ReplyStatus::Positive;
                }
                if(mode==3)return ReplyStatus::Timeout;
                *reply=QByteArray::fromHex(mode==4||step==1?"73c007":"73c003");
                return ReplyStatus::Positive;
            },[&](){return clock;},[&](int ms){clock+=ms;return true;},[](){return false;},&report,true);
            ok&=require((report.value("signal_test_state").toString()=="completed")==(mode==0)&&
                (report.value("signal_test_result",-1).toInt()==3)==(mode==0),
                "5AS association only reports a final result from the actual ECU reply");
            if(mode==1||mode==2)ok&=require(calls==1,"refused or unresolved learn start is never retried");
            if(mode==3)ok&=require(calls==2,"unresolved result is never retried");
            if(mode==4)ok&=require(clock<=5010&&!report.contains("signal_test_result"),"learning deadline is bounded");
        }
    }
    // T08-I: scripted signal observations; no physical ECU or serial port.
    {
        for(int i=0;i<256;++i){
            QByteArray packet=QByteArray::fromHex("73c000");packet[2]=char(i);
            int value=-1;
            ok&=require(immobiliserSignalResult(packet,&value)&&value==i,"C0 preserves raw result byte");
        }
        int value=-1;
        ok&=require(!immobiliserSignalResult(QByteArray::fromHex("73c0"),&value)&&
            !immobiliserSignalResult(QByteArray::fromHex("73c101"),&value)&&
            !immobiliserSignalResult(QByteArray::fromHex("73c00100"),&value)&&value==-1,
            "C0 rejects wrong selector or length");
        struct Step{QByteArray request;ReplyStatus status;QByteArray response;};
        const auto make=[](const char *request,ReplyStatus status,const char *response){
            return Step{QByteArray::fromHex(request),status,QByteArray::fromHex(response)};
        };
        const auto ack=make("31c0",ReplyStatus::Positive,"71c0");
        const auto pending=make("33c0",ReplyStatus::Positive,"73c007");
        const auto busy=make("33c0",ReplyStatus::Negative,"7f3310");
        const auto run=[&](QList<Step> script,bool repeatLast=false,int cancelAt=-1){
            QVariantMap report;
            qint64 clock=0;int calls=0;
            runImmobiliserSignalTest([&](const QByteArray &request,const QByteArray &prefix,int timeout,QByteArray *reply){
                const int index=calls++;
                ok&=require(!script.isEmpty()&&(index<script.size()||repeatLast),"C0 no unexpected repeated request");
                if(script.isEmpty()||(index>=script.size()&&!repeatLast))return ReplyStatus::Timeout;
                const auto step=script.at(qMin(index,script.size()-1));
                ok&=require(request==step.request&&prefix==QByteArray::fromHex(index==0?"71c0":"73c0")&&
                    timeout>0&&timeout<=400,"C0 order, exact correlated response and bounded RX");
                *reply=step.response;clock+=10;
                return step.status;
            },[&](){return clock;},[&](int ms){clock+=ms;return true;},
                [&](){return cancelAt>=0&&clock>=cancelAt;},&report);
            report.insert("test_calls",calls);report.insert("test_clock",clock);
            return report;
        };
        for(int i=0;i<7;++i){
            auto final=make("33c0",ReplyStatus::Positive,"73c000");final.response[2]=char(i);
            const auto report=run({ack,busy,pending,final});
            ok&=require(report.value("signal_test_state").toString()=="completed"&&
                report.value("signal_test_result").toInt()==i&&report.value("signal_test_pending_seen").toBool()&&
                report.value("test_calls").toInt()==4,"C0 waits for actual final result, no repeated start");
        }
        for(const auto &start:{make("31c0",ReplyStatus::Negative,"7f3110"),make("31c0",ReplyStatus::Timeout,""),
            make("31c0",ReplyStatus::Positive,"71c000")}){
            const auto report=run({start});
            ok&=require(!report.contains("signal_test_result")&&report.value("test_calls").toInt()==1,
                "C0 missing/refused/malformed start never produces a result");
        }
        for(const auto &result:{make("33c0",ReplyStatus::Negative,"7f3333"),
            make("33c0",ReplyStatus::Timeout,""),make("33c0",ReplyStatus::Positive,"73c0"),
            make("33c0",ReplyStatus::Positive,"73c0ff")}){
            const auto report=run({ack,result});
            ok&=require(!report.contains("signal_test_result")&&report.value("test_calls").toInt()==2,
                "C0 refused, absent, malformed or unknown result stops without false diagnosis");
        }
        for(const auto &last:{pending,busy}){
            const auto report=run({ack,last},true);
            ok&=require(report.value("signal_test_state").toString()=="deadline"&&
                !report.contains("signal_test_result")&&report.value("test_clock").toLongLong()<=5010,
                "C0 repeated pending or general reject has one finite host deadline");
        }
        const auto malformedAfterPending=run({ack,pending,make("33c0",ReplyStatus::Positive,"73c0")});
        ok&=require(malformedAfterPending.value("signal_test_state").toString()=="malformed"&&
            !malformedAfterPending.contains("signal_test_result_raw")&&
            !malformedAfterPending.contains("signal_test_result"),
            "C0 malformed reply never displays stale pending byte");
        const auto completedAfterReject=run({ack,busy,make("33c0",ReplyStatus::Positive,"73c001")});
        ok&=require(completedAfterReject.value("signal_test_result").toInt()==1&&
            !completedAfterReject.contains("signal_test_last_nrc"),
            "C0 final result does not retain prior NRC");
        const auto cancelled=run({ack,pending},true,60);
        ok&=require(cancelled.value("signal_test_state").toString()=="interrupted"&&
            cancelled.value("test_calls").toInt()==1&&!cancelled.contains("signal_test_result"),
            "C0 cancellation during spacing prevents next request");
    }
    // Lot 235: existing Injection dashboard history, actual receipts and
    // explicit loss rather than the legacy 0.5 s Mode-4 polling interval.
    {
        using namespace MemsStructuredSample;
        const QString key=QStringLiteral("injection_calculated1_ms");
        const qint64 epoch=1700000000000LL;
        const auto sample=[&](double value,int offset,int seq,bool available){
            return QVariantMap{{key,value},{"_received_at",QVariantMap{{key,epoch+offset}}},
                {"_measurement_available",QVariantMap{{key,available}}},
                {"_measurement_field_sequence",QVariantMap{{key,seq}}}};
        };
        InjectionPlotHistory2J history;
        ok&=require(history.observe(sample(0,100,1,true),epoch+300,0.3)&&
            !history.observe(sample(0,100,1,true),epoch+1000,1.0)&&
            history.observe(sample(2.5,2100,2,true),epoch+2300,2.3)&&
            history.points.size()==2&&history.points[0]==0&&history.points[1]==2.5&&
            qAbs(history.time[1]-history.time[0]-2.0)<1e-8,
            "235 real zero and two valid slow receipts without manufactured intermediate points");
        ok&=require(history.observe(sample(2.5,2100,2,false),epoch+3000,3.0)&&
            !history.observe(sample(2.5,2100,2,false),epoch+3500,3.5)&&
            !history.observe(sample(2.5,2100,2,true),epoch+4000,4.0)&&
            history.observe(sample(3.0,4100,3,true),epoch+4300,4.3)&&
            history.points.size()==4&&qIsNaN(history.points[2])&&history.points[3]==3.0,
            "235 real unavailable observation is one gap, cache cannot restart it");
        ok&=require(history.observe(sample(3.0,4100,4,true),epoch+4400,4.4)&&
            history.time[4]==history.time[3]&&history.points[4]==3.0&&
            history.observe(sample(4.0,900,5,true),epoch+1000,4.5)&&
            replayTimeDiscontinuity(history.time[4],history.time[5]),
            "235 independent equal-time receipt and wall-clock rollback preserved");
        ok&=require(history.observe(sample(4.0,900,5,true),epoch+122000,123.0)&&
            history.points.size()==4&&qIsNaN(history.points.first()),
            "235 rolling window evicts by monotonic observation");
        history.reset();ok&=require(history.points.isEmpty()&&history.lastAt==0&&history.sequence==0,
            "235 session reset clears only its history");
    }
    // Lot 236: lack of a scheduled DTC request is not a failed DTC read.
    {
        QVariantMap v;
        QByteArray fault(28,char(0));fault[0]=char(0x61);fault[1]=char(0x19);fault[12]=char(4);
        noteFaultReadSuccess(&v,fault,true);
        const auto stamp=MemsStructuredSample::receivedAt(v,QStringLiteral("faults_raw"));
        const auto seq=v.value("_faults_receipt_sequence");
        for(int i=0;i<8;++i){
            decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&v);
            beginMeasurementAttempt(&v,0x06);
            auto report=faultReportReceipt(v,QDateTime::currentMSecsSinceEpoch());
            ok&=require(report.current&&report.complete&&!report.faults.isEmpty()&&
                v.value("_faults_receipt_sequence")==seq&&
                MemsStructuredSample::receivedAt(v,QStringLiteral("faults_raw"))==stamp,
                "236 unrelated successful or failed requests do not invalidate or renew DTC receipt");
        }
        noteFaultReadFailure(&v);
        auto report=faultReportReceipt(v,QDateTime::currentMSecsSinceEpoch());
        ok&=require(!report.current&&!report.complete&&!report.faults.isEmpty(),
            "236 actual DTC failure retains history without asserting current fault");
        noteFaultReadSuccess(&v,fault,true);
        report=faultReportReceipt(v,QDateTime::currentMSecsSinceEpoch());
        ok&=require(report.current&&report.complete&&!report.faults.isEmpty(),
            "236 a real DTC response restores current evidence");
    }
    // TestBook DDBR3601: an on-demand read, not a cached report.
    {
        using namespace Mems2JAcquisition;
        for(unsigned cycle=0;cycle<12;++cycle){
            const auto plan=scopedPollPlan(WorkshopFaultRead,cycle,true);
            ok&=require(plan.ids==QList<quint8>({0x19})&&plan.scheduled==1&&!ramRequired(WorkshopFaultRead),
                "DDBR3601 schedules only DTC even with unknown identity");
        }
        QVariantMap v;
        QByteArray fault(28,char(0));fault[0]=char(0x61);fault[1]=char(0x19);
        noteFaultReadSuccess(&v,fault,true);
        const auto base=v.value("_faults_receipt_sequence").toULongLong();
        const auto start=QDateTime::currentMSecsSinceEpoch();
        const auto accepts=[&](const QVariantMap &sample){return workshopFreshFaultRead(sample,QDateTime::currentMSecsSinceEpoch(),base,start);};
        ok&=require(!accepts(v),"DDBR3601 cached read rejected");
        decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&v);
        ok&=require(!accepts(v),"DDBR3601 unrelated receipt rejected");
        noteFaultReadSuccess(&v,fault.left(12),false);
        ok&=require(!accepts(v),"DDBR3601 partial reply rejected");
        noteFaultReadSuccess(&v,fault,true);
        ok&=require(accepts(v),"DDBR3601 new complete reply accepted");
        auto old=v;auto times=old.value("_received_at").toMap();times.insert("faults_raw",start-1);old.insert("_received_at",times);
        ok&=require(!accepts(old),"DDBR3601 pre-start timestamp rejected");
        auto terminal=v;terminal.insert("_terminal_receipt",true);
        ok&=require(!accepts(terminal),"DDBR3601 terminal receipt rejected");
        noteFaultReadFailure(&v);
        ok&=require(!accepts(v),"DDBR3601 failed read rejected");
    }
    // Lots 132/141 and ISO0008 DDBR5604: discrete outputs, three distinct states.
    {
        using S=DiscreteOutputState;
        for(quint8 id:{0xa1,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa}){
            for(auto state:{S::Normal,S::ForcedOff,S::ForcedOn}){
                const auto request=discreteOutputRequest(id,state);
                const quint8 argument=state==S::Normal?0:state==S::ForcedOff?0xf0:0xff;
                QByteArray wire;
                wire.append(char(3));wire.append(char(0x30));wire.append(char(id));wire.append(char(argument));
                wire.append(char((3+0x30+id+argument)&0xff));
                ok&=require(frame(request)==wire,"2J discrete output exact request/checksum");
            }
            QByteArray ack;ack.append(char(0x70));ack.append(char(id));
            ok&=require(discreteOutputAcknowledged(id,ack)&&
                !discreteOutputAcknowledged(id,ack+QByteArray(1,char(0)))&&
                !discreteOutputAcknowledged(quint8(id^1),ack),"2J discrete ACK exact ID and size");
        }
        for(quint8 id:{0xa0,0xa2,0xb1,0xb2,0xb7,0xba,0xc1,0xc2})
            ok&=require(discreteOutputRequest(id,S::ForcedOn).isEmpty(),"2J other command not a common discrete output");
        ok&=require(discreteOutputRequest(0xa1,S::Unknown).isEmpty(),"unknown is not a command");
        const auto read=decodeDiscreteOutputReadback(QByteArray::fromHex("630000010a00000112"));
        ok&=require(read.valid&&read.state(0xa1)==S::ForcedOn&&read.state(0xa3)==S::ForcedOff&&
            read.state(0xa8)==S::ForcedOn&&read.state(0xa4)==S::Normal&&read.state(0xb2)==S::Unknown,
            "2J force mask has precedence over stored value");
        ok&=require(!decodeDiscreteOutputReadback(QByteArray::fromHex("630000010a000001")).valid&&
            !decodeDiscreteOutputReadback(QByteArray::fromHex("630000010a0000011200")).valid&&
            !decodeDiscreteOutputReadback(QByteArray::fromHex("7f2331")).valid&&
            !decodeDiscreteOutputReadback(QByteArray::fromHex("70a1")).valid,
            "2J incomplete, excessive, refused and ACK-only readbacks are not confirmation");
        const QList<QPair<QString,quint16>> maps={
            {"ADJMP002",0x0230},{"ADJMP003",0x0230},{"KMJ7P003",0x02b0},{"KMJ7V001",0x02ac},
            {"KSJ3P008",0x0240},{"KSJ3P010",0x0248},{"KSJBI009",0x0290},{"KSJBP005",0x023c},{"KSJBP007",0x023c}};
        for(const auto &map:maps){
            const auto layout=documentedDiscreteOutputRead(map.first);
            const auto request=ram2JReadPayload(layout);
            ok&=require(layout.address==map.second&&layout.count==8&&request.size()==5&&
                u16(request,2)==map.second&&Mems2JProtocol::byte(request,4)==8,"2J proven force read addresses");
        }
        for(const QString &identity:{QString(),QStringLiteral("UNKNOWN")}){
            Ram2JTracker tracker;QVariantMap values;
            ok&=require(tracker.beginDiscreteOutputRead(identity,&values).isEmpty()&&
                !tracker.waiting()&&!discreteOutputRequest(0xa1,S::ForcedOn).isEmpty(),
                "2J missing RAM map does not prevent building common command");
        }
        {
            Ram2JTracker tracker;QVariantMap values;
            const QString identity=QStringLiteral("ADJMP002");
            ok&=require(!tracker.begin(identity,&values).isEmpty()&&
                tracker.beginDiscreteOutputRead(identity,&values).isEmpty(),"2J outstanding ordinary RAM blocks new readback");
            tracker.releaseUnsent();
            const int position=tracker.nextPosition();
            ok&=require(tracker.beginDiscreteOutputRead(identity,&values)==QByteArray::fromHex("2300023008")&&
                tracker.nextPosition()==position&&tracker.begin(identity,&values).isEmpty(),
                "2J readback uses sole context without changing polling rotation");
            ok&=require(!tracker.accept(QByteArray::fromHex("630000"),identity,&values)&&tracker.waiting(),
                "2J malformed readback leaves request outstanding");
            ok&=require(tracker.accept(QByteArray::fromHex("630000010a00000112"),identity,&values)&&
                !tracker.waiting()&&values.value("_actuator_force_mask").toUInt()==0x10a&&
                values.value("_actuator_force_value").toUInt()==0x112,"2J correlated logical readback retained");
        }
    }
    // TestBook C1 results: strict format and original signed 16-bit arithmetic.
    {
        for(unsigned word=0;word<65536u;++word){
            QByteArray packet=QByteArray::fromHex("73c1a5");
            packet.append(char(word>>8));packet.append(char(word&255u));
            QVariantMap result;
            const int raw=word<32768u?int(word):int(word)-65536;
            const int twice=raw*2;
            const int expected=twice>32767?twice-65536:twice< -32768?twice+65536:twice;
            ok&=require(appendTestBookCoilResult(packet,&result)&&
                result.value("opaque_result_byte").toInt()==165&&
                result.value("charge_raw_signed").toInt()==raw&&
                result.value("charge_testbook_us").toInt()==expected&&
                !result.value("result_age_known").toBool(),"2J TestBook C1 result arithmetic");
        }
        for(const char *hex:{"","73c1","73c10012","73c100123400","73c2001234","71c1001234"}){
            QVariantMap result;
            ok&=require(!appendTestBookCoilResult(QByteArray::fromHex(hex),&result)&&result.isEmpty(),
                "2J TestBook C1 malformed result rejected");
        }
        using S=ReplyStatus;
        for(int scenario=0;scenario<7;++scenario){
            int calls=0;
            const auto result=readTestBookCoilResult(
                [&](const QByteArray &request,const QByteArray &positive,int timeout,QByteArray *reply){
                    ++calls;
                    ok&=require(request==QByteArray::fromHex("33c1")&&positive==QByteArray::fromHex("73c1")&&timeout==400,
                        "2J TestBook C1 exact read-only exchange");
                    if(scenario==1){*reply=QByteArray::fromHex("7f3310");return S::Negative;}
                    if(scenario==2)return S::Timeout;
                    if(scenario==3){*reply=QByteArray::fromHex("73c100");return S::Positive;}
                    if(scenario==4)return S::StoppedPositive;
                    if(scenario==5){*reply=QByteArray::fromHex("7f3110");return S::Negative;}
                    *reply=QByteArray::fromHex("73c1a50064");return S::Positive;
                },[&](){return scenario==6;});
            const char *states[]={"received","refused","no_response","malformed","interrupted","malformed","interrupted"};
            ok&=require(calls==(scenario==6?0:1)&&result.value("read_state").toString()==QString::fromLatin1(states[scenario])&&
                result.contains("charge_testbook_us")== (scenario==0)&&
                (scenario!=0||result.value("charge_testbook_us").toInt()==200),
                "2J TestBook C1 one read and independent result status");
        }
    }
    // Maintenance actuator paths: no firmware allowlist; topology is
    // operator-verified logical wiring, not a cylinder mapping.
    {
        using S=ReplyStatus;
        ok&=require(ignitionInjectionTestRequest(0xc1,2,4)==QByteArray::fromHex("31c102")&&
            ignitionInjectionTestRequest(0xc1,3,6)==QByteArray::fromHex("31c103")&&
            ignitionInjectionTestRequest(0xc2,4,4)==QByteArray::fromHex("31c204")&&
            ignitionInjectionTestRequest(0xc2,6,6)==QByteArray::fromHex("31c206")&&
            ignitionInjectionTestRequest(0xc1,3,4).isEmpty()&&ignitionInjectionTestRequest(0xc2,5,4).isEmpty()&&
            ignitionInjectionTestRequest(0xc2,0,4).isEmpty()&&ignitionInjectionTestRequest(0xc2,1,0).isEmpty(),
            "2J verified logical channel selection");
        // EU2 Mapper 10.39 x64: six one-shot call sites AF9B06–AF9E5D.
        // Payload constructors 8850E0 / 885430 send only 31, ID, channel.
        // No duration parameter and no physical measurement is required
        // for the request to be accepted.
        const struct {quint8 id;int channel;const char *payload;} mapperCases[]={
            {0xc1,1,"31c101"},{0xc1,2,"31c102"},
            {0xc2,1,"31c201"},{0xc2,2,"31c202"},{0xc2,3,"31c203"},{0xc2,4,"31c204"}
        };
        for(const auto &c:mapperCases){
            QList<QByteArray> requests;
            const auto report=runIgnitionInjectionTest2J(c.id,c.channel,4,
                [&](const QByteArray &request,const QByteArray &positive,int,QByteArray *reply,bool *sent){
                    requests.append(request);*sent=true;
                    if(requests.size()==1)*reply=QByteArray::fromHex("611803");
                    else if(requests.size()==2)*reply=QByteArray::fromHex("61090000");
                    else *reply=positive;
                    return S::Positive;
                },[](){return false;});
            ok&=require(requests.size()==3&&requests.last()==QByteArray::fromHex(c.payload)&&
                report.value("start").toMap().value("acknowledged").toBool()&&
                !report.value("recovery_required").toBool()&&!report.value("electrical_confirmed").toBool(),
                "2J Mapper parity: exact one-shot payload, no duration or physical measurement prerequisite");
        }
        for(quint8 id:{quint8(0xc1),quint8(0xc2)}){
            for(int scenario=0;scenario<5;++scenario){
                QList<QByteArray> requests;
                const auto report=runIgnitionInjectionTest2J(id,1,4,
                    [&](const QByteArray &request,const QByteArray &positive,int,QByteArray *reply,bool *sent){
                        requests.append(request);*sent=true;
                        if(requests.size()==1){*reply=QByteArray::fromHex(scenario==1?"611802":"611803");return S::Positive;}
                        if(requests.size()==2){*reply=QByteArray::fromHex(scenario==2?"61090001":"61090000");return S::Positive;}
                        if(scenario==3){reply->clear();return S::Timeout;}
                        if(scenario==4){*reply=QByteArray::fromHex("7f3110");return S::Negative;}
                        *reply=positive;return S::Positive;
                    },[](){return false;});
                ok&=require(requests.size()==(scenario==1?1:scenario==2?2:3)&&
                    report.value("routine_return_confirmed").toBool()==(scenario==0&&id==0xc1)&&
                    report.value("recovery_required").toBool()==(scenario==3)&&
                    !report.value("electrical_confirmed").toBool(),
                    "2J C1/C2 one fresh session/speed, one test, refusal/timeout and completion distinct");
            }
        }
        for(int scenario=0;scenario<3;++scenario){
            QList<QByteArray> requests;
            const auto report=requestGlobalActuatorRelease2J(
                [&](const QByteArray &request,const QByteArray &,int,QByteArray *reply,bool *sent){
                    requests.append(request);*sent=true;
                    if(scenario==1){*reply=QByteArray::fromHex("7f2010");return S::Negative;}
                    if(scenario==2){reply->clear();return S::Timeout;}
                    *reply=QByteArray::fromHex("60");return S::Positive;
                },[](){return false;});
            ok&=require(requests==QList<QByteArray>{QByteArray::fromHex("20")}&&
                report.value("session_closure_required").toBool()==(scenario!=1)&&
                report.value("recovery_required").toBool()==(scenario==2)&&
                !report.value("release_verified").toBool(),
                "2J global release submits 20 once; ACK does not prove release");
        }
    }
    // Lot 143: access and stationary engine checks use fresh responses,
    // independent of any catalog identity; a command ACK is not state feedback.
    {
        using S=DiscreteOutputState;
        ok&=require(discreteSessionGranted(QByteArray::fromHex("611803"))&&
            !discreteSessionGranted(QByteArray::fromHex("611802"))&&
            !discreteSessionGranted(QByteArray::fromHex("611801"))&&
            !discreteSessionGranted(QByteArray::fromHex("611800"))&&
            !discreteSessionGranted(QByteArray::fromHex("6118"))&&
            !discreteSessionGranted(QByteArray::fromHex("611903")),
            "2J discrete test requires observed total session");
        ok&=require(discreteEngineStopped(QByteArray::fromHex("61090000"))&&
            !discreteEngineStopped(QByteArray::fromHex("61090001"))&&
            !discreteEngineStopped(QByteArray::fromHex("610900"))&&
            !discreteEngineStopped(QByteArray::fromHex("61060000")),
            "2J discrete test requires observed zero speed");
        DiscreteOutputTestResult r;
        ok&=require(!r.releaseAccepted()&&!r.release.logicallyConfirmed(S::Normal),
            "2J no response is not a release");
        r.release.acknowledged=true;
        ok&=require(r.releaseAccepted()&&!r.release.logicallyConfirmed(S::Normal),
            "2J ACK without RAM map is accepted but not logically confirmed");
        r.release.observed=S::ForcedOff;
        ok&=require(!r.releaseAccepted(),"2J forced OFF is not normal release");
        r.release.observed=S::ForcedOn;
        ok&=require(!r.releaseAccepted(),"2J forced ON contradicts release ACK");
        r.release.observed=S::Normal;
        ok&=require(r.releaseAccepted()&&r.release.logicallyConfirmed(S::Normal),
            "2J ACK and logical release readback distinguished");
        r.release.acknowledgementAmbiguous=true;
        ok&=require(!r.releaseAccepted(),"2J delayed start ACK cannot confirm release transaction");
    }
    // Lot 146: duty word and short release; the discrete value word is
    // irrelevant to the B1 force state. No firmware identity involved.
    {
        using S=DiscreteOutputState;
        ok&=require(purgeForceRequest(0)==QByteArray::fromHex("30b1ff0000")&&
            purgeForceRequest(5000)==QByteArray::fromHex("30b1ff1388")&&
            purgeForceRequest(10000)==QByteArray::fromHex("30b1ff2710")&&
            purgeForceRequest(-1).isEmpty()&&purgeForceRequest(10001).isEmpty(),
            "2J purge range and big-endian duty word");
        ok&=require(frame(purgeForceRequest(5000))==QByteArray::fromHex("0530b1ff138880")&&
            frame(purgeReleaseRequest())==QByteArray::fromHex("0330b100e4"),
            "2J purge force and short release wire");
        ok&=require(outputCommandAcknowledged(0xb1,QByteArray::fromHex("70b1"))&&
            !outputCommandAcknowledged(0xb1,QByteArray::fromHex("70b100"))&&
            !outputCommandAcknowledged(0xb1,QByteArray::fromHex("70b2"))&&
            discreteOutputRequest(0xb1,S::ForcedOn).isEmpty(),
            "2J purge is not a discrete output");
        const auto forced=decodeDiscreteOutputReadback(QByteArray::fromHex("630002000000000000"));
        const auto normal=decodeDiscreteOutputReadback(QByteArray::fromHex("630000000000020000"));
        ok&=require(forced.state(0xb1)==S::ForcedParameter&&normal.state(0xb1)==S::Normal&&
            DiscreteOutputReadback{}.state(0xb1)==S::Unknown,
            "2J purge mask only, not a duty or electrical confirmation");
    }
    // Lot 147: the general B2 mask, IAC manager force, lock and motion
    // are separate observations, all from one correlated RAM response.
    // Lot 148: referencing independently inhibits normal idle control.
    {
        struct Window { const char *rom; quint16 base; int count; quint16 refAddress; quint8 refMask; };
        const Window windows[]={
            {"ADJMP002",0x021e,22,0x0223,4},{"ADJMP003",0x021e,22,0x0223,4},
            {"KMJ7P003",0x029b,25,0x02a1,0x40},{"KMJ7V001",0x029e,18,0x02a4,0x40},
            {"KSJBI009",0x027b,25,0x0280,0x40},{"KSJBP005",0x0229,23,0x022e,0x40},
            {"KSJBP007",0x0229,23,0x022e,0x40},{"KSJ3P008",0x0232,18,0x0237,0x40},
            {"KSJ3P010",0x0232,26,0x0237,0x40}
        };
        for(const auto &w:windows){
            const auto identity=QString::fromLatin1(w.rom);
            const auto read=documentedIacControlRead(identity);
            ok&=require(read.address==w.base&&read.count==w.count&&read.fields.size()==6,
                "2J IAC combined documented window");
            bool referenceMapped=false,calibrationMapped=false;
            for(const auto &field:read.fields){
                if(field.key==QStringLiteral("_iac_referencing"))referenceMapped=field.address==w.refAddress&&field.mask==w.refMask;
                if(field.key==QStringLiteral("_iac_calibration_forced"))calibrationMapped=field.address==w.base&&field.mask==((w.base==0x029b||w.base==0x029e)?0x40:0x10);
            }
            ok&=require(referenceMapped&&calibrationMapped,"2J IAC exact reference and calibration flag maps");
            for(int flags=0;flags<64;++flags){
                QByteArray packet(1+read.count,char(0));packet[0]=char(0x63);
                for(const auto &field:read.fields){
                    const int offset=1+int(field.address)-int(read.address);
                    if(offset<1||offset+field.width>packet.size())continue;
                    if(field.key==QStringLiteral("_actuator_force_mask")){
                        if(flags&1)packet[offset+1]=char(4);
                    }else{
                        const int bit=field.key==QStringLiteral("iac_force_requested")?2:
                            field.key==QStringLiteral("iac_lock_requested")?4:
                            field.key==QStringLiteral("iac_moving")?8:
                            field.key==QStringLiteral("_iac_referencing")?16:32;
                        if(flags&bit)packet[offset]=char(quint8(packet.at(offset))|field.mask);
                    }
                }
                const auto state=decodeIacControlReadback(read,packet);
                ok&=require(state.valid&&state.maskForced==bool(flags&1)&&
                    state.forceRequested==bool(flags&2)&&state.lockRequested==bool(flags&4)&&
                    state.moving==bool(flags&8)&&state.referencing==bool(flags&16)&&
                    state.calibrationForced==bool(flags&32)&&state.forceReleased()==!(flags&35)&&
                    state.normalSelectionConfirmed()==!(flags&55)&&state.noMovementReported()==!(flags&8),
                    "2J IAC independent state flags");
                ok&=require(!decodeIacControlReadback(read,packet.left(packet.size()-1)).valid,
                    "2J IAC truncated observation is unknown");
            }
            QVariantMap values;
            Ram2JTracker tracker;
            const auto ordinary=tracker.begin(identity,&values);
            ok&=require(!ordinary.isEmpty()&&tracker.beginIacControlRead(identity,&values).isEmpty(),
                "2J IAC must not overtake an outstanding RAM request");
            tracker.releaseUnsent();
            const auto position=tracker.nextPosition();
            ok&=require(tracker.beginIacControlRead(identity,&values)==ram2JReadPayload(read)&&
                tracker.nextPosition()==position&&tracker.begin(identity,&values).isEmpty(),
                "2J IAC observation shares context without changing rotation");
        }
        for(const auto &identity:{QString(),QStringLiteral("UNKNOWN")}){
            QVariantMap values;Ram2JTracker tracker;
            ok&=require(documentedIacControlRead(identity).count==0&&
                tracker.beginIacControlRead(identity,&values).isEmpty()&&!tracker.waiting(),
                "2J IAC unknown map has no invented address");
        }
        ok&=require(!IacControlReadback{}.forceReleased()&&!IacControlReadback{}.normalSelectionConfirmed()&&
            !IacControlReadback{}.noMovementReported(),"2J missing IAC observation never confirms release");
    }
    // P10-IAC-C: no identity gate, active course and correlated logical state
    // rather than a fixed 180-step limit or a release inferred from an ACK.
    {
        ok&=require(iacForceRequest(250,360)==QByteArray::fromHex("30b2ff00fa")&&
            iacForceRequest(360,360)==QByteArray::fromHex("30b2ff0168")&&
            iacForceRequest(400,500)==QByteArray::fromHex("30b2ff0190")&&
            iacForceRequest(-1,360).isEmpty()&&iacForceRequest(361,360).isEmpty()&&
            iacForceRequest(0,0).isEmpty()&&iacForceRequest(0,32768).isEmpty(),
            "2J IAC uses active half-step course and signed word limits");
        ok&=require(frame(iacReleaseRequest())==QByteArray::fromHex("0530b2000000e7")&&
            iacReleaseRequest().size()==5&&iacCommandAcknowledged(QByteArray::fromHex("70b2"))&&
            !iacCommandAcknowledged(QByteArray::fromHex("70b200"))&&
            !iacCommandAcknowledged(QByteArray::fromHex("70b1")),"2J IAC long release and exact ACK");
        QVariantMap observation;
        for(const auto *key:{"engine_stopped","engine_stopped_after","calibration_pointer_stable",
                "IAC_normal_selection","IAC_normal_selection_after","IAC_force_released","IAC_force_released_after"})
            observation.insert(QString::fromLatin1(key),true);
        for(const auto *key:{"interrupted","IAC_moving","IAC_moving_after"})
            observation.insert(QString::fromLatin1(key),false);
        observation.insert("_test2j_course_raw_half_steps",360);
        observation.insert("_test2j_iac_estimated_half_steps",248);
        observation.insert("_test2j_iac_estimated_half_steps_after",248);
        observation.insert("_test2j_iac_demanded_half_steps",248);
        observation.insert("_test2j_speed_raw_steps_s",125);
        observation.insert("_test2j_calibration_force_raw",65535);
        observation.insert("_test2j_timer_raw",0);
        observation.insert("_test2j_timer_state",1);
        observation.insert("_test2j_timer_command",0);
        observation.insert("_test2j_timeout_calibration_raw",50);
        observation.insert("iac_selected_position_steps",124.0);
        observation.insert("iac_commanded_position_steps",124.0);
        const auto positive=planIacMove(observation,IacTargetMode::RelativeHalfSteps,2);
        const auto negative=planIacMove(observation,IacTargetMode::RelativeHalfSteps,-2);
        ok&=require(positive.valid&&positive.targetHalfSteps==250&&negative.valid&&negative.targetHalfSteps==246&&
            planIacMove(observation,IacTargetMode::AbsoluteHalfSteps,360).valid&&
            !planIacMove(observation,IacTargetMode::AbsoluteHalfSteps,361).valid&&
            !planIacMove(observation,IacTargetMode::RelativeHalfSteps,0).valid&&
            !planIacMove(observation,IacTargetMode::RelativeHalfSteps,2147483647).valid,
            "2J IAC bounded absolute and relative targets, no overflow");
        ok&=require(planIacMove(observation,IacTargetMode::CalibratedQuarter,0).valid&&
            planIacMove(observation,IacTargetMode::CalibratedQuarter,1).targetHalfSteps==90&&
            planIacMove(observation,IacTargetMode::CalibratedQuarter,2).targetHalfSteps==180&&
            planIacMove(observation,IacTargetMode::CalibratedQuarter,3).targetHalfSteps==270&&
            planIacMove(observation,IacTargetMode::CalibratedQuarter,4).targetHalfSteps==360&&
            !planIacMove(observation,IacTargetMode::CalibratedQuarter,-1).valid&&
            !planIacMove(observation,IacTargetMode::CalibratedQuarter,5).valid,
            "2J IAC original slider detents map to calibrated course");
        auto differentCourse=observation;differentCourse.insert("_test2j_course_raw_half_steps",501);
        ok&=require(planIacMove(differentCourse,IacTargetMode::CalibratedQuarter,2).targetHalfSteps==251&&
            planIacMove(differentCourse,IacTargetMode::CalibratedQuarter,4).targetHalfSteps==501,
            "2J IAC slider uses fresh course not fixed 180 steps");
        for(const auto &key:observation.keys()){
            auto missing=observation;missing.remove(key);
            ok&=require(!planIacMove(missing,IacTargetMode::RelativeHalfSteps,2).valid,
                "2J IAC missing preflight field is not a valid zero");
        }
        auto inconsistent=observation;inconsistent.insert("_test2j_iac_estimated_half_steps_after",249);
        ok&=require(!planIacMove(inconsistent,IacTargetMode::RelativeHalfSteps,2).valid,
            "2J IAC changed position is not a settled baseline");
        IacControlReadback state;state.valid=true;
        DiscreteCommandReceipt release;release.acknowledged=true;
        ok&=require(iacReleaseVerified(false,release,state)&&!iacReleaseVerified(true,release,state)&&
            !iacReleaseVerified(false,release,IacControlReadback{}),"2J IAC release needs fresh state and correlated ACK");
        state.forceRequested=true;
        ok&=require(!iacReleaseVerified(false,release,state),"2J IAC force still requested is not released");
        state.forceRequested=false;state.lockRequested=true;
        ok&=require(!iacReleaseVerified(false,release,state),"2J IAC locked is not normal selection");
        IacControlReadback active,normal;active.valid=true;active.forceRequested=true;normal.valid=true;
        ok&=require(iacNaturalReleaseVerified(true,active,normal)&&
            !iacNaturalReleaseVerified(false,active,normal)&&
            !iacNaturalReleaseVerified(true,normal,normal)&&
            !iacNaturalReleaseVerified(true,active,IacControlReadback{})&&
            !iacNaturalReleaseVerified(true,active,active)&&
            !iacNaturalReleaseVerified(true,active,state),
            "2J IAC natural release requires active and normal evidence before stop TX");
    }
    // P10-IAC-F: the real termination decision and release coordinator are
    // exercised with synthetic receipts and the existing RAM tracker.
    // No serial port or mechanical movement is claimed by these vectors.
    {
        IacControlReadback active,normal,movingNormal;
        active.valid=true;active.forceRequested=true;
        normal.valid=true;movingNormal=normal;movingNormal.moving=true;
        DiscreteCommandReceipt absent,refused,accepted,uncertain;
        refused.mayHaveSent=true;refused.refused=true;
        accepted.mayHaveSent=true;accepted.acknowledged=true;
        uncertain.mayHaveSent=true;
        using A=IacFinishAction;
        ok&=require(iacFinishAction(absent,{}, {})==A::None&&
            iacFinishAction(refused,{}, {})==A::None&&
            iacFinishAction(accepted,active,normal)==A::Natural&&
            iacFinishAction(accepted,active,active)==A::Release&&
            iacFinishAction(accepted,active,{})==A::Release&&
            iacFinishAction(accepted,{},normal)==A::Release&&
            iacFinishAction(uncertain,active,normal)==A::Release,
            "2J IAC no stop before start or after proven natural release; one cleanup otherwise");
        ok&=require(iacFinishAction(accepted,active,movingNormal)==A::Natural&&
            !movingNormal.noMovementReported(),
            "2J IAC normal controller selection is not physical stop feedback");

        // Test actual tracker and framing with delayed 63, negative terminal,
        // pending/fragmented/missing reply, and loss of transport.
        const QString rom=QStringLiteral("KSJ3P010");
        const auto window=documentedIacControlRead(rom);
        QByteArray payload(1+window.count,char(0));payload[0]=char(0x63);
        const auto terminal=frame(payload);
        for(int scenario=0;scenario<7;++scenario){
            QVariantMap values;Ram2JTracker tracker;
            const auto read=tracker.beginIacControlRead(rom,&values);
            tracker.finishTimeout(true,&values);
            const auto generation=tracker.unresolvedGeneration();
            const auto lastSent=frame(read);
            QByteArray rx;
            int preparations=0,sends=0,reads=0;
            QStringList order;
            bool reservedUntilTerminal=false;
            const bool expectReady=scenario==0||scenario==1||scenario==2;
            const auto outcome=completeIacRelease(false,[&](){
                ++preparations;order.append(QStringLiteral("prepare"));
                // Simulate cancellation after TX 23. The cleanup itself is
                // independent of that cancellation; transport loss is not.
                const bool initiallyBlocked=!consumeBeforeRam(rx,lastSent,tracker,rom,&values);
                reservedUntilTerminal=initiallyBlocked&&generation!=0&&
                    tracker.unresolvedGeneration()==generation;
                if(scenario==6)return false; // transport unusable
                if(scenario==0)rx=terminal;
                if(scenario==1)rx=frame(QByteArray::fromHex("7f2310"));
                if(scenario==2||scenario==4){
                    rx=terminal.left(2);
                    reservedUntilTerminal=reservedUntilTerminal&&
                        !consumeBeforeRam(rx,lastSent,tracker,rom,&values)&&
                        tracker.unresolvedGeneration()==generation;
                    if(scenario==2)rx+=terminal.mid(2);
                }
                if(scenario==3)rx=frame(QByteArray::fromHex("7f2378"));
                // Scenario 5: no bytes; original 400 ms budget exhausted.
                return mutationPreflightReady(consumeBeforeRam(rx,lastSent,tracker,rom,&values),
                    0,0,false,false);
            },[&](const QByteArray &request){
                ++sends;order.append(QStringLiteral("send"));
                ok&=require(request==iacReleaseRequest()&&!tracker.waiting()&&rx.isEmpty(),
                    "2J IAC release TX only after original RAM context resolves");
                return accepted;
            },[&](){
                ++reads;order.append(QStringLiteral("read"));
                return normal;
            });
            ok&=require(!read.isEmpty()&&reservedUntilTerminal&&preparations==1&&
                outcome.contextReady==expectReady&&outcome.verified==expectReady&&
                sends==int(expectReady)&&reads==int(expectReady)&&
                tracker.waiting()!=expectReady&&
                order==(expectReady?QStringList{QStringLiteral("prepare"),QStringLiteral("send"),QStringLiteral("read")}:
                    QStringList{QStringLiteral("prepare")}),
                "2J IAC cleanup waits for original RAM terminal, no extra TX on failure");
        }
        // Once the context is clear, no retry is permitted if the stop
        // reply is absent/refused/ambiguous or if the fresh state is forced.
        for(int scenario=0;scenario<7;++scenario){
            int preparations=0,sends=0,reads=0;
            const bool ambiguousStart=scenario==1;
            const bool expected=scenario==0||scenario==6;
            const auto outcome=completeIacRelease(ambiguousStart,
                [&](){++preparations;return true;},
                [&](const QByteArray &request){
                    ++sends;
                    ok&=require(request==iacReleaseRequest(),"2J IAC exact long stop");
                    if(scenario==2)return refused;
                    if(scenario==3)return uncertain;
                    return accepted;
                },
                [&](){
                    ++reads;
                    if(scenario==4)return active;
                    if(scenario==5)return IacControlReadback{};
                    if(scenario==6)return movingNormal;
                    return normal;
                });
            ok&=require(preparations==1&&sends==1&&reads==1&&outcome.contextReady&&
                outcome.verified==expected&&outcome.receipt.acknowledgementAmbiguous==ambiguousStart,
                "2J IAC stop receipt and fresh logical state, no retry or false verification");
        }
    }
    // P10-IAC-L: first renewal is admitted only by the actual production
    // decision helper, never by a fixed keepalive or a firmware whitelist.
    {
        IacMovePlan up;up.valid=true;up.initialHalfSteps=248;up.courseHalfSteps=360;up.targetHalfSteps=360;
        IacMovePlan down=up;down.targetHalfSteps=0;
        DiscreteCommandReceipt start;start.mayHaveSent=true;start.acknowledged=true;
        IacControlReadback state;state.valid=true;state.maskForced=true;state.forceRequested=true;state.moving=true;
        auto allow=[&](const IacMovePlan &plan,int position,bool stopped=true,bool cancelled=false,int renewals=0,
                      qint64 now=320,qint64 budget=150){
            return iacFirstRenewalAllowed(plan,start,state,position,stopped,cancelled,renewals,now,budget);
        };
        ok&=require(allow(up,276)&&allow(down,220)&&!allow(up,248)&&!allow(up,247)&&!allow(up,361)&&
            !allow(up,360)&&!allow(down,0)&&!allow(down,249)&&!allow(down,-1),
            "2J IAC renewal requires progress in requested direction, within course and short of target");
        ok&=require(!allow(up,276,false)&&!allow(up,276,true,true)&&!allow(up,276,true,false,1)&&
            !allow(up,276,true,false,0,900,150)&&!allow(up,276,true,false,0,320,100),
            "2J IAC renewal refuses running engine, stop, second renewal or insufficient time");
        state.otherOutputForced=true;ok&=require(!allow(up,276),"2J IAC no renewal during other override");state.otherOutputForced=false;
        state.lockRequested=true;ok&=require(!allow(up,276),"2J IAC no renewal while locked");state.lockRequested=false;
        state.referencing=true;ok&=require(!allow(up,276),"2J IAC no renewal during reference");state.referencing=false;
        state.calibrationForced=true;ok&=require(!allow(up,276),"2J IAC no renewal during calibration force");state.calibrationForced=false;
        state.maskForced=false;ok&=require(!allow(up,276),"2J IAC no renewal after mask cleared");state.maskForced=true;
        state.forceRequested=false;ok&=require(!allow(up,276),"2J IAC no renewal after internal release");state.forceRequested=true;
        state.moving=false;ok&=require(!allow(up,276),"2J IAC no renewal without movement flag");state.moving=true;
        state.valid=false;ok&=require(!allow(up,276),"2J IAC no renewal on missing state");state.valid=true;
        start.acknowledged=false;ok&=require(!allow(up,276),"2J IAC no renewal without ACK");start.acknowledged=true;
        start.acknowledgementAmbiguous=true;ok&=require(!allow(up,276),"2J IAC no renewal after ambiguous ACK");
        ok&=require(iacRenewalRemainingMs(50,22,260,320)==150&&
            iacRenewalRemainingMs(50,18,260,330)==100&&
            iacRenewalRemainingMs(50,50,260,490)==0&&
            iacRenewalRemainingMs(50,51,260,320)==0&&
            iacRenewalRemainingMs(50,0,260,320)==0&&
            iacRenewalRemainingMs(50,22,330,320)==0&&
            iacRenewalRemainingMs(32767,32767,0,0)==327660,
            "2J IAC renewal budget charges read duration and original elapsed time");
    }
    // P10-IAC-O: the calibrated selector may renew at target, with fresh
    // exclusive state and stopped engine, bounded by one absolute host limit.
    {
        IacMovePlan plan;plan.valid=true;plan.initialHalfSteps=248;plan.courseHalfSteps=360;plan.targetHalfSteps=360;
        DiscreteCommandReceipt ack;ack.mayHaveSent=true;ack.acknowledged=true;
        IacControlReadback state;state.valid=true;state.maskForced=true;state.forceRequested=true;
        const auto allowed=[&](int previous,int observed,bool stopped=true,bool cancel=false,
                               int count=1,qint64 now=641,qint64 remaining=164){
            return iacMaintainedRenewalAllowed(plan,ack,state,previous,observed,stopped,cancel,count,now,remaining);
        };
        ok&=require(allowed(277,360)&&allowed(360,360)&&!allowed(360,359)&&!allowed(277,277)&&
            !allowed(277,361)&&!allowed(-1,360)&&!allowed(248,277),
            "2J IAC hold requires exact target or genuine movement");
        state.moving=true;
        ok&=require(allowed(248,277)&&!allowed(277,276)&&!allowed(277,277)&&!allowed(360,359),
            "2J IAC hold never renews a stalled, reverse or drifting position");
        ok&=require(!allowed(360,360,false)&&!allowed(360,360,true,true)&&
            !allowed(360,360,true,false,8)&&!allowed(360,360,true,false,-1)&&
            !allowed(360,360,true,false,7,2900,164)&&!allowed(360,360,true,false,1,641,100)&&
            allowed(360,360,true,false,7,2899,101),
            "2J IAC hold hard count/deadline and strict safety margin");
        state.otherOutputForced=true;ok&=require(!allowed(360,360),"2J hold no other override");state.otherOutputForced=false;
        state.lockRequested=true;ok&=require(!allowed(360,360),"2J hold no lock");state.lockRequested=false;
        state.referencing=true;ok&=require(!allowed(360,360),"2J hold no referencing");state.referencing=false;
        state.calibrationForced=true;ok&=require(!allowed(360,360),"2J hold no calibration override");state.calibrationForced=false;
        state.maskForced=false;ok&=require(!allowed(360,360),"2J hold never restarts released B2");state.maskForced=true;
        state.valid=false;ok&=require(!allowed(360,360),"2J hold missing state");state.valid=true;
        ack.acknowledgementAmbiguous=true;ok&=require(!allowed(360,360),"2J hold ambiguous ACK");ack.acknowledgementAmbiguous=false;
        ack.refused=true;ok&=require(!allowed(360,360),"2J hold refusal");ack.refused=false;
        ack.acknowledged=false;ok&=require(!allowed(360,360),"2J hold missing ACK");ack.acknowledged=true;
        plan.targetHalfSteps=90;
        ok&=require(allowed(248,219)&&allowed(126,90)&&allowed(90,90)&&!allowed(90,91)&&!allowed(219,220),
            "2J IAC hold checks descending course as well");
        ok&=require(iacRenewalRemainingFromMs(50,43,322,385,641)==164&&
            iacRenewalRemainingFromMs(50,43,322,385,705)==100&&
            iacRenewalRemainingFromMs(50,43,322,385,812)==0&&
            iacRenewalRemainingFromMs(50,43,322,321,641)==0&&
            iacRenewalRemainingFromMs(50,51,322,385,641)==0&&
            iacRenewalRemainingFromMs(50,0,322,385,641)==0,
            "2J IAC budget reanchors only on validated reload");
        ok&=require(iacCounterReloadObserved(50,25,322,322,43)&&
            iacCounterReloadObserved(50,43,449,641,43)&&
            !iacCounterReloadObserved(50,43,449,641,25)&&
            !iacCounterReloadObserved(50,43,449,448,43)&&
            !iacCounterReloadObserved(50,43,449,641,51)&&
            !iacCounterReloadObserved(50,43,449,641,0),
            "2J IAC repeated ACK needs new counter evidence, not just a successful frame");
    }
    // Lot 132: optional instruments are not common discrete outputs.
    {
        using S=DiscreteOutputState;
        ok&=require(experimentalOutputRequest(0xb7,S::ForcedOn)==QByteArray::fromHex("30b7ff")&&
            experimentalOutputRequest(0xba,S::ForcedOff)==QByteArray::fromHex("30baf0")&&
            experimentalOutputRequest(0xa2,S::Normal)==QByteArray::fromHex("30a200"),
            "2J optional instrument modes and individual release");
        ok&=require(experimentalOutputRequest(0xb2,S::ForcedOn).isEmpty()&&
            experimentalOutputRequest(0xc2,S::ForcedOn).isEmpty()&&
            experimentalOutputRequest(0xba,S::Unknown).isEmpty(),"2J no unsafe substitution");
        ok&=require(outputCommandAcknowledged(0xb7,QByteArray::fromHex("70b7"))&&
            !outputCommandAcknowledged(0xb7,QByteArray::fromHex("70ba"))&&
            !outputCommandAcknowledged(0xba,QByteArray::fromHex("70ba00")),"2J optional exact ACK");
        const auto read=decodeDiscreteOutputReadback(QByteArray::fromHex("630480000404800000"));
        ok&=require(read.state(0xb7)==S::ForcedOn&&read.state(0xba)==S::ForcedOn&&read.state(0xa2)==S::ForcedOff,
            "2J separate optional logical output masks");
        ok&=require(decodeDiscreteOutputReadback(QByteArray::fromHex("630000000004800004")).state(0xba)==S::Normal,
            "2J cleared mask, not a physical output confirmation");
    }
    // Lots 132/133: auxiliary masks alone never authorize a command; AA has separate command evidence.
    {
        using S=DiscreteOutputState;
        const struct {const char *name;quint8 id;unsigned bit;} cases[]={
            {"A0_extended_powerdown",0xa0,0},{"AA_cruise_disable",0xaa,10},
            {"B5_idle_control",0xb5,21},{"B6_lambda_control",0xb6,22},
            {"B9_fuel_consumption_output",0xb9,25}};
        ok&=require(auxiliaryOverrideObservation(DiscreteOutputReadback{}).isEmpty(),
            "2J missing auxiliary snapshot is not a normal state");
        for(const auto &c:cases){
            const QString key=QStringLiteral("_test2j_")+QString::fromLatin1(c.name);
            const auto active=key+QStringLiteral("_override_active");
            const auto value=key+QStringLiteral("_forced_value_bit");
            for(unsigned mask=0;mask<2;++mask)for(unsigned bit=0;bit<2;++bit){
                DiscreteOutputReadback snapshot;
                snapshot.valid=true;snapshot.mask=quint32(mask)<<c.bit;
                snapshot.value=quint32(bit)<<c.bit;
                const auto report=auxiliaryOverrideObservation(snapshot);
                ok&=require(report.contains(active)&&report.value(active).toBool()==bool(mask)&&
                    report.contains(value)==bool(mask)&&(!mask||report.value(value).toBool()==bool(bit)),
                    "2J auxiliary override mask and value are independent");
                for(const auto &other:cases)if(other.id!=c.id)
                    ok&=require(!report.value(QStringLiteral("_test2j_")+QString::fromLatin1(other.name)+
                        QStringLiteral("_override_active")).toBool(),"2J auxiliary bits do not alias");
            }
            if(c.id==0xaa){
                ok&=require(discreteOutputRequest(c.id,S::ForcedOn)==QByteArray::fromHex("30aaff")&&
                    discreteOutputRequest(c.id,S::ForcedOff)==QByteArray::fromHex("30aaf0")&&
                    discreteOutputRequest(c.id,S::Normal)==QByteArray::fromHex("30aa00")&&
                    interactiveRequiresConfirmation(discreteOutputRequest(c.id,S::ForcedOn))&&
                    !interactiveExperimentalRequest(discreteOutputRequest(c.id,S::ForcedOn))&&
                    !interactiveSupportedRequest(QByteArray::fromHex("30aa01"))&&
                    !interactiveSupportedRequest(QByteArray::fromHex("30aaff00")),
                    "DDBR5604 AA exact bounded commands, no raw fallback");
                for(unsigned mask=0;mask<2;++mask)for(unsigned bit=0;bit<2;++bit){
                    DiscreteOutputReadback snapshot;
                    snapshot.valid=true;snapshot.mask=quint32(mask)<<10;snapshot.value=quint32(bit)<<10;
                    ok&=require(snapshot.state(c.id)==(!mask?S::Normal:bit?S::ForcedOn:S::ForcedOff),
                        "DDBR5604 AA independent logical readback");
                }
                ok&=require(DiscreteOutputReadback{}.state(c.id)==S::Unknown,
                    "DDBR5604 absent readback is not release");
            }else{
                ok&=require(discreteOutputRequest(c.id,S::ForcedOn).isEmpty()&&
                    experimentalOutputRequest(c.id,S::ForcedOn).isEmpty(),
                    "2J other passive auxiliary observations do not add active commands");
            }
        }
    }
    // P10-IAC-P: an observer sees each actually received signed half-step
    // value, including initial, target and return. No cached fallback.
    {
        QVariantMap values;
        QList<int> observed;
        int raw=999;
        const auto observer=[&](int halfSteps){observed.append(halfSteps);};
        ok&=require(publishIacPositionReadback(QByteArray::fromHex("611200f8"),&values,&raw,observer)&&
            raw==248&&values.value("idle_steps").toDouble()==124.0,
            "2J IAC passive progress initial");
        ok&=require(publishIacPositionReadback(QByteArray::fromHex("61120115"),&values,&raw,observer)&&
            raw==277&&values.value("idle_steps").toDouble()==138.5,
            "2J IAC passive progress preserves half steps");
        ok&=require(publishIacPositionReadback(QByteArray::fromHex("61120168"),&values,&raw,observer)&&
            raw==360&&values.value("idle_steps").toDouble()==180.0,
            "2J IAC passive progress actual target");
        ok&=require(!publishIacPositionReadback(QByteArray::fromHex("611201"),&values,&raw,observer)&&
            !publishIacPositionReadback(QByteArray::fromHex("61130168"),&values,&raw,observer)&&
            !publishIacPositionReadback(QByteArray::fromHex("7f2178"),&values,&raw,observer)&&
            raw==360&&observed.size()==3,
            "2J IAC no publication for a truncated, foreign or negative reply");
        ok&=require(publishIacPositionReadback(QByteArray::fromHex("6112012d"),&values,&raw,observer)&&
            raw==301&&values.value("idle_steps").toDouble()==150.5&&
            publishIacPositionReadback(QByteArray::fromHex("6112ff7a"),&values,&raw,observer)&&
            raw==-134&&values.value("idle_steps").toDouble()==-67.0&&
            publishIacPositionReadback(QByteArray::fromHex("61120000"),&values,&raw,observer)&&raw==0&&
            observed==QList<int>({248,277,360,301,-134,0}),
            "2J IAC publication keeps actual return, negative and real zero");
        ok&=require(publishIacPositionReadback(QByteArray::fromHex("611200f8"),&values,&raw,{})&&
            raw==248&&observed.size()==6,
            "2J IAC optional observer does not change decoder");
    }
    // Lot 156: common fresh fields and separate before/after IAC state.
    {
        QVariantMap values,report;
        const QString key=QStringLiteral("idle_steps");
        const QString first=QStringLiteral("_test2j_idle_steps");
        const QString after=first+QStringLiteral("_after");
        ok&=require(decodeMeasurement(0x12,QByteArray::fromHex("61120014"),&values)&&
            appendFreshObservationFields(values,0x12,0,{key},QString(),&report)&&
            report.value(first).toDouble()==10.0,"2J experiment common current position");
        const auto prior=values.value(QStringLiteral("_receipt_sequence")).toULongLong();
        ok&=require(!appendFreshObservationFields(values,0x12,prior,{key},QStringLiteral("_after"),&report)&&
            !report.contains(after),"2J no stale second position");
        ok&=require(decodeMeasurement(0x15,QByteArray::fromHex("61150112"),&values)&&
            !appendFreshObservationFields(values,0x15,prior,{key},QStringLiteral("_after"),&report)&&
            !appendFreshObservationFields(values,0x12,prior,{key},QStringLiteral("_after"),&report),
            "2J other block cannot refresh position");
        ok&=require(decodeMeasurement(0x12,QByteArray::fromHex("61120016"),&values)&&
            appendFreshObservationFields(values,0x12,prior,{key},QStringLiteral("_after"),&report)&&
            report.value(first).toDouble()==10.0&&report.value(after).toDouble()==11.0,
            "2J separate sequential positions");
        IacControlReadback state;state.valid=true;state.calibrationForced=true;
        appendIacObservationState(&report,state);
        appendIacObservationState(&report,IacControlReadback{},QStringLiteral("_after"));
        ok&=require(!report.value(QStringLiteral("IAC_force_released")).toBool()&&
            !report.contains(QStringLiteral("IAC_force_released_after")),"2J unavailable second state not normal");
        state.calibrationForced=false;state.moving=true;
        appendIacObservationState(&report,state,QStringLiteral("_after"));
        ok&=require(report.value(QStringLiteral("IAC_force_released_after")).toBool()&&
            report.value(QStringLiteral("IAC_moving_after")).toBool()&&
            !report.value(QStringLiteral("IAC_force_released")).toBool(),
            "2J after release and movement independent of before state");
        const DiscreteOutputTestResult unsent;
        ok&=require(unsent.hostReleaseRequestOffsetMs<0&&unsent.hostReleaseExchangeEndOffsetMs<0&&
            unsent.hostReadbackEndOffsetMs<0&&unsent.hostStartExchangeEndOffsetMs<0&&
            unsent.hostStartReadbackEndOffsetMs<0&&unsent.hostPostAckBeforeReleaseMs()<0&&
            unsent.start.response.isEmpty(),"2J no host time or response fabricated for unsent test");
        DiscreteOutputTestResult timed;
        timed.hostStartExchangeEndOffsetMs=350;
        timed.hostReleaseRequestOffsetMs=1000;
        ok&=require(timed.hostPostAckBeforeReleaseMs()<0,"2J no post-ACK interval without ACK");
        timed.start.acknowledged=true;
        ok&=require(timed.hostPostAckBeforeReleaseMs()==650,
            "2J actual host post-ACK interval differs from total elapsed time");
        timed.hostReleaseRequestOffsetMs=349;
        ok&=require(timed.hostPostAckBeforeReleaseMs()<0,"2J inconsistent host times not reported");
    }
    // Lot 135: passive C1 stored value, signed and address-qualified.
    {
        const struct {const char *name;const char *request;} cases[]={
            {"ADJMP002","2300037c02"},{"ADJMP003","2300038602"},
            {"KMJ7P003","2300042402"},{"KMJ7V001","2300041c02"},
            {"KSJ3P008","2300039802"},{"KSJ3P010","2300039402"},
            {"KSJBI009","230003da02"},{"KSJBP005","2300038602"},{"KSJBP007","2300038602"}};
        const auto key=QStringLiteral("_test2j_C1_stored_signed_raw");
        for(const auto &c:cases){
            const auto read=documentedStoredCoilResultRead(QString::fromLatin1(c.name));
            QVariantMap decoded;
            ok&=require(ram2JReadPayload(read)==QByteArray::fromHex(c.request)&&
                decodeRam2JRead(read,QByteArray::fromHex("63ffff"),&decoded)&&
                decoded.value(key).toInt()==-1,"2J C1 stored signed word and proven address");
            ok&=require(!decodeRam2JRead(read,QByteArray::fromHex("63ff"),&decoded),
                "2J C1 truncated stored word rejected");
        }
        ok&=require(documentedStoredCoilResultRead(QStringLiteral("UNKNOWN")).count==0&&
            documentedStoredCoilResultRead(QString()).count==0,"2J no guessed C1 address");
    }
    // Lots 137/140/149/152: mapped observations and 24-bit active calibration.
    {
        const auto key=QStringLiteral("_test2j_calibration_word");
        IacObservationLayout layout{};
        ok&=require(documentedIacObservationLayout(QStringLiteral("KSJ3P008"),&layout)&&
            layout.pointer==0x28&&layout.course==0x26&&layout.speed==0x1c&&
            layout.force==0xe0&&layout.timeout==0x246&&layout.c2==0x248&&
            layout.counter==0x14a&&layout.command==0x1ff&&layout.state==0x530&&
            layout.selected==0xcc&&layout.demanded==0xe8,"2J exact observation map");
        ok&=require(!documentedIacObservationLayout(QStringLiteral("UNKNOWN"),&layout),
            "2J unmapped absolute address never guessed");
        auto window=activeCalibrationWord(key,0x116b00,0x26);
        ok&=require(ram2JReadPayload(window)==QByteArray::fromHex("23116b2602"),
            "2J calibration address retains its upper byte");
        QVariantMap decoded;
        ok&=require(decodeRam2JRead(window,QByteArray::fromHex("63ffff"),&decoded)&&
            decoded.value(key).toUInt()==65535,"2J calibration FFFF sentinel retained unsigned");
        ok&=require(!decodeRam2JRead(window,QByteArray::fromHex("63ff"),&decoded),
            "2J short calibration reply not accepted");
        for(quint32 base:{0u,0x0ffffeu,0x100001u,0x120000u,0xffffffffu})
            ok&=require(activeCalibrationWord(key,base,0x26).count==0,"2J invalid calibration pointer");
        ok&=require(activeCalibrationWord(key,0x11fffe,2).count==0&&
            ram2JReadPayload(observationWord(key,0xffff,2)).isEmpty()&&
            ram2JReadPayload(observationWord(key,0x11ffff,2)).isEmpty(),
            "2J full requested span must stay in proven address range");
        Ram2JTracker tracker;
        QVariantMap values;
        const auto identity=QStringLiteral("KSJ3P008");
        ok&=require(!tracker.begin(identity,&values).isEmpty()&&
            tracker.beginObservationRead(identity,window,&values).isEmpty(),
            "2J experiment cannot overtake ordinary RAM request");
        tracker.releaseUnsent();
        ok&=require(tracker.beginObservationRead(identity,window,&values)==QByteArray::fromHex("23116b2602")&&
            tracker.begin(identity,&values).isEmpty()&&
            tracker.accept(QByteArray::fromHex("630123"),identity,&values)&&
            values.value(key).toUInt()==0x123,"2J experiment uses correlated RAM context");
        values.insert(QStringLiteral("_ram_unmatched"),QVariantMap{{QStringLiteral("23116B2602"),QStringLiteral("6301")}});
        values.insert(QStringLiteral("_read_refusals"),QVariantMap{{QStringLiteral("23116B2802"),QStringLiteral("7F2331")}});
        bool fullAddress=false,unmatchedAddress=false,refusedAddress=false;
        for(const auto &row:MemsStructuredSample::received2JRows(values,QDateTime::currentMSecsSinceEpoch())){
            fullAddress|=row.address==QStringLiteral("63/116B26 [00]");
            unmatchedAddress|=row.address==QStringLiteral("23/116B26");
            refusedAddress|=row.address==QStringLiteral("23/116B28");
        }
        ok&=require(fullAddress&&unmatchedAddress&&refusedAddress,"2J experimental evidence never truncates the upper address byte");
    }
    // Real learned-setting requests use signed raw counts and one fresh
    // 61/3A before/after, independent of firmware identification.
    {
        using O=LearnedSettingOutcome;using S=ReplyStatus;
        const QByteArray before=QByteArray::fromHex("613affff00000000");
        int target=0;O failure=O::NotSent;
        ok&=require(learnedSettingStepRequest(0xc5,+1,before,&target,&failure)==QByteArray::fromHex("31c50000")&&target==0&&
            learnedSettingStepRequest(0xc6,-1,before,&target,&failure)==QByteArray::fromHex("31c6ffff")&&target==-1&&
            learnedSettingStepRequest(0xdb,+1,before,&target,&failure)==QByteArray::fromHex("31db0001")&&target==1,
            "2J signed settings C5/C6/DB one raw step, big endian");
        // MEMS Mapper 10.39: 61 3A 00 00 00 03 00 01 (10 Dec 2026).
        const auto mapper=QByteArray::fromHex("613a000000030001");
        ok&=require(learnedSettingStepRequest(0xc6,+1,mapper,&target,&failure)==QByteArray::fromHex("31c60004")&&target==4&&
            learnedSettingStepRequest(0xc6,-1,mapper,&target,&failure)==QByteArray::fromHex("31c60002")&&target==2&&
            learnedSettingStepRequest(0xc5,-1,mapper,&target,&failure)==QByteArray::fromHex("31c5ffff")&&target==-1&&
            learnedSettingStepRequest(0xdb,-1,mapper,&target,&failure)==QByteArray::fromHex("31db0000")&&target==0,
            "2J maintenance controls use actual signed 61/3A values; Mapper reference sample");
        ok&=require(learnedSettingStepRequest(0xdb,+1,before+QByteArray::fromHex("0000"),&target,&failure).isEmpty()&&failure==O::MultiBank,
            "2J DB cannot silently change second injection bank");
        ok&=require(learnedSettingStepRequest(0xc5,+1,QByteArray::fromHex("613a7fff00000000"),&target,&failure).isEmpty()&&failure==O::Limit&&
            learnedSettingStepRequest(0xc5,-1,QByteArray::fromHex("613a800000000000"),&target,&failure).isEmpty()&&failure==O::Limit&&
            learnedSettingStepRequest(0xc5,+1,before.left(6),&target,&failure).isEmpty()&&failure==O::BeforeUnavailable,
            "2J settings no overflow or write from incomplete read");
        ok&=require(guidedIdleTargetValid(50,true)&&!guidedIdleTargetValid(75,true)&&
            guidedIdleTargetValid(200,false)&&!guidedIdleTargetValid(225,false)&&!guidedIdleTargetValid(-25,false)&&!guidedIdleTargetValid(26,false)&&
            learnedSettingStepRequest(0xc6,25,mapper,&target,&failure,true)==QByteArray::fromHex("31c60019")&&target==25&&
            learnedSettingStepRequest(0xc6,0,mapper,&target,&failure,true)==QByteArray::fromHex("31c60000")&&target==0&&
            learnedSettingStepRequest(0xc6,200,mapper,&target,&failure,true)==QByteArray::fromHex("31c600c8")&&target==200&&
            learnedSettingStepRequest(0xc6,-25,mapper,&target,&failure,true).isEmpty()&&
            learnedSettingStepRequest(0xc5,25,mapper,&target,&failure,true).isEmpty(),
            "DDBR5202 absolute C6 offset; automatic gearbox 0-50, manual 0-200, 25 rpm increments");
        const auto run=[&](S mutation,const QByteArray &ack,S verify,const QByteArray &after,bool firstValid=true){
            QList<QByteArray> requests;
            auto result=adjustLearnedSetting2J(0xc6,+1,[&](const QByteArray &request,const QByteArray &,int,QByteArray *response,bool *sent){
                requests.append(request);*sent=true;
                if(requests.size()==1){*response=firstValid?before:before.left(6);return S::Positive;}
                if(requests.size()==2){*response=ack;return mutation;}
                *response=after;return verify;
            },[](){return false;});
            return qMakePair(result,requests);
        };
        const auto good=run(S::Positive,QByteArray::fromHex("71c6"),S::Positive,QByteArray::fromHex("613affff00010000"));
        ok&=require(good.first.outcome==O::Confirmed&&good.second==QList<QByteArray>{QByteArray::fromHex("213a"),QByteArray::fromHex("31c60001"),QByteArray::fromHex("213a")},
            "2J settings fresh read exact write exact readback, no repeated mutation");
        const auto unchanged=run(S::Positive,QByteArray::fromHex("71c6"),S::Positive,before);
        const auto refusal=run(S::Negative,QByteArray::fromHex("7f3110"),S::Positive,before);
        const auto lost=run(S::Timeout,{},S::Positive,before);
        const auto invalid=run(S::Positive,QByteArray::fromHex("71c6"),S::Positive,before,false);
        const auto lostRead=run(S::Positive,QByteArray::fromHex("71c6"),S::Timeout,{});
        ok&=require(unchanged.first.outcome==O::ReadbackUnconfirmed&&unchanged.second.size()==3&&
            refusal.first.outcome==O::Refused&&refusal.second.size()==2&&!refusal.first.recoveryRequired&&
            lost.first.outcome==O::Uncertain&&lost.first.recoveryRequired&&lost.second.size()==2&&
            invalid.first.outcome==O::BeforeUnavailable&&invalid.second.size()==1&&
            lostRead.first.outcome==O::ReadbackUnconfirmed&&lostRead.first.recoveryRequired,
            "2J settings refusal, ACK without change, lost ACK and readback kept distinct");
    }
    // Explicit save reasserts the current ignition correction to request
    // storage. Explicit correction reset never sends C9 or clears DTCs.
    {
        using O=LearnedSettingOutcome;using S=ReplyStatus;using P=LearnedSettingsOperation;
        const auto run=[&](P operation,QByteArray current,int failId=-1,bool timeout=false,bool changedSave=false){
            QList<QByteArray> requests;
            auto result=manageLearnedSettings2J(operation,[&](const QByteArray &request,const QByteArray &,int,QByteArray *response,bool *sent){
                requests.append(request);*sent=true;
                if(request==QByteArray::fromHex("213a")){*response=current;return S::Positive;}
                const int id=Mems2JProtocol::byte(request,1);
                if(id==failId){*response=timeout?QByteArray{}:QByteArray::fromHex("7f3110");return timeout?S::Timeout:S::Negative;}
                const int offset=learnedSettingOffset(quint8(id));
                current[offset]=request.at(2);current[offset+1]=request.at(3);
                if(id==0xdb&&current.size()==10){current[8]=request.at(2);current[9]=request.at(3);}
                if(changedSave&&operation==P::Save)current[5]=char(1);
                *response=QByteArray::fromHex("71")+request.mid(1,1);return S::Positive;
            },[](){return false;});
            return qMakePair(result,requests);
        };
        const auto save=run(P::Save,QByteArray::fromHex("613affff00000005"));
        ok&=require(save.first.outcome==O::SaveRequested&&save.second==QList<QByteArray>{
            QByteArray::fromHex("213a"),QByteArray::fromHex("31c5ffff"),QByteArray::fromHex("213a")},
            "2J save requests storage without altering a correction");
        const auto drift=run(P::Save,QByteArray::fromHex("613affff00000005"),-1,false,true);
        const auto lost=run(P::Save,QByteArray::fromHex("613affff00000005"),0xc5,true);
        ok&=require(drift.first.outcome==O::ReadbackUnconfirmed&&lost.first.outcome==O::Uncertain&&
            lost.first.recoveryRequired&&lost.second.size()==2,"2J save does not claim persistence or retry ambiguous ACK");
        const auto reset=run(P::ResetCorrections,QByteArray::fromHex("613affff000200030004"));
        ok&=require(reset.first.outcome==O::ResetCorrectionsConfirmed&&reset.second==QList<QByteArray>{
            QByteArray::fromHex("213a"),QByteArray::fromHex("31c50000"),QByteArray::fromHex("213a"),
            QByteArray::fromHex("31c60000"),QByteArray::fromHex("213a"),QByteArray::fromHex("31db0000"),
            QByteArray::fromHex("213a")}&&learnedAdaptationsAtDefaults(reset.first.after),
            "2J targeted reset both banks, readback each, no C9");
        const auto refused=run(P::ResetCorrections,QByteArray::fromHex("613affff00020003"),0xdb);
        const auto already=run(P::ResetCorrections,QByteArray::fromHex("613a000000000000"));
        const auto invalid=run(P::ResetCorrections,QByteArray::fromHex("613a0000"));
        ok&=require(refused.first.outcome==O::ResetCorrectionsIncomplete&&!refused.first.recoveryRequired&&
            refused.second.size()==6&&already.first.outcome==O::ResetCorrectionsConfirmed&&already.second.size()==1&&
            invalid.first.outcome==O::BeforeUnavailable&&invalid.second.size()==1,
            "2J targeted reset partial, already default and invalid read distinguished");
    }
    ok&=require(frame(learnedDataResetRequest())==QByteArray::fromHex("0231c9fc"),"2J learned-data reset frame");
    {
        QByteArray payload;
        ok&=require(unpack(QByteArray::fromHex("0231c9fc"),&payload)&&payload==learnedDataResetRequest(),
            "2J reset request short length and checksum");
        ok&=require(unpack(QByteArray::fromHex("0271c93c"),&payload)&&learnedDataResetAcknowledged(payload),
            "2J reset response short length and checksum");
        ok&=require(!unpack(QByteArray::fromHex("0231c9fd"),&payload)&&
            !unpack(QByteArray::fromHex("0231c9"),&payload)&&
            !unpack(QByteArray::fromHex("0331c9fc"),&payload),"2J reset malformed length/checksum rejected");
    }
    ok&=require(learnedDataResetAcknowledged(QByteArray::fromHex("71c9"))&&
        !learnedDataResetAcknowledged(QByteArray::fromHex("71cb"))&&
        !learnedDataResetAcknowledged(QByteArray::fromHex("7f3110"))&&
        !learnedDataResetAcknowledged(QByteArray::fromHex("71c900")),"2J reset exact acknowledgement distinct from clear faults");
    {
        using S=ReplyStatus;
        ok&=require(!mutationUncertain(false,false,S::Timeout,{})&&
            mutationUncertain(true,false,S::Timeout,{})&&
            !mutationUncertain(true,true,S::StoppedPositive,QByteArray::fromHex("71cb")),"CB/C9 submission uncertainty");
        ok&=require(!mutationUncertain(true,false,S::Negative,QByteArray::fromHex("7f3110"))&&
            mutationUncertain(true,false,S::Negative,QByteArray::fromHex("7f3178"))&&
            mutationUncertain(true,false,S::Negative,QByteArray::fromHex("7f311000")),"CB/C9 only terminal refusal resolves mutation");
        ok&=require(mutationPreflightReady(true,0,0,false,false)&&
            !mutationPreflightReady(false,0,0,false,false)&&!mutationPreflightReady(true,1,0,false,false)&&
            !mutationPreflightReady(true,0,1,false,false)&&!mutationPreflightReady(true,0,0,true,false)&&
            !mutationPreflightReady(true,0,0,false,true),"CB/C9 unresolved context or serial queue prevents TX");
    }
    // Mapper comparison: exercise the exact CB preflight helper with a fake
    // exchange. These are synthetic responses, not a physical ECU test.
    {
        using S=ReplyStatus;
        const auto exercise=[&](const QList<QByteArray> &responses,int failAt,bool stopAtPause,
                                QList<QByteArray> &requests,bool &recovery){
            int i=0;
            return renewFaultClearSession(
                [&](const QByteArray &request,const QByteArray &,QByteArray *reply,bool *sent){
                    requests.append(request);*sent=true;
                    const int at=i++;
                    if(at==failAt)return S::Timeout;
                    *reply=responses.value(at);
                    return reply->startsWith(QByteArray::fromHex("7f"))?S::Negative:S::Positive;
                },[&](){return !stopAtPause;},[](){return false;},&recovery);
        };
        QList<QByteArray> req;bool recovery=false;
        const auto session=QByteArray::fromHex("50a0");
        const auto nonzero=QByteArray::fromHex("67011234");
        const auto zero=QByteArray::fromHex("67010000");
        const auto keyOk=QByteArray::fromHex("6702");
        ok&=require(exercise({session,nonzero,keyOk},-1,false,req,recovery)&&!recovery&&
            req==QList<QByteArray>{QByteArray::fromHex("10a0"),QByteArray::fromHex("2701"),QByteArray::fromHex("27028247")},
            "CB renew session then seed then computed key");
        req.clear();
        ok&=require(exercise({session,zero},-1,false,req,recovery)&&!recovery&&req.size()==2,
            "CB zero seed skips key");
        req.clear();
        ok&=require(!exercise({QByteArray::fromHex("7f1010")},-1,false,req,recovery)&&!recovery&&req.size()==1,
            "CB terminal session refusal prevents security and clear");
        req.clear();
        ok&=require(!exercise({},0,false,req,recovery)&&recovery&&req.size()==1,
            "CB uncertain session request requires recovery");
        req.clear();
        ok&=require(!exercise({session,QByteArray::fromHex("670112")},-1,false,req,recovery)&&recovery&&req.size()==2,
            "CB truncated seed stops transaction");
        req.clear();
        ok&=require(!exercise({session,nonzero,QByteArray::fromHex("7f2735")},-1,false,req,recovery)&&recovery&&req.size()==3,
            "CB key refused prevents clear");
        req.clear();
        ok&=require(!exercise({session},-1,true,req,recovery)&&recovery&&req.size()==1,
            "CB cancelled between stages prevents clear");
        ok&=require(faultClearPendingWindow(QByteArray::fromHex("7f3178"))==10000&&
            faultClearPendingWindow(QByteArray::fromHex("7f317800fa"))==250&&
            faultClearPendingDeadline(900,66435,QByteArray::fromHex("7f3178"))==10900&&
            faultClearPendingDeadline(66000,66435,QByteArray::fromHex("7f3178"))==66435,
            "CB pending extends same receive window with absolute ceiling");
    }
    // Report 46: CB and C9 share the short positive response constructor.
    {
        QByteArray payload;
        ok&=require(unpack(QByteArray::fromHex("0271cb3e"),&payload)&&faultClearAcknowledged(payload),"CB exact framed ACK");
        ok&=require(!faultClearAcknowledged(QByteArray::fromHex("71cb00"))&&
            !faultClearAcknowledged(QByteArray::fromHex("71c9"))&&
            !faultClearAcknowledged(QByteArray::fromHex("7f3110"))&&
            !unpack(QByteArray::fromHex("0271cb3f"),&payload),"CB nonmatching or corrupt ACK cannot confirm clear");
        using S=ReplyStatus;
        ok&=require(mutationReadInterrupted(S::Timeout,true,false)&&
            !mutationReadInterrupted(S::Timeout,false,false)&&
            mutationReadInterrupted(S::StoppedPositive,true,false)&&
            mutationReadInterrupted(S::StoppedNegative,true,false)&&
            mutationReadInterrupted(S::Positive,true,true)&&
            !mutationReadInterrupted(S::Positive,true,false)&&
            !mutationReadInterrupted(S::Negative,true,false),"CB/C9 no next exchange after an unresolved submitted read");
    }
    // Fresh readback, not ACK or a cached zero, authorizes completion.
    {
        LearnedResetReadback r;
        ok&=require(!r.consistent(),"C9 ACK alone is not readback");
        r.adaptations=QByteArray::fromHex("613a000000000000");
        r.faults=QByteArray::fromHex("6119")+QByteArray(26,char(0));
        ok&=require(r.consistent()&&!r.liveConfirmed(),"C9 historical bytes alone not live confirmation");
        r.faultsLive=true;
        ok&=require(!r.liveConfirmed(),"C9 one live block insufficient");
        r.adaptationsLive=true;
        ok&=require(r.liveConfirmed(),"C9 both live blocks confirm");
        r.interrupted=true;
        ok&=require(r.consistent()&&!r.liveConfirmed(),"C9 interrupted final reply is evidence only");
        r.interrupted=false;
        r.adaptations=QByteArray::fromHex("613a0000000000000000");
        r.faults[10]=char(1);r.faults[14]=char(1);r.faults[22]=char(1);r.faults[26]=char(1);
        ok&=require(r.consistent(),"C9 two-bank readback with current faults");
        // Every bit of the five historical registers must be clear,
        // including inferred faults in byte 27; current faults are independent.
        for(int i:{2,3,4,5,6,7,8,9,18,19,20,21,24,25,27})
            for(int bit=0;bit<8;++bit){
                r.faults[i]=char(1u<<bit);
                ok&=require(!r.consistent(),"C9 remaining historical bit not confirmed");
                r.faults[i]=char(0);
            }
        for(int i:{10,11,12,13,14,15,16,17,22,23,26}){
            const char previous=r.faults.at(i);
            r.faults[i]=char(0xff);
            ok&=require(r.consistent(),"C9 independent current/detected register does not block readback");
            r.faults[i]=previous;
        }
        ok&=require(r.consistent(),"C9 all five historical registers cleared");
        r.adaptations[9]=char(1);ok&=require(!r.consistent(),"C9 nonzero second bank");
        r.adaptations=QByteArray::fromHex("613a00000000");ok&=require(!r.consistent(),"C9 truncated adaptations");
        r.adaptations=QByteArray::fromHex("613a000000000000");r.faults.truncate(27);ok&=require(!r.consistent(),"C9 truncated fault read");
        r.faults=QByteArray::fromHex("7f2110");ok&=require(!r.consistent(),"C9 fault refusal");
    }
    // Documented RAM windows are additional knowledge, never a connection gate.
    const QStringList ramNames{QStringLiteral("ADJMP002"),QStringLiteral("ADJMP003"),
        QStringLiteral("KMJ7P003"),QStringLiteral("KMJ7V001"),QStringLiteral("KSJBI009"),
        QStringLiteral("KSJBP005"),QStringLiteral("KSJBP007"),
        QStringLiteral("KSJ3P008"),QStringLiteral("KSJ3P010")};
    const int baseAddresses[]={0x028c,0x028c,0x0328,0x032c,0x02ec,0x0298,0x0298,0x02a4,0x02a4};
    const int countAddresses[]={0x041e,0x0428,0x04c6,0x04cc,0x0478,0x0424,0x0424,0x0434,0x0432};
    const int advanceAddresses[]={0x0342,0x0342,0x03ea,0x03ee,0x03a0,0x034c,0x034c,0x035a,0x035a};
    const int stateAddresses[]={0x0536,0x0540,0x05ff,0x0607,0x0597,0x0543,0x0543,0x0557,0x0555};
    for(int i=0;i<ramNames.size();++i){
        const auto plan=documentedRam2JReads(ramNames.at(i));
        ok&=require(plan.size()==15,"fifteen documented RAM windows");
        if(plan.size()!=15)continue;
        const int lambdaAddresses[]={0x04e4,0x04ee,0x05ad,0x05b3,0x0548,0x04f4,0x04f4,0x0507,0x0505};
        ok&=require(plan.at(5).address==lambdaAddresses[i]&&plan.at(5).count==14,"documented lambda and idle phase window");
        const int idleSpeedAddresses[]={0x02c0,0x02c0,0x0368,0x036c,0x031e,0x02ca,0x02ca,0x02d8,0x02d8};
        const int phaseAddresses[]={0x04ed,0x04f7,0x05b6,0x05bc,0x0551,0x04fd,0x04fd,0x0510,0x050e};
        const auto &phaseWindow=plan.at(5);
        const auto &speedWindow=plan.at(11);
        ok&=require(phaseWindow.fields.at(phaseWindow.fields.size()-2).address==phaseAddresses[i]&&
            phaseWindow.fields.at(phaseWindow.fields.size()-2).key==QStringLiteral("idle_test_phase")&&
            phaseWindow.fields.at(phaseWindow.fields.size()-2).unsignedValue,"exact phase address and unsigned byte");
        ok&=require(speedWindow.address==idleSpeedAddresses[i]&&speedWindow.count==6&&speedWindow.fields.size()==3,
            "exact three-word idle-test window");
        for(unsigned b=0;b<256;++b){
            QByteArray packet(15,char(0));packet[0]=char(0x63);packet[10]=char(b);packet[14]=char(255-b);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(phaseWindow,packet,&decoded)&&
                decoded.value("idle_test_phase").toUInt()==b&&
                decoded.value("_received").toMap().value("idle_test_phase").toUInt()==b&&
                decoded.value("iac_monitor_phase").toUInt()==255-b&&
                decoded.value("_received").toMap().value("iac_monitor_phase").toUInt()==255-b,
                "phase byte including unrecognized states");
        }
        const auto &monitor=phaseWindow.fields.last();
        ok&=require(monitor.key==QStringLiteral("iac_monitor_phase")&&monitor.address==phaseWindow.address+13&&monitor.unsignedValue,
            "independent response monitor phase address");
        const int baseLearned[]={0x059a,0x05a2,0x066e,0x0676,0x05fe,0x05aa,0x05aa,0x05be,0x05ba};
        const auto &baseWindow=plan.at(14);
        ok&=require(baseWindow.address==baseLearned[i]&&baseWindow.count==3&&baseWindow.fields.size()==1&&
            baseWindow.fields.first().address==baseLearned[i]&&baseWindow.fields.first().key==QStringLiteral("idle_learned_base_steps"),
            "exact learned base address and unique response length");
        QVariantMap learned;
        ok&=require(decodeRam2JRead(baseWindow,QByteArray::fromHex("6300f9ff"),&learned)&&
            learned.value("idle_learned_base_steps").toDouble()==124.5&&
            learned.value("_received").toMap().value("idle_learned_base_steps").toUInt()==249u&&
            !learned.contains("idle_steps"),"learned half steps independent of live position");
        ok&=require(decodeRam2JRead(baseWindow,QByteArray::fromHex("630000ff"),&learned)&&
            learned.value("idle_learned_base_steps").toDouble()==0&&
            !decodeRam2JRead(baseWindow,QByteArray::fromHex("630000"),&learned), "real zero and truncated learned reply");
        ok&=require(!decodeRam2JRead(phaseWindow,QByteArray::fromHex("630000000000000000000000"),&learned),
            "old short phase reply not attributed to extended window");
        QVariantMap speedTest;
        ok&=require(decodeRam2JRead(speedWindow,QByteArray::fromHex("630064012cd120"),&speedTest)&&
            speedTest.value("idle_test_speed_difference_rpm").toInt()==100&&
            speedTest.value("idle_test_max_difference_rpm").toInt()==300&&
            speedTest.value("idle_test_error_reference_rpm").toInt()==-12000&&
            speedTest.value("_received").toMap().value("idle_test_error_reference_rpm").toUInt()==0xd120u,
            "signed stored words including negative initialization sentinel");
        ok&=require(decodeRam2JRead(speedWindow,QByteArray::fromHex("63000000002ee0"),&speedTest)&&
            speedTest.value("idle_test_speed_difference_rpm").toInt()==0&&
            speedTest.value("idle_test_max_difference_rpm").toInt()==0&&
            speedTest.value("idle_test_error_reference_rpm").toInt()==12000,
            "received zeros and positive initialization sentinel");
        const int stepAddresses[]={0xc6,0xc6,0xe2,0xe2,0x118,0xc6,0xc6,0xc6,0xc6};
        const int purgeAppliedAddr[]={0xbc,0xbc,0xda,0xda,0x110,0xbc,0xbc,0xbc,0xbc};
        const int purgeOutputAddr[]={0xc0,0xc0,0xdc,0xdc,0x112,0xc0,0xc0,0xc0,0xc0};
        const int purgeOnAddr[]={0x03c6,0x03d0,0x046e,0x0476,0x0422,0x03ce,0x03ce,0x03e0,0x03dc};
        const auto &step=plan.at(12);
        ok&=require(step.address==purgeAppliedAddr[i]&&step.count==24&&step.fields.size()==5&&
            step.fields.at(0).address==stepAddresses[i]&&step.fields.at(1).address==stepAddresses[i]+6&&
            step.fields.at(2).address==stepAddresses[i]+10&&step.fields.at(3).address==purgeAppliedAddr[i]&&
            step.fields.at(4).address==purgeOutputAddr[i]&&step.fields.at(4).mask==2,
            "exact independent IAC and purge fields in shared window");
        const int pos=1+stepAddresses[i]-step.address;
        QByteArray positions(25,char(0));positions[0]=char(0x63);
        positions[pos]=char(0xff);positions[pos+1]=char(0xfd);
        positions[pos+6]=char(0x01);positions[pos+7]=char(0x01);
        positions[pos+10]=char(0x00);positions[pos+11]=char(0x05);
        positions[1]=char(0x09);positions[2]=char(0xc4);
        positions[1+purgeOutputAddr[i]-step.address]=char(2);
        QVariantMap stepValues;
        ok&=require(decodeRam2JRead(step,positions,&stepValues)&&
            stepValues.value("iac_forced_position_steps").toDouble()==-1.5&&
            stepValues.value("iac_selected_position_steps").toDouble()==128.5&&
            stepValues.value("iac_commanded_position_steps").toDouble()==2.5&&
            stepValues.value("_received").toMap().value("iac_forced_position_steps").toUInt()==65533u&&
            !stepValues.contains("idle_steps")&&!stepValues.contains("purge_requested_percent")&&
            stepValues.value("purge_applied_percent").toDouble()==25.0&&
            stepValues.value("purge_output_requested").toBool(),"signed half steps and independent purge demand");
        ok&=require(!decodeRam2JRead(step,positions.left(24),&stepValues),"truncated shared response refused");
        const auto &pwm=plan.at(13);
        ok&=require(pwm.address==purgeOnAddr[i]&&pwm.count==4&&pwm.fields.size()==2&&
            pwm.fields.at(1).address==purgeOnAddr[i]+2,"exact independent PWM word addresses");
        QVariantMap pwmValues;
        ok&=require(decodeRam2JRead(pwm,QByteArray::fromHex("630019004b"),&pwmValues)&&
            pwmValues.value("purge_on_time_ms").toDouble()==25&&pwmValues.value("purge_off_time_ms").toDouble()==75,
            "nominal PWM intervals");
        ok&=require(decodeRam2JRead(pwm,QByteArray::fromHex("630065ffff"),&pwmValues)&&
            pwmValues.value("purge_on_time_ms").toDouble()==101&&pwmValues.value("purge_off_time_ms").toDouble()==-1&&
            pwmValues.value("_received").toMap().value("purge_off_time_ms").toUInt()==65535u,
            "out-of-range stored intervals retained, not clamped");
        ok&=require(!decodeRam2JRead(pwm,QByteArray::fromHex("63001900"),&pwmValues),"truncated PWM response refused");
        const int airAddresses[]={0x056c,0x0576,0x0641,0x0649,0x05d0,0x057c,0x057c,0x0590,0x058e};
        const auto &backup=plan.at(6);
        ok&=require(backup.address==airAddresses[i]&&backup.count==21&&backup.fields.size()==(i<4?25:24),"documented backup window");
        const unsigned masks[]={i<4?2u:4u,i<4?8u:16u,(i==2||i==3)?128u:1u,
            (i==2||i==3)?128u:(i<2?1u:2u),i<4?2u:4u};
        const int offsets[]={0,0,(i==2||i==3)?1:2,(i==2||i==3)?4:5,9};
        // T04/T06: one phase byte and three independent bits in the same windows.
        const auto &learnPhase=phaseWindow.fields.at(phaseWindow.fields.size()-3);
        ok&=require(learnPhase.key==QStringLiteral("idle_learning_phase")&&learnPhase.address==phaseWindow.address+8&&
            learnPhase.unsignedValue,"learning phase uses the independently proven byte");
        const char *monitorKeys[]={"idle_learning_authorized","iac_monitor_pass_signal","iac_monitor_abort_signal"};
        const int monitorOffsets[]={12,i<3?12:13,12};
        const unsigned monitorMasks[]={i<3?2u:i==3?4u:8u,i<3?0x80u:i==3?1u:2u,i<3?4u:i==3?8u:0x10u};
        for(int j=0;j<3;++j){
            const auto &f=backup.fields.at(backup.fields.size()-5+j);
            ok&=require(f.key==QString::fromLatin1(monitorKeys[j])&&f.address==backup.address+monitorOffsets[j]&&f.mask==monitorMasks[j],
                "exact learning and IAC monitor addresses and masks");
            QByteArray bits(22,char(0));bits[0]=char(0x63);bits[1+monitorOffsets[j]]=char(monitorMasks[j]);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,bits,&decoded),"monitor bit response");
            for(int k=0;k<3;++k)ok&=require(decoded.value(QString::fromLatin1(monitorKeys[k])).toBool()==(j==k),"monitor bits independent");
        }
        // T07-D/G: separate result and guard, exact per-map masks and offsets.
        const auto selfTestWindow=documentedSelfTestObservation(ramNames.at(i));
        ok&=require(selfTestWindow.address==backup.address&&selfTestWindow.count==backup.count&&
            selfTestWindow.fields.size()==2&&ram2JReadPayload(selfTestWindow)==ram2JReadPayload(backup),
            "T07 explicit startup flags use only the existing proven window");
        if(selfTestWindow.fields.size()==2){
            ok&=require(selfTestWindow.fields.at(0).key==QStringLiteral("ecu_self_test_ram_positive_flag")&&
                selfTestWindow.fields.at(1).key==QStringLiteral("ecu_self_test_read_guard"),
                "T07 independent startup flags only");
        }
        {
            const QString identity=QStringLiteral("KSJ3P008");
            const QString a=QStringLiteral("ecu_self_test_ram_positive_flag"),b=QStringLiteral("ecu_self_test_read_guard");
            QVariantMap received{{a,0},{b,1},{QStringLiteral("_measurement_available"),QVariantMap{{a,true},{b,true}}},
                {QStringLiteral("_received_at"),QVariantMap{{a,qint64(1000)},{b,qint64(1000)}}},
                {QStringLiteral("_measurement_field_sequence"),QVariantMap{{a,QVariant::fromValue(qulonglong(4))},{b,QVariant::fromValue(qulonglong(4))}}}};
            received.insert(QStringLiteral("_received_at"),QVariantMap{{a,qint64(1000)},{b,qint64(1001)}});
            const auto prior=cachedSelfTestObservation(received,identity,1100);
            ok&=require(prior.value(QStringLiteral("received_at")).toLongLong()==1001,"T07 same packet across millisecond boundary");
            ok&=require(!prior.isEmpty()&&prior.value(a).toInt()==0,"T07 coherent cached zero before C8");
            QVariantMap after=prior;
            after.insert(QStringLiteral("receipt_sequence"),QVariant::fromValue(qulonglong(5)));
            after.insert(QStringLiteral("received_at"),qint64(1200));
            ok&=require(compareSelfTestObservations(prior,after)==QStringLiteral("unchanged"),"T07 unchanged is not execution proof");
            after.insert(a,1);
            ok&=require(compareSelfTestObservations(prior,after)==QStringLiteral("changed"),"T07 actual changed flag, not proof of fresh execution");
            auto invalid=after;invalid.remove(b);
            ok&=require(compareSelfTestObservations(prior,invalid)==QStringLiteral("unavailable")&&
                compareSelfTestObservations(prior,prior)==QStringLiteral("unavailable")&&
                cachedSelfTestObservation(received,QStringLiteral("UNKNOWN1"),1100).isEmpty()&&
                cachedSelfTestObservation(received,identity,100000).isEmpty(),"T07 missing, duplicate, stale and unknown evidence rejected");
            invalid=after;invalid.insert(QStringLiteral("identity"),QStringLiteral("KSJ3P010"));
            ok&=require(compareSelfTestObservations(prior,invalid)==QStringLiteral("unavailable"),"T07 cross identity comparison rejected");
            received.insert(QStringLiteral("_measurement_field_sequence"),QVariantMap{{a,4},{b,5}});
            ok&=require(cachedSelfTestObservation(received,identity,1100).isEmpty(),"T07 mixed receipts rejected");
        }
        ok&=require(documentedSelfTestObservation(QStringLiteral("UNKNOWN1")).fields.isEmpty()&&
            documentedSelfTestObservation(QString()).fields.isEmpty(),"T07 no invented addresses");
        const auto &ramPositive=backup.fields.at(backup.fields.size()-2);
        const auto &readGuard=backup.fields.last();
        const unsigned ramMask=i<2?0x40u:i<4?0x20u:0x80u;
        const unsigned guardMask=i<4?0x10u:0x20u;
        ok&=require(ramPositive.key==QStringLiteral("ecu_self_test_ram_positive_flag")&&
            ramPositive.address==backup.address+5&&ramPositive.mask==ramMask&&
            readGuard.key==QStringLiteral("ecu_self_test_read_guard")&&
            readGuard.address==backup.address+10&&readGuard.mask==guardMask,
            "T07 exact independent RAM result and read guard");
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet(22,char(0));packet[0]=char(0x63);
            packet[6]=char(bits);packet[11]=char(bits^0xffu);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,packet,&decoded)&&
                decoded.contains(ramPositive.key)&&decoded.value(ramPositive.key).toBool()==bool(bits&ramMask)&&
                decoded.contains(readGuard.key)&&decoded.value(readGuard.key).toBool()==bool((bits^0xffu)&guardMask)&&
                decoded.value("_received").toMap().value(ramPositive.key).toUInt()==bits&&
                decoded.value("_received").toMap().value(readGuard.key).toUInt()==(bits^0xffu),
                "T07 raw byte and masked signals retained, not an ECU verdict");
        }
        ok&=require(ramFieldNeededByScope(ramPositive.key,Mems2JAcquisition::Errors)&&
            ramFieldNeededByScope(readGuard.key,Mems2JAcquisition::Full)&&
            !ramFieldNeededByScope(readGuard.key,Mems2JAcquisition::Actuators)&&
            !ramFieldNeededByScope(ramPositive.key,Mems2JAcquisition::Overview),
            "T07 scoped acquisition, no new window or global polling");
        const int throttle[]={0x051c,0x0526,0x05e6,0x05ee,0x0580,0x052c,0x052c,0x0540,0x053e};
        const int validation[]={0x021e,0x021e,0x029b,0x029e,0x027b,0x0229,0x0229,0x0232,0x0232};
        const bool kmj=i==2||i==3;
        const auto &strategy=plan.at(7);
        const auto &sync=plan.at(8);
        ok&=require(strategy.address==throttle[i]&&strategy.count==12&&strategy.fields.size()==2&&
            strategy.fields.at(1).address==throttle[i]+(kmj?9:7),"exact MAP and throttle states");
        ok&=require(sync.address==validation[i]&&sync.count==13&&sync.fields.size()==(kmj?10:9)&&
            sync.fields.at(0).mask==(kmj?2:1)&&sync.fields.at(1).address==validation[i]+(kmj?10:i<2?8:9)&&
            sync.fields.at(1).mask==(kmj?0x20:i<2?0x10:1)&&
            sync.fields.at(2).address==validation[i]+3&&sync.fields.at(2).mask==(kmj?0x80:i<2?1:8),
            "exact independent synchronization masks");
        if(kmj)ok&=require(sync.fields.at(3).address==validation[i]+9&&sync.fields.at(3).mask==4,"KMJ cam loss address");
        QByteArray enumPacket(13,char(0));enumPacket[0]=char(0x63);enumPacket[1]=char(3);
        enumPacket[1+(kmj?9:7)]=char(0xff);
        QVariantMap enumDecoded;
        ok&=require(decodeRam2JRead(strategy,enumPacket,&enumDecoded)&&
            enumDecoded.value("throttle_strategy_state").toUInt()==3&&
            enumDecoded.value("map_strategy_state").toUInt()==255,"state 3 and unknown unsigned enum not coerced");
        QByteArray syncPacket(14,char(0));syncPacket[0]=char(0x63);
        syncPacket[1]=char(kmj?2:1);syncPacket[1+(kmj?10:i<2?8:9)]=char(kmj?0x20:i<2?0x10:1);
        syncPacket[4]=char(kmj?0x80:i<2?1:8);if(kmj)syncPacket[10]=char(4);
        QVariantMap syncDecoded;
        ok&=require(decodeRam2JRead(sync,syncPacket,&syncDecoded)&&
            syncDecoded.value("crank_missing_tooth_validation_failed").toBool()&&
            syncDecoded.value("crank_missing_tooth_interval_invalid").toBool()&&syncDecoded.value("cam_signal_ok").toBool()&&
            (kmj?syncDecoded.value("cam_sync_loss_detected").toBool():!syncDecoded.contains("cam_sync_loss_detected")),
            "separate sync flags and no guessed cam loss");
        QByteArray failed(22,char(0));failed[0]=char(0x63);failed[11]=char(4);
        QVariantMap start;
        ok&=require(decodeRam2JRead(backup,failed,&start)&&
            (i<4?start.value("engine_failed_start").toBool():!start.contains("engine_failed_start")),
            "failed start only on four documented variants");
        // Lot 93: exact independent SCI, idle and adaptation flags.
        const int noise[]={0x0573,0x057d,0x0648,0x0650,0x05d7,0x0583,0x0583,0x0597,0x0595};
        const int idle[]={0x057e,0x0588,0x0653,0x065b,0x05e2,0x058e,0x058e,0x05a2,0x05a0};
        const int irq[]={0x0224,0x0224,0x02a2,0x02a5,0x0281,0x022f,0x022f,0x0238,0x0238};
        const int idx=i<4?6:5;
        const char *internalKeys[]={"ecu_serial_noise_flag","ecu_serial_data_loss_flag",
            "ecu_serial_frame_error_flag","idle_control_abort_flag","adaptation_disabled_fault_flag"};
        const int internalAddresses[]={noise[i],noise[i]+1,noise[i]+4,idle[i],idle[i]};
        const unsigned internalMasks[]={i<4?0x20u:0x40u,i<4?0x20u:0x40u,i<4?1u:4u,
            i<3?0x20u:i==3?0x40u:0x80u,i<3?8u:i==3?0x10u:0x20u};
        if(backup.fields.size()==idx+19)for(int j=0;j<5;++j){
            const auto &field=backup.fields.at(idx+j);
            ok&=require(field.key==QString::fromLatin1(internalKeys[j])&&field.address==internalAddresses[j]&&
                field.mask==internalMasks[j],"exact SCI/idle/adaptation source");
            QByteArray packet(22,char(0));packet[0]=char(0x63);
            packet[1+internalAddresses[j]-backup.address]=char(internalMasks[j]);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,packet,&decoded),"SCI/idle masked read");
            for(int k=0;k<5;++k)
                ok&=require(decoded.contains(QString::fromLatin1(internalKeys[k]))&&
                    decoded.value(QString::fromLatin1(internalKeys[k])).toBool()==(k==j),
                    "independent internal flags, shared byte not conflated");
        }
        const unsigned irqMask=i<2?1u:kmj?0x20u:0x10u;
        ok&=require(sync.fields.at(kmj?4:3).address==irq[i]&&sync.fields.at(kmj?4:3).mask==irqMask&&
            sync.fields.at(kmj?4:3).key==QStringLiteral("ecu_serial_unexpected_interrupt_flag"),"exact SCI interrupt flag");
        QByteArray irqPacket(14,char(0));irqPacket[0]=char(0x63);
        irqPacket[1+irq[i]-sync.address]=char(irqMask);
        QVariantMap irqDecoded;
        ok&=require(decodeRam2JRead(sync,irqPacket,&irqDecoded)&&irqDecoded.value("ecu_serial_unexpected_interrupt_flag").toBool()&&
            !irqDecoded.value("crank_missing_tooth_validation_failed").toBool()&&!irqDecoded.value("cam_signal_ok").toBool()&&
            !irqDecoded.value("crank_missing_tooth_interval_invalid").toBool(),"SCI interrupt independent of synchronization");
        // Lot 94: independently documented storage warnings, structure and TX loss.
        const int contentAddresses[]={0x057c,0x0586,0x0651,0x0659,0x05e0,0x058c,0x058c,0x05a0,0x059e};
        const int defaultAddresses[]={0x0221,0x0221,0x029f,0x02a2,0x027e,0x022c,0x022c,0x0235,0x0235};
        const int txAddresses[]={0x05b4,0x05bc,0x068a,0x0692,0x0618,0x05c4,0x05c4,0x05d8,0x05d4};
        const unsigned contentMask=i<3?8u:i==3?0x10u:0x20u;
        const unsigned defaultMask=i<2?2u:kmj?1u:0x10u;
        const unsigned previousMask=i<2?2u:kmj?4u:0x10u;
        // Lot 95: two strategy bits in existing window, independent of DTCs.
        const int inhibitAddresses[]={0x0579,0x0583,0x064e,0x0656,0x05dd,0x0589,0x0589,0x059d,0x059b};
        const int stopAddresses[]={0x0576,0x0580,0x064b,0x0653,0x05da,0x0586,0x0586,0x059a,0x0598};
        const unsigned inhibitMask=i<3?1u:i==3?2u:4u;
        const unsigned stopMask=i<4?0x20u:0x80u;
        const auto &inhibit=backup.fields.at(idx+5);
        const auto &stop=backup.fields.at(idx+6);
        ok&=require(inhibit.key==QStringLiteral("fuel_cranking_inhibited")&&
            inhibit.address==inhibitAddresses[i]&&inhibit.mask==inhibitMask&&
            stop.key==QStringLiteral("ignition_coil_stop_request")&&
            stop.address==stopAddresses[i]&&stop.mask==stopMask,
            "exact independent fuel inhibition and coil stop request");
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet(22,char(0));packet[0]=char(0x63);
            packet[1+inhibit.address-backup.address]=char(bits);
            packet[1+stop.address-backup.address]=char(0xffu^bits);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,packet,&decoded)&&
                decoded.value("fuel_cranking_inhibited").toBool()==bool(bits&inhibitMask)&&
                decoded.value("ignition_coil_stop_request").toBool()==bool((0xffu^bits)&stopMask)&&
                decoded.value("_received").toMap().value("fuel_cranking_inhibited").toUInt()==bits&&
                decoded.value("_received").toMap().value("ignition_coil_stop_request").toUInt()==(0xffu^bits)&&
                (i<4?decoded.value("engine_failed_start").toBool()==bool((0xffu^bits)&4u):
                !decoded.contains("engine_failed_start")),
                "strategy bits independent of failed start and raw bytes retained");
        }
        const auto &structure=backup.fields.at(idx+7);
        ok&=require(structure.address==contentAddresses[i]&&structure.mask==contentMask&&
            structure.key==QStringLiteral("ecu_message_contents_error_flag"),"exact structure bit including KMJ V");
        QByteArray contentPacket(22,char(0));contentPacket[0]=char(0x63);
        contentPacket[1+structure.address-backup.address]=char(contentMask);
        QVariantMap contents;
        ok&=require(decodeRam2JRead(backup,contentPacket,&contents)&&
            contents.value("ecu_message_contents_error_flag").toBool()&&!contents.value("ecu_serial_noise_flag").toBool()&&
            !contents.value("ecu_serial_data_loss_flag").toBool()&&!contents.value("ecu_serial_frame_error_flag").toBool(),
            "structure error independent of SCI errors");
        // Lot 101: three separate idle-test bits, including shared SCI and
        // structure bytes; false is an observation, never an inferred fault.
        const int conditions[]={0x0570,0x057a,0x0644,0x064c,0x05d4,0x0580,0x0580,0x0594,0x0592};
        const int pass[]={0x057b,0x0585,0x0650,0x0659,0x05e0,0x058c,0x058c,0x05a0,0x059e};
        const int range[]={0x057f,0x0589,0x0654,0x065d,0x05e4,0x0590,0x0590,0x05a4,0x05a2};
        const unsigned condMask=i<2?1u:i<4?0x80u:2u;
        const unsigned resultMask=i<3?0x80u:i==3?1u:2u;
        const char *idleKeys[]={"idle_test_conditions_met","idle_test_pass_signal","idle_test_speed_difference_in_range"};
        const int idleAddresses[]={conditions[i],pass[i],range[i]};
        const unsigned idleMasks[]={condMask,resultMask,resultMask};
        for(int j=0;j<3;++j){
            const auto &field=backup.fields.at(idx+8+j);
            ok&=require(field.key==QString::fromLatin1(idleKeys[j])&&field.address==idleAddresses[j]&&
                field.mask==idleMasks[j],"exact idle-test flag address and mask");
        }
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet(22,char(0));packet[0]=char(0x63);
            for(int j=0;j<3;++j)packet[1+idleAddresses[j]-backup.address]=char(bits);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,packet,&decoded),"idle-test flags read");
            for(int j=0;j<3;++j){
                const auto key=QString::fromLatin1(idleKeys[j]);
                ok&=require(decoded.contains(key)&&decoded.value(key).toBool()==bool(bits&idleMasks[j])&&
                    decoded.value("_received").toMap().value(key).toUInt()==bits,"idle-test mask and raw byte");
            }
        }
        // Lot 103: independent ECU immobilisation status, not the input.
        const int immAddresses[]={0x0571,0x057b,0x0646,0x064e,0x05d6,0x0582,0x0582,0x0596,0x0594};
        const unsigned immMask=i<2?0x80u:i<4?0x40u:1u;
        // Lot 112: separate diagnostic overrides, not general engine
        // inhibition, not immobilisation, not a physical output test.
        const int fuelDisableAddr[]={0x0570,0x057a,0x0645,0x064d,0x05d4,0x0580,0x0580,0x0594,0x0592};
        const int ignDisableAddr[]={0x0572,0x057c,0x0647,0x064f,0x05d6,0x0582,0x0582,0x0596,0x0594};
        const unsigned fuelDisableMask=i<2?0x20u:kmj?0x10u:0x40u;
        const unsigned ignDisableMask=i<4?1u:2u;
        const auto &fuelDisable=backup.fields.at(backup.fields.size()-8);
        const auto &ignDisable=backup.fields.at(backup.fields.size()-7);
        ok&=require(fuelDisable.key==QStringLiteral("diagnostic_fuel_disable")&&
            fuelDisable.address==fuelDisableAddr[i]&&fuelDisable.mask==fuelDisableMask&&
            ignDisable.key==QStringLiteral("diagnostic_ignition_disable")&&
            ignDisable.address==ignDisableAddr[i]&&ignDisable.mask==ignDisableMask,
            "exact independent diagnostic overrides");
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet(22,char(0));packet[0]=char(0x63);
            packet[1+fuelDisableAddr[i]-backup.address]=char(bits);
            packet[1+ignDisableAddr[i]-backup.address]=char(0xffu^bits);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,packet,&decoded)&&
                decoded.contains("diagnostic_fuel_disable")&&decoded.contains("diagnostic_ignition_disable")&&
                decoded.value("diagnostic_fuel_disable").toBool()==bool(bits&fuelDisableMask)&&
                decoded.value("diagnostic_ignition_disable").toBool()==bool((0xffu^bits)&ignDisableMask)&&
                decoded.value("_received").toMap().value("diagnostic_fuel_disable").toUInt()==bits&&
                decoded.value("_received").toMap().value("diagnostic_ignition_disable").toUInt()==(0xffu^bits),
                "independent raw diagnostic overrides");
        }
        const auto &imm=backup.fields.at(backup.fields.size()-6);
        ok&=require(imm.key==QStringLiteral("ecu_immobilised")&&imm.address==immAddresses[i]&&
            imm.mask==immMask,"exact ECU immobilisation source");
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet(22,char(0));packet[0]=char(0x63);
            packet[1+immAddresses[i]-backup.address]=char(bits);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,packet,&decoded)&&
                decoded.contains("ecu_immobilised")&&decoded.value("ecu_immobilised").toBool()==bool(bits&immMask)&&
                decoded.value("_received").toMap().value("ecu_immobilised").toUInt()==bits&&
                !decoded.contains("security_input_high"),"immobilisation mask independent of input, raw retained");
        }
        // Lot 109: force and lock are independent internal requests.
        const int forceAddr[]={0x0222,0x0222,0x02a0,0x02a3,0x027f,0x022d,0x022d,0x0236,0x0236};
        const int lockAddr[]={0x0226,0x0226,0x02a5,0x02a8,0x0283,0x0231,0x0231,0x023a,0x023a};
        const unsigned forceMask=i<2?4u:kmj?8u:0x20u;
        const unsigned lockMask=i<4?4u:0x40u;
        // Lot 111: movement is distinct from force, lock and crank validation.
        const auto &moving=sync.fields.at(sync.fields.size()-5);
        const unsigned movingMask=kmj?0x20u:8u;
        ok&=require(moving.key==QStringLiteral("iac_moving")&&moving.address==validation[i]&&
            moving.mask==movingMask,"exact ECU stepper movement bit");
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet(14,char(0));packet[0]=char(0x63);packet[1]=char(bits);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(sync,packet,&decoded)&&decoded.contains("iac_moving")&&
                decoded.value("iac_moving").toBool()==bool(bits&movingMask)&&
                decoded.value("crank_missing_tooth_validation_failed").toBool()==bool(bits&(kmj?2u:1u))&&
                !decoded.value("iac_force_requested").toBool()&&!decoded.value("iac_lock_requested").toBool()&&
                decoded.value("_received").toMap().value("iac_moving").toUInt()==bits,
                "movement independent of force, lock and crank validation; raw byte preserved");
        }
        const auto &force=sync.fields.at(sync.fields.size()-4);
        const auto &lock=sync.fields.at(sync.fields.size()-3);
        ok&=require(force.key==QStringLiteral("iac_force_requested")&&force.address==forceAddr[i]&&force.mask==forceMask&&
            lock.key==QStringLiteral("iac_lock_requested")&&lock.address==lockAddr[i]&&lock.mask==lockMask,
            "exact independent stepper requests");
        for(unsigned bits=0;bits<256;++bits){
            for(bool selectLock:{false,true}){
                QByteArray packet(14,char(0));packet[0]=char(0x63);
                packet[1+(selectLock?lockAddr[i]:forceAddr[i])-sync.address]=char(bits);
                QVariantMap decoded;
                const auto key=selectLock?QStringLiteral("iac_lock_requested"):QStringLiteral("iac_force_requested");
                const auto other=selectLock?QStringLiteral("iac_force_requested"):QStringLiteral("iac_lock_requested");
                ok&=require(decodeRam2JRead(sync,packet,&decoded)&&decoded.contains(key)&&decoded.contains(other)&&
                    decoded.value(key).toBool()==bool(bits&(selectLock?lockMask:forceMask))&&
                    !decoded.value(other).toBool()&&decoded.value("_received").toMap().value(key).toUInt()==bits,
                    "stepper bit mask independent of other request and raw preserved");
            }
        }
        const auto &defaults=sync.fields.at(sync.fields.size()-2);
        const auto &previous=sync.fields.last();
        ok&=require(defaults.address==defaultAddresses[i]&&defaults.mask==defaultMask&&
            previous.address==defaultAddresses[i]+1&&previous.mask==previousMask,"exact independent storage masks");
        for(int j=0;j<2;++j){
            QByteArray packet(14,char(0));packet[0]=char(0x63);
            packet[1+(j?previous.address:defaults.address)-sync.address]=char(j?previousMask:defaultMask);
            QVariantMap warning;
            ok&=require(decodeRam2JRead(sync,packet,&warning)&&
                warning.value("ecu_saved_data_defaults_warning").toBool()==(j==0)&&
                warning.value("ecu_saved_data_not_latest_warning").toBool()==(j==1)&&
                !warning.value("cam_signal_ok").toBool(),"storage warning independent of other flags");
        }
        const auto &tx=plan.at(9);
        ok&=require(tx.address==txAddresses[i]&&tx.count==1&&tx.fields.size()==1&&tx.fields.first().mask==4,
            "exact single-byte TX window");
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet(2,char(0));packet[0]=char(0x63);packet[1]=char(bits);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(tx,packet,&decoded)&&
                decoded.value("ecu_tx_buffer_loss_flag").toBool()==bool(bits&4u)&&
                decoded.value("_received").toMap().value("ecu_tx_buffer_loss_flag").toUInt()==bits,
                "TX loss bit not buffer full; preserve all raw bits");
        }
        // Lot 96: exact raw CPU32 copied-stack location; no inferred fault.
        const int stackAddresses[]={0x0040,0x0040,0x0048,0x0048,0x0094,0x0040,0x0040,0x0040,0x0040};
        const auto &stack=plan.at(10);
        ok&=require(stack.address==stackAddresses[i]&&stack.count==8&&stack.fields.size()==2&&
            stack.fields.first().address==stack.address&&stack.fields.last().address==stack.address+4&&
            stack.fields.first().width==4&&stack.fields.last().width==4&&
            stack.fields.first().unsignedValue&&stack.fields.last().unsignedValue,"exact eight CPU32 bytes");
        const char *stackPackets[]={"630000000000000000","632700001040a60010","63ffffffff80000000","632000001000002014"};
        const quint32 stack0[]={0u,0x27000010u,0xffffffffu,0x20000010u};
        const quint32 stack1[]={0u,0x40a60010u,0x80000000u,0x00002014u};
        for(int j=0;j<4;++j){
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(stack,QByteArray::fromHex(stackPackets[j]),&decoded)&&
                decoded.value("cpu32_stack_word0_raw").toDouble()==double(stack0[j])&&
                decoded.value("cpu32_stack_word1_raw").toDouble()==double(stack1[j])&&
                decoded.value("_received").toMap().value("cpu32_stack_word0_raw").toUInt()==stack0[j]&&
                decoded.value("_received").toMap().value("cpu32_stack_word1_raw").toUInt()==stack1[j]&&
                !decoded.contains("faults_raw"),"unsigned raw words, including zero and high bit");
        }
        QVariantMap rejected;
        ok&=require(!decodeRam2JRead(stack,QByteArray::fromHex("6300000000000000"),&rejected)&&rejected.isEmpty(),
            "truncated copied stack not decoded");
        const char *backupKeys[]={"intake_air_backup_active","ambient_air_failure_flag",
            "map_range_backup_logged","map_variation_backup_logged","map_backup_active"};
        if(backup.fields.size()==(i<4?25:24))for(int j=0;j<5;++j){
            ok&=require(backup.fields.at(j).address==backup.address+offsets[j]&&
                backup.fields.at(j).mask==masks[j]&&backup.fields.at(j).key==QString::fromLatin1(backupKeys[j]),
                "exact sensor backup mask and address");
            ok&=require(ramFieldNeededByScope(backup.fields.at(j).key,Mems2JAcquisition::Overview)==(j==0||j==4),
                "only live intake and MAP backup bits feed overview lamps");
            QByteArray packet(22,char(0));packet[0]=char(0x63);packet[1+offsets[j]]=char(masks[j]);
            QVariantMap decoded;
            ok&=require(decodeRam2JRead(backup,packet,&decoded),"masked backup reply");
            for(int k=0;k<5;++k)
                ok&=require(decoded.contains(QString::fromLatin1(backupKeys[k]))&&
                    decoded.value(QString::fromLatin1(backupKeys[k])).toBool()==(k==j),
                    "independent backup cause and active flag");
        }
        ok&=require(plan.at(4).address==countAddresses[i]-10&&plan.at(4).count==30&&
                    plan.at(4).fields.size()==10&&plan.at(4).fields.at(5).address==countAddresses[i],
                    "exact transient window and asynchronous event counter");
        for(int word=0;word<6;++word)
            ok&=require(plan.at(4).fields.at(word).address==countAddresses[i]-10+2*word&&
                        plan.at(4).fields.at(word).width==2,
                        "six independent contiguous signed words");
        for(int gain=0;gain<4;++gain)
            ok&=require(plan.at(4).fields.at(6+gain).address==countAddresses[i]+12+2*gain&&
                        plan.at(4).fields.at(6+gain).width==2&&
                        qAbs(plan.at(4).fields.at(6+gain).factor-(gain==0?0.01:0.001))<1e-9,
                        "four independently scaled gain words");
        ok&=require(plan.at(2).address==advanceAddresses[i]&&plan.at(2).fields.at(1).address==advanceAddresses[i]+4&&
                    plan.at(3).address==stateAddresses[i]-1&&plan.at(3).count==2&&
                    plan.at(3).fields.last().address==stateAddresses[i],"exact advance and both state addresses");
        const int asyncAddresses[]={0x0258,0x0258,0x02d8,0x02dc,0x02b8,0x0264,0x0264,0x0270,0x0270};
        const int banks=(i==2||i==3)?2:1;
        ok&=require(plan.at(1).address==asyncAddresses[i]-20&&plan.at(1).count==28&&plan.at(1).fields.size()==7&&
                    plan.at(1).fields.first().address==asyncAddresses[i]-20,
                    "exact cranking and asynchronous window");
        for(int bank=0;bank<banks;++bank)
            ok&=require(plan.at(0).fields.at(bank*3+2).address==plan.at(0).address+4*banks+4*bank,
                        "minimum duration address per bank");
        ok&=require(plan.at(0).fields.at(1).address==baseAddresses[i],"exact documented base address");
        ok&=require(plan.at(0).count==(i==2||i==3?32:16),"one or two documented banks");
        for(int j=0;j<plan.size();++j){
            ok&=require(ram2JReadPayload(plan.at(j)).size()==5,"short read request");
            for(int k=j+1;k<plan.size();++k)
                ok&=require(plan.at(j).count!=plan.at(k).count,"different windows have different response lengths");
            QByteArray zero(1+plan.at(j).count,char(0));zero[0]=char(0x63);
            QVariantMap fields;
            ok&=require(decodeRam2JRead(plan.at(j),zero,&fields),"zero RAM value is received data");
            ok&=require(!decodeRam2JRead(plan.at(j),zero.left(zero.size()-1),&fields),"short RAM reply not decoded");
        }
    }
    ok&=require(documentedRam2JReads(QStringLiteral("UNKNOWN1")).isEmpty()&&
                documentedRam2JReads(QString()).isEmpty(),"no guessed absolute address");
    // Lot 114: end-to-end coverage of every documented RAM field and
    // every window, rather than only the newest fields of one ROM.
    for(const auto &rom:ramNames){
        const auto plan=documentedRam2JReads(rom);
        if(plan.size()!=15){ok&=require(false,"complete RAM rotation");continue;}
        Ram2JTracker audit;
        QVariantMap evidence;
        // The real session derives its RAM identity from received packets.
        // Supply the same synthetic identity to the tracker AND the journal.
        QByteArray identityPacket=QByteArray::fromHex("610e");
        for(char c:rom.toLatin1()){identityPacket.append(c);identityPacket.append(c);}
        decodeMeasurement(0x0e,identityPacket,&evidence);
        ok&=require(MemsStructuredSample::ramIdentity2J(evidence)==rom,
            "RAM rotation fixture has matching received identity");
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&evidence);
        QSet<QString> allKeys;
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        for(const auto &window:plan){
            const auto request=ram2JReadPayload(window);
            const auto previous=evidence;
            ok&=require(!request.isEmpty()&&audit.begin(rom,&evidence)==request,
                "every window issued in the documented order");
            ok&=require(!audit.accept(QByteArray::fromHex("63"),rom,&evidence)&&audit.waiting(),
                "short reply never completes the pending window");
            QByteArray packet(window.count+1,char(0xff));packet[0]=char(0x63);
            ok&=require(audit.accept(packet,rom,&evidence)&&!audit.waiting(),
                "complete high-bit reply accepted after short reply");
            const auto raw=evidence.value("_received").toMap();
            const auto addresses=evidence.value("_ram_field_addresses").toMap();
            const auto sequence=evidence.value("_receipt_sequence").toULongLong();
            const auto now=QDateTime::currentMSecsSinceEpoch();
            for(const auto &f:window.fields){
                ok&=require(!allKeys.contains(f.key),"no RAM key owned by two windows");
                allKeys.insert(f.key);
                const quint32 expectedRaw=f.width==4?0xffffffffu:f.width==2?0xffffu:0xffu;
                const double expected=f.mask?1.0:(f.unsignedValue?double(expectedRaw):-1.0)*f.factor;
                int catalogMatches=0;
                for(int k=0;k<catalog.count;++k)
                    if(f.key==QString::fromLatin1(catalog.rows[k].key)&&
                       QString::fromLatin1(catalog.rows[k].packet)==QStringLiteral("63"))++catalogMatches;
                ok&=require(catalogMatches==1&&evidence.contains(f.key)&&raw.contains(f.key)&&
                    raw.value(f.key).toUInt()==expectedRaw&&addresses.contains(f.key)&&
                    addresses.value(f.key).toUInt()==f.address&&
                    qAbs(evidence.value(f.key).toDouble()-expected)<1e-9&&
                    MemsStructuredSample::fieldReceiptSequence(evidence,f.key)==sequence&&
                    MemsStructuredSample::fieldAvailableForDisplay(evidence,f.key,now),
                    "each RAM field has catalog, address, raw value, conversion and receipt");
            }
            // An accepted RAM response may not replace an earlier window's
            // value or receipt timestamp, or an ordinary measurement.
            for(const auto &key:allKeys)if(previous.contains(key))
                ok&=require(evidence.value(key)==previous.value(key)&&
                    MemsStructuredSample::fieldReceiptSequence(evidence,key)==
                    MemsStructuredSample::fieldReceiptSequence(previous,key),
                    "other accepted RAM windows retain their original evidence");
            ok&=require(evidence.value("rpm").toDouble()==100&&
                !MemsStructuredSample::currentFaultRead(evidence,now),
                "ordinary measurement independent; no fabricated DTC read");
        }
        ok&=require(audit.nextPosition()==0,"complete rotation returns to first window");
        const auto snapshot=MemsStructuredSample::readReceivedEvidenceJson(
            MemsStructuredSample::receivedEvidenceJson(evidence));
        const auto now=QDateTime::currentMSecsSinceEpoch();
        ok&=require(MemsStructuredSample::ramIdentity2J(snapshot)==rom,
            "RAM rotation identity survives JSON");
        const auto rows=MemsStructuredSample::received2JDisplayRows(snapshot,now);
        auto unidentified=snapshot;
        auto packets=unidentified.value(QStringLiteral("_measurement_packets")).toMap();
        packets.remove(QStringLiteral("0E"));
        unidentified.insert(QStringLiteral("_measurement_packets"),packets);
        const auto unidentifiedRows=MemsStructuredSample::received2JDisplayRows(unidentified,now);
        for(const auto &row:unidentifiedRows)
            if(MemsStructuredSample::complementaryDiagnostic2JField(row.translationKey))
                ok&=require(!row.current,"RAM diagnostic without received identity remains historical");
        for(const auto &window:plan)for(const auto &f:window.fields){
            int shown=0;
            const auto expectedAddress=QStringLiteral("63/%1").arg(f.address,4,16,QLatin1Char('0')).toUpper();
            for(int k=0;k<catalog.count;++k)if(f.key==QString::fromLatin1(catalog.rows[k].key))
                for(const auto &row:rows)if(row.description==QString::fromUtf8(catalog.rows[k].rawLabel)&&
                    row.translationKey==f.key&&row.address==expectedAddress&&row.current&&
                    row.at==MemsStructuredSample::receivedAt(evidence,f.key))++shown;
            ok&=require(shown==1&&snapshot.contains(f.key)&&
                qAbs(snapshot.value(f.key).toDouble()-evidence.value(f.key).toDouble())<1e-9&&
                snapshot.value("_received").toMap().contains(f.key)&&
                snapshot.value("_received").toMap().value(f.key).toUInt()==
                    evidence.value("_received").toMap().value(f.key).toUInt()&&
                MemsStructuredSample::fieldReceiptSequence(snapshot,f.key)==
                    MemsStructuredSample::fieldReceiptSequence(evidence,f.key),
                "every received RAM field survives JSON and is represented exactly once");
        }
        // A complete second rotation of actual refusals invalidates only
        // the attempted window, retaining all original values and evidence.
        QSet<QString> refused;
        for(const auto &window:plan){
            ok&=require(audit.begin(rom,&evidence)==ram2JReadPayload(window)&&
                audit.accept(QByteArray::fromHex("7f2331"),rom,&evidence)&&!audit.waiting(),
                "refusal completes only the attempted RAM window");
            for(const auto &f:window.fields)refused.insert(f.key);
            const auto at=QDateTime::currentMSecsSinceEpoch();
            for(const auto &key:allKeys)
                ok&=require(evidence.value(key).toDouble()==snapshot.value(key).toDouble()&&
                    evidence.value("_received").toMap().value(key).toUInt()==
                        snapshot.value("_received").toMap().value(key).toUInt()&&
                    MemsStructuredSample::fieldReceiptSequence(evidence,key)==
                        MemsStructuredSample::fieldReceiptSequence(snapshot,key)&&
                    MemsStructuredSample::fieldAvailableForDisplay(evidence,key,at)==!refused.contains(key),
                    "refusal does not erase raw values or invalidate unrelated windows");
        }
        ok&=require(audit.nextPosition()==0&&evidence.value("rpm").toDouble()==100,
            "refusals do not block later windows or ordinary measurements");
    }

    const auto miniRam=documentedRam2JReads(QStringLiteral("ADJMP002"));
    if(miniRam.size()==15){
        QVariantMap count;
        ok&=require(decodeRam2JRead(miniRam.at(4),QByteArray::fromHex("63ff9c00c8fed4000004d20028a1a2a3a4a5a6a7a8a9aa007b01c80315ff06"),&count)&&
                    count.value("injection_async_count").toDouble()==40&&
                    qAbs(count.value("injection_transient_map_fast_gain").toDouble()-1.23)<1e-9&&
                    qAbs(count.value("injection_transient_map_medium_gain").toDouble()-0.456)<1e-9&&
                    qAbs(count.value("injection_transient_map_slow_gain").toDouble()-0.789)<1e-9&&
                    qAbs(count.value("injection_async_fine_gain").toDouble()+0.25)<1e-9&&
                    count.value("_received").toMap().value("injection_async_fine_gain").toUInt()==65286u&&
                    qAbs(count.value("injection_transient_throttle_percent").toDouble()+1.0)<1e-9&&
                    qAbs(count.value("injection_transient_map_fast_percent").toDouble()-2.0)<1e-9&&
                    qAbs(count.value("injection_transient_map_medium_percent").toDouble()+3.0)<1e-9&&
                    count.value("injection_transient_map_slow_percent").toDouble()==0&&
                    qAbs(count.value("injection_async_filter_deg").toDouble()-12.34)<1e-9&&
                    count.value("_received").toMap().value("injection_transient_throttle_percent").toUInt()==65436u,
                    "signed corrections, filter, zero and independent count with raw words");
        ok&=require(ram2JReadPayload(miniRam.at(4))==QByteArray::fromHex("230004141e"),
                    "exact ADJMP002 transient window request");
        ok&=require(!decodeRam2JRead(miniRam.at(4),QByteArray::fromHex("630028"),&count),
                    "old short response is not attributed to enlarged window");
        ok&=require(decodeRam2JRead(miniRam.at(4),QByteArray::fromHex("63000000000000000000008000")+QByteArray(18,char(0)),&count)&&
                    count.value("injection_async_count").toDouble()==-32768&&
                    count.value("_received").toMap().value("injection_async_count").toUInt()==32768u,
                    "signed counter rollover and exact raw word retained");
        ok&=require(ram2JReadPayload(miniRam.at(0))==QByteArray::fromHex("2300028010"),"ADJMP002 read-window request");
        QVariantMap fields;
        ok&=require(decodeRam2JRead(miniRam.at(0),QByteArray::fromHex("6300001388000007d00000000000000bb8"),&fields)&&
                    qAbs(fields.value("injection_corrected1_ms").toDouble()-5.0)<1e-9&&
                    qAbs(fields.value("injection_minimum1_ms").toDouble()-2.0)<1e-9&&
                    qAbs(fields.value("injection_base1_ms").toDouble()-3.0)<1e-9,
                    "independent corrected and base durations");
        ok&=require(decodeRam2JRead(miniRam.at(1),QByteArray::fromHex("63000005dc000003e8000007d000000bb800000fa0ffffff0600002710"),&fields)&&
                    qAbs(fields.value("injection_cranking_remaining_ms").toDouble()-1.5)<1e-9&&
                    qAbs(fields.value("injection_electrical1_ms").toDouble()-1.0)<1e-9&&
                    qAbs(fields.value("injection_cranking_base_ms").toDouble()-2.0)<1e-9&&
                    qAbs(fields.value("injection_cranking_battery_ms").toDouble()-3.0)<1e-9&&
                    qAbs(fields.value("injection_cranking_decayed_ms").toDouble()-4.0)<1e-9&&
                    qAbs(fields.value("injection_async_ms").toDouble()+0.25)<1e-9&&
                    qAbs(fields.value("injection_transient_percent").toDouble()-100.0)<1e-9,
                    "four cranking and electrical words plus signed asynchronous duration and percentage");
        ok&=require(decodeRam2JRead(miniRam.at(3),QByteArray::fromHex("630103"),&fields)&&
                    fields.value("injection_async_state").toDouble()==1&&fields.value("injection_transient_state").toDouble()==3,
                    "two distinct control states");
        ok&=require(decodeRam2JRead(miniRam.at(2),QByteArray::fromHex("63ff9c00000096000000fa"),&fields)&&
                    qAbs(fields.value("ignition_advance_deg").toDouble()+10.0)<1e-9&&
                    qAbs(fields.value("ignition_base_or_idle_deg").toDouble()-15.0)<1e-9&&
                    qAbs(fields.value("ignition_base_advance_deg").toDouble()-25.0)<1e-9,
                    "signed advance and base advance");
        ok&=require(!decodeRam2JRead(miniRam.at(2),QByteArray::fromHex("7f2310"),&fields),"negative reply not a RAM measurement");
    }

    // Lot 90: all possible 61/14 status bytes, with no identity dependency.
    {
        const char *keys[]={"idle_control_closed_loop","engine_cranking","engine_started",
                            "engine_stopped","fuel_overrun_cutoff","fuel_high_speed_cutoff"};
        const unsigned masks[]={0x01,0x08,0x10,0x20,0x40,0x80};
        QVariantMap states;
        decodeMeasurement(0x13,QByteArray::fromHex("611301"),&states);
        decodeMeasurement(0x0f,QByteArray::fromHex("610f00"),&states);
        for(unsigned b=0;b<256;++b){
            QByteArray packet=QByteArray::fromHex("6114");
            packet.append(char(b));
            ok&=require(decodeMeasurement(0x14,packet,&states),"ordinary status independent of ROM identification");
            const auto raw=states.value("_received").toMap();
            ok&=require(states.value("engine_status_raw").toUInt()==b&&
                states.value("_measurement_packets").toMap().value("14").toByteArray()==packet,
                "complete original status byte and packet retained");
            for(int j=0;j<6;++j){
                const QString key=QString::fromLatin1(keys[j]);
                ok&=require(states.contains(key)&&states.value(key).toBool()==bool(b&masks[j])&&
                    raw.value(key).toUInt()==b&&
                    MemsStructuredSample::fieldAvailableForDisplay(states,key,QDateTime::currentMSecsSinceEpoch()),
                    "independent engine status flag and raw source");
            }
            ok&=require(states.value("closed_loop").toBool()&&states.value("throttle_closed").toBool(),
                "engine status does not overwrite lambda loop or throttle reading");
        }
        const auto rows=MemsStructuredSample::received2JDisplayRows(states,QDateTime::currentMSecsSinceEpoch());
        const auto meta=MemsStructuredDisplay::additional2JFields();
        for(int j=0;j<6;++j){
            const QString key=QString::fromLatin1(keys[j]);
            bool displayed=false;
            for(int k=0;k<meta.count;++k)if(key==QString::fromLatin1(meta.rows[k].key))
                for(const auto &row:rows)
                    if(row.description==QString::fromUtf8(meta.rows[k].rawLabel)&&
                        row.address==QStringLiteral("61/14")&&row.current)displayed=true;
            ok&=require(displayed,"decoded engine status in existing data rows");
        }
        ok&=require(!decodeMeasurement(0x14,QByteArray::fromHex("6114"),&states),
            "truncated status not decoded");
        for(const auto *key:keys)
            ok&=require(states.value(key).toBool()&&
                !MemsStructuredSample::fieldAvailableForDisplay(states,QString::fromLatin1(key),QDateTime::currentMSecsSinceEpoch()),
                "truncated status retains historical value without presenting it as current");
        ok&=require(decodeMeasurement(0x14,QByteArray::fromHex("611400"),&states),
            "received zero status valid");
        for(const auto *key:keys)
            ok&=require(states.contains(key)&&!states.value(key).toBool()&&
                MemsStructuredSample::fieldAvailableForDisplay(states,QString::fromLatin1(key),QDateTime::currentMSecsSinceEpoch()),
                "zero bit is inactive only after actual receipt");
    }

    // Lot 98: complete 61/0F byte, independent of the ROM identity.
    {
        const char *keys[]={"fan_request_input","drive_neutral_input","security_input_high","kick_down_request"};
        const unsigned masks[]={4,16,32,64};
        QVariantMap inputs;
        for(unsigned bits=0;bits<256;++bits){
            QByteArray packet=QByteArray::fromHex("610f");packet.append(char(bits));
            ok&=require(decodeMeasurement(0x0f,packet,&inputs),"input byte accepted without firmware identity");
            const auto raw=inputs.value("_received").toMap();
            for(int j=0;j<4;++j){
                const QString key=QString::fromLatin1(keys[j]);
                ok&=require(inputs.contains(key)&&inputs.value(key).toBool()==bool(bits&masks[j])&&
                    raw.value(key).toUInt()==bits&&
                    MemsStructuredSample::fieldAvailableForDisplay(inputs,key,QDateTime::currentMSecsSinceEpoch()),
                    "independent input flag with original byte");
            }
            ok&=require(inputs.value("throttle_closed").toBool()==!(bits&1u)&&
                inputs.value("ignition_on").toBool()==bool(bits&2u)&&
                inputs.value("ac_requested").toBool()==bool(bits&8u)&&
                !inputs.contains("faults_raw"),"original 61/0F semantics unchanged; no invented DTC");
        }
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(inputs));
        const auto rows=MemsStructuredSample::received2JDisplayRows(replay,now);
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        for(const auto *k:keys){
            const QString key=QString::fromLatin1(k);
            bool shown=false;
            for(int j=0;j<catalog.count;++j)if(key==QString::fromLatin1(catalog.rows[j].key))
                for(const auto &row:rows)
                    if(row.description==QString::fromUtf8(catalog.rows[j].rawLabel)&&
                        row.address==QStringLiteral("61/0F")&&row.current)shown=true;
            ok&=require(shown&&replay.value("_received").toMap().value(key).toUInt()==255u,
                "catalog and journal retain the decoded input");
        }
        ok&=require(!decodeMeasurement(0x0f,QByteArray::fromHex("610f"),&inputs),"missing input byte not a measurement");
        for(const auto *k:keys){
            const QString key=QString::fromLatin1(k);
            ok&=require(inputs.value(key).toBool()&&
                !MemsStructuredSample::fieldAvailableForDisplay(inputs,key,QDateTime::currentMSecsSinceEpoch()),
                "truncated input preserves history but invalidates availability");
        }
        ok&=require(decodeMeasurement(0x0f,QByteArray::fromHex("610f00"),&inputs),"zero byte is actual input evidence");
        for(const auto *k:keys)
            ok&=require(inputs.contains(QString::fromLatin1(k))&&!inputs.value(k).toBool()&&
                MemsStructuredSample::fieldAvailableForDisplay(inputs,QString::fromLatin1(k),QDateTime::currentMSecsSinceEpoch()),
                "received zero not an absent value");
    }

    // 61/20: unsigned, big-endian feature word. Exercise every bit and both identity paths.
    {
        using namespace MemsStructuredSample;
        const struct {unsigned bit;const char *key;} flags[]={
            {1,"feature_two_banks"},
            {2,"feature_bay_warning"},
            {3,"feature_automatic"},
            {4,"feature_vvc"},
            {5,"feature_vis"},
            {6,"feature_six_cylinders"},
            {8,"feature_lambda_heaters"},
            {9,"feature_oil_sensor"},
            {10,"feature_fuel_sensor"},
            {11,"feature_ambient_sensor"},
            {12,"feature_full_adaptation"},
            {13,"feature_purge"},
            {14,"feature_bay_fan"},
            {15,"feature_cruise_disable"},
            {16,"feature_twin_speed_fan"},
            {17,"feature_radiator_fan"},
            {19,"feature_speed_sensor"},
            {23,"feature_pwm_gauge"}
        };
        for(const auto &identity:{QByteArray(),QByteArray("UNKNOWN1"),QByteArray("KSJ3P010")}){
            QVariantMap v;
            if(!identity.isEmpty())decodeMeasurement(0x32,QByteArray::fromHex("6132")+identity,&v);
            for(unsigned bit=0;bit<32;++bit){
                const quint32 mask=(bit==16||bit==18)?0x50000u:(1u<<bit);
                QByteArray packet=QByteArray::fromHex("6120");
                for(int shift=24;shift>=0;shift-=8)packet.append(char((mask>>shift)&255u));
                ok&=require(decodeMeasurement(0x20,packet,&v)&&v.value("features_raw").toUInt()==mask,
                    "61/20 entire unsigned word retained");
                const auto now=QDateTime::currentMSecsSinceEpoch();
                for(const auto &flag:flags){
                    const QString k=QString::fromLatin1(flag.key);
                    ok&=require(currentDataRow2J(v,k,now)&&v.value(k).toBool()==bool(mask&(1u<<flag.bit))&&
                        v.value("_received").toMap().value(k).toUInt()==((mask>>(8*(flag.bit/8)))&255u)&&
                        fieldReceiptSequence(v,k)==fieldReceiptSequence(v,"features_raw"),
                        "61/20 bit, source byte and receipt");
                }
            }
            decodeMeasurement(0x20,QByteArray::fromHex("61200002a763"),&v);
            const auto journal=readReceivedEvidenceJson(receivedEvidenceJson(v));
            ok&=require(declaresTwoBanks2J(journal)&&journal.value("feature_six_cylinders").toBool()&&
                journal.value("feature_vis").toBool()&&!journal.value("feature_vvc").toBool(),"KV6 configuration in journal");
            int shown=0;
            for(const auto &row:received2JDisplayRows(v,QDateTime::currentMSecsSinceEpoch(),false))
                if(row.translationKey.startsWith("feature_")&&row.current)++shown;
            ok&=require(shown==18,"all configuration rows reach mechanic display");
            decodeMeasurement(0x20,QByteArray::fromHex("612000010000"),&v);
            ok&=require(!currentDataRow2J(v,"feature_twin_speed_fan",QDateTime::currentMSecsSinceEpoch()),
                "discordant fan bits are not interpreted");
            ok&=require(!decodeMeasurement(0x20,QByteArray::fromHex("61200002a7"),&v)&&
                !currentDataRow2J(v,"feature_six_cylinders",QDateTime::currentMSecsSinceEpoch()),"truncated config not current");
            decodeMeasurement(0x20,QByteArray::fromHex("612000000000"),&v);
            ok&=require(!declaresTwoBanks2J(v)&&currentDataRow2J(v,"feature_two_banks",QDateTime::currentMSecsSinceEpoch()),
                "a received zero is not a missing response");
            beginMeasurementAttempt(&v,0x20);
            ok&=require(!currentDataRow2J(v,"feature_two_banks",QDateTime::currentMSecsSinceEpoch()),"failed config read retired");
        }
        QVariantMap v;
        decodeMeasurement(0x20,QByteArray::fromHex("61200002a763"),&v);
        ok&=require(!v.contains("lambda_bank2_voltage_v"),"configuration alone never fabricates a voltage");
        decodeMeasurement(0x0a,QByteArray::fromHex("610a271001f401902762025801c8048e"),&v);
        decodeMeasurement(0x13,QByteArray::fromHex("611302"),&v);
        ok&=require(currentVariantLambda2J(v,"lambda_bank2_voltage_v",QDateTime::currentMSecsSinceEpoch())&&
            v.value("lambda_bank2_closed_loop").toBool(),"second bank from declared layout without firmware identity");
        decodeMeasurement(0x20,QByteArray::fromHex("612000822701"),&v);
        ok&=require(!currentVariantLambda2J(v,"lambda_bank2_voltage_v",QDateTime::currentMSecsSinceEpoch())&&
            v.value("feature_pwm_gauge").toBool(),"Mini MPI configuration retires old bank 2 data");
    }
    // Lot 99: layout-specific labels never replace common received fields.
    {
        const auto packet=QByteArray::fromHex("610a271001f401902762025801c8048e");
        const auto status=QByteArray::fromHex("611302");
        const char *names[]={"KMJ7P003","KMJ7V001","ADJMP002","ADJMP003","KSJBI009","KSJBP005","KSJBP007","KSJ3P008","KSJ3P010","UNKNOWN1"};
        for(int j=0;j<10;++j){
            QVariantMap v;
            QByteArray id=QByteArray::fromHex("6132");id.append(names[j]);
            decodeMeasurement(0x32,id,&v);
            ok&=require(decodeMeasurement(0x0a,packet,&v)&&decodeMeasurement(0x13,status,&v),"common lambda packet accepted for every identity");
            ok&=require(qAbs(v.value("lambda_other_correction_percent").toDouble()-100.82)<0.0001&&
                qAbs(v.value("lambda2_acquired_v").toDouble()-0.456)<0.0001&&
                v.value("lambda_feedback_bit1").toBool()&&!v.value("closed_loop").toBool(),
                "neutral correction, acquisition and feedback bits retained on all layouts");
            const auto now=QDateTime::currentMSecsSinceEpoch();
            if(j<2){
                ok&=require(qAbs(v.value("lambda_bank2_feedback_percent").toDouble()-100.82)<0.0001&&
                    qAbs(v.value("lambda_bank2_voltage_v").toDouble()-0.600)<0.0001&&
                    v.value("lambda_bank2_closed_loop").toBool()&&
                    !v.contains("lambda_bank1_average_percent"),"documented bank 2 layout and independent state");
                ok&=require(v.value("_received").toMap().value("lambda_bank2_voltage_v").toUInt()==600u&&
                    MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_bank2_voltage_v",now),"actual received bank 2 voltage");
            }else if(j<7){
                ok&=require(qAbs(v.value("lambda_bank1_average_percent").toDouble()-100.82)<0.0001&&
                    !v.contains("lambda_bank2_feedback_percent")&&!v.contains("lambda_bank2_voltage_v")&&
                    !v.contains("lambda_bank2_closed_loop"),"average not mislabelled as bank 2");
            }else{
                ok&=require(!v.contains("lambda_bank1_average_percent")&&!v.contains("lambda_bank2_feedback_percent")&&
                    !v.contains("lambda_bank2_voltage_v")&&!v.contains("lambda_bank2_closed_loop"),
                    "unproven labels not guessed; packet still accepted");
            }
        }
        QVariantMap v;
        decodeMeasurement(0x0a,packet,&v);decodeMeasurement(0x13,status,&v);
        ok&=require(!v.contains("lambda_bank2_voltage_v")&&v.contains("lambda_other_correction_percent"),"unidentified ECU retains common measurement");
        decodeMeasurement(0x32,QByteArray("a2KMJ7P003",10),&v);
        ok&=require(!v.contains("lambda_bank2_voltage_v"),"identity alone does not manufacture a new sample");
        decodeMeasurement(0x0a,packet,&v);decodeMeasurement(0x13,status,&v);
        const auto oldAt=MemsStructuredSample::receivedAt(v,"lambda_bank2_voltage_v");
        const auto record=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        ok&=require(MemsStructuredSample::currentVariantLambda2J(record,"lambda_bank2_voltage_v",QDateTime::currentMSecsSinceEpoch())&&
            record.value("_received").toMap().value("lambda_bank2_voltage_v").toUInt()==600u,
            "bank 2 evidence survives journal");
        decodeMeasurement(0x0a,QByteArray::fromHex("610a271001f401902762"),&v);
        ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_bank2_voltage_v",QDateTime::currentMSecsSinceEpoch())&&
            MemsStructuredSample::receivedAt(v,"lambda_bank2_voltage_v")==oldAt&&
            MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_bank2_feedback_percent",QDateTime::currentMSecsSinceEpoch()),
            "missing voltage word retains history without invalidating received correction");
        decodeMeasurement(0x0a,packet,&v);
        decodeMeasurement(0x33,QByteArray("a3TPUM0101ADJMP002",18),&v);
        ok&=require(MemsStructuredSample::ramIdentity2J(v).isEmpty()&&
            !MemsStructuredSample::currentVariantLambda2J(v,"lambda_bank2_voltage_v",QDateTime::currentMSecsSinceEpoch())&&
            !MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_bank2_feedback_percent",QDateTime::currentMSecsSinceEpoch())&&
            !MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_bank2_voltage_v",QDateTime::currentMSecsSinceEpoch())&&
            !MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_bank2_closed_loop",QDateTime::currentMSecsSinceEpoch())&&
            MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_other_correction_percent",QDateTime::currentMSecsSinceEpoch()),
            "conflicting identity invalidates only variant interpretation");
        decodeMeasurement(0x0a,packet,&v);decodeMeasurement(0x13,status,&v);
        ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(v,"lambda_bank2_voltage_v",QDateTime::currentMSecsSinceEpoch())&&
            MemsStructuredSample::fieldAvailableForDisplay(v,"lambda2_acquired_v",QDateTime::currentMSecsSinceEpoch())&&
            !v.contains("faults_raw"),"common reads continue under contradictory identity");
    }

    // Lot 100: transmitted speed and four-word VVC layout, no ROM gate.
    {
        QVariantMap v;
        for(unsigned b=0;b<256;++b){
            QByteArray p=QByteArray::fromHex("610d");p.append(char(b));
            ok&=require(decodeMeasurement(0x0d,p,&v)&&v.value("speed_raw").toUInt()==b&&
                v.value("vehicle_speed_kmh").toDouble()==double(b)&&
                v.value("_received").toMap().value("vehicle_speed_kmh").toUInt()==b,
                "all transmitted speeds, including zero and high bit");
        }
        const auto speedAt=MemsStructuredSample::receivedAt(v,"vehicle_speed_kmh");
        ok&=require(!decodeMeasurement(0x0d,QByteArray::fromHex("610d"),&v)&&
            v.value("vehicle_speed_kmh").toInt()==255&&MemsStructuredSample::receivedAt(v,"vehicle_speed_kmh")==speedAt&&
            !MemsStructuredSample::fieldAvailableForDisplay(v,"vehicle_speed_kmh",QDateTime::currentMSecsSinceEpoch()),
            "missing speed byte retains history only");
        const auto packet=QByteArray::fromHex("61250a280a3201231c20");
        ok&=require(decodeMeasurement(0x25,packet,&v)&&v.value("cam_raw").toUInt()==2600u&&
            qAbs(v.value("vvc_requested_period_deg").toDouble()-260.0)<0.0001&&
            qAbs(v.value("vvc_measured_period_deg").toDouble()-261.0)<0.0001&&
            qAbs(v.value("vvc_start_angle_deg").toDouble()-29.1)<0.0001&&
            qAbs(v.value("vvc_end_angle_deg").toDouble()-720.0)<0.0001,
            "four independent VVC words, exact signed scaling");
        const char *keys[]={"vvc_requested_period_deg","vvc_measured_period_deg","vvc_start_angle_deg","vvc_end_angle_deg"};
        const unsigned expected[]={2600,2610,291,7200};
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        const auto raw=replay.value("_received").toMap();
        const auto rows=MemsStructuredSample::received2JDisplayRows(replay,QDateTime::currentMSecsSinceEpoch());
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        for(int j=0;j<4;++j){
            const QString key=QString::fromLatin1(keys[j]);
            bool shown=false;
            for(int k=0;k<catalog.count;++k)if(key==QString::fromLatin1(catalog.rows[k].key))
                for(const auto &row:rows)
                    if(row.description==QString::fromUtf8(catalog.rows[k].rawLabel)&&
                        row.address==QStringLiteral("61/25")&&row.current)shown=true;
            ok&=require(raw.value(key).toUInt()==expected[j]&&shown,"VVC original word and catalog after journal roundtrip");
        }
        ok&=require(decodeMeasurement(0x25,QByteArray::fromHex("61250000"),&v)&&v.value("cam_raw").toUInt()==0u,
            "other positive response retains legacy raw word");
        for(const auto *k:keys)
            ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(v,QString::fromLatin1(k),QDateTime::currentMSecsSinceEpoch()),
                "other layout is not a new VVC measurement");
        ok&=require(decodeMeasurement(0x25,QByteArray::fromHex("612500000000ffff8000"),&v)&&
            v.value("vvc_requested_period_deg").toDouble()==0.0&&v.value("vvc_measured_period_deg").toDouble()==0.0&&
            qAbs(v.value("vvc_start_angle_deg").toDouble()+0.1)<0.0001&&
            qAbs(v.value("vvc_end_angle_deg").toDouble()+3276.8)<0.0001&&!v.contains("faults_raw"),
            "zero and signed anomalous words remain ECU evidence, not inferred DTCs");
        beginMeasurementAttempt(&v,0x25);
        for(const auto *k:keys)
            ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(v,QString::fromLatin1(k),QDateTime::currentMSecsSinceEpoch()),
                "failed VVC request invalidates new fields without deleting raw evidence");
    }

    // Lots 64/83/86: synthetic masked values and post-clear freshness.
    {
        QVariantMap v;
        ok&=require(decodeMeasurement(0x14,QByteArray::fromHex("611480"),&v)&&
            v.value("fuel_high_speed_cutoff").toBool(),"high speed cutoff active");
        ok&=require(decodeMeasurement(0x14,QByteArray::fromHex("61147f"),&v)&&
            !v.value("fuel_high_speed_cutoff").toBool(),"unrelated status bits are not cutoff");
        beginMeasurementAttempt(&v,0x14);
        ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(v,"fuel_high_speed_cutoff",QDateTime::currentMSecsSinceEpoch()),"failed cutoff read not current");
        ok&=require(decodeMeasurement(0x13,QByteArray::fromHex("611302"),&v)&&
            !v.value("closed_loop").toBool()&&v.value("lambda_feedback_bit1").toBool(),"independent feedback bits");
        ok&=require(decodeMeasurement(0x13,QByteArray::fromHex("611380"),&v)&&
            !v.value("closed_loop").toBool()&&!v.value("lambda_feedback_bit1").toBool(),"reserved feedback bit not a state");
        const auto km=documentedRam2JReads("KMJ7P003");
        const auto ks=documentedRam2JReads("KSJ3P008");
        ok&=require(km.size()==15&&decodeRam2JRead(km.at(5),(QByteArray::fromHex("6302a50301")+QByteArray(10,char(0))),&v)&&
            !v.value("lambda_fault1_present").toBool()&&v.value("lambda_fault2_present").toBool()&&
            v.value("lambda_fault1_logged").toBool()&&!v.value("lambda_fault2_logged").toBool()&&
            v.value("lambda_fitted1").toBool()&&v.value("lambda_fitted2").toBool(),"independent lambda bank masks");
        ok&=require(miniRam.size()==15&&decodeRam2JRead(miniRam.at(5),(QByteArray::fromHex("63807f8080")+QByteArray(10,char(0))),&v)&&
            !v.value("lambda_fault1_present").toBool()&&!v.value("lambda_fault1_logged").toBool()&&
            !v.value("lambda_fitted1").toBool()&&!v.contains("lambda_fault2_present"),"reserved bits and undocumented bank not projected");
        ok&=require(ks.size()==15&&decodeRam2JRead(ks.at(5),(QByteArray::fromHex("6301000101")+QByteArray(10,char(0))),&v)&&
            v.value("lambda_fault1_present").toBool()&&!v.contains("lambda_fitted1"),"KSJ3 fitted not guessed");
        Ram2JTracker lambdaTracker;
        QVariantMap evidence;
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&evidence);
        const QString rom=QStringLiteral("ADJMP002");
        for(int i=0;i<5;++i){
            ok&=require(!lambdaTracker.begin(rom,&evidence).isEmpty(),"advance RAM plan");
            ok&=require(lambdaTracker.accept(QByteArray::fromHex("7f2331"),rom,&evidence),"terminal refusal advances");
        }
        ok&=require(lambdaTracker.begin(rom,&evidence)==QByteArray::fromHex("230004e40e"),"lambda read starts");
        ok&=require(lambdaTracker.accept((QByteArray::fromHex("6301000101")+QByteArray(10,char(0))),rom,&evidence)&&
            evidence.value("lambda_fault1_present").toBool(),"lambda receipt projected");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto active=MemsStructuredSample::complementaryLambda2JFaults(evidence,now);
        ok&=require(active.size()==2&&active.at(0).current&&active.at(0).asserted&&
            active.at(1).current&&active.at(1).asserted&&
            !MemsStructuredSample::currentFaultRead(evidence,now),"supplementary lambda faults independent of standard fault packet");
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(evidence));
        ok&=require(MemsStructuredSample::currentComplementaryLambda2J(replay,"lambda_fault1_present",now),
            "valid supplemental lambda receipt survives journal roundtrip");
        auto terminal=evidence;
        terminal.insert("_terminal_receipt",true);
        ok&=require(!MemsStructuredSample::currentComplementaryLambda2J(terminal,"lambda_fault1_present",now),
            "terminal evidence not a current fault");
        QVariantMap noEvidence;
        ok&=require(MemsStructuredSample::complementaryLambda2JFaults(noEvidence,now).isEmpty(),"no invented fault on missing response");
        lambdaTracker.faultClearAcknowledged(&evidence);
        const auto cleared=MemsStructuredSample::complementaryLambda2JFaults(evidence,now);
        ok&=require(cleared.size()==2&&!cleared.at(0).current&&!cleared.at(0).asserted&&
            !cleared.at(1).current&&!cleared.at(1).asserted,"old complementary faults unavailable after clear");
        ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(evidence,"lambda_fault1_present",QDateTime::currentMSecsSinceEpoch())&&
            !MemsStructuredSample::fieldAvailableForDisplay(evidence,"lambda_fitted1",QDateTime::currentMSecsSinceEpoch()),"clear invalidates the lambda window without manufacturing new values");
        for(int i=0;i<documentedRam2JReads(rom).size()-1;++i){
            lambdaTracker.begin(rom,&evidence);
            lambdaTracker.accept(QByteArray::fromHex("7f2331"),rom,&evidence);
        }
        lambdaTracker.begin(rom,&evidence);
        lambdaTracker.faultClearAcknowledged(&evidence);
        ok&=require(lambdaTracker.accept((QByteArray::fromHex("6300000100")+QByteArray(10,char(0))),rom,&evidence)&&
            evidence.value("lambda_fault1_present").toBool()&&
            !MemsStructuredSample::fieldAvailableForDisplay(evidence,"lambda_fault1_present",QDateTime::currentMSecsSinceEpoch()),
            "late pre-clear lambda reply retained but not projected");
    }

    // Lot 91: the supplemental sensor read is independent of 61/19.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        Ram2JTracker tracker;
        for(int j=0;j<6;++j){
            tracker.begin(rom,&v);
            tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);
        }
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("2300056c15"),"exact Mini MPI backup request");
        QByteArray packet(22,char(0));packet[0]=char(0x63);
        packet[1]=char(0x0a);packet[3]=char(1);packet[6]=char(1);packet[10]=char(2);
        packet[8]=char(0x20);packet[9]=char(0x20);packet[12]=char(1);packet[17]=char(8);packet[19]=char(0x28);
        packet[11]=char(0x20);packet[14]=char(1);
        packet[5]=char(1);packet[16]=char(0x80);packet[20]=char(0x80);
        packet[6]=char(0x81); // shared byte: MAP history and immobilisation
        ok&=require(tracker.accept(packet,rom,&v),"backup reply accepted");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const char *idleKeys[]={"idle_test_conditions_met","idle_test_pass_signal","idle_test_speed_difference_in_range"};
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        const auto idleRows=MemsStructuredSample::received2JDisplayRows(replay,now);
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        for(const auto *k:idleKeys){
            const QString key=QString::fromLatin1(k);
            ok&=require(MemsStructuredSample::currentComplementaryDiagnostic2J(v,key,now)&&
                v.value(key).toBool()&&replay.value("_received").toMap().contains(key),
                "idle-test observations current and raw data journaled");
            bool shown=false;
            for(int j=0;j<catalog.count;++j)if(key==QString::fromLatin1(catalog.rows[j].key))
                for(const auto &row:idleRows)if(row.description==QString::fromUtf8(catalog.rows[j].rawLabel)&&row.current)shown=true;
            ok&=require(shown,"idle-test received field displayed");
        }
        ok&=require(MemsStructuredSample::currentComplementaryDiagnostic2J(v,"ecu_immobilised",now)&&
            v.value("ecu_immobilised").toBool()&&replay.value("_received").toMap().value("ecu_immobilised").toUInt()==0x81u&&
            !v.contains("security_input_high"),"immobilisation receipt and journal independent of absent input");
        decodeMeasurement(0x0f,QByteArray::fromHex("610f00"),&v);
        ok&=require(!v.value("security_input_high").toBool()&&v.value("ecu_immobilised").toBool(),
            "low security input does not overwrite reported immobilisation");
        bool immShown=false;
        for(int j=0;j<catalog.count;++j)if(QString::fromLatin1(catalog.rows[j].key)==QStringLiteral("ecu_immobilised"))
            for(const auto &row:idleRows)if(row.description==QString::fromUtf8(catalog.rows[j].rawLabel)&&row.current)immShown=true;
        ok&=require(immShown,"received immobilisation displayed");
        const auto states=MemsStructuredSample::complementaryBackup2JStates(v,now);
        ok&=require(states.size()==5,"five distinct backup fields");
        const auto sci=MemsStructuredSample::complementaryCommunication2JStates(v,now);
        ok&=require(sci.size()==4,"four received communication flags");
        for(const auto &state:sci)ok&=require(state.current&&state.asserted,"SCI evidence received");
        ok&=require(MemsStructuredSample::currentComplementaryDiagnostic2J(v,"idle_control_abort_flag",now)&&
            v.value("idle_control_abort_flag").toBool()&&
            MemsStructuredSample::currentComplementaryDiagnostic2J(v,"adaptation_disabled_fault_flag",now)&&
            v.value("adaptation_disabled_fault_flag").toBool(),"independent idle and adaptation flags received");
        ok&=require(MemsStructuredSample::currentComplementaryDiagnostic2J(v,"fuel_cranking_inhibited",now)&&
            v.value("fuel_cranking_inhibited").toBool()&&
            MemsStructuredSample::currentComplementaryDiagnostic2J(v,"ignition_coil_stop_request",now)&&
            v.value("ignition_coil_stop_request").toBool()&&
            !v.value("engine_failed_start").toBool(),"two actual strategy flags, no inferred failed start");
        for(const auto &state:MemsStructuredSample::complementaryEngine2JStates(v,now))
            ok&=require(state.key!=QStringLiteral("fuel_cranking_inhibited")&&state.key!=QStringLiteral("ignition_coil_stop_request"),
                "normal strategy flags are not listed as faults");
        for(const auto &state:states)ok&=require(state.current&&state.asserted,"all actual asserted states available");
        ok&=require(!MemsStructuredSample::currentFaultRead(v,now),"backup flags do not manufacture a standard DTC receipt");
        tracker.faultClearAcknowledged(&v);
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"ecu_immobilised",now)&&
            v.value("ecu_immobilised").toBool(),"fault clear does not imply immobilisation has ended");
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"fuel_cranking_inhibited",now)&&
            !MemsStructuredSample::currentComplementaryDiagnostic2J(v,"ignition_coil_stop_request",now),
            "old strategy flags unavailable after clear acknowledgement");
        for(const auto *k:idleKeys)
            ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,QString::fromLatin1(k),now),
                "old idle-test observations not current after clear");
        for(const auto &state:MemsStructuredSample::complementaryCommunication2JStates(v,now))
            ok&=require(!state.current&&!state.asserted,"old SCI flags not current after clear acknowledgement");
        for(const auto &state:MemsStructuredSample::complementaryBackup2JStates(v,now))
            ok&=require(!state.current&&!state.asserted,"pre-clear backup states not current");
        for(int j=0;j<documentedRam2JReads(rom).size()-1;++j){
            tracker.begin(rom,&v);
            tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);
        }
        tracker.begin(rom,&v);
        tracker.faultClearAcknowledged(&v);
        ok&=require(tracker.accept(packet,rom,&v),"late pre-clear reply retained");
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"ecu_immobilised",now),"late pre-clear reply not current immobilisation");
        for(const auto *k:idleKeys)
            ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,QString::fromLatin1(k),now),
                "late reply cannot revive pre-clear idle-test observations");
        for(const auto &state:MemsStructuredSample::complementaryBackup2JStates(v,now))
            ok&=require(!state.current,"late reply cannot revive pre-clear states");
    }

    // Lot 94: independent storage and TX receipts, clear invalidation and refusal.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        Ram2JTracker tracker;
        for(int j=0;j<8;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("2300021e0d"),"existing sync read carries storage flags");
        QByteArray reply(14,char(0));reply[0]=char(0x63);reply[4]=char(2);reply[5]=char(2);
        ok&=require(tracker.accept(reply,rom,&v),"storage response received");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto warnings=MemsStructuredSample::complementaryStorage2JStates(v,now);
        ok&=require(warnings.size()==2,"two separate storage warnings");
        for(const auto &state:warnings)ok&=require(state.current&&state.asserted,"received warning");
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("230005b401"),"one byte TX read");
        ok&=require(tracker.accept(QByteArray::fromHex("6305"),rom,&v)&&v.value("ecu_tx_buffer_loss_flag").toBool(),"TX loss received");
        tracker.faultClearAcknowledged(&v);
        for(const auto &state:MemsStructuredSample::complementaryStorage2JStates(v,now))
            ok&=require(!state.current,"storage not declared cleared by DTC acknowledgement");
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"ecu_tx_buffer_loss_flag",now),"TX old flag invalidated");
        for(int j=0;j<documentedRam2JReads(rom).size()-1;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        tracker.begin(rom,&v);
        tracker.faultClearAcknowledged(&v);
        ok&=require(tracker.accept(QByteArray::fromHex("6300"),rom,&v)&&v.value("ecu_tx_buffer_loss_flag").toBool()&&
            !MemsStructuredSample::currentComplementaryDiagnostic2J(v,"ecu_tx_buffer_loss_flag",QDateTime::currentMSecsSinceEpoch()),
            "late pre-clear TX zero retained without false fresh result");
    }

    // Lot 109: existing sync read exposes independent stepper requests,
    // with no implied physical motion, no DTC and no new command.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        Ram2JTracker tracker;
        for(int j=0;j<8;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("2300021e0d"),"unchanged sync request includes stepper bits");
        QByteArray packet(14,char(0));packet[0]=char(0x63);packet[5]=char(4);
        ok&=require(tracker.accept(packet,rom,&v)&&v.value("iac_force_requested").toBool()&&
            v.contains("iac_lock_requested")&&!v.value("iac_lock_requested").toBool(),"received force without lock");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto restored=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        const auto rows=MemsStructuredSample::received2JDisplayRows(restored,now);
        for(const auto key:{QStringLiteral("iac_force_requested"),QStringLiteral("iac_lock_requested")}){
            bool shown=false;
            for(int j=0;j<catalog.count;++j)if(QString::fromLatin1(catalog.rows[j].key)==key)
                for(const auto &row:rows)if(row.description==QString::fromUtf8(catalog.rows[j].rawLabel)&&row.current)shown=true;
            ok&=require(shown&&MemsStructuredSample::currentComplementaryDiagnostic2J(restored,key,now)&&
                restored.value("_received").toMap().contains(key),"stepper request current, visible and logged");
            ok&=require(!MemsStructuredSample::complementaryEngine2JField(key),"stepper requests are not engine faults");
        }
        ok&=require(!MemsStructuredSample::currentFaultRead(v,now),"no invented standard DTC receipt");
        tracker.faultClearAcknowledged(&v);
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"iac_force_requested",now)&&
            v.value("iac_force_requested").toBool(),"clear invalidates evidence without claiming release");
        for(int j=0;j<documentedRam2JReads(rom).size()-1;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        tracker.begin(rom,&v);
        tracker.faultClearAcknowledged(&v);
        packet[5]=char(0);
        ok&=require(tracker.accept(packet,rom,&v)&&v.value("iac_force_requested").toBool()&&
            !MemsStructuredSample::currentComplementaryDiagnostic2J(v,"iac_force_requested",QDateTime::currentMSecsSinceEpoch()),
            "late pre-clear zero cannot falsely confirm release");
    }
    // Lot 96: a copied stack is raw evidence, not a DTC or sensor graph.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        Ram2JTracker tracker;
        for(int j=0;j<10;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("2300004008"),"exact stack read");
        // Earlier refused reads deliberately leave unavailable diagnostic rows.
        // Compare those rows across the stack receipt, rather than expecting
        // that attempted (but refused) engine reads disappear from the report.
        const auto beforeStack=MemsStructuredSample::complementaryEngine2JStates(v,QDateTime::currentMSecsSinceEpoch());
        ok&=require(!beforeStack.isEmpty(),"prior refused engine reads are represented as unavailable");
        for(const auto &state:beforeStack)
            ok&=require(!state.current&&!state.asserted,"refused engine read does not invent a fault or healthy value");
        ok&=require(tracker.accept(QByteArray::fromHex("63ffffffff80000000"),rom,&v),"stack response retained");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        ok&=require(replay.value("_received").toMap().value("cpu32_stack_word0_raw").toUInt()==0xffffffffu&&
            replay.value("_received").toMap().value("cpu32_stack_word1_raw").toUInt()==0x80000000u&&
            replay.value("_ram_packets").toMap().value("2300004008").toString()==QStringLiteral("63FFFFFFFF80000000"),
            "complete unsigned bytes survive journal roundtrip");
        const auto afterStack=MemsStructuredSample::complementaryEngine2JStates(v,now);
        ok&=require(afterStack.size()==beforeStack.size(),"stack receipt does not add engine fault rows");
        for(int i=0;i<qMin(beforeStack.size(),afterStack.size());++i){
            const auto &before=beforeStack.at(i),&after=afterStack.at(i);
            ok&=require(after.key==before.key&&after.label==before.label&&
                after.current==before.current&&after.asserted==before.asserted,
                "stack receipt does not change refused engine state");
        }
        ok&=require(!MemsStructuredSample::currentFaultRead(v,now)&&
            !MemsStructuredSample::complementaryEngine2JField(QStringLiteral("cpu32_stack_word0_raw"))&&
            !MemsStructuredSample::complementaryEngine2JField(QStringLiteral("cpu32_stack_word1_raw"))&&
            !MemsStructuredSample::plotColumn("cpu32_stack_word0_raw")&&
            !MemsStructuredSample::plotColumn("cpu32_stack_word1_raw"),"raw stack is not a DTC or physical graph");
        tracker.faultClearAcknowledged(&v);
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"cpu32_stack_word0_raw",now)&&
            v.value("_received").toMap().value("cpu32_stack_word0_raw").toUInt()==0xffffffffu,
            "clear does not assert stack reset or delete evidence");
    }

    // Lot 102: received phase and three signed words share the journal and
    // invalidation path; no new fault or physical engine RPM is synthesized.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        Ram2JTracker tracker;
        for(int j=0;j<5;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("230004e40e"),"phase read with lambda");
        QByteArray phase(15,char(0));phase[0]=char(0x63);phase[10]=char(5);phase[14]=char(4);
        ok&=require(tracker.accept(phase,rom,&v)&&v.value("idle_test_phase").toUInt()==5,"phase receipt");
        for(int j=0;j<5;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("230002c006"),"three idle-test words requested");
        ok&=require(!tracker.accept(QByteArray::fromHex("630064012c"),rom,&v)&&tracker.waiting(),"truncated words not projected");
        ok&=require(tracker.accept(QByteArray::fromHex("630064012cd120"),rom,&v),"complete words received");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        const auto rows=MemsStructuredSample::received2JDisplayRows(replay,now);
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        const char *keys[]={"idle_test_phase","iac_monitor_phase","idle_test_speed_difference_rpm","idle_test_max_difference_rpm","idle_test_error_reference_rpm"};
        for(const auto *k:keys){
            const auto key=QString::fromLatin1(k);
            bool shown=false;
            for(int j=0;j<catalog.count;++j)if(key==QString::fromLatin1(catalog.rows[j].key))
                for(const auto &row:rows)if(row.description==QString::fromUtf8(catalog.rows[j].rawLabel)&&row.current)shown=true;
            ok&=require(shown&&MemsStructuredSample::currentComplementaryDiagnostic2J(v,key,now)&&
                replay.value("_received").toMap().contains(key),"idle test current and retained in journal");
        }
        ok&=require(!MemsStructuredSample::currentFaultRead(v,now)&&!v.contains("rpm"),"test data not a DTC or current engine RPM");
        tracker.faultClearAcknowledged(&v);
        for(const auto *k:keys)ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,QString::fromLatin1(k),now),"old test values invalidated");
    }

    // Lot 112: diagnostic override evidence is not a DTC and does not
    // modify the separately decoded cranking or coil-stop strategy.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        Ram2JTracker tracker;
        for(int j=0;j<6;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("2300056c15"),"unchanged backup read includes diagnostic override");
        QByteArray packet(22,char(0));packet[0]=char(0x63);packet[5]=char(0x20);packet[7]=char(1);
        ok&=require(tracker.accept(packet,rom,&v)&&v.value("diagnostic_fuel_disable").toBool()&&
            v.value("diagnostic_ignition_disable").toBool()&&!v.value("fuel_cranking_inhibited").toBool()&&
            !v.value("ignition_coil_stop_request").toBool()&&!v.value("ecu_immobilised").toBool(),
            "diagnostic override distinct from strategy and immobilisation");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto restored=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        const auto rows=MemsStructuredSample::received2JDisplayRows(restored,now);
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        for(const auto key:{QStringLiteral("diagnostic_fuel_disable"),QStringLiteral("diagnostic_ignition_disable")}){
            bool shown=false;
            for(int j=0;j<catalog.count;++j)if(QString::fromLatin1(catalog.rows[j].key)==key)
                for(const auto &row:rows)if(row.description==QString::fromUtf8(catalog.rows[j].rawLabel)&&row.current)shown=true;
            ok&=require(shown&&MemsStructuredSample::currentComplementaryDiagnostic2J(restored,key,now)&&
                !MemsStructuredSample::complementaryEngine2JField(key),"diagnostic override visible, logged, not engine DTC");
        }
        ok&=require(!MemsStructuredSample::currentFaultRead(v,now),"no invented DTC read");
        tracker.faultClearAcknowledged(&v);
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"diagnostic_fuel_disable",now)&&
            v.value("diagnostic_fuel_disable").toBool(),"fault clear is not confirmation of override release");
    }

    // Lot 111: an ECU movement flag is an observation, not physical
    // confirmation of release. Refusal, clearing and late replies matter.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        Ram2JTracker tracker;
        for(int j=0;j<8;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        const auto request=tracker.begin(rom,&v);
        ok&=require(request==QByteArray::fromHex("2300021e0d"),"unchanged sync request carries movement");
        QByteArray packet(14,char(0));packet[0]=char(0x63);packet[1]=char(8);
        ok&=require(tracker.accept(packet,rom,&v)&&v.value("iac_moving").toBool()&&
            !v.value("iac_force_requested").toBool()&&!v.value("iac_lock_requested").toBool(),
            "movement with no force or lock is valid");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        ok&=require(MemsStructuredSample::currentComplementaryDiagnostic2J(replay,"iac_moving",now)&&
            replay.value("_received").toMap().value("iac_moving").toUInt()==8u&&
            !MemsStructuredSample::complementaryEngine2JField("iac_moving")&&
            !MemsStructuredSample::currentFaultRead(v,now),"movement retained in journal without creating DTC");
        for(int j=0;j<documentedRam2JReads(rom).size()-1;++j){
            tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);
        }
        ok&=require(tracker.begin(rom,&v)==request,"movement refresh returns to original request");
        ok&=require(tracker.accept(QByteArray::fromHex("7f2331"),rom,&v)&&
            !MemsStructuredSample::currentComplementaryDiagnostic2J(v,"iac_moving",QDateTime::currentMSecsSinceEpoch())&&
            v.value("iac_moving").toBool(),"refusal is not a stopped stepper");
        for(int j=0;j<documentedRam2JReads(rom).size()-1;++j){
            tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);
        }
        tracker.begin(rom,&v);
        tracker.faultClearAcknowledged(&v);
        packet[1]=char(0);
        ok&=require(tracker.accept(packet,rom,&v)&&v.value("iac_moving").toBool()&&
            !MemsStructuredSample::currentComplementaryDiagnostic2J(v,"iac_moving",QDateTime::currentMSecsSinceEpoch()),
            "late pre-clear zero is not a current stopped state");
    }

    // Lot 110: the new supplemental read must not change the existing
    // position gauge or fabricate physical motion, a fault or a release.
    {
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        decodeMeasurement(0x12,QByteArray::fromHex("61120014"),&v);
        const auto before=v.value("idle_steps");
        Ram2JTracker tracker;
        for(int j=0;j<12;++j){tracker.begin(rom,&v);tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);}
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("230000bc18"),"shared read after all prior windows");
        QByteArray packet(25,char(0));packet[0]=char(0x63);packet[12]=char(11);packet[18]=char(21);packet[22]=char(31);
        packet[1]=char(0x09);packet[2]=char(0xc4);packet[5]=char(2);
        decodeMeasurement(0x16,QByteArray::fromHex("611603e8"),&v);
        ok&=require(tracker.accept(packet,rom,&v)&&v.value("idle_steps")==before&&before.toDouble()==10.0&&
            v.value("iac_forced_position_steps").toDouble()==5.5&&
            v.value("iac_selected_position_steps").toDouble()==10.5&&
            v.value("iac_commanded_position_steps").toDouble()==15.5&&
            v.value("purge_requested_percent").toDouble()==10.0&&
            v.value("purge_applied_percent").toDouble()==25.0&&v.value("purge_output_requested").toBool(),
            "three stored positions and selected purge do not overwrite ordinary measurements");
        ok&=require(tracker.begin(rom,&v)==QByteArray::fromHex("230003c604")&&
            tracker.accept(QByteArray::fromHex("630019004b"),rom,&v),
            "PWM intervals read separately from selected duty and normal demand");
        const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto restored=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        const auto rows=MemsStructuredSample::received2JDisplayRows(restored,now);
        const auto catalog=MemsStructuredDisplay::additional2JFields();
        for(const auto key:{QStringLiteral("iac_forced_position_steps"),QStringLiteral("iac_selected_position_steps"),
                            QStringLiteral("iac_commanded_position_steps"),QStringLiteral("purge_applied_percent"),
                            QStringLiteral("purge_output_requested"),QStringLiteral("purge_on_time_ms"),
                            QStringLiteral("purge_off_time_ms")}){
            bool shown=false;
            for(int j=0;j<catalog.count;++j)if(QString::fromLatin1(catalog.rows[j].key)==key)
                for(const auto &row:rows)if(row.description==QString::fromUtf8(catalog.rows[j].rawLabel)&&row.current)shown=true;
            ok&=require(shown&&MemsStructuredSample::currentComplementaryDiagnostic2J(restored,key,now)&&
                !MemsStructuredSample::complementaryEngine2JField(key),"position evidence available, not an engine fault");
        }
        ok&=require(!MemsStructuredSample::currentFaultRead(v,now)&&!v.contains("iac_force_requested"),
            "position alone does not establish a force request or DTC");
        tracker.faultClearAcknowledged(&v);
        ok&=require(!MemsStructuredSample::currentComplementaryDiagnostic2J(v,"iac_selected_position_steps",now)&&
            !MemsStructuredSample::currentComplementaryDiagnostic2J(v,"purge_applied_percent",now)&&
            !MemsStructuredSample::currentComplementaryDiagnostic2J(v,"purge_on_time_ms",now)&&
            v.value("idle_steps")==before&&v.value("purge_requested_percent").toDouble()==10.0,
            "clear invalidates complementary evidence, keeps ordinary measurements");
    }

    // Timeout retains the one outstanding RAM address; 21 is still usable.
    QVariantMap ramEvidence;
    decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&ramEvidence);
    Ram2JTracker tracker;
    const auto identity2J=MemsStructuredSample::ramIdentity2J(ramEvidence);
    ok&=require(identity2J==QStringLiteral("ADJMP002"),"consistent ROM evidence for absolute RAM");
    ok&=require(tracker.begin(identity2J,&ramEvidence)==QByteArray::fromHex("2300028010"),"first RAM request");
    ok&=require(tracker.waiting()&&tracker.begin(identity2J,&ramEvidence).isEmpty(),"no second RAM request while first unresolved");
    decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&ramEvidence);
    ok&=require(ramEvidence.value("rpm").toDouble()==100,"ordinary polling continues while RAM reply pending");
    ok&=require(!tracker.accept(QByteArray::fromHex("7f2378"),identity2J,&ramEvidence)&&tracker.waiting(),"pending reply not terminal");
    ok&=require(!tracker.accept(QByteArray::fromHex("6300"),identity2J,&ramEvidence)&&tracker.waiting(),"wrong length not attributed");
    const auto ramReply=QByteArray::fromHex("6300001388000000000000000000000bb8");
    ok&=require(tracker.accept(ramReply,identity2J,&ramEvidence)&&!tracker.waiting(),"late matching reply resolves original request");
    ok&=require(qAbs(ramEvidence.value("injection_base1_ms").toDouble()-3.0)<1e-9&&
        MemsStructuredSample::fieldAvailableForDisplay(ramEvidence,QStringLiteral("injection_base1_ms"),QDateTime::currentMSecsSinceEpoch()),
        "real base duration and availability");
    const auto evidenceRoundTrip=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(ramEvidence));
    ok&=require(evidenceRoundTrip.value("_ram_packets").toMap().value("2300028010").toString()==QString::fromLatin1(ramReply.toHex().toUpper()),
        "RAM payload survives JSON evidence");
    const auto ramRows=MemsStructuredSample::received2JDisplayRows(ramEvidence,QDateTime::currentMSecsSinceEpoch());
    bool baseRow=false,ramByte=false,unmatchedRow=false;
    for(const auto &row:ramRows){if(row.address==QStringLiteral("63/028C")&&row.hex==QStringLiteral("3 ms"))baseRow=true;
        if(row.address==QStringLiteral("63/0280 [00]"))ramByte=true;
        if(row.address==QStringLiteral("23/0280")&&row.received==QStringLiteral("63 00")&&!row.current)unmatchedRow=true;}
    ok&=require(baseRow&&ramByte&&unmatchedRow,"decoded RAM, original bytes and unmatched raw reply visible");
    ok&=require(tracker.begin(identity2J,&ramEvidence)==QByteArray::fromHex("230002441c"),"next distinct RAM request");
    ok&=require(tracker.accept(QByteArray::fromHex("7f2310"),identity2J,&ramEvidence)&&!tracker.waiting(),"negative reply permits next request");
    ok&=require(!ramEvidence.contains("injection_async_ms"),"refusal does not invent a value");
    decodeMeasurement(0x32,QByteArray("a2UNKNOWN1",10),&ramEvidence);
    const auto conflicting=MemsStructuredSample::ramIdentity2J(ramEvidence);
    tracker.synchronize(conflicting,&ramEvidence);
    ok&=require(conflicting.isEmpty()&&tracker.begin(conflicting,&ramEvidence).isEmpty()&&
        !MemsStructuredSample::fieldAvailableForDisplay(ramEvidence,QStringLiteral("injection_base1_ms"),QDateTime::currentMSecsSinceEpoch()),
        "contradictory ROM evidence invalidates only absolute RAM projection");
    ok&=require(ramEvidence.value("rpm").toDouble()==100,"ordinary data preserved");
    // Lot 104: identity changes and returns before a pending RAM reply.
    // The address-free reply remains raw evidence, not a current projection.
    {
        QVariantMap v;
        Ram2JTracker pending;
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        const auto rom=MemsStructuredSample::ramIdentity2J(v);
        const auto request=pending.begin(rom,&v);
        ok&=require(request==QByteArray::fromHex("2300028010"),"identity transition original RAM request");
        decodeMeasurement(0x32,QByteArray("a2UNKNOWN1",10),&v);
        pending.synchronize(MemsStructuredSample::ramIdentity2J(v),&v);
        ok&=require(MemsStructuredSample::ramIdentity2J(v).isEmpty()&&pending.waiting(),"contradictory identity retains pending request");
        decodeMeasurement(0x32,QByteArray("a2adjmp002",10),&v);
        pending.synchronize(MemsStructuredSample::ramIdentity2J(v),&v);
        ok&=require(MemsStructuredSample::ramIdentity2J(v)==rom&&pending.begin(rom,&v).isEmpty(),"restored identity does not authorize a second outstanding request");
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&v);
        ok&=require(pending.accept(ramReply,rom,&v)&&!pending.waiting()&&
            !v.contains("injection_base1_ms")&&v.value("rpm").toDouble()==100&&
            v.value("_ram_packets").toMap().value("2300028010").toString()==QString::fromLatin1(ramReply.toHex().toUpper()),
            "late reply across identity discontinuity retained raw only, common reads preserved");
        ok&=require(pending.begin(rom,&v)==request&&pending.accept(ramReply,rom,&v)&&
            qAbs(v.value("injection_base1_ms").toDouble()-3.0)<1e-9,
            "new read after terminal response restores documented RAM projection");
    }
    // Lot 105: unsent requests never lock the rotation. Unattributable
    // validated packets are evidence, not measurements or terminal replies.
    {
        QVariantMap v;
        Ram2JTracker local;
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        const auto rom=MemsStructuredSample::ramIdentity2J(v);
        const auto first=local.begin(rom,&v);
        const auto before=v.value("_receipt_sequence").toULongLong();
        local.releaseUnsent();
        ok&=require(!local.waiting()&&v.value("_receipt_sequence").toULongLong()==before&&
            !v.contains("injection_base1_ms"),"no submission creates no receipt and releases request");
        ok&=require(!local.accept(ramReply,rom,&v)&&!local.waiting()&&!v.contains("injection_base1_ms"),
            "orphan positive has no inferred address or reading");
        ok&=require(!local.accept(QByteArray::fromHex("7f2310"),rom,&v)&&!v.contains("_read_refusals"),
            "orphan negative not attributed to a request");
        const auto next=local.begin(rom,&v);
        ok&=require(!next.isEmpty()&&next!=first&&local.waiting(),"next RAM window after proven unsent request");
        ok&=require(!local.accept(QByteArray::fromHex("7f2378"),rom,&v)&&local.waiting()&&
            local.begin(rom,&v).isEmpty(),"pending reply cannot release outstanding sent request");
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        const auto packets=replay.value("_ram_unattributed").toMap();
        ok&=require(packets.value("positive").toMap().value("payload").toString()==QString::fromLatin1(ramReply.toHex().toUpper())&&
            packets.value("negative").toMap().value("payload").toString()==QStringLiteral("7F2310")&&
            packets.value("pending").toMap().value("request_context").toString()==QString::fromLatin1(next.toHex().toUpper())&&
            MemsStructuredSample::receivedAt(replay,QStringLiteral("_ram_unattributed"))>0,
            "nonterminal and orphan evidence survives JSON without inventing fields");
        ok&=require(local.accept(QByteArray::fromHex("7f2310"),rom,&v)&&!local.waiting(),
            "attributed terminal refusal still releases request");
    }
    // F02-B: only the explicit active-transaction uncertainty signal
    // prevents the next automatic reconnect. Manual connection remains
    // possible; a normal loss keeps the original retry policy.
    {
        using P=EcuReconnectPolicy;
        for(bool lostBeforeSignal:{false,true}){
            P policy;
            ok&=require(policy.startManual()&&policy.established(),"F02-B established session");
            if(lostBeforeSignal)ok&=require(policy.lost(),"F02-B loss before signal");
            policy.requireManualAfterClose();
            if(!lostBeforeSignal)ok&=require(policy.lost(),"F02-B loss after signal");
            ok&=require(policy.closed()==P::Outcome::None&&policy.idle()&&!policy.startRetry(),
                "F02-B no automatic wake after uncertain active command");
            ok&=require(policy.startManual()&&policy.established()&&policy.lost()&&
                policy.closed()==P::Outcome::Retry&&policy.startRetry(),
                "F02-B explicit manual request allowed; later ordinary loss retries normally");
        }
        P cancelled;
        ok&=require(cancelled.startManual()&&cancelled.established(),"F02-B cancel fixture");
        cancelled.requireManualAfterClose();
        ok&=require(cancelled.cancel()&&cancelled.closed()==P::Outcome::None&&cancelled.idle()&&
            cancelled.startManual(),"F02-B manual cancellation still finalizes normally");
        P idle;
        idle.requireManualAfterClose();
        ok&=require(idle.startManual()&&idle.established()&&idle.lost()&&
            idle.closed()==P::Outcome::Retry,"F02-B signal outside an established session is ignored");
    }
    // F02-A: before a new force, the existing RAM transaction must be
    // resolved. This does not depend on firmware identity or disable
    // mandatory release of an already started actuator test.
    {
        QVariantMap v;
        Ram2JTracker tracker;
        const QString rom=QStringLiteral("ADJMP002");
        const auto request=tracker.begin(rom,&v);
        tracker.finishTimeout(true,&v);
        const auto lastSent=frame(QByteArray::fromHex("2109"));
        QByteArray buffer;
        ok&=require(!request.isEmpty()&&tracker.waiting()&&
            !consumeBeforeRam(buffer,lastSent,tracker,rom,&v),
            "F02-A unresolved RAM blocks a new force even with an empty RX buffer");
        buffer=frame(QByteArray::fromHex("7f2378"));
        ok&=require(!consumeBeforeRam(buffer,lastSent,tracker,rom,&v)&&tracker.waiting(),
            "F02-A pending response cannot authorize new force");
        const auto refusal=frame(QByteArray::fromHex("7f2310"));
        buffer=refusal.left(2);
        ok&=require(!consumeBeforeRam(buffer,lastSent,tracker,rom,&v)&&tracker.waiting(),
            "F02-A partial terminal reply cannot authorize new force");
        buffer+=refusal.mid(2);
        ok&=require(consumeBeforeRam(buffer,lastSent,tracker,rom,&v)&&!tracker.waiting()&&buffer.isEmpty(),
            "F02-A correlated terminal reply resolves context before new force");
        QVariantMap unknown;
        Ram2JTracker noOutstanding;
        ok&=require(consumeBeforeRam(buffer,lastSent,noOutstanding,QString(),&unknown),
            "F02-A empty context is not gated by firmware identity");
    }
    // F02-D1: waiting for a terminal RAM response before an explicit
    // mutation does not authorize retransmission or discard its context.
    {
        ok&=require(explicitRamWaitAllowed(true,0,false,false,400)&&
            !explicitRamWaitAllowed(false,0,false,false,400)&&
            !explicitRamWaitAllowed(true,1,false,false,400)&&
            !explicitRamWaitAllowed(true,0,true,false,400)&&
            !explicitRamWaitAllowed(true,0,false,true,400)&&
            !explicitRamWaitAllowed(true,0,false,false,0),
            "F02-D1 bounded RX-only wait requires original unresolved RAM and empty TX");
        Ram2JTracker tracker;
        QVariantMap v;
        const QString rom=QStringLiteral("ADJMP002");
        const auto request=tracker.begin(rom,&v);
        tracker.finishTimeout(true,&v);
        const auto generation=tracker.unresolvedGeneration();
        const auto echo=frame(QByteArray::fromHex("2109"));
        QByteArray rx=frame(QByteArray::fromHex("7f2378"));
        ok&=require(!request.isEmpty()&&generation!=0&&
            !consumeBeforeRam(rx,echo,tracker,rom,&v)&&tracker.unresolvedGeneration()==generation,
            "F02-D1 pending RAM during explicit wait retains original generation");
        const auto terminal=frame(QByteArray::fromHex("7f2310"));
        rx=terminal.left(2);
        ok&=require(!consumeBeforeRam(rx,echo,tracker,rom,&v)&&tracker.unresolvedGeneration()==generation,
            "F02-D1 fragmented RAM reply cannot release original generation");
        rx+=terminal.mid(2);
        ok&=require(consumeBeforeRam(rx,echo,tracker,rom,&v)&&
            mutationPreflightReady(true,0,0,false,false)&&!tracker.waiting(),
            "F02-D1 terminal RAM resolves preflight without another request");
        using S=ReplyStatus;
        ok&=require(passiveLateReadEligible(S::Timeout,true,false,false,true)&&
            !passiveLateReadEligible(S::Timeout,false,false,false,true)&&
            !passiveLateReadEligible(S::Timeout,true,true,false,true)&&
            !passiveLateReadEligible(S::Timeout,true,false,true,true)&&
            !passiveLateReadEligible(S::Timeout,true,false,false,false)&&
            !passiveLateReadEligible(S::Positive,true,false,false,true),
            "F02-D1 only a real deadline with buffered RX allows late parsing before next TX");
    }
    // F01: optional RAM recovery must not close a responsive session
    // while the engine is running or its stopped state is unproved.
    {
        const QString key=QStringLiteral("rpm");
        const qint64 now=1700000000000LL;
        const qulonglong before=10;
        QVariantMap v;
        ok&=require(!ramRecoveryEngineStopped(v,before,now),"F01 absent RPM cannot authorize recovery");
        v.insert(key,1774);
        v.insert("_received_at",QVariantMap{{key,now}});
        v.insert("_measurement_available",QVariantMap{{key,true}});
        v.insert("_measurement_field_sequence",QVariantMap{{key,qulonglong(11)}});
        ok&=require(!ramRecoveryEngineStopped(v,before,now),"F01 running RPM cannot authorize recovery");
        v.insert(key,1195);
        ok&=require(!ramRecoveryEngineStopped(v,before,now),"F01 second recorded running RPM");
        v.insert(key,0);
        ok&=require(ramRecoveryEngineStopped(v,before,now),"F01 current valid stopped RPM");
        ok&=require(!ramRecoveryEngineStopped(v,11,now),"F01 previous cycle zero is not proof");
        ok&=require(!ramRecoveryEngineStopped(v,before,now+3001),"F01 stale zero is not proof");
        v.insert("_measurement_available",QVariantMap{{key,false}});
        ok&=require(!ramRecoveryEngineStopped(v,before,now),"F01 invalidated zero is not proof");
        v.remove("_measurement_available");
        ok&=require(!ramRecoveryEngineStopped(v,before,now),"F01 missing explicit availability is not proof");
        v.insert("_measurement_available",QVariantMap{{key,true}});
        v.insert(key,QStringLiteral("invalid"));
        ok&=require(!ramRecoveryEngineStopped(v,before,now),"F01 nonnumeric RPM is not proof");
        // Preserve the protocol checksum/length protections for the
        // actual three failed RAM envelopes, and ordinary reply acceptance.
        ok&=require(!unpack(QByteArray::fromHex("0d63010301010101010289010593"),nullptr)&&
                    !unpack(QByteArray::fromHex("1163020006e9000006e90000248e000006dae4"),nullptr)&&
                    !unpack(QByteArray::fromHex("03630103b5"),nullptr)&&
                    unpack(QByteArray::fromHex("037f2110b3"),nullptr),
                    "F01 recorded damaged RAM envelopes rejected; ordinary refusal remains valid");
    }
    // F01-B: a safety probe must not expand the normal page rotation.
    {
        ok&=require(ramRecoveryProbeRequired(true,true,false,false,-1)&&
                    ramRecoveryProbeRequired(true,true,false,false,3000),
                    "F01-B unresolved candidate can acquire missing RPM at bounded interval");
        ok&=require(!ramRecoveryProbeRequired(false,true,false,false,-1)&&
                    !ramRecoveryProbeRequired(true,false,false,false,-1)&&
                    !ramRecoveryProbeRequired(true,true,true,false,-1)&&
                    !ramRecoveryProbeRequired(true,true,false,true,-1)&&
                    !ramRecoveryProbeRequired(true,true,false,false,2999),
                    "F01-B no probe without candidate, allowance or missing unattempted RPM, no rapid retry");
        QVariantMap v;
        Ram2JTracker tracker;
        const QString rom=QStringLiteral("ADJMP002");
        const auto request=tracker.beginBackground(rom,&v,true);
        tracker.finishTimeout(true,&v);
        const auto generation=tracker.unresolvedGeneration();
        const auto before=v.value("_receipt_sequence").toULongLong();
        ok&=require(!request.isEmpty()&&tracker.recoveryNeeded(generation,true,true,false)&&
                    !ramRecoveryEngineStopped(v,before,QDateTime::currentMSecsSinceEpoch()),
                    "F01-B injection page without RPM cannot restart session");
        decodeMeasurement(0x09,QByteArray::fromHex("610904A7"),&v);
        ok&=require(!ramRecoveryEngineStopped(v,before,QDateTime::currentMSecsSinceEpoch())&&
                    tracker.waiting()&&tracker.beginBackground(rom,&v,true).isEmpty(),
                    "F01-B running probe keeps RAM reserved");
        const auto next=v.value("_receipt_sequence").toULongLong();
        decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&v);
        ok&=require(ramRecoveryEngineStopped(v,next,QDateTime::currentMSecsSinceEpoch())&&
                    tracker.recoveryNeeded(generation,true,true,false),
                    "F01-B fresh stopped probe permits existing recovery path");
        ok&=require(tracker.accept(QByteArray::fromHex("7F2310"),rom,&v)&&
                    !tracker.recoveryNeeded(generation,true,true,false),
                    "F01-B late terminal response cancels recovery");
    }
    // F01-D: all 34 actual corrupt RX envelopes from SESSION 356,
    // with the next actual valid response. No reconstructed measurements.
    {
        struct Case{const char *tx,*rx,*nextTx,*nextRx;bool retryEvidence;};
        const Case cases[]={
            {"02210629","0c61062854286901ce0238000081","02211033","0661102f052ebe97",true},
            {"02210629","0c61062854945a404e30000081","02210c2f","16610c0708000080ec000080ec000080ec000080ec022569",false},
            {"0221193c","1c6119000042800000180000005a000000000010000000000000000000ca","02210c2f","16610c07080000810c0000810c0000810c0000810c0225ed",true},
            {"02210c2f","16610c0708000080ec000080ec800080ec000080ec022569","0221193c","1c6119000042800000180000005a000000000000000000000000000000ca",true},
            {"0221193c","1c6119000042800000180000005a000000000000000000002000000000ca","02210629","0c61062854286901ce0230000081",true},
            {"02210a2d","1061851274b507bb27100000001300007a","02212144","046121000086",false},
            {"0221193c","1c6119000042800000180000005a000000000000000000000000000800ca","02211134","07611103fffffffa73",true},
            {"0221193c","1c611d000042800000180000005a000000000000000000000000000000ca","02211134","07611103fffffffa73",false},
            {"02210f32","03610f02dd","02211336","0361130077",true},
            {"02210023","1661200aed0aed0aed08b80af30af30251108800fc08b8bd","0221193c","1c6119000042800000180000005a000000000000000000000000000000ca",false},
            {"02210326","0461030afb65","02210629","0c61062854286901ce0230000081",true},
            {"02210629","865810490ae915ce023000006d","02210c2f","16610c0708000084f8000084f8000084f8000084f803b237",false},
            {"02210a2d","10610a10b3bb1000045d006201b800000048","02210b2e","0f610b089808981b50144806380d400f1c",true},
            {"02211235","04611202d74e","02210f32","03610f2295",true},
            {"02210c2f","16610c1c6000000acc00000acc00000acc00000acc014f67","02210a2d","10610a27100963096e27100000000904eac3",true},
            {"02210c2f","16610c20000a000a000a000a01c273034e58480058585800","02210a2d","10610a271009da09ed2710000000040622ee",true},
            {"02210c2f","16610c1ca000000807000008070000080700000807015652","02210a2d","10610a27100a630a7627100000000906ebd0",true},
            {"052300051c0c55","0d63010301010101010289010593","02210629","0c61061311131b01f0024006f6f4",false},
            {"02210a2d","10610b27100fc70ff6271000000013055d39","02210f32","03610f2295",false},
            {"02210c2f","16610c1c20000008ad000008ad000088ad000008ad0156ea","02210a2d","10610a27100fc30fd3271000000013050bc0",true},
            {"02210a2d","10610a27100fc248ee820000000e04d67b","0221193c","1c6119000042800000180000005a000000000000000000000000000000ca",false},
            {"0221193c","1c6119000042800000180000005a000000000000000000000000000002ca","02213356","1261335450554d3031303161646a6d703030324c",true},
            {"02210326","8461030b0073","02210629","0c6106159415a001f0024004e2ea",false},
            {"02210c2f","16610c1c20000006ca000006ca200006ca000006ca015555","02210a2d","10610a20e60791064822660000000e04d1d2",true},
            {"02211336","0361130978","02210023","1661000c000c000b6f08b80b070b070251108800fc08b894",true},
            {"02210a2d","10610a26eb032e041a226d0000000904ba2d","0221193c","1c6119000042800000180000005a000000000000000000000000000000ca",true},
            {"02210c2f","16610c1c20000006f9000006f9000006f9004006f9015612","02210a2d","10610a231505b40598229100000009049962",true},
            {"052300028010ba","1163020006e9000006e90000248e000006dae4","02210629","0c610615d315df01f0024004a72d",false},
            {"02210a2d","10610a62763a30000080009a56000000ca58","02210b2e","0f610b06a406d61bdb14d306c30dcb0f8e",true},
            {"02210629","0d610614ef14fa01f00240045813","02210c2f","16610c1c200000067c0000067c0000067c0000067c01571f",false},
            {"02210c2f","16610c1c20000006bc000678000006780000067801550d","02210a2d","10610a22d904110365226a00000004047a01",false},
            {"02211336","03611340ff","0221193c","1c6119000042800000180000005a000000000000000000000000000000ca",true},
            {"02210c2f","16610c1c240000088d0000088d0000088d0000088d01586c","0221092c","0461090563d6",true},
            {"05230005350264","03630103b5","02210c2f","16610c1c20000005f2000005f2000005f2000005f20157f3",false},
        };
        int evidence=0;
        for(const auto &c:cases){
            const auto tx=QByteArray::fromHex(c.tx),rx=QByteArray::fromHex(c.rx);
            const auto nextTx=QByteArray::fromHex(c.nextTx),nextRx=QByteArray::fromHex(c.nextRx);
            const auto captured=tx+rx;
            ok&=require(!unpack(rx,nullptr)&&unpack(nextRx,nullptr),"356 corrupt envelope and following valid reply");
            evidence+=c.retryEvidence?1:0;
            for(int split=0;split<=captured.size();++split){
                QVariantMap v;Ram2JTracker tracker;
                QByteArray buf=captured.left(split),payload;
                bool corrupt=false;
                ok&=require(!takeFramedPayload(buf,tx,&payload,&corrupt),"356 damaged first fragment not accepted");
                buf+=captured.mid(split);
                ok&=require(!takeFramedPayload(buf,tx,&payload,&corrupt)&&corrupt==c.retryEvidence,
                    "356 complete damaged RX never accepted; retry evidence requires matching complete ordinary envelope");
                prepareOrdinaryRead(buf,tx,tracker,QString(),&v,true);
                ok&=require(buf.isEmpty(),"356 residual expired fragment removed");
                buf=nextTx+nextRx;
                bool nextCorrupt=false;
                ok&=require(takeFramedPayload(buf,nextTx,&payload,&nextCorrupt)&&!nextCorrupt&&
                    payload==nextRx.mid(1,nextRx.size()-2)&&buf.isEmpty(),
                    "356 actual subsequent valid response remains intact");
            }
        }
        ok&=require(sizeof(cases)/sizeof(cases[0])==34&&evidence==21,"356 exact captured coverage");
        using R=ReplyStatus;
        ok&=require(ordinaryCorruptionRetryAllowed(R::Timeout,true,true,false,false,false,false,false),
            "F01-D bounded retry after genuine expiry and matching corrupt envelope");
        ok&=require(!ordinaryCorruptionRetryAllowed(R::Timeout,false,true,false,false,false,false,false)&&
            !ordinaryCorruptionRetryAllowed(R::Timeout,true,false,false,false,false,false,false)&&
            !ordinaryCorruptionRetryAllowed(R::Timeout,true,true,true,false,false,false,false)&&
            !ordinaryCorruptionRetryAllowed(R::Timeout,true,true,false,true,false,false,false)&&
            !ordinaryCorruptionRetryAllowed(R::Timeout,true,true,false,false,true,false,false)&&
            !ordinaryCorruptionRetryAllowed(R::Timeout,true,true,false,false,false,true,false)&&
            !ordinaryCorruptionRetryAllowed(R::Timeout,true,true,false,false,false,false,true),
            "F01-D no retry without expiry, corruption, safety, budget, or empty incoming queue");
        for(const auto status:{R::Positive,R::Negative,R::StoppedPositive,R::StoppedNegative})
            ok&=require(!ordinaryCorruptionRetryAllowed(status,true,true,false,false,false,false,false),
                "F01-D no retry after a terminal response");
    }
    // F01-E: actual incomplete ordinary replies with intact service and ID.
    // These are not measurements. Only a genuinely expired request may be
    // retried under the existing single-retry and transport safety guards.
    {
        struct Case{const char *tx,*rx;};
        const Case cases[]={
            {"02210629","0c61062854945a404e30000081"},
            {"02210a2d","10610a27100fc248ee820000000e04d67b"},
            {"02210326","8461030b0073"},
            {"02210629","0d610614ef14fa01f00240045813"},
            {"02210c2f","16610c1c20000006bc000678000006780000067801550d"},
        };
        for(const auto &c:cases){
            const auto tx=QByteArray::fromHex(c.tx),rx=QByteArray::fromHex(c.rx);
            QByteArray buf=tx+rx,payload;
            bool corrupt=false;
            ok&=require(!takeFramedPayload(buf,tx,&payload,&corrupt)&&!corrupt&&buf==rx&&
                incompleteExpectedOrdinary(buf,tx),"F01-E captured matching incomplete frame is retry evidence only");
            using R=ReplyStatus;
            ok&=require(!ordinaryCorruptionRetryAllowed(R::Timeout,false,true,false,false,false,false,false)&&
                ordinaryCorruptionRetryAllowed(R::Timeout,true,true,false,false,false,false,false),
                "F01-E incomplete evidence requires a genuine expired receive window");
        }
        const auto tx=QByteArray::fromHex("02210629");
        const auto wrongId=QByteArray::fromHex("0c610728");
        const auto wrongService=QByteArray::fromHex("0c630628");
        const auto ramTx=QByteArray::fromHex("05230005350264");
        const auto ramFragment=QByteArray::fromHex("036301");
        ok&=require(!incompleteExpectedOrdinary({},tx)&&
            !incompleteExpectedOrdinary(QByteArray::fromHex("0c61"),tx)&&
            !incompleteExpectedOrdinary(wrongId,tx)&&
            !incompleteExpectedOrdinary(wrongService,tx)&&
            !incompleteExpectedOrdinary(ramFragment,ramTx)&&
            !incompleteExpectedOrdinary(frame(QByteArray::fromHex("610600")),tx)&&
            !incompleteExpectedOrdinary(QByteArray::fromHex("0c6106"),QByteArray::fromHex("02210600")),
            "F01-E missing ID, wrong ID/service, RAM, complete response and invalid TX are excluded");
    }
    // F01-F: a driver timeout is distinct from a hard I/O failure.
    {
        for(auto error:{QSerialPort::ResourceError,QSerialPort::DeviceNotFoundError,
                QSerialPort::NotOpenError,QSerialPort::PermissionError,
                QSerialPort::ReadError,QSerialPort::WriteError})
            ok&=require(passiveSerialFatal(error),"F01-F hard driver error stops passive acquisition");
        for(auto error:{QSerialPort::NoError,QSerialPort::TimeoutError,
                QSerialPort::UnknownError,QSerialPort::UnsupportedOperationError})
            ok&=require(!passiveSerialFatal(error),"F01-F no false hard failure from wait timeout or unqualified error");
        ok&=require(passiveWriteConfirmed(4,4,true,0)&&
            !passiveWriteConfirmed(4,-1,false,0)&&
            !passiveWriteConfirmed(4,0,false,0)&&
            !passiveWriteConfirmed(4,2,true,0)&&
            !passiveWriteConfirmed(4,4,false,0)&&
            !passiveWriteConfirmed(4,4,true,1)&&
            !passiveWriteConfirmed(0,0,true,0),
            "F01-F full confirmed write and empty queue required");
        using R=ReplyStatus;
        ok&=require(!ordinaryCorruptionRetryAllowed(R::Timeout,true,true,false,false,false,true,false),
            "F01-F stopped transport cannot authorize ordinary retry");
    }
    // P02: an unresolved sent request can request a session recovery,
    // but no ordinary reply, timeout, pending or incorrect length is an
    // authority to assign its eventual answer to another RAM address.
    {
        QVariantMap v;
        Ram2JTracker tracker;
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        const auto rom=MemsStructuredSample::ramIdentity2J(v);
        const auto first=tracker.begin(rom,&v);
        tracker.finishTimeout(false,&v);
        ok&=require(!tracker.waiting()&&!tracker.unresolved()&&
            tracker.unresolvedGeneration()==0&&!tracker.recoveryNeeded(1,true,true,false),"P02 unsent request needs no reconnect");
        tracker.reset();
        ok&=require(tracker.begin(rom,&v)==first&&!first.isEmpty(),"P02 original context");
        const auto before=v.value("_receipt_sequence").toULongLong();
        tracker.finishTimeout(true,&v);
        const auto originalGeneration=tracker.unresolvedGeneration();
        ok&=require(originalGeneration!=0&&tracker.waiting()&&tracker.unresolved()&&tracker.begin(rom,&v).isEmpty()&&
            v.value("_receipt_sequence").toULongLong()==before,"P02 sent timeout is not a terminal response");
        decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&v);
        ok&=require(!tracker.recoveryNeeded(0,true,true,false)&&
            !tracker.recoveryNeeded(originalGeneration,false,true,false)&&
            !tracker.recoveryNeeded(originalGeneration,true,false,false)&&
            !tracker.recoveryNeeded(originalGeneration,true,true,true)&&
            tracker.recoveryNeeded(originalGeneration,true,true,false)&&tracker.waiting(),
            "P02 reconnect candidate only after a following responding cycle, real demand and safe transaction boundary");
        ok&=require(!tracker.accept(QByteArray::fromHex("7f2378"),rom,&v)&&
            !tracker.accept(QByteArray::fromHex("6301"),rom,&v)&&tracker.unresolved()&&
            tracker.beginDiscreteOutputRead(rom,&v).isEmpty()&&tracker.beginIacControlRead(rom,&v).isEmpty(),
            "P02 pending and wrong length cannot change the outstanding address");
        ok&=require(tracker.accept(ramReply,rom,&v)&&!tracker.unresolved()&&
            !tracker.recoveryNeeded(originalGeneration,true,true,false)&&v.value("injection_base1_ms").toDouble()==3.0,
            "P02 late valid original reply prevents needless reconnect");
        ok&=require(!tracker.begin(rom,&v).isEmpty(),"P02 normal rotation resumes after terminal reply");
        tracker.finishTimeout(true,&v);
        const auto nextGeneration=tracker.unresolvedGeneration();
        ok&=require(nextGeneration!=0&&nextGeneration!=originalGeneration&&
            !tracker.recoveryNeeded(originalGeneration,true,true,false)&&
            tracker.recoveryNeeded(nextGeneration,true,true,false),
            "P02 a new timeout cannot inherit the previous request's recovery eligibility");
        ok&=require(tracker.accept(QByteArray::fromHex("7f2310"),rom,&v)&&!tracker.unresolved(),
            "P02 real terminal refusal resolves context");
        ok&=require(!tracker.begin(rom,&v).isEmpty(),"P02 next request after refusal");
        tracker.finishTimeout(true,&v);
        // Model the existing Session::close and fresh confirmed handshake;
        // never call reset from an in-session timeout.
        tracker.reset();
        QVariantMap newSession;
        ok&=require(!tracker.accept(ramReply,rom,&newSession)&&!newSession.contains("injection_base1_ms")&&
            tracker.begin(rom,&newSession)==first&&!tracker.unresolved()&&
            tracker.accept(ramReply,rom,&newSession)&&newSession.value("injection_base1_ms").toDouble()==3.0,
            "P02 new session has no previous address; fresh request permits fresh projection");
    }
    // P02: actual worker budget helper, including unavailable demand,
    // a pending test/cancellation (eligible=false), and automatic reconnect.
    {
        QAtomicInteger<int> allowance{0};
        ok&=require(!consumeRamRecoveryAllowance(allowance,true),"P02 no unarmed recovery");
        allowance.storeRelease(1);
        for(int i=0;i<5;++i)
            ok&=require(!consumeRamRecoveryAllowance(allowance,false)&&allowance.loadAcquire()==1,
                "P02 deferred or cancelled recovery does not consume quota");
        ok&=require(consumeRamRecoveryAllowance(allowance,true)&&allowance.loadAcquire()==0,
            "P02 first eligible recovery consumes exactly one quota");
        for(int i=0;i<10;++i)
            ok&=require(!consumeRamRecoveryAllowance(allowance,true),
                "P02 automatic reconnection and repeated RAM loss cannot replenish quota");
        allowance.storeRelease(1);
        ok&=require(consumeRamRecoveryAllowance(allowance,true),
            "P02 new manually armed connection permits one recovery");
        EcuReconnectPolicy policy;
        using Outcome=EcuReconnectPolicy::Outcome;
        allowance.storeRelease(1);
        ok&=require(policy.startManual()&&policy.established()&&
            consumeRamRecoveryAllowance(allowance,true)&&policy.lost()&&
            !policy.startRetry()&&policy.closed()==Outcome::Retry&&policy.startRetry()&&policy.established(),
            "P02 new session only after closure and successful reconnection");
        policy.receivedData();
        ok&=require(!consumeRamRecoveryAllowance(allowance,true)&&policy.connected(),
            "P02 successful ordinary polling never rearms RAM allowance");
        ok&=require(policy.cancel()&&policy.closed()==Outcome::None&&!policy.startRetry(),
            "P02 cancellation suppresses further reconnection");
    }
    // Lot 217: a second independent loss after productive RAM must not
    // permanently disable readings. No credit for ordinary traffic or
    // reconnecting without a complete positive background sweep.
    {
        const QString rom=QStringLiteral("ADJMP002");
        const auto plan=documentedRam2JReads(rom);
        Ram2JTracker tracker;
        QVariantMap v;
        QAtomicInteger<int> allowance{1};
        ok&=require(plan.size()>1&&consumeRamRecoveryAllowance(allowance,true),
            "217 first lost RAM consumes credit");
        tracker.reset(); // new session, never reset an in-flight address
        ok&=require(!tracker.takeBackgroundRecoveryProgress()&&
            !replenishRamRecoveryAllowance(allowance,false)&&allowance.loadAcquire()==0,
            "217 reconnect alone earns no credit");
        const auto positive=[&](const Ram2JRead &read){
            QByteArray p(1+read.count,char(0));p[0]=char(0x63);return p;
        };
        // On-demand observation of the same window is not a background sweep.
        ok&=require(!tracker.beginObservationRead(rom,plan.first(),&v).isEmpty()&&
            tracker.accept(positive(plan.first()),rom,&v)&&!tracker.takeBackgroundRecoveryProgress(),
            "217 on-demand RAM cannot rearm automatic recovery");
        for(int i=0;i<plan.size();++i){
            const auto &read=plan.at(i);
            ok&=require(tracker.beginBackground(rom,&v,true)==ram2JReadPayload(read)&&
                tracker.accept(positive(read),rom,&v),"217 valid background window");
            const bool sweep=tracker.takeBackgroundRecoveryProgress();
            ok&=require(sweep==(i==plan.size()-1),"217 only full positive sweep earns credit");
            if(sweep)ok&=require(replenishRamRecoveryAllowance(allowance,sweep)&&
                !replenishRamRecoveryAllowance(allowance,sweep),"217 one credit, never stacked");
        }
        ok&=require(!tracker.takeBackgroundRecoveryProgress()&&
            consumeRamRecoveryAllowance(allowance,true)&&allowance.loadAcquire()==0,
            "217 later independent loss can recover once");
        tracker.reset();
        for(int i=0;i<plan.size();++i){
            const auto &read=plan.at(i);
            ok&=require(tracker.beginBackground(rom,&v,true)==ram2JReadPayload(read),
                "217 partial sweep request");
            ok&=require(tracker.accept(i==0?QByteArray::fromHex("7f2331"):positive(read),rom,&v),
                "217 terminal refusal or positive");
        }
        // Lot 218: a real refusal is terminal, not a lost response. One
        // refused window must not prevent recovery of the other windows.
        ok&=require(replenishRamRecoveryAllowance(allowance,tracker.takeBackgroundRecoveryProgress())&&
            consumeRamRecoveryAllowance(allowance,true)&&allowance.loadAcquire()==0,
            "218 complete mixed sweep permits later recovery without stacking credits");
        const auto request=tracker.beginBackground(rom,&v,true);
        tracker.finishTimeout(true,&v);
        ok&=require(!request.isEmpty()&&tracker.waiting()&&tracker.unresolved()&&
            tracker.beginBackground(rom,&v,true).isEmpty()&&!tracker.takeBackgroundRecoveryProgress(),
            "217 second no-progress loss stays reserved, no automatic loop");
        tracker.reset();
        for(int i=0;i<plan.size()-1;++i){
            const auto &read=plan.at(i);
            tracker.beginBackground(rom,&v,true);
            tracker.accept(positive(read),rom,&v);
        }
        tracker.synchronize(QStringLiteral("UNKNOWN1"),&v);
        ok&=require(!tracker.takeBackgroundRecoveryProgress()&&
            tracker.beginBackground(QStringLiteral("UNKNOWN1"),&v,true).isEmpty(),
            "217 changing identity clears partial sweep; no guessed addresses");
    }
    // Lot 218: exercise the real background tracker on all documented
    // maps; terminal refusal is not positive data or a timeout.
    for(const auto &rom:ramNames){
        const auto plan=documentedRam2JReads(rom);
        QSet<QByteArray> distinct;
        for(const auto &read:plan)distinct.insert(ram2JReadPayload(read));
        ok&=require(!plan.isEmpty()&&distinct.size()==plan.size(),
            "218 every background window has a distinct request");
        for(int mode=0;mode<3;++mode){
            Ram2JTracker tracker;
            QVariantMap v;
            for(int i=0;i<plan.size();++i){
                const auto &read=plan.at(i);
                const auto request=tracker.beginBackground(rom,&v,true);
                ok&=require(request==ram2JReadPayload(read)&&!request.isEmpty(),
                    "218 request order unchanged");
                const int cursor=tracker.nextPosition();
                ok&=require(tracker.beginBackground(rom,&v,false).isEmpty()&&
                    tracker.nextPosition()==cursor&&tracker.waiting(),
                    "218 overview pause preserves outstanding request");
                ok&=require(!tracker.accept(QByteArray::fromHex("7f2378"),rom,&v)&&
                    !tracker.takeBackgroundRecoveryProgress(),
                    "218 pending is never terminal progress");
                if(mode==2&&i==plan.size()-1){
                    tracker.finishTimeout(true,&v);
                    ok&=require(tracker.waiting()&&tracker.unresolved()&&
                        tracker.beginBackground(rom,&v,true).isEmpty()&&
                        !tracker.takeBackgroundRecoveryProgress(),
                        "218 missing response cannot complete a sweep");
                    break;
                }
                const bool positive=mode!=0&&i==0;
                QByteArray packet=QByteArray::fromHex("7f2331");
                if(positive){packet=QByteArray(read.count+1,char(0));packet[0]=char(0x63);}
                ok&=require(tracker.accept(packet,rom,&v)&&!tracker.waiting(),
                    "218 terminal positive or refusal releases only its own context");
                const bool complete=tracker.takeBackgroundRecoveryProgress();
                ok&=require(complete==(mode==1&&i==plan.size()-1),
                    "218 all refusals or incomplete sweep cannot rearm; mixed productive sweep can");
                if(!positive)for(const auto &field:read.fields)
                    ok&=require(!v.value("_measurement_available").toMap().value(field.key).toBool(),
                        "218 refused window never creates a current measurement");
            }
        }
    }
    // Lot 219: a transmitted timeout does not erase the preceding
    // terminal coverage when its own late reply is still attributable.
    for(const auto &rom:ramNames){
        const auto plan=documentedRam2JReads(rom);
        for(int mode=0;mode<4;++mode){
            Ram2JTracker tracker;
            QVariantMap v;
            for(int i=0;i<plan.size();++i){
                const auto &read=plan.at(i);
                ok&=require(tracker.beginBackground(rom,&v,true)==ram2JReadPayload(read),
                    "219 original window order");
                QByteArray packet(read.count+1,char(0));packet[0]=char(0x63);
                if(i==plan.size()-1){
                    tracker.finishTimeout(mode!=2,&v);
                    ok&=require(!tracker.takeBackgroundRecoveryProgress(),
                        "219 timeout alone never grants recovery credit");
                    if(mode==2){
                        ok&=require(!tracker.waiting(),"219 proved unsent releases context");
                        break;
                    }
                    const auto generation=tracker.unresolvedGeneration();
                    ok&=require(generation!=0&&tracker.beginBackground(rom,&v,true).isEmpty()&&
                        !tracker.accept(QByteArray::fromHex("7f2378"),rom,&v)&&
                        !tracker.accept(QByteArray::fromHex("63"),rom,&v)&&
                        !tracker.takeBackgroundRecoveryProgress(),
                        "219 pending and wrong length cannot resolve address or grant credit");
                    if(mode==3){
                        tracker.reset();
                        ok&=require(!tracker.takeBackgroundRecoveryProgress()&&
                            !tracker.accept(packet,rom,&v),
                            "219 session close drops old coverage and rejects orphan projection");
                        break;
                    }
                    if(mode==1)packet=QByteArray::fromHex("7f2331");
                    ok&=require(tracker.accept(packet,rom,&v)&&
                        !tracker.recoveryNeeded(generation,true,true,false)&&
                        tracker.takeBackgroundRecoveryProgress()&&
                        !tracker.takeBackgroundRecoveryProgress(),
                        "219 correlated late terminal finishes productive sweep once");
                }else{
                    ok&=require(tracker.accept(packet,rom,&v)&&!tracker.takeBackgroundRecoveryProgress(),
                        "219 preceding valid windows recorded without premature credit");
                }
            }
        }
    }
    // Lot 220: bounded repeated losses and rotation order after a fresh
    // session. The previous request and its data are never transferred.
    {
        const int limit=EcuReconnectPolicy::maxRetries;
        QAtomicInteger<int> allowance{limit};
        for(int i=0;i<limit;++i){
            ok&=require(!consumeRamRecoveryAllowance(allowance,false)&&
                allowance.loadAcquire()==limit-i,"220 deferred recovery consumes no budget");
            ok&=require(consumeRamRecoveryAllowance(allowance,true)&&
                allowance.loadAcquire()==limit-i-1,"220 bounded burst consumes one credit");
            ok&=require(!replenishRamRecoveryAllowance(allowance,false,limit),
                "220 reconnect/ordinary data never rearm");
        }
        ok&=require(!consumeRamRecoveryAllowance(allowance,true)&&allowance.loadAcquire()==0,
            "220 repeated losses without productive sweep stop recovery");
        ok&=require(replenishRamRecoveryAllowance(allowance,true,limit)&&
            allowance.loadAcquire()==limit&&!replenishRamRecoveryAllowance(allowance,true,limit),
            "220 productive sweep restores bounded budget, never stacks");
        ok&=require(consumeRamRecoveryAllowance(allowance,true)&&
            replenishRamRecoveryAllowance(allowance,true,limit)&&allowance.loadAcquire()==limit,
            "220 productive sweep restores partly spent burst");
    }
    for(const auto &rom:ramNames){
        const auto plan=documentedRam2JReads(rom);
        Ram2JTracker old;
        QVariantMap previous;
        const auto first=old.beginBackground(rom,&previous,true);
        old.finishTimeout(true,&previous);
        const auto hint=old.backgroundRecoveryResumeHint();
        ok&=require(plan.size()>1&&first==ram2JReadPayload(plan.first())&&
            hint.first==rom&&hint.second==ram2JReadPayload(plan.at(1))&&
            !old.resumeBackgroundAt(hint)&&old.waiting(),
            "220 hint cannot release pending address in old session");
        Ram2JTracker fresh;
        QVariantMap values;
        fresh.synchronize(rom,&values);
        ok&=require(!fresh.resumeBackgroundAt({QStringLiteral("UNKNOWN1"),hint.second})&&
            !fresh.resumeBackgroundAt({rom,QByteArray::fromHex("2300000000")})&&
            fresh.resumeBackgroundAt(hint)&&!fresh.waiting()&&values.value("_ram_packets").toMap().isEmpty(),
            "220 fresh matching plan only, no old packet or guessed address");
        for(int i=0;i<plan.size();++i){
            const auto &read=plan.at((i+1)%plan.size());
            ok&=require(fresh.beginBackground(rom,&values,true)==ram2JReadPayload(read),
                "220 resume after lost window, eventually revisit every window");
            QByteArray packet(read.count+1,char(0));packet[0]=char(0x63);
            ok&=require(fresh.accept(packet,rom,&values)&&
                fresh.takeBackgroundRecoveryProgress()==(i==plan.size()-1),
                "220 only fresh terminal replies establish productive sweep");
        }
        Ram2JTracker other;
        QVariantMap unknown;
        other.synchronize(QStringLiteral("UNKNOWN1"),&unknown);
        ok&=require(!other.resumeBackgroundAt(hint)&&other.beginBackground(QStringLiteral("UNKNOWN1"),&unknown,true).isEmpty(),
            "220 unknown identity never inherits absolute address");
        old.reset();
        ok&=require(old.backgroundRecoveryResumeHint().first.isEmpty(),
            "220 closure removes old tracker context");
    }
    // Lot 221: reproduce the recorded corrupted RAM envelope from lot 207.
    // The following fresh replies and reconnection are synthetic, not a
    // hardware replay of SESSION 355. Exercise the passive consumer and JSON.
    {
        using namespace MemsStructuredSample;
        const auto idPacket=QByteArray::fromHex("610e616164646a6a6d6d7070303030303232");
        const auto pulsePacket=QByteArray::fromHex("610c07080000372c0000000000000001000000020211");
        const auto lost=QByteArray::fromHex("2300056c15");
        const auto corrupt=QByteArray::fromHex("1663081008004c200400001000001040001101000022c03d");
        const QString rom=QStringLiteral("ADJMP002");
        const auto plan=documentedRam2JReads(rom);
        int failed=-1;
        for(int i=0;i<plan.size();++i)if(ram2JReadPayload(plan.at(i))==lost)failed=i;
        ok&=require(failed>0&&failed<plan.size()-1,"221 recorded lost window in actual plan");
        if(failed>0&&failed<plan.size()-1){
            auto response=[&](int i){
                const auto &read=plan.at(i);
                if(i==0)return ramReply;
                QByteArray packet(read.count+1,char(0));packet[0]=char(0x63);
                for(const auto &field:read.fields)
                    if(field.key==QStringLiteral("ignition_advance_deg")){
                        const int pos=1+int(field.address)-int(read.address);
                        packet[pos]=char(0);packet[pos+1]=char(84);
                    }
                return packet;
            };
            QVariantMap previous;
            decodeMeasurement(0x0e,idPacket,&previous);
            decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&previous);
            decodeMeasurement(0x0c,pulsePacket,&previous);
            Ram2JTracker old;
            for(int i=0;i<failed;++i){
                const auto req=old.beginBackground(ramIdentity2J(previous),&previous,true);
                QByteArray rx=frame(req)+frame(response(i));
                ok&=require(req==ram2JReadPayload(plan.at(i))&&
                    consumeBeforeRam(rx,frame(req),old,rom,&previous),
                    "221 initial positive window through framed receive");
            }
            double number=0;
            const auto time=QDateTime::currentMSecsSinceEpoch();
            ok&=require(numeric2J(previous,"injection_base1_ms",time,&number)&&qAbs(number-3.0)<1e-9,
                "221 initial RAM measurement available");
            const auto request=old.beginBackground(rom,&previous,true);
            const auto seq=previous.value("_receipt_sequence");
            QByteArray rx=frame(request)+corrupt;
            ok&=require(request==lost&&!consumeBeforeRam(rx,frame(request),old,rom,&previous)&&
                old.waiting()&&previous.value("_receipt_sequence")==seq,
                "221 corrupt captured response neither projects nor resolves RAM");
            old.finishTimeout(true,&previous);
            ok&=require(!numeric2J(previous,"injection_base1_ms",time,&number)&&
                calculatedInjection2J(previous,1,time,&number)&&qAbs(number-14.124)<1e-9&&
                numeric2J(previous,"rpm",time,&number)&&number==100,
                "221 RAM loss does not suppress valid ordinary measures");
            const auto hint=old.backgroundRecoveryResumeHint();
            ok&=require(hint.first==rom&&hint.second==ram2JReadPayload(plan.at(failed+1)),
                "221 resume follows recorded lost window");
            old.reset();
            QVariantMap freshValues;
            Ram2JTracker fresh;
            decodeMeasurement(0x0e,idPacket,&freshValues);
            decodeMeasurement(0x09,QByteArray::fromHex("610900c8"),&freshValues);
            decodeMeasurement(0x0c,pulsePacket,&freshValues);
            const auto freshRom=ramIdentity2J(freshValues);
            fresh.synchronize(freshRom,&freshValues);
            // Old reply before any new request is evidence only.
            QByteArray orphan=frame(response(failed));
            ok&=require(consumeBeforeRam(orphan,{},fresh,freshRom,&freshValues)&&
                freshValues.value("_ram_packets").toMap().isEmpty()&&
                !freshValues.contains("injection_base1_ms")&&fresh.resumeBackgroundAt(hint),
                "221 fresh received identity, orphan not projected, resume order only");
            for(int n=0;n<plan.size();++n){
                const int i=(failed+1+n)%plan.size();
                const auto req=fresh.beginBackground(freshRom,&freshValues,true);
                QByteArray input=frame(req)+frame(response(i));
                ok&=require(req==ram2JReadPayload(plan.at(i))&&
                    consumeBeforeRam(input,frame(req),fresh,freshRom,&freshValues)&&
                    fresh.takeBackgroundRecoveryProgress()==(n==plan.size()-1),
                    "221 new framed replies cover all windows including the lost one");
            }
            const auto stamp=QStringLiteral("2026-12-06T11:53:51.585+01:00");
            const QStringList keys{"injection_base1_ms","ignition_advance_deg","rpm","injection_calculated1_ms"};
            const auto record=journalRecord2J(freshValues,keys,stamp);
            const auto prefix=QStringLiteral("# RECEIVED_JSON=");
            const auto replay=readReceivedEvidenceJson(record.mid(prefix.size(),record.indexOf(QLatin1Char('\n'))-prefix.size()).toUtf8());
            const auto now=QDateTime::currentMSecsSinceEpoch();
            ok&=require(record.startsWith(prefix)&&ramIdentity2J(replay)==rom&&
                numeric2J(replay,"injection_base1_ms",now,&number)&&qAbs(number-3.0)<1e-9&&
                numeric2J(replay,"ignition_advance_deg",now,&number)&&qAbs(number-8.4)<1e-9&&
                numeric2J(replay,"rpm",now,&number)&&number==200&&
                calculatedInjection2J(replay,1,now,&number)&&qAbs(number-14.124)<1e-9&&
                replay.value("_ram_packets").toMap().size()==plan.size(),
                "221 fresh injection and advance usable by passive consumers after journal round trip");
            auto terminal=replay;terminal.insert("_terminal_receipt",true);
            ok&=require(!numeric2J(terminal,"injection_base1_ms",now,&number)&&
                !numeric2J(terminal,"ignition_advance_deg",now,&number),
                "221 terminal evidence cannot masquerade as a live measurement");
        }
    }
    // Lot 115: delayed ordinary replies survive without changing current values.
    {
        QVariantMap v;
        Ram2JTracker local;
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&v);
        const auto initial=v;
        const auto rom=QStringLiteral("ADJMP002");
        const auto echo=frame(QByteArray::fromHex("2109"));
        QByteArray buffer=echo+frame(QByteArray::fromHex("610900c8"))+
            frame(QByteArray::fromHex("6119ff"))+
            frame(QByteArray::fromHex("61fe00ff"))+
            frame(QByteArray::fromHex("7f2131"))+
            frame(QByteArray::fromHex("7f2178"));
        ok&=require(consumeBeforeRam(buffer,echo,local,rom,&v)&&buffer.isEmpty(),
            "old ordinary frames consumed before RAM");
        const auto raw=v.value("_unattributed_21").toMap();
        ok&=require(raw.size()==5&&raw.value("61/09").toString()==QStringLiteral("610900C8")&&
            raw.value("61/19").toString()==QStringLiteral("6119FF")&&
            raw.value("61/FE").toString()==QStringLiteral("61FE00FF")&&
            raw.value("7F/21/31").toString()==QStringLiteral("7F2131")&&
            raw.value("7F/21/78").toString()==QStringLiteral("7F2178"),
            "known and unknown blocks, refusal and pending retained without attribution");
        ok&=require(v.value("rpm")==initial.value("rpm")&&
            v.value("_measurement_packets")==initial.value("_measurement_packets")&&
            v.value("_measurement_available")==initial.value("_measurement_available")&&
            v.value("_measurement_field_sequence")==initial.value("_measurement_field_sequence")&&
            !v.contains("faults_raw")&&!v.contains("_read_refusals")&&
            v.value("_receipt_sequence").toULongLong()==initial.value("_receipt_sequence").toULongLong()+5,
            "no invented measurement, fault receipt or block refusal");
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(v));
        ok&=require(replay.value("_unattributed_21").toMap()==raw&&
            MemsStructuredSample::latestUnattributed21Received(replay)>0&&
            MemsStructuredSample::hasNewEvidence(v,initial),
            "unattributed ordinary evidence survives JSON and receipt tracking");
        QVariantMap only;
        ok&=require(retainUnattributed21(&only,QByteArray::fromHex("61fe00ff"))&&
            !retainUnattributed21(&only,QByteArray::fromHex("61"))&&
            !retainUnattributed21(&only,QByteArray::fromHex("7f23ff"))&&
            !retainUnattributed21(&only,QByteArray::fromHex("7100"))&&
            MemsStructuredSample::latestJournalEvidence(only)>0&&
            MemsStructuredSample::latestEvidenceReceived(only)==0&&
            MemsStructuredSample::hasNewEvidence(only,QVariantMap{})&&
            MemsStructuredSample::recordTime(only,QStringLiteral("MEMS2J_PARTIAL"),0)==
                MemsStructuredSample::latestUnattributed21Received(only),
            "orphan-only receipt journalled, never qualified as live data");
    }
    // Lot 117: batched metadata preserves the former field semantics.
    {
        QVariantMap v;
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&v);
        const auto initial=v;
        const auto firstAt=QDateTime::currentMSecsSinceEpoch();
        ok&=require(decodeMeasurement(0x15,QByteArray::fromHex("6115ffff"),&v),
            "complete multi-field output block");
        const auto lastAt=QDateTime::currentMSecsSinceEpoch();
        const auto raw=v.value("_received").toMap();
        const auto sources=v.value("_measurement_sources").toMap();
        const auto sequence=v.value("_receipt_sequence").toULongLong();
        const auto catalogue=MemsStructuredDisplay::additional2JFields();
        int outputs=0;
        for(int i=0;i<catalogue.count;++i){
            const auto &f=catalogue.rows[i];
            const QString key=QString::fromLatin1(f.key);
            if(!key.startsWith(QStringLiteral("output_request_")))continue;
            ++outputs;
            const auto at=MemsStructuredSample::receivedAt(v,key);
            ok&=require(v.value(key).toInt()==1&&raw.value(key).toUInt()==255u&&
                sources.value(key).toUInt()==0x15u&&
                MemsStructuredSample::fieldReceiptSequence(v,key)==sequence&&at>=firstAt&&at<=lastAt&&
                MemsStructuredSample::fieldAvailableForDisplay(v,key,lastAt),
                "all fields retain individual times and actual packet ownership");
        }
        ok&=require(outputs==11&&v.value("output_status_raw").toUInt()==65535u&&
            v.value("rpm")==initial.value("rpm")&&
            MemsStructuredSample::receivedAt(v,"rpm")==MemsStructuredSample::receivedAt(initial,"rpm")&&
            MemsStructuredSample::fieldReceiptSequence(v,"rpm")==MemsStructuredSample::fieldReceiptSequence(initial,"rpm"),
            "batched output projection preserves independent measurement");
        decodeMeasurement(0x15,QByteArray::fromHex("611501"),&v);
        ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(v,"output_request_fuel_pump",lastAt)&&
            v.value("output_request_fuel_pump").toInt()==1&&
            MemsStructuredSample::fieldAvailableForDisplay(v,"output_request_vis2",lastAt),
            "truncated update does not erase older values or validate absent bits");
        QVariantMap unknown;
        ok&=require(!decodeMeasurement(0xfe,QByteArray::fromHex("61fe01"),&unknown)&&
            !unknown.contains("_received")&&!unknown.contains("_received_at")&&
            !unknown.contains("_measurement_sources")&&
            !unknown.contains("_measurement_field_sequence"),
            "unknown raw packet does not fabricate field maps");
        QVariantMap header;
        ok&=require(decodeMeasurement(0x00,QByteArray::fromHex("6100"),&header)&&
            header.value("DATA_00_RAW").toString()==QStringLiteral("61 00")&&
            !header.contains("_received")&&
            MemsStructuredSample::fieldReceiptSequence(header,"DATA_00_RAW")==1,
            "legacy raw text has receipt metadata without invented numeric value");

        // Compare cached display predicate to the public pre-existing rule
        // for explicit true/false, missing status, and absent timestamps.
        QVariantMap display=v;
        const QString key=QStringLiteral("output_request_vis2");
        const auto at=MemsStructuredSample::receivedAt(display,key);
        for(int scenario=0;scenario<5;++scenario){
            auto flags=display.value("_measurement_available").toMap();
            auto times=display.value("_received_at").toMap();
            if(scenario==0)flags.insert(key,true);
            if(scenario==1)flags.insert(key,false);
            if(scenario==2||scenario==3)flags.remove(key);
            if(scenario==4)times.remove(key);
            display.insert("_measurement_available",flags);
            display.insert("_received_at",times);
            const qint64 now=scenario==3?at+3001:at;
            int shown=0;
            for(const auto &row:MemsStructuredSample::received2JDisplayRows(display,now)){
                if(row.description!=QStringLiteral("Ouverture VIS 2 demandée"))continue;
                ++shown;
                ok&=require(row.current==MemsStructuredSample::fieldAvailableForDisplay(display,key,now)&&
                    row.translationKey==key&&row.at==at&&row.address==QStringLiteral("61/15"),
                    "cached passive status matches original display rule");
            }
            ok&=require(shown==(scenario==4?0:1),"same row inclusion with missing timestamp");
        }
    }
    // Lot 116: a clear exchange may receive other frames before its ACK.
    // The historical snapshot must be journalled before updating the live cache.
    {
        QVariantMap prior;
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&prior);
        auto after=prior;
        Ram2JTracker tracker;
        const auto rom=QStringLiteral("ADJMP002");
        const auto request=tracker.begin(rom,&after);
        ok&=require(!request.isEmpty(),"clear exchange outstanding RAM context");
        ok&=require(retainUnattributed21(&after,QByteArray::fromHex("61fe00ff"))&&
            tracker.accept(QByteArray(1,char(0x63))+QByteArray(16,char(0xff)),rom,&after),
            "late ordinary and RAM evidence during clear exchange");
        archiveFaultReadBeforeClear(&after);
        tracker.faultClearAcknowledged(&after);
        ok&=require(MemsStructuredSample::hasNewEvidence(after,prior)&&
            !MemsStructuredSample::hasNewEvidence(prior,prior),
            "only new clear-exchange receipts need an extra journal record");
        after.insert(QStringLiteral("_terminal_receipt"),true);
        after.insert(QStringLiteral("_faults_current"),false);
        const auto saved=MemsStructuredSample::readReceivedEvidenceJson(
            MemsStructuredSample::receivedEvidenceJson(after));
        const auto ack=MemsStructuredSample::clearAcknowledgementEvidence(
            prior,QByteArray::fromHex("71cb"),QDateTime::currentMSecsSinceEpoch());
        ok&=require(saved.value("_unattributed_21").toMap().value("61/FE").toString()==QStringLiteral("61FE00FF")&&
            saved.value("_ram_packets").toMap().contains(QString::fromLatin1(request.toHex().toUpper()))&&
            saved.value("rpm").toInt()==100&&
            !MemsStructuredSample::currentFaultRead(saved,QDateTime::currentMSecsSinceEpoch())&&
            !MemsStructuredSample::currentFaultRead(ack,QDateTime::currentMSecsSinceEpoch())&&
            ack.value("_clear_acknowledged").toBool(),
            "journal preserves late evidence independently of the clear acknowledgement");
    }
    // Lot 108: frames already in the buffer belong to the old context.
    {
        QVariantMap v;
        Ram2JTracker local;
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        const auto rom=MemsStructuredSample::ramIdentity2J(v);
        const auto echo=frame(QByteArray::fromHex("2109"));
        const auto previous=frame(ramReply);
        const auto refusal=frame(QByteArray::fromHex("7f2310"));
        QByteArray buffer=echo+previous+refusal;
        ok&=require(consumeBeforeRam(buffer,echo,local,rom,&v)&&buffer.isEmpty()&&
            !v.contains("injection_base1_ms")&&!v.contains("_read_refusals"),
            "already buffered orphan reply and refusal cannot qualify a future request");
        ok&=require(v.value("_ram_unattributed").toMap().value("negative").toMap().value("payload").toString()==QStringLiteral("7F2310"),
            "pre-request refusal preserved without guessed address");
        buffer=previous.left(4);
        ok&=require(!consumeBeforeRam(buffer,echo,local,rom,&v)&&buffer==previous.left(4),
            "partial previous frame defers only supplementary RAM");
        buffer+=previous.mid(4);
        ok&=require(consumeBeforeRam(buffer,echo,local,rom,&v)&&buffer.isEmpty(),
            "old fragment completed before next request");
        const auto first=local.begin(rom,&v);
        ok&=require(first==QByteArray::fromHex("2300028010"),"preflight did not advance future RAM address");
        buffer=frame(QByteArray::fromHex("7f2378"))+previous+previous+refusal;
        ok&=require(consumeBeforeRam(buffer,echo,local,rom,&v)&&!local.waiting()&&
            v.value("injection_base1_ms").toDouble()==3.0&&
            v.value("_ram_packets").toMap().size()==1&&!v.contains("_read_refusals"),
            "only first terminal response attributed to old request, duplicates remain raw");
        const auto next=local.begin(rom,&v);
        ok&=require(!next.isEmpty()&&next!=first&&local.waiting(),
            "next address starts only after buffered evidence processed");
        buffer=frame(QByteArray::fromHex("7f2378"));
        ok&=require(!consumeBeforeRam(buffer,echo,local,rom,&v)&&local.waiting(),
            "pending response is not a terminal barrier");
        local.accept(QByteArray::fromHex("7f2310"),rom,&v);
        QByteArray packet=echo.left(2),payload;
        ok&=require(!takeFramedPayload(packet,echo,&payload)&&packet==echo.left(2),
            "fragmented echo retained");
        packet+=echo.mid(2)+frame(QByteArray::fromHex("61090064"));
        ok&=require(takeFramedPayload(packet,echo,&payload)&&payload==QByteArray::fromHex("61090064")&&packet.isEmpty(),
            "shared parser strips echo without discarding ordinary response");
    }
    // Lot 159: real SESSION 354 damaged RAM envelope. The service byte
    // is 67 rather than 63, so the captured checksum fails. Its length
    // agrees with the actual outstanding 23 request; reject all 33 bytes.
    // The following captured 61 replies must not be stranded in the buffer.
    {
        const auto request=QByteArray::fromHex("05230004141e5e");
        const auto damaged=QByteArray::fromHex("1f67ffcdff1b0086001201ce0000003400050246001c00e50176074101101b5894");
        const auto captured=request+damaged;
        const auto next=QByteArray::fromHex("0221092c");
        const auto rpm=QByteArray::fromHex("04610904f466");
        const auto dtcRequest=QByteArray::fromHex("0221193c");
        const auto dtc=QByteArray::fromHex("1c6119000042800000180000005a000000000000000000000000000000ca");
        ok&=require(damaged.size()==33&&!unpack(damaged,nullptr)&&
            unpack(rpm,nullptr)&&unpack(dtc,nullptr),"354 captured envelopes and checksums");
        for(int split=0;split<=captured.size();++split){
            QByteArray buffer=captured.left(split),payload;
            ok&=require(!takeFramedPayload(buffer,request,&payload),
                "354 corrupt RAM never accepted, including fragmented RX");
            buffer+=captured.mid(split);
            ok&=require(!takeFramedPayload(buffer,request,&payload)&&buffer.isEmpty(),
                "354 damaged known-size RAM envelope discarded in full");
            buffer+=next+rpm;
            ok&=require(takeFramedPayload(buffer,next,&payload)&&
                payload==QByteArray::fromHex("610904f4")&&buffer.isEmpty(),
                "354 immediately following actual RPM frame recovered");
            buffer+=dtcRequest+dtc;
            ok&=require(takeFramedPayload(buffer,dtcRequest,&payload)&&
                payload==dtc.mid(1,dtc.size()-2)&&buffer.isEmpty(),
                "354 immediately following actual DTC frame recovered");
        }
        // If a valid ordinary envelope follows the damaged envelope in
        // the same RX chunk, preserve it rather than clearing the buffer.
        {
            QByteArray combined=captured+rpm,payload;
            ok&=require(takeFramedPayload(combined,request,&payload)&&
                payload==QByteArray::fromHex("610904f4")&&combined.isEmpty(),
                "354 valid trailing frame is not discarded with corrupt RAM");
        }
        // A valid RAM fragment must still wait for its remaining bytes.
        auto validPayload=damaged.mid(1,damaged.size()-2);
        validPayload[0]=char(0x63);
        const auto validFrame=frame(validPayload);
        for(int split=0;split<validFrame.size();++split){
            QByteArray buffer=validFrame.left(split),payload;
            ok&=require(!takeFramedPayload(buffer,request,&payload)&&
                buffer==validFrame.left(split),"354 valid RAM fragment preserved");
            buffer+=validFrame.mid(split);
            ok&=require(takeFramedPayload(buffer,request,&payload)&&
                payload==validPayload&&buffer.isEmpty(),"354 complete valid RAM preserved");
        }
        QVariantMap v;Ram2JTracker tracker;
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        const auto rom=MemsStructuredSample::ramIdentity2J(v);
        auto window=observationWord(QStringLiteral("test354"),0x0414,2);
        window.count=30; // exact captured request, not a second RAM address
        const auto outstanding=tracker.beginObservationRead(rom,window,&v);
        ok&=require(frame(outstanding)==request&&tracker.waiting(),"354 independent RAM context");
        QByteArray buffer=captured,payload;
        ok&=require(!consumeBeforeRam(buffer,request,tracker,rom,&v)&&
            buffer.isEmpty()&&tracker.waiting()&&!v.contains(QStringLiteral("test354")),
            "354 corruption does not authorize a new RAM address or a value");
        buffer=next+rpm;
        ok&=require(takeFramedPayload(buffer,next,&payload)&&decodeMeasurement(0x09,payload,&v)&&
            v.value("rpm").toInt()==1268&&tracker.waiting(),
            "354 ordinary measurements recover independently of pending RAM");
    }
    // Lot 160: actual SESSION 354 truncated/invalid ordinary responses.
    // The following intact read must not be hidden behind the expired
    // prefix. No arbitrary packet length or ROM whitelist is introduced.
    {
        struct Case{const char *oldTx,*oldRx,*nextTx,*nextRx;};
        const Case cases[]={
            {"0221193c","1c6119000042800000180000005a0000000000000000000000000080ca","02210a2d","10610a271007b507b627100000001d00007f"},
            {"0221072a","825810c9a4ff","0221082b","046108019f0d"},
            {"02210326","1461030b1588","02210225","0461020b1082"},
            {"02210528","046141fc66","0221092c","0461090489fb"},
            {"02210023","1661000d860d860d8608b80bad0bad025110c4fc08b807","02210225","0461020d86fa"},
            {"0221092c","82584220b5","0221193c","1c6119000042800000180000005a000000000000000000000000000000ca"}
        };
        for(const auto &c:cases){
            const auto oldTx=QByteArray::fromHex(c.oldTx),oldRx=QByteArray::fromHex(c.oldRx);
            const auto nextTx=QByteArray::fromHex(c.nextTx),nextRx=QByteArray::fromHex(c.nextRx);
            QVariantMap values;Ram2JTracker tracker;
            const auto rom=QString();
            QByteArray buffer=oldTx+oldRx,payload;
            while(takeFramedPayload(buffer,oldTx,&payload)){
                ok&=require(!payload.startsWith(QByteArray::fromHex("61")+oldTx.mid(2,1)),
                    "354 damaged previous read cannot update its measurement");
            }
            ok&=require(!unpack(oldRx,nullptr)&&unpack(nextRx,nullptr),
                "354 captured corrupt then valid envelopes");
            const auto fragment=buffer;
            ok&=require(prepareOrdinaryRead(buffer,oldTx,tracker,rom,&values,false)==0&&buffer==fragment,
                "354 no expiry: preserve remaining fragment");
            ok&=require(prepareOrdinaryRead(buffer,oldTx,tracker,rom,&values,true)==int(fragment.size())&&buffer.isEmpty(),
                "354 expired unframed bytes do not block next read");
            buffer=nextTx+nextRx;
            ok&=require(takeFramedPayload(buffer,nextTx,&payload)&&
                payload==nextRx.mid(1,nextRx.size()-2)&&buffer.isEmpty(),
                "354 exact next ordinary response recovered");
        }
        // Complete late frames arriving BEFORE the next TX are consumed
        // under the previous context, not misattributed to the new read.
        QVariantMap values;Ram2JTracker tracker;
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&values);
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&values);
        const auto rom=MemsStructuredSample::ramIdentity2J(values);
        const auto request=tracker.begin(rom,&values);
        const auto echo=frame(request);
        const auto sequence=MemsStructuredSample::fieldReceiptSequence(values,"rpm");
        QByteArray buffer=frame(QByteArray::fromHex("61090489"))+QByteArray::fromHex("82584220b5");
        ok&=require(prepareOrdinaryRead(buffer,echo,tracker,rom,&values,true)==5&&buffer.isEmpty()&&tracker.waiting()&&
            MemsStructuredSample::fieldReceiptSequence(values,"rpm")==sequence&&values.value("rpm").toInt()==100&&
            values.value("_unattributed_21").toMap().value("61/09").toString()==QStringLiteral("61090489"),
            "354 abandoned bytes neither release RAM nor create a fresh ordinary measurement");
        const auto complete=frame(ramReply);
        buffer=complete.left(4);
        ok&=require(prepareOrdinaryRead(buffer,echo,tracker,rom,&values,false)==0&&buffer==complete.left(4),
            "354 unexpired partial RAM response preserved");
        buffer+=complete.mid(4);
        ok&=require(prepareOrdinaryRead(buffer,echo,tracker,rom,&values,true)==0&&buffer.isEmpty()&&
            !tracker.waiting()&&values.value("injection_base1_ms").toDouble()==3.0,
            "354 complete late RAM response still resolves its original address before new TX");
    }
    // Lot 120: old complete frames before a new ordinary read cannot
    // refresh its measurements, including a reply with the same ID.
    {
        QVariantMap v;
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&v);
        decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&v);
        const auto rom=MemsStructuredSample::ramIdentity2J(v);
        Ram2JTracker tracker;
        const auto request=tracker.begin(rom,&v);
        const auto echo=frame(request);
        const auto oldRpmSeq=MemsStructuredSample::fieldReceiptSequence(v,"rpm");
        QByteArray buffered=echo+frame(QByteArray::fromHex("610903e8"))+
            frame(QByteArray::fromHex("7f2110"))+frame(ramReply);
        ok&=require(consumeBeforeRam(buffered,echo,tracker,rom,&v)&&buffered.isEmpty()&&
            v.value("rpm").toInt()==100&&
            MemsStructuredSample::fieldReceiptSequence(v,"rpm")==oldRpmSeq&&
            v.value("_unattributed_21").toMap().value("61/09").toString()==QStringLiteral("610903E8")&&
            v.value("_unattributed_21").toMap().value("7F/21/10").toString()==QStringLiteral("7F2110")&&
            !v.contains("_read_refusals")&&v.value("injection_base1_ms").toDouble()==3.0,
            "old same-ID and negative replies remain historical; pending RAM completes independently");
        const auto nextEcho=frame(QByteArray::fromHex("2109"));
        buffered=nextEcho+frame(QByteArray::fromHex("610900c8"));
        QByteArray payload;
        ok&=require(takeFramedPayload(buffered,nextEcho,&payload)&&
            decodeMeasurement(0x09,payload,&v)&&buffered.isEmpty()&&
            v.value("rpm").toInt()==200&&
            MemsStructuredSample::fieldReceiptSequence(v,"rpm")>oldRpmSeq,
            "new ordinary reply still updates normally");
        const auto fragment=frame(QByteArray::fromHex("6109012c")).left(3);
        buffered=fragment;
        ok&=require(!consumeBeforeRam(buffered,nextEcho,tracker,rom,&v)&&buffered==fragment,
            "preflight does not discard an incomplete frame or add a waiting deadline");
    }
    ok&=require(wakeHighMs(0)==25&&wakeHighMs(1)==75,"documented and archived fast wake timings");
    ok&=require(wakeDurationNs(25)==25000000&&wakeDurationNs(75)==75000000,"nanosecond wake conversion");
    // Deterministic clock: exact target, nonzero origin, already expired
    // deadline and cancellation both before and during the wait.
    for(int duration:{25,75}){
        qint64 simulated=123456789;
        const qint64 target=simulated+wakeDurationNs(duration);
        auto now=[&](){const auto current=simulated;simulated+=1000;return current;};
        ok&=require(waitWakeDeadline(target,now,[](){return false;})&&simulated==target+1000,
                    "wake waits until exact monotonic deadline");
        const auto previous=simulated;
        ok&=require(waitWakeDeadline(target,now,[](){return false;})&&simulated==previous+1000,
                    "expired wake deadline is not waited twice");
        const auto start=simulated;
        ok&=require(!waitWakeDeadline(start+wakeDurationNs(duration),now,[](){return true;})&&simulated==start,
                    "cancelled wake does not wait");
        const auto cut=start+10000;
        ok&=require(!waitWakeDeadline(start+wakeDurationNs(duration),now,[&](){return simulated>=cut;})&&simulated==cut,
                    "wake cancellation interrupts the interval");
    }
    for(bool cancelled:{false,true})for(bool usable:{false,true}){
        ok&=require(retryWake(ReplyStatus::Timeout,cancelled,usable)==(!cancelled&&usable),"retry only absent wake on usable transport");
        for(auto status:{ReplyStatus::Positive,ReplyStatus::Negative,ReplyStatus::StoppedPositive,ReplyStatus::StoppedNegative})
            ok&=require(!retryWake(status,cancelled,usable),"never retry wake after a verified reply");
    }
    // Lot 216: old bytes queued during a connection gap cannot satisfy
    // a request which has not yet been sent. Synthetic continuation.
    {
        QVariantMap values;Ram2JTracker tracker;
        const auto oldTx=frame(QByteArray::fromHex("10a0"));
        const auto nextTx=frame(QByteArray::fromHex("2701"));
        const auto oldSeed=frame(QByteArray::fromHex("6701315e"));
        const auto oldRpm=frame(QByteArray::fromHex("61090064"));
        const auto newSeed=frame(QByteArray::fromHex("670118ae"));
        for(int fragment=0;fragment<oldSeed.size();++fragment){
            QByteArray buffered=oldTx+frame(QByteArray::fromHex("50"))+
                oldSeed+oldRpm+oldSeed.left(fragment);
            ok&=require(prepareConnectionRequest(buffered,oldTx,tracker,&values)&&
                buffered.isEmpty()&&!values.contains("rpm")&&
                values.value("_unattributed_21").toMap().value("61/09").toString()==QStringLiteral("61090064"),
                "2J pre-key boundary retains old ordinary proof but never projects it");
            QByteArray decoded;
            buffered=nextTx+newSeed;
            ok&=require(takeFramedPayload(buffered,nextTx,&decoded)&&
                decoded==QByteArray::fromHex("670118ae")&&buffered.isEmpty(),
                "2J subsequent seed originates from the new response");
        }
        const QString rom=QStringLiteral("ADJMP002");
        const auto pending=tracker.begin(rom,&values);
        QByteArray buffered=oldSeed;
        ok&=require(!pending.isEmpty()&&tracker.waiting()&&
            !prepareConnectionRequest(buffered,oldTx,tracker,&values)&&
            buffered==oldSeed&&tracker.waiting(),
            "2J connection boundary cannot discard an outstanding RAM context");
    }
    // Lot 225: pending is not permission to start another request.
    {
        const int base=passiveReadTimeoutMs();
        for(quint8 service:{quint8(0x21),quint8(0x23)}){
            const auto pending=QByteArray::fromHex(service==0x21?"7f2178":"7f2378");
            QByteArray input=frame(pending),decoded;
            ok&=require(takeFramedPayload(input,{},&decoded)&&
                responsePendingForService(decoded,service)&&
                !responsePendingForService(decoded,service==0x21?0x23:0x21),
                "225 only a validated pending for current service extends its deadline");
            ok&=require(!responsePendingForService(QByteArray::fromHex("7f21"),service)&&
                !responsePendingForService(QByteArray::fromHex("7f2331"),service),
                "225 incomplete or terminal negative never extends deadline");
            ok&=require(passiveReceiveBudget(base,false,true)==450&&
                passiveReceiveBudget(base,true,true)==900&&
                passiveReceiveBudget(base,true,false)==450,
                "225 one absolute pending ceiling for passive reads only");
            for(int n=0;n<8;++n)
                ok&=require(passiveReceiveBudget(base,true,true)==900,
                    "225 repeated pending never pushes absolute deadline");
            ok&=require(!passivePendingExpired(true,true,false)&&
                !passivePendingExpired(true,false,true)&&
                !passivePendingExpired(false,true,true)&&
                passivePendingExpired(true,true,true),
                "225 persistent pending at passive deadline requires stop");
        }
    }
    // Lot 224: exactly one exchange, including the receive extension,
    // before a cancellable quiet interval. No resend during the grace.
    {
        using R=ReplyStatus;
        ok&=require(passiveReadGapMs()==50&&passiveReadTimeoutMs()==450,
            "224 passive pacing independent of active command deadlines");
        for(const auto status:{R::Positive,R::Negative,R::Timeout,R::StoppedPositive,R::StoppedNegative}){
            QStringList calls;
            bool durations=true;
            const auto result=runPassiveRead(
                [&](int ms){durations=durations&&ms==450;calls<<"exchange";return status;},
                [&](int ms){durations=durations&&ms==50;calls<<"pause";return true;},
                [](){return false;});
            QStringList expected{QStringLiteral("exchange")};
            if(status!=R::StoppedPositive&&status!=R::StoppedNegative)expected<<"pause";
            ok&=require(result==status&&calls==expected&&durations,
                "224 one exchange retains same receive context, pause follows completion");
        }
        int writes=0,pauses=0;
        ok&=require(runPassiveRead(
            [&](int){++writes;return R::Positive;},
            [&](int){++pauses;return true;},[](){return true;})==R::Timeout&&
            writes==0&&pauses==0,"224 cancellation before write prevents traffic");
        bool cancelled=false;
        ok&=require(runPassiveRead(
            [&](int){++writes;return R::Positive;},
            [&](int){++pauses;cancelled=true;return false;},[&](){return cancelled;})==R::StoppedPositive&&
            writes==1&&pauses==1,"224 cancelled quiet interval retains terminal evidence and stops cycle");
    }
    // Lot 215: observed ACR4 connection pacing, deterministic clock.
    {
        ok&=require(connectionGapMs(true)==100&&connectionGapMs(false)==50,
            "2J connection gaps match observed ACR4 pacing");
        for(bool afterWake:{false,true}){
            const int minimum=connectionGapMs(afterWake);
            qint64 elapsed=0;
            int calls=0;
            bool bounded=true;
            ok&=require(waitConnectionGap(minimum,[&](){return elapsed;},
                [&](int ms){bounded=bounded&&ms>0&&ms<=10;elapsed+=ms;++calls;},
                [](){return false;})&&elapsed==minimum&&bounded&&calls==minimum/10,
                "2J connection gap monotonic bounded waits");
            elapsed=minimum;calls=0;
            ok&=require(waitConnectionGap(minimum,[&](){return elapsed;},
                [&](int){++calls;},[](){return false;})&&calls==0,
                "2J elapsed connection gap needs no additional pause");
            elapsed=0;calls=0;
            ok&=require(!waitConnectionGap(minimum,[&](){return elapsed;},
                [&](int ms){elapsed+=ms;++calls;},[](){return true;})&&calls==0,
                "2J cancelled connection never waits or permits next request");
            ok&=require(!waitConnectionGap(minimum,[&](){return elapsed;},
                [&](int ms){elapsed+=ms;++calls;},[&](){return elapsed>=20;})&&elapsed==20,
                "2J cancelled during connection gap prevents next request");
        }
    }
    // Lot 214: no new wake after an unproved receive boundary.
    // The production helper preserves the read-before-purge order.
    {
        for(bool initialStop:{false,true})for(bool purgeOk:{false,true}){
            QStringList calls;
            const bool ready=prepareWakeInput([&](){calls<<QStringLiteral("read");},
                [&](){calls<<QStringLiteral("purge");return purgeOk;},
                [&](){return initialStop;});
            const QStringList expected=initialStop?QStringList{}:
                QStringList{QStringLiteral("read"),QStringLiteral("purge")};
            ok&=require(ready==(!initialStop&&purgeOk)&&calls==expected,
                "2J wake input boundary reads before purge and requires purge success");
        }
        bool stopped=false,purged=false;
        ok&=require(!prepareWakeInput([&](){stopped=true;},
            [&](){purged=true;return true;},[&](){return stopped;})&&!purged,
            "2J cancellation after residual read prevents wake purge");
        stopped=false;
        ok&=require(!prepareWakeInput([](){},[&](){stopped=true;return true;},
            [&](){return stopped;}),"2J cancellation during purge prevents wake");
    }
    // Lot 213: exact corrupted RAM RX from SESSION 355 (lot 207).
    // The following RPM response is a synthetic continuation, not a
    // claim that it followed this capture on the vehicle.
    {
        const auto request=QByteArray::fromHex("052300056c15ae");
        const auto damaged=QByteArray::fromHex("1663081008004c200400001000001040001101000022c03d");
        const auto ordinary=frame(QByteArray::fromHex("610904f4"));
        unsigned sum=0;
        for(int i=0;i<damaged.size()-1;++i)sum+=Mems2JProtocol::byte(damaged,i);
        ok&=require(damaged.size()==24&&(sum&255u)==0x5d&&
            Mems2JProtocol::byte(damaged,damaged.size()-1)==0x3d&&
            !unpack(damaged,nullptr),"355 exact damaged RAM checksum 5D versus 3D");
        const auto captured=request+damaged;
        for(int split=0;split<=captured.size();++split){
            QByteArray buffer=captured.left(split),payload;
            ok&=require(!takeFramedPayload(buffer,request,&payload),
                "355 corrupt RAM never accepted at any RX split");
            buffer+=captured.mid(split)+ordinary;
            ok&=require(takeFramedPayload(buffer,request,&payload)&&
                payload==QByteArray::fromHex("610904f4")&&buffer.isEmpty(),
                "355 damaged RAM does not hide trailing valid ordinary frame");
        }
    }
    // Lot 213: full-page plan, independently of any firmware identity.
    // Lot 226 changes the scheduled policy to seven grouped-first reads.
    // With complete grouped replies, extra fallbacks are unnecessary;
    // discovery is preserved when there is no response.
    {
        int primary=0,extra=0;
        QSet<quint8> covered;
        for(int round=0;round<23;++round){
            const auto plan=pollPlan(primary,extra);
            PollCoverage linked,refused,silent;
            linked.observe(true,false);refused.observe(false,true);
            QVariantMap complete;
            decodeMeasurement(0x06,QByteArray::fromHex("61061557156201ce02300397"),&complete);
            decodeMeasurement(0x00,QByteArray::fromHex("61000db10db10dc808b80c070c070251108800fc08b8"),&complete);
            QList<quint8> normal,negative,noLink;
            QSet<quint8> seen;
            for(int i=0;i<plan.size();++i){
                const auto id=plan.at(i);
                ok&=require(!seen.contains(id),"355 full-page plan has no duplicate request");
                seen.insert(id);
                if(ordinaryPollRequired(linked,i,scheduledPollCount(),false,id,complete,0,true))normal<<id;
                if(ordinaryPollRequired(refused,i,scheduledPollCount(),false,id,complete,0,true))negative<<id;
                if(ordinaryPollRequired(silent,i,scheduledPollCount(),false,id,{},0))noLink<<id;
            }
            ok&=require(normal.size()==7&&normal==plan.mid(0,7)&&negative==normal&&noLink==plan,
                "355 full-page scheduled reads and silent discovery preserved");
            for(auto id:normal)covered.insert(id);
            if(round==22)ok&=require(covered==seen,"355 full-page rotation covers all established IDs");
        }
    }
    // SESSION 355, lot 207: corrupt seed response, then valid seed on a
    // separate connection. The corrupted reply must never supply a key.
    {
        const auto request=QByteArray::fromHex("0227012a");
        QByteArray rx=request+QByteArray::fromHex("046701315ef9");
        QByteArray decoded;
        ok&=require(!unpack(QByteArray::fromHex("046701315ef9"),nullptr)&&
            !takeFramedPayload(rx,request,&decoded),
            "SESSION 355 corrupt seed rejected");
        rx=request+QByteArray::fromHex("04670118ae32");
        ok&=require(takeFramedPayload(rx,request,&decoded)&&
            decoded==QByteArray::fromHex("670118ae"),
            "SESSION 355 valid seed accepted on fresh handshake");
    }
    for(unsigned attempt:{0u,1u,2u})
        for(bool deadline:{false,true})for(bool cancelled:{false,true})
            ok&=require(retryConnectionBeforeKey(attempt,deadline,cancelled)==
                (attempt==0&&deadline&&!cancelled),
                "pre-key retry bounded and requires completed receive deadline");
    // Lot 106: buffered data never needs another blocking wait.
    ok&=require(receiveWaitMs(1,400)==0&&receiveWaitMs(35,60)==0&&
        receiveWaitMs(0,400)==60&&receiveWaitMs(0,17)==17&&
        receiveWaitMs(0,0)==0&&receiveWaitMs(10,-1)==0,
        "buffered serial bytes and remaining wait budget");
    // Lot 107: a partial write notification is not a drained frame.
    {
        qint64 pending=7,elapsed=0;
        QList<int> waits;
        const auto queue=[&](){return pending;};
        const auto clock=[&](){return elapsed;};
        const auto noStop=[](){return false;};
        ok&=require(drainQueuedWrite(400,queue,[&](int ms){
            waits.append(ms);pending-=qMin(qint64(3),pending);elapsed+=10;return true;
        },clock,noStop)&&pending==0&&waits==(QList<int>{400,390,380}),
            "partial write notifications drain whole queue under one deadline");
        waits.clear();
        ok&=require(drainQueuedWrite(400,queue,[&](int ms){waits.append(ms);return false;},
            clock,noStop)&&waits.isEmpty(),"empty output queue needs no redundant wait");
        pending=2;elapsed=0;
        ok&=require(!drainQueuedWrite(400,queue,[&](int){elapsed=400;--pending;return true;},clock,noStop)&&pending==1,
            "write progress does not restart deadline");
        pending=2;elapsed=0;
        ok&=require(!drainQueuedWrite(400,queue,[](int){return false;},clock,noStop)&&pending==2,
            "write error or timeout does not imply full transmission");
        ok&=require(!drainQueuedWrite(400,queue,[](int){return true;},clock,[](){return true;}),
            "cancellation prevents further blocking writes");
    }
    // Lot 164: an explicit background pause neither sends nor advances a RAM
    // request. A previous lost reply remains reserved, including across
    // a later request to resume full acquisition.
    {
        const auto rom=QStringLiteral("ADJMP002");
        const auto plan=documentedRam2JReads(rom);
        Ram2JTracker tracker;QVariantMap v;
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&v);
        tracker.synchronize(rom,&v);
        ok&=require(!plan.isEmpty()&&tracker.beginBackground(rom,&v,false).isEmpty()&&
            !tracker.waiting()&&tracker.nextPosition()==0,"paused acquisition sends no background RAM");
        const auto first=tracker.beginBackground(rom,&v,true);
        const auto cursor=tracker.nextPosition();
        ok&=require(first==ram2JReadPayload(plan.first())&&tracker.waiting(),
            "recording or other page restores normal RAM request");
        ok&=require(tracker.beginBackground(rom,&v,false).isEmpty()&&tracker.waiting()&&
            tracker.nextPosition()==cursor&&tracker.beginBackground(rom,&v,true).isEmpty(),
            "pause/resume preserves sole pending address");
        QByteArray payload(1+plan.first().count,char(0));payload[0]=char(0x63);
        ok&=require(tracker.accept(payload,rom,&v)&&!tracker.waiting(),
            "late RAM result still belongs to original address");
        const auto addresses=v.value("_ram_field_addresses").toMap();
        const auto previousTimes=v.value("_received_at");
        tracker.finishBackgroundCycle(&v,false);
        ok&=require(!addresses.isEmpty()&&v.value("_received_at")==previousTimes&&
            v.value("_ram_field_addresses").toMap()==addresses&&
            MemsStructuredSample::fieldAvailableForDisplay(v,"rpm",QDateTime::currentMSecsSinceEpoch()),
            "overview pause keeps history and ordinary measurement");
        for(auto it=addresses.cbegin();it!=addresses.cend();++it)
            ok&=require(!MemsStructuredSample::fieldLastAttemptAccepted(v,it.key()),
                "unpolled RAM field is historical rather than current");
        ok&=require(tracker.beginBackground(rom,&v,true)==ram2JReadPayload(plan.at(cursor)),
            "full demand resumes original rotation without dropping a window");
        tracker.accept(QByteArray::fromHex("7f2331"),rom,&v);
        ok&=require(tracker.beginBackground(QStringLiteral("UNKNOWN1"),&v,true).isEmpty()&&
            v.value("rpm").toDouble()==100,"unknown ROM keeps ordinary data");
    }
    // All cached plans reproduce the original request order over two
    // rotations. Switching ROMs or resetting must not reuse old addresses.
    {
        Ram2JTracker cached;
        QVariantMap v;
        for(const auto &rom:ramNames){
            const auto plan=documentedRam2JReads(rom);
            for(int j=0;j<2*plan.size();++j){
                const auto request=cached.begin(rom,&v);
                ok&=require(request==ram2JReadPayload(plan.at(j%plan.size())),
                    "cached RAM plan preserves complete request order");
                ok&=require(cached.accept(QByteArray::fromHex("7f2331"),rom,&v),
                    "terminal reply advances cached plan");
            }
        }
        ok&=require(cached.begin(QStringLiteral("UNKNOWN1"),&v).isEmpty(),
            "unknown identity does not reuse cached addresses");
        decodeMeasurement(0x09,QByteArray::fromHex("61090064"),&v);
        ok&=require(v.value("rpm").toDouble()==100,"unknown identity leaves ordinary polling usable");
        cached.reset();
        const auto first=cached.begin(ramNames.first(),&v);
        ok&=require(first==ram2JReadPayload(documentedRam2JReads(ramNames.first()).first()),
            "reset restores first documented request");
        ok&=require(cached.accept(QByteArray::fromHex("7f2331"),ramNames.first(),&v),
            "reset plan receives terminal response");
    }
    // A verified, buffered response is usable at the end of the read
    // window. Only cancellation or a real transport failure interrupts it.
    for(bool positive:{false,true}){
        ok&=require(validatedReplyStatus(positive,false,false)==
            (positive?ReplyStatus::Positive:ReplyStatus::Negative),"validated reply remains usable");
        for(bool cancelled:{false,true})for(bool failed:{false,true}){
            if(!cancelled&&!failed)continue;
            ok&=require(validatedReplyStatus(positive,cancelled,failed)==
                (positive?ReplyStatus::StoppedPositive:ReplyStatus::StoppedNegative),
                "validated terminal reply retained without continuing failed session");
        }
    }
    ok &= require(frame(QByteArray::fromHex("2109"))==QByteArray::fromHex("0221092c"),"RPM request");
    ok &= require(frame(QByteArray::fromHex("2119"))==QByteArray::fromHex("0221193c"),"fault request");
    ok &= require(frame(QByteArray::fromHex("2101"))==QByteArray::fromHex("02210124"),"coolant request");
    QByteArray reply;
    ok &= require(unpack(QByteArray::fromHex("0461090bb831"),&reply) &&
                  reply==QByteArray::fromHex("61090bb8"),"length/checksum");
    ok &= require(!unpack(QByteArray::fromHex("0461090bb830"),&reply),"checksum rejection");
    ok &= require(!unpack(QByteArray::fromHex("0461090b"),&reply),"truncated frame");
    ok &= require(unpack(QByteArray::fromHex("037f2131d4"),&reply) &&
                  reply==QByteArray::fromHex("7f2131"),"negative response");
    for(int n=1;n<=255;++n){
        const QByteArray source(n,char(0x61));
        const auto packet=frame(source);
        ok &= require(packet.size()==n+2&&unpack(packet,&reply)&&reply==source,"all valid unsigned payload lengths");
    }
    ok &= require(frame(QByteArray(256,char(0))).isEmpty(),"length overflow rejected");
    // Every valid positive payload is retained byte-for-byte, even if a
    // partial or undocumented block produces no numeric measurement.
    for(int n=2;n<=255;++n){
        QVariantMap captured;
        QByteArray payload(n,char(0xA5));payload[0]=char(0x61);payload[1]=char(0x0A);
        const bool decoded=decodeMeasurement(0x0A,payload,&captured);
        ok&=require(decoded==(n>=4),"numeric qualification unchanged");
        ok&=require(captured.value("_measurement_packets").toMap().value("0A").toByteArray()==payload&&
            captured.value("_measurement_packets_at").toMap().value("0A").toLongLong()>0,
            "entire payload retained independently of decoded length");
        const auto previous=captured.value("_measurement_packets");
        ok&=require(!decodeMeasurement(0x09,payload,&captured)&&
            captured.value("_measurement_packets")==previous,"mismatched reply cannot replace evidence");
        ok&=require(!decodeMeasurement(0x0A,payload+QByteArray(256,char(0)),&captured)&&
            captured.value("_measurement_packets")==previous,"oversize payload cannot replace evidence");
        const auto logged=QJsonDocument::fromJson(MemsStructuredSample::receivedEvidenceJson(captured)).toVariant().toMap();
        ok&=require(QByteArray::fromHex(logged.value("_measurement_packets").toMap().value("0A").toByteArray())==payload&&
            logged.value("_measurement_packets_at").toMap().value("0A").toLongLong()==
                captured.value("_measurement_packets_at").toMap().value("0A").toLongLong()&&
            MemsStructuredSample::latestPacketReceived(captured)>0,"lossless logged packet and receipt");
        ok&=require(MemsStructuredSample::latestEvidenceReceived(captured)>=
            MemsStructuredSample::latestPacketReceived(captured),"raw-only receipt participates in session freshness");
        if(n<4)ok&=require(!captured.contains("lambda_feedback_percent")&&
            !captured.value("_received_at").toMap().contains("lambda_feedback_percent"),
            "packet receipt never fabricates a numeric receipt");
    }
    QVariantMap unlisted;
    unlisted.insert(QStringLiteral("additional_received_value"),0);
    unlisted.insert(QStringLiteral("_received_at"),QVariantMap{{QStringLiteral("additional_received_value"),qint64(1234)}});
    const auto stored=QJsonDocument::fromJson(MemsStructuredSample::receivedEvidenceJson(unlisted)).toVariant().toMap();
    ok&=require(stored.contains("additional_received_value")&&stored.value("additional_received_value").toInt()==0&&
        stored.value("_received_at").toMap().value("additional_received_value").toLongLong()==1234,
        "unlisted received zero preserved with receipt");
    ok&=require(MemsStructuredSample::logStem2J(QStringLiteral("2026-12-04_08.00"),true,QStringLiteral("20261205_190000_123"))==
        QStringLiteral("Mesures_MEMS2J_20261205_190000_123")&&
        MemsStructuredSample::logStem2J(QStringLiteral("Essai route"),false,QStringLiteral("20261205_190000_123"))==
        QStringLiteral("Essai route_MEMS2J_20261205_190000_123"),"2J generated filename uses one actual segment date; custom name retained");
    // A compact schema-1 record remains independently replayable. Only a
    // fully identical numbered cycle at the same recorded time is redundant.
    {
        const QString rpm=QStringLiteral("rpm"),missing=QStringLiteral("missing");
        const QStringList keys{rpm,missing};
        const QString stamp=QStringLiteral("2026-12-05T19:00:00.123+01:00");
        QVariantMap sample{{rpm,0},
            {QStringLiteral("_receipt_sequence"),qulonglong(9)},
            {QStringLiteral("_cycle_received_at"),qint64(1234)},
            {QStringLiteral("_received_at"),QVariantMap{{rpm,qint64(1200)}}},
            {QStringLiteral("_measurement_packets"),QVariantMap{{QStringLiteral("09"),QByteArray::fromHex("61090000")}}},
            {QStringLiteral("_measurement_available"),QVariantMap{{rpm,true}}},
            {QStringLiteral("_faults_current"),true}};
        using namespace MemsStructuredSample;
        const QString first=journalRecord2J(sample,keys,stamp);
        const QString expected=QStringLiteral("# RECEIVED_JSON=")+QString::fromUtf8(receivedEvidenceJson(sample))+
            QStringLiteral("\n")+stamp+QStringLiteral(",0,,1200,,1,0\n");
        ok&=require(first==expected&&duplicateJournalCycle2J(sample,1234,first,first)&&
            !duplicateJournalCycle2J(sample,1234,first,QString())&&
            !duplicateJournalCycle2J(sample,1235,first,first),
            "2J exact old-format record, duplicate only with recorded cycle time and same segment");
        auto different=sample;different.insert(QStringLiteral("_receipt_sequence"),qulonglong(10));
        ok&=require(!duplicateJournalCycle2J(different,1234,journalRecord2J(different,keys,stamp),first),
            "2J identical physical values at same time with new receipt are retained");
        different=sample;different.insert(QStringLiteral("_measurement_available"),QVariantMap{{rpm,false}});
        ok&=require(!duplicateJournalCycle2J(different,1234,journalRecord2J(different,keys,stamp),first),
            "2J changed read status is retained");
        different=sample;different.insert(QStringLiteral("_measurement_packets"),QVariantMap{{QStringLiteral("09"),QByteArray::fromHex("61090001")}});
        ok&=require(!duplicateJournalCycle2J(different,1234,journalRecord2J(different,keys,stamp),first),
            "2J changed raw packet is retained");
        different=sample;different.remove(QStringLiteral("_receipt_sequence"));
        const QString unnumbered=journalRecord2J(different,keys,stamp);
        ok&=require(!duplicateJournalCycle2J(different,1234,unnumbered,unnumbered),
            "2J unnumbered evidence is never deduplicated");
        for(const auto &flag:{QStringLiteral("_terminal_receipt"),QStringLiteral("_clear_acknowledged")}){
            different=sample;different.insert(flag,true);
            const QString event=journalRecord2J(different,keys,stamp);
            ok&=require(!duplicateJournalCycle2J(different,1234,event,event),"2J terminal and clear events are retained");
        }
    }
    // A legacy Qt reader on a different locale must still recover all
    // Unicode JSON evidence from a new 2J segment, without a schema change.
    {
        using namespace MemsStructuredSample;
        const QString label=QString::fromUtf8("temp\xC3\xA9rature \xCE\xA9");
        const QString key=QStringLiteral("unknown_note");
        QVariantMap sample{{key,label},{QStringLiteral("rpm"),0}};
        QByteArray bytes;
        {
            QTextStream writer(&bytes,QIODevice::WriteOnly);
            writer.setCodec("ISO-8859-1");
            configureJournalStream2J(writer);
            writer<<"# STRUCTURED_SCHEMA=1\n# FAMILY=MEMS2J\n#time,rpm,rpm_received_at,_faults_current,_faults_complete\n";
            writer<<journalRecord2J(sample,QStringList{QStringLiteral("rpm")},QStringLiteral("2026-12-05T19:00:00.123+01:00"));
            writer.flush();
            ok&=require(writer.status()==QTextStream::Ok,"2J UTF-8 record stream");
        }
        QTextStream reader(&bytes,QIODevice::ReadOnly);
        reader.setCodec("ISO-8859-1");
        reader.setAutoDetectUnicode(true);
        const QString schema=reader.readLine(),family=reader.readLine(),header=reader.readLine();
        const QString proof=reader.readLine(),row=reader.readLine();
        ok&=require(bytes.startsWith(QByteArray::fromHex("efbbbf"))&&
            schema==QStringLiteral("# STRUCTURED_SCHEMA=1")&&family==QStringLiteral("# FAMILY=MEMS2J")&&
            header==QStringLiteral("#time,rpm,rpm_received_at,_faults_current,_faults_complete")&&
            proof.startsWith(QStringLiteral("# RECEIVED_JSON="))&&
            readReceivedEvidenceJson(proof.mid(16).toUtf8()).value(key).toString()==label&&
            row==QStringLiteral("2026-12-05T19:00:00.123+01:00,0,,0,0"),
            "2J UTF-8 BOM auto-detection preserves legacy schema, Unicode proof and zero");
    }
    // Same-row fallback restores an existing column and its actual receipt,
    // including zero, without changing conflicting CSV data or adding columns.
    {
        const QStringList header{QStringLiteral("time"),QStringLiteral("additional_received_value"),
            QStringLiteral("additional_received_value_received_at")};
        const auto evidence=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(unlisted));
        const auto restored=MemsStructuredSample::restoreRecordedFields(header,{QStringLiteral("12:00:00"),QString(),QString()},evidence);
        ok&=require(restored.size()==3&&restored.at(1)==QStringLiteral("0")&&restored.at(2)==QStringLiteral("1234"),"restore actual recorded zero and timestamp");
        const auto conflict=MemsStructuredSample::restoreRecordedFields(header,{QStringLiteral("12:00:00"),QStringLiteral("9"),QString()},evidence);
        ok&=require(conflict.at(1)==QStringLiteral("9")&&conflict.at(2).isEmpty(),"conflicting original value preserved");
        using PlotProof=MemsStructuredSample::RecordedPlotEvidence2J;
        const QString key=QStringLiteral("additional_received_value");
        const auto proof=[&](const QString &value,qint64 at){
            return MemsStructuredSample::recordedPlotEvidence2J(evidence,key,value,at);
        };
        ok&=require(proof(QStringLiteral("0"),1234)==PlotProof::Matching&&
            proof(QStringLiteral("0,0"),1234)==PlotProof::Matching&&
            proof(QStringLiteral("9"),1234)==PlotProof::Conflict&&
            proof(QStringLiteral("0"),1235)==PlotProof::Conflict&&
            proof(QStringLiteral("0"),0)==PlotProof::Conflict&&
            MemsStructuredSample::recordedPlotEvidence2J({},key,QStringLiteral("0"),1234)==PlotProof::Absent,
            "2J plot distinguishes matching, contradictory and CSV-only evidence");
        ok&=require(MemsStructuredSample::readReceivedEvidenceJson(QByteArray("{invalid")).isEmpty(),"invalid evidence not replayed");
    }
    // Nominal lambda projection preserves the internal word, including
    // valid zero and negative/over-range evidence, with no second scaling.
    {
        const QString key=QStringLiteral("lambda_sensor_estimated_mv");
        for(int word:{0,499,1973,3745,4357,-1}){
            QVariantMap sample;
            QByteArray packet=QByteArray::fromHex("610a27100000");
            const quint16 raw=quint16(word);
            packet[4]=char(raw>>8);packet[5]=char(raw&255);
            decodeMeasurement(0x0a,packet,&sample);
            const auto time=MemsStructuredSample::receivedAt(sample,key);
            ok&=require(sample.contains(key)&&qAbs(sample.value(key).toDouble()-word/4.5)<1e-9&&
                sample.value("lambda_mv").toDouble()==word&&
                sample.value("_received").toMap().value(key).toUInt()==raw&&time>0&&
                MemsStructuredSample::fieldReceiptSequence(sample,key)==MemsStructuredSample::fieldReceiptSequence(sample,"lambda_voltage_v"),
                "lambda estimate preserves original internal measurement and receipt");
            const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(sample));
            ok&=require(MemsStructuredSample::withLegacyLambdaEstimate2J(replay)==replay,"no double conversion");
            auto old=replay;old.remove(key);
            const auto restored=MemsStructuredSample::withLegacyLambdaEstimate2J(old);
            ok&=require(restored.value(key)==sample.value(key)&&MemsStructuredSample::receivedAt(restored,key)==
                MemsStructuredSample::receivedAt(old,"lambda_voltage_v"),"old structured evidence yields separate estimate");
            beginMeasurementAttempt(&sample,0x0a);
            ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(sample,key,time),"failed read invalidates estimate");
        }
        QVariantMap missing;
        decodeMeasurement(0x0a,QByteArray::fromHex("610a2710"),&missing);
        ok&=require(!missing.contains(key)&&!MemsStructuredSample::withLegacyLambdaEstimate2J(missing).contains(key),
            "missing word never fabricates lambda estimate");
    }
    QVariantMap partial;
    ok &= require(decodeMeasurement(0x0A,QByteArray::fromHex("610a2710"),&partial)&&
        partial.value("lambda_feedback_percent").toDouble()==100&&!partial.contains("lambda_o2_raw"),"partial lambda block");
    ok &= require(!decodeMeasurement(0x0B,QByteArray::fromHex("610bfa"),&partial)&&
        !partial.contains("coil1_raw"),"incomplete coil word never interpreted");
    ok &= require(decodeMeasurement(0x0B,QByteArray::fromHex("610b00fac034"),&partial)&&
        partial.value("coil1_ms").toDouble()==0.5&&partial.value("coil2_raw").toUInt()==0xc034&&
        !partial.contains("coil2_ms"),"two coil words, negative duration retained raw");
    ok &= require(decodeMeasurement(0x0C,QByteArray::fromHex("610c07080000372c"),&partial)&&
        partial.value("injection_interval_deg").toDouble()==180&&
        qAbs(partial.value("injection_calculated1_ms").toDouble()-14.124)<1e-9&&
        partial.value("injector1_raw").toUInt()==0x372c&&!partial.contains("injector2_raw"),"partial injection block uses full word");
    {
        QVariantMap extended;
        ok&=require(decodeMeasurement(0x0c,QByteArray::fromHex("610c07080000000100000002000000030000000400000005000000060211"),&extended)&&
            qAbs(extended.value("injection_calculated6_ms").toDouble()-0.006)<1e-9&&
            qAbs(extended.value("injection_deadtime_ms").toDouble()-0.529)<1e-9,"extended calculated slots and terminal deadtime");
    }
    ok &= require(decodeMeasurement(0x3A,QByteArray::fromHex("613a0064"),&partial)&&
        partial.value("ignition_correction_deg").toDouble()==10&&!partial.contains("idle_target_correction_rpm"),"partial correction block");
    ok &= require(!decodeMeasurement(0x0A,QByteArray::fromHex("610a27"),&partial),"incomplete word never decoded");
    {
        QVariantMap layouts;
        ok&=require(decodeMeasurement(0x0b,QByteArray::fromHex("610bc034c0341c1b151307030e0b0f"),&layouts)&&
            qAbs(layouts.value("ignition_calculated1_deg").toDouble()-719.5)<1e-9&&
            qAbs(layouts.value("ignition_calculated4_deg").toDouble()-359.5)<1e-9&&
            !layouts.contains("coil1_ms"),"short captured layout: angles separated from negative charge words");
        ok&=require(decodeMeasurement(0x0b,QByteArray::fromHex("610b00fa00fa00fa000100020003000400050006ff"),&layouts)&&
            layouts.value("coil3_ms").toDouble()==0.5&&
            qAbs(layouts.value("ignition_calculated6_deg").toDouble()-0.6)<1e-9,"extended charge and angle layout");
        ok&=require(decodeMeasurement(0x0a,QByteArray::fromHex("610a271007b007bb2710000000000000"),&layouts)&&
            layouts.value("lambda_other_correction_percent").toDouble()==100,"variant dependent correction retains common unit");
        ok&=require(decodeMeasurement(0x20,QByteArray::fromHex("6120fedcba98"),&layouts)&&
            layouts.value("_received").toMap().value("features_raw").toUInt()==0xfedcba98u,"unsigned feature word preserved");
        ok&=require(decodeMeasurement(0x3a,QByteArray::fromHex("613aff9cfffffff0ff10"),&layouts)&&
            layouts.value("injection_adaptation2_us").toDouble()==-240&&
            layouts.value("idle_target_correction_rpm").toDouble()==-1,"extended signed corrections");
        for(quint8 id:{quint8(0x0e),quint8(0x14),quint8(0x17),quint8(0x18),quint8(0x24),quint8(0x32),quint8(0x33)}){
            QByteArray packet;packet.append(char(0x61));packet.append(char(id));packet.append(char(0xa5));
            decodeMeasurement(id,packet,&layouts);
            const QString key=QStringLiteral("%1").arg(id,2,16,QLatin1Char('0')).toUpper();
            ok&=require(layouts.value("_measurement_packets").toMap().value(key).toByteArray()==packet,
                "new read with unassigned semantics is preserved in full");
        }
    }
    QVariantMap v;
    ok &= require(decodeMeasurement(0x09,QByteArray::fromHex("61090bb8"),&v) &&
                  v.value("rpm").toDouble()==3000.0,"RPM 3000");
    ok &= require(decodeMeasurement(0x01,QByteArray::fromHex("61010b74"),&v) &&
                  qAbs(v.value("coolant_c").toDouble()-20.0)<1e-9,"coolant 20 C");
    ok &= require(decodeMeasurement(0x07,QByteArray::fromHex("61072710"),&v) &&
                  v.value("map_kpa").toDouble()==100.0,"MAP 100 kPa");
    ok &= require(decodeMeasurement(0x08,QByteArray::fromHex("61080e74"),&v) &&
                  v.value("throttle_deg").toDouble()==37.0,"TPS 37 degrees");
    ok &= require(decodeMeasurement(0x10,QByteArray::fromHex("611000003039"),&v) &&
                  v.value("battery_v").toDouble()==0 && qAbs(v.value("battery_acquired_v").toDouble()-12.345)<1e-9 &&
                  v.value("_received").toMap().value("battery_v").toUInt()==0,"battery first and second words independent");
    ok &= require(decodeMeasurement(0x21,QByteArray::fromHex("6121ffff"),&v) &&
                  v.value("rpm_error").toInt()==-1,"signed FFFF");
    ok &= require(decodeMeasurement(0x21,QByteArray::fromHex("61218000"),&v) &&
                  v.value("rpm_error").toInt()==-32768,"signed 8000");
    ok &= require(decodeMeasurement(0x10,QByteArray::fromHex("61103039"),&v)&&
                  qAbs(v.value("battery_v").toDouble()-12.345)<1e-9&&
                  !MemsStructuredSample::fieldAvailableForDisplay(v,"battery_acquired_v",QDateTime::currentMSecsSinceEpoch()),
                  "complete first battery word remains available without second");
    ok &= require(decodeMeasurement(0x00,QByteArray::fromHex("6100aabb"),&v) &&
                  v.value("DATA_00_RAW").toString()==QStringLiteral("61 00 AA BB"),
                  "preserve undecoded 21 00 bytes");
    ok &= require(decodeMeasurement(0x06,QByteArray::fromHex("61060102"),&v) &&
                  v.value("DATA_06_RAW").toString()==QStringLiteral("61 06 01 02"),
                  "preserve undecoded 21 06 bytes");
    ok &= require(frame(QByteArray::fromHex("10a0"))==QByteArray::fromHex("0210a0b2"),
                  "start diagnostic packet");
    ok &= require(frame(QByteArray::fromHex("2701"))==QByteArray::fromHex("0227012a"),
                  "seed request packet");
    ok &= require(generateKey(0x1234)==0x8247,"seed key 1234");
    ok &= require(generateKey(0xABCD)==0x85AF,"seed key ABCD");
    const QByteArray capturedFaults=QByteArray::fromHex("6119000042800000180000005a000000000000000000000000000000");
    ok&=require(capturedFaults.size()==28&&faultReadComplete(capturedFaults),"captured MKC104290 28 byte DTC layout");
    ok&=require(!faultReadComplete(capturedFaults.left(27))&&!faultReadComplete(QByteArray(28,char(0))),"short or wrong service not complete");
    ok&=require(decodeFaults(capturedFaults).size()==9,"actual positive DTC bits including ambient pressure low and active");
    // Each decoded bit remains independent even after component grouping.
    {
        using Role=FaultBitRole;using State=FaultBitState;
        const auto groups=faultComponents(capturedFaults);
        QSet<QString> all,asserted;
        int total=0;
        for(auto it=groups.cbegin();it!=groups.cend();++it)for(const auto &obs:it.value()){
            ++total;all.insert(faultBitIdentity(obs.bit));
            if(obs.state==State::Set)asserted.insert(faultBitIdentity(obs.bit));
        }
        ok&=require(total==faultBitLabels().size()&&all.size()==total&&asserted.size()==decodeFaults(capturedFaults).size(),
            "2J component grouping retains every offset/mask and all asserted bits");
        QByteArray partial(13,char(0));partial[0]=char(0x61);partial[1]=char(0x19);
        partial[4]=char(4);partial[8]=char(4);
        auto coolant=faultComponents(partial).value(analogFaultComponent(4,4));
        int historical=0,presentClear=0,unavailable=0;
        for(const auto &obs:coolant){
            if(obs.role==Role::Historical&&obs.state==State::Set)++historical;
            if(obs.role==Role::Present&&obs.state==State::Clear)++presentClear;
            if(obs.state==State::Unavailable)++unavailable;
        }
        ok&=require(coolant.size()==5&&historical==2&&presentClear==1&&unavailable==2,
            "2J stored low and high coolant bits do not become present; missing coherence bytes unavailable");
        ok&=require(faultComponentState(coolant)==State::Set,"2J known historical fault lights component despite missing bytes");
        partial[4]=char(0);partial[8]=char(0);
        ok&=require(faultComponentState(faultComponents(partial).value(analogFaultComponent(4,4)))==State::Unavailable,
            "2J component cannot be clear if required bytes are missing");
        QByteArray full(28,char(0));full[0]=char(0x61);full[1]=char(0x19);
        ok&=require(faultComponentState(faultComponents(full).value(analogFaultComponent(4,4)))==State::Clear&&
            faultComponentState(faultComponents(full).value(QStringLiteral("road_speed")))==State::Clear&&
            faultComponentState(faultComponents(full).value(QStringLiteral("fuel_feedback_variant")))==State::Unavailable,
            "2J optional byte does not invalidate common component; variant-only bit unavailable");
        partial[12]=char(4);
        coolant=faultComponents(partial).value(analogFaultComponent(4,4));
        int presentSet=0;
        for(const auto &obs:coolant)if(obs.role==Role::Present&&obs.state==State::Set)++presentSet;
        ok&=require(presentSet==1&&faultBitRole(15)==Role::Detected&&faultBitRole(23)==Role::Detected&&
            faultBitRole(27)==Role::Historical&&faultBitRole(28)==Role::VariantHistorical,
            "2J present, detected, historical and optional variant registers distinguished");
        QByteArray variant(29,char(0));variant[0]=char(0x61);variant[1]=char(0x19);
        variant[27]=char(1);variant[28]=char(1);
        ok&=require(decodeFaults(variant).size()==2&&decodeFaults(variant).first()==decodeFaults(variant).last()&&
            faultBitIds(variant)==QStringList{QStringLiteral("27_1"),QStringLiteral("28_1")}&&
            faultComponents(variant).value(QStringLiteral("road_speed")).size()==3,
            "2J equal legacy descriptions do not collapse two independent mask identities");
        variant[0]=char(0x63);
        ok&=require(faultBitIds(variant).isEmpty()&&decodeFaults(variant).isEmpty(),
            "2J wrong service never produces a fault");
    }
    // Alert baselines track received positions, never absent optional bytes.
    {
        QByteArray full(29,char(0));full[0]=char(0x61);full[1]=char(0x19);full[28]=char(1);
        QSet<QString> baseline;bool valid=false;
        ok&=require(!updateFaultAlertBaseline(full,true,&baseline,&valid)&&valid&&baseline.contains(QStringLiteral("28_1")),
            "2J first complete receipt establishes alert baseline");
        ok&=require(!updateFaultAlertBaseline(full.left(28),true,&baseline,&valid)&&baseline.contains(QStringLiteral("28_1")),
            "2J absent optional byte does not retire previous alert");
        ok&=require(!updateFaultAlertBaseline(full,true,&baseline,&valid),"2J optional byte reappears unchanged without false alert");
        full[28]=char(0);
        ok&=require(!updateFaultAlertBaseline(full,true,&baseline,&valid)&&!baseline.contains(QStringLiteral("28_1")),
            "2J actual clear retires the observed alert identity");
        full[28]=char(1);
        ok&=require(updateFaultAlertBaseline(full,true,&baseline,&valid),"2J newly asserted optional bit alerts again");
        full[4]=char(4);
        ok&=require(updateFaultAlertBaseline(full.left(5),false,&baseline,&valid)&&baseline.contains(QStringLiteral("28_1")),
            "2J partial positive bit alerts without retiring unreceived bits");
        full[4]=char(0);
        ok&=require(!updateFaultAlertBaseline(full.left(5),false,&baseline,&valid)&&!baseline.contains(QStringLiteral("4_4")),
            "2J partial received clear retires only its own bit");
        const auto before=baseline;
        ok&=require(!updateFaultAlertBaseline(QByteArray::fromHex("6319"),true,&baseline,&valid)&&baseline==before,
            "2J wrong service never alters alert history");
    }
    // CB readback verifies all five historical masks, not every current
    // bit. An unknown historical bit cannot be ignored as a missing label.
    {
        using Result=FaultClearReadback;
        QByteArray cleared(28,char(0));cleared[0]=char(0x61);cleared[1]=char(0x19);
        cleared[12]=char(4);cleared[15]=char(0x20);cleared[23]=char(1);cleared[26]=char(2);
        ok&=require(faultClearReadback(cleared)==Result::HistoriesCleared&&
            !decodeFaults(cleared).isEmpty(),"CB five histories clear while present/detected faults persist");
        for(int index:{2,3,4,5,6,7,8,9,18,19,20,21,24,25,27}){
            auto stillStored=cleared;stillStored[index]=char(0x80);
            ok&=require(faultClearReadback(stillStored)==Result::HistoriesRemain,"CB every historical byte checked even if unknown");
        }
        ok&=require(faultClearReadback(cleared.left(27))==Result::Unavailable&&
            faultClearReadback(QByteArray::fromHex("71cb"))==Result::Unavailable&&
            faultClearReadback(QByteArray::fromHex("7f2110"))==Result::Unavailable,"CB ACK, refusal and short readback do not prove clear");
        // Reproduce the observed LDR repair: its two histories disappear,
        // other histories and a detected check can still be asserted.
        QByteArray before(28,char(0));before[0]=char(0x61);before[1]=char(0x19);
        before[8]=char(0x04);before[25]=char(0x01);before[4]=char(0x02);
        QByteArray after=before;after[8]=char(0);after[25]=char(0);
        after[23]=char(0x01);after[12]=char(0x02);
        const auto compared=compareFaultsAfterClear(before,after);
        ok&=require(compared.clearedHistories.size()==2&&compared.remainingHistories.size()==1&&
            compared.presentAfter.size()==1&&compared.detectedAfter.size()==1&&
            compared.newlyObservedHistories.isEmpty(),"CB component-level repair check independent of other stored faults");
        const auto missing=compareFaultsAfterClear(before,QByteArray());
        ok&=require(missing.clearedHistories.isEmpty()&&missing.unavailableHistories.size()==3,
            "CB no missing reply can prove a history disappeared");
        const auto partial=compareFaultsAfterClear(before,after.left(9));
        ok&=require(partial.clearedHistories.size()==1&&partial.unavailableHistories.size()==1,
            "CB partial result only proves received bits");
        const auto noBefore=compareFaultsAfterClear(QByteArray(),after);
        ok&=require(noBefore.clearedHistories.isEmpty()&&noBefore.remainingHistories.size()==1&&
            noBefore.newlyObservedHistories.isEmpty(),"CB absent baseline never fabricates transitions");
        auto newHistory=after;newHistory[8]=char(0x08);
        const auto newly=compareFaultsAfterClear(before,newHistory);
        ok&=require(newly.newlyObservedHistories.size()==1&&newly.remainingHistories.size()==2,
            "CB new bit after clear is an observation, not proof of cause");
        QVariantMap sample;
        noteFaultReadSuccess(&sample,capturedFaults,true);
        const auto prior=sample;
        const qint64 now=QDateTime::currentMSecsSinceEpoch();
        archiveFaultReadBeforeClear(&sample);
        const auto ack=MemsStructuredSample::clearAcknowledgementEvidence(prior,QByteArray::fromHex("71cb"),now);
        ok&=require(!faultReportReceipt(ack,now).current&&!faultReportReceipt(sample,now).current&&
            faultReportReceipt(ack,now).faults==decodeFaults(capturedFaults),"CB ACK retains pre-clear report without current status");
        noteFaultReadSuccess(&sample,cleared,true);
        auto report=faultReportReceipt(sample,QDateTime::currentMSecsSinceEpoch());
        ok&=require(report.current&&report.complete&&!report.interpreted()&&report.faults==decodeFaults(cleared)&&
            report.unassigned==unassignedFaultBits(cleared),"CB report reflects new packet including unknown and persistent current bits");
        noteFaultReadFailure(&sample);
        report=faultReportReceipt(sample,QDateTime::currentMSecsSinceEpoch());
        ok&=require(!report.current&&!report.complete&&report.faults==decodeFaults(cleared),"CB failed later read retains dated evidence without current status");
        sample.insert(QStringLiteral("_faults_current"),true);
        sample.insert(QStringLiteral("_faults_complete"),true);
        sample.insert(QStringLiteral("faults_raw"),QStringLiteral("63 19 00"));
        report=faultReportReceipt(sample,QDateTime::currentMSecsSinceEpoch());
        ok&=require(!report.current&&!report.complete&&report.faults.isEmpty(),"2J report ignores a wrong-service packet despite inconsistent metadata");
    }
    // Recorded ADJMP002-compatible packet: keep the actual stored low/high
    // masks and current analog mask separate, even for an unknown ROM.
    const auto registers=faultRegisterEvidence(capturedFaults);
    ok&=require(registers.value("analog_low_log").toMap().value("mask").toUInt()==0x00004280u&&
        registers.value("analog_high_log").toMap().value("mask").toUInt()==0x00001800u&&
        registers.value("analog_current").toMap().value("mask").toUInt()==0x00005a00u,
        "distinct historical and current analog masks");
    const auto partialRegisters=faultRegisterEvidence(capturedFaults.left(5));
    ok&=require(partialRegisters.size()==1&&
        partialRegisters.value("analog_low_log").toMap().value("raw").toString()==QStringLiteral("000042")&&
        !partialRegisters.value("analog_low_log").toMap().contains("mask"),
        "partial register retains bytes without invented missing bits");
    // Lot 60: the two remaining descriptor blocks must be retained too.
    ok&=require(registers.size()==9&&
        registers.value("drive_detected").toMap().value("mask").toUInt()==0u&&
        registers.value("sensor_detected").toMap().value("mask").toUInt()==0u,
        "all nine DTC registers are structured even when zero");
    QByteArray deduced=capturedFaults;
    deduced[14]=char(0x12);deduced[15]=char(0x04);deduced[16]=char(0x56);deduced[17]=char(0x78);
    deduced[18]=char(0x01);deduced[19]=char(0x02);deduced[20]=char(0x03);deduced[21]=char(0x04);
    deduced[22]=char(0x9a);deduced[23]=char(0x08);
    deduced[24]=char(0x02);deduced[25]=char(0x01);
    const auto allBlocks=faultRegisterEvidence(deduced);
    ok&=require(allBlocks.value("drive_detected").toMap().value("mask").toUInt()==0x12045678u&&
        allBlocks.value("drive_log").toMap().value("mask").toUInt()==0x01020304u&&
        allBlocks.value("sensor_detected").toMap().value("mask").toUInt()==0x9a08u&&
        allBlocks.value("sensor_log").toMap().value("mask").toUInt()==0x0201u,
        "detected and logged drive and sensor blocks are independent big-endian evidence");
    const auto partialDrive=faultRegisterEvidence(deduced.left(16));
    const auto partialSensor=faultRegisterEvidence(deduced.left(23));
    ok&=require(partialDrive.value("drive_detected").toMap().value("raw").toString()==QStringLiteral("1204")&&
        !partialDrive.value("drive_detected").toMap().value("complete").toBool()&&
        !partialDrive.value("drive_detected").toMap().contains("mask")&&!partialDrive.contains("drive_log")&&
        partialSensor.value("sensor_detected").toMap().value("raw").toString()==QStringLiteral("9A")&&
        !partialSensor.value("sensor_detected").toMap().value("complete").toBool()&&
        !partialSensor.value("sensor_detected").toMap().contains("mask")&&!partialSensor.contains("sensor_log")&&
        !faultRegisterEvidence(deduced.left(14)).contains("drive_detected")&&
        !faultRegisterEvidence(deduced.left(22)).contains("sensor_detected"),
        "missing and partial descriptor blocks never fabricate zeros or masks");
    deduced[26]=char(1);deduced[27]=char(2);
    const auto deducedRegisters=faultRegisterEvidence(deduced);
    ok&=require(deducedRegisters.value("deduced_current").toMap().value("mask").toUInt()==1&&
        deducedRegisters.value("deduced_log").toMap().value("mask").toUInt()==2&&
        !faultRegisterEvidence(deduced.left(27)).contains("deduced_log"),
        "current and historical deduced flags independently received");
    QVariantMap registerEvidence;
    noteFaultReadSuccess(&registerEvidence,deduced,true);
    noteFaultReadFailure(&registerEvidence);
    ok&=require(registerEvidence.value("_faults_2j_registers").toMap()==deducedRegisters,
        "failed read retains original DTC register evidence");
    const auto registerAck=MemsStructuredSample::clearAcknowledgementEvidence(registerEvidence,QByteArray::fromHex("540000"),QDateTime::currentMSecsSinceEpoch());
    ok&=require(registerAck.value("_faults_2j_registers").toMap()==deducedRegisters&&
        !registerAck.value("_faults_current").toBool(),"clear event retains original register evidence");
    archiveFaultReadBeforeClear(&registerEvidence);
    ok&=require(!registerEvidence.contains("_faults_2j_registers")&&
        registerEvidence.value("_previous_fault_read").toMap().value("registers_2j").toMap()==deducedRegisters,
        "archived registers cannot be presented as a fresh DTC read");
    noteFaultReadSuccess(&registerEvidence,deduced.left(5),false);
    ok&=require(registerEvidence.value("_faults_2j_registers").toMap().size()==1,
        "new partial reply does not reuse older register bytes");
    const auto unassigned=unassignedFaultBits(capturedFaults);
    ok&=require(unassigned.isEmpty()&&
        decodeFaults(capturedFaults).contains(QStringLiteral("Pression atmosphérique : tension basse"))&&
        decodeFaults(capturedFaults).contains(QStringLiteral("Pression atmosphérique : présent"))&&
        !decodeFaults(capturedFaults).contains(QStringLiteral("Pression atmosphérique : tension haute")),
        "captured ambient pressure low and current flags independently decoded");
    QVariantMap identity;
    decodeMeasurement(0x0e,QByteArray::fromHex("610e616164646a6a6d6d7070303030303232"),&identity);
    ok&=require(MemsStructuredSample::firmwareName2J(identity)==QStringLiteral("ADJMP002"),"actual doubled ROM identity");
    decodeMeasurement(0x32,QByteArray::fromHex("613261646a6d703030326164686d653030323431313720202020"),&identity);
    decodeMeasurement(0x33,QByteArray::fromHex("61335450554d3031303161646a6d70303032"),&identity);
    ok&=require(MemsStructuredSample::firmwareName2J(identity)==QStringLiteral("ADJMP002"),"three independent identification replies agree");
    // Lot 97: documentary references only, no automatic DTC inference.
    {
        const auto now=QDateTime::currentMSecsSinceEpoch();
        ok&=require(MemsStructuredSample::miniMpiReference2J(identity,now)==QStringLiteral("ADHME002"),
            "captured ROM/calibration pair selects reference");
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(identity));
        ok&=require(MemsStructuredSample::miniMpiReference2J(replay,now)==QStringLiteral("ADHME002"),
            "reference recoverable from recorded receipt");
        QVariantMap other;
        QByteArray p=QByteArray::fromHex("6132");p.append("adjmp003adhme005");
        decodeMeasurement(0x32,p,&other);
        ok&=require(MemsStructuredSample::miniMpiReference2J(other,QDateTime::currentMSecsSinceEpoch())==QStringLiteral("ADHME005"),
            "second documented reference");
        p=QByteArray::fromHex("6132");p.append("adjmp003adhme002");
        decodeMeasurement(0x32,p,&other);
        ok&=require(MemsStructuredSample::miniMpiReference2J(other,QDateTime::currentMSecsSinceEpoch()).isEmpty(),
            "mismatched pair not a reference");
        p=QByteArray::fromHex("6132");p.append("adjmp002unknown1");
        decodeMeasurement(0x32,p,&other);
        ok&=require(MemsStructuredSample::miniMpiReference2J(other,QDateTime::currentMSecsSinceEpoch()).isEmpty()&&
            MemsStructuredSample::ramIdentity2J(other)==QStringLiteral("ADJMP002"),
            "unknown calibration does not disable absolute map or ordinary reads");
        auto invalid=identity;
        beginMeasurementAttempt(&invalid,0x32);
        ok&=require(MemsStructuredSample::miniMpiReference2J(invalid,now).isEmpty(),
            "failed identity acquisition not a new reference");
        invalid=identity;
        retainReadRefusal(&invalid,QByteArray::fromHex("2132"),QByteArray::fromHex("7f2131"));
        ok&=require(MemsStructuredSample::miniMpiReference2J(invalid,QDateTime::currentMSecsSinceEpoch()).isEmpty(),
            "negative reply does not supply reference");
        invalid=identity;
        decodeMeasurement(0x33,QByteArray("a3TPUM0101OTHER001",18),&invalid);
        ok&=require(MemsStructuredSample::miniMpiReference2J(invalid,QDateTime::currentMSecsSinceEpoch()).isEmpty(),
            "contradictory ROM evidence not used");
        invalid=identity;
        invalid.insert("_terminal_receipt",true);
        ok&=require(MemsStructuredSample::miniMpiReference2J(invalid,now).isEmpty(),"terminal receipt not reference");
        const auto analog=MemsStructuredSample::miniMpiAnalogReference2J();
        const int lows[]={10,31,46,0,0,0,0,239,882,10,31,31,26,742,31,0,0};
        const int highs[]={940,1001,891,1023,1023,1023,1023,837,1013,940,1001,1001,1001,1013,1001,1023,1023};
        const int backups[]={843,586,290,1,368,368,1,558,980,843,252,252,252,928,593,1,1};
        int restricted=0;
        ok&=require(analog.size()==32,"all 32 reference analog slots");
        for(int k=0;k<analog.size();++k){
            const auto &r=analog.at(k);
            if(r.low!=0||r.high!=1023)++restricted;
            ok&=require(r.low==(k<17?lows[k]:0)&&r.high==(k<17?highs[k]:1023)&&r.backup==(k<17?backups[k]:1),
                "exact reference threshold and backup");
        }
        ok&=require(restricted==11,"eleven restrictive ranges");
        const auto functional=MemsStructuredSample::miniMpiFunctionalReference2J();
        const int expected[]={12000,8000,120,60,1500,2000,60,100,8001,2,20,250,500,4};
        ok&=require(functional.size()==14,"all functional reference parameters");
        for(int k=0;k<functional.size()&&k<14;++k)
            ok&=require(functional.at(k).raw==expected[k],"exact functional reference");
        ok&=require(!identity.contains("faults_raw")&&!MemsStructuredSample::currentFaultRead(identity,now),
            "reference creates no faults or measurement evidence");
    }
    QVariantMap unknownIdentity;
    decodeMeasurement(0x32,QByteArray("a2NEW!0001",10),&unknownIdentity);
    ok&=require(MemsStructuredSample::firmwareName2J(unknownIdentity)==QStringLiteral("NEW!0001"),"no firmware catalogue or identifier character whitelist");
    decodeMeasurement(0x33,QByteArray("a3TPUM0101OTHER001",18),&unknownIdentity);
    ok&=require(MemsStructuredSample::firmwareName2J(unknownIdentity).isEmpty(),"contradictory identities not guessed");
    decodeMeasurement(0x0f,QByteArray::fromHex("610f22"),&identity);
    ok&=require(identity.value("throttle_closed").toBool(),"actual closed throttle flag is active low");
    decodeMeasurement(0x0f,QByteArray::fromHex("610f23"),&identity);
    ok&=require(!identity.value("throttle_closed").toBool(),"open throttle flag is high");
    decodeMeasurement(0x0b,QByteArray::fromHex("610bc034c0341c1b151307030e0b0f"),&identity);
    ok&=require(MemsStructuredSample::coilWordWithoutDuration(identity,"coil1_ms",QDateTime::currentMSecsSinceEpoch())==QStringLiteral("49204"),"negative coil word remains visible");
    const auto displayRows=MemsStructuredSample::received2JDisplayRows(identity,QDateTime::currentMSecsSinceEpoch());
    ok&=require(displayRows.size()>MemsStructuredSample::received2JRows(identity,QDateTime::currentMSecsSinceEpoch()).size(),"decoded rows supplement every original byte");
    QVariantMap pulses;
    double pulse=0;
    ok&=require(!MemsStructuredSample::calculatedInjection2J(pulses,1,QDateTime::currentMSecsSinceEpoch(),&pulse),"no pulse without real reception");
    decodeMeasurement(0x0c,QByteArray::fromHex("610c07080000372c0000000000000001000000020211"),&pulses);
    ok&=require(MemsStructuredSample::calculatedInjection2J(pulses,1,QDateTime::currentMSecsSinceEpoch(),&pulse)&&qAbs(pulse-14.124)<1e-9,"calculated pulse slot 1");
    ok&=require(MemsStructuredSample::calculatedInjection2J(pulses,2,QDateTime::currentMSecsSinceEpoch(),&pulse)&&pulse==0,"actual zero slot preserved");
    ok&=require(!MemsStructuredSample::calculatedInjection2J(pulses,5,QDateTime::currentMSecsSinceEpoch(),&pulse),"absent slot not invented");
    double numeric=0;
    const auto now2J=QDateTime::currentMSecsSinceEpoch();
    ok&=require(MemsStructuredSample::numeric2J(pulses,QStringLiteral("injection_calculated2_ms"),now2J,&numeric)&&numeric==0&&
        !MemsStructuredSample::numeric2J(pulses,QStringLiteral("injection_transient_percent"),now2J,&numeric),
        "2J common page numeric helper separates zero and absent measurements");
    ok&=require(MemsStructuredSample::injectionField2J(QStringLiteral("injection_transient_percent"))&&
        MemsStructuredSample::injectionField2J(QStringLiteral("ignition_advance_deg"))&&
        !MemsStructuredSample::injectionField2J(QStringLiteral("faults_raw")),
        "2J live injection analysis includes actual fuel and ignition fields, not DTC text");
    QVariantMap outputs;
    decodeMeasurement(0x15,QByteArray::fromHex("61150442"),&outputs);
    ok&=require(outputs.value("output_status_raw").toUInt()==0x0442&&
        outputs.value("output_request_fuel_pump").toBool()&&
        outputs.value("output_request_oxygen_heater1").toBool()&&
        outputs.value("output_request_cruise_disable").toBool()&&
        outputs.contains("output_request_radiator_fan")&&!outputs.value("output_request_radiator_fan").toBool()&&
        outputs.value("_received").toMap().value("output_request_fuel_pump").toUInt()==0x42,
        "2J output request word preserves eleven separately decoded flags and raw bytes");
    // Independently exercise every flag, including the reserved high bits.
    // No firmware identification is supplied to the common decoder.
    const char *requestKeys[]={"output_request_extended_powerdown","output_request_fuel_pump",
        "output_request_mil","output_request_ac","output_request_radiator_fan",
        "output_request_auxiliary_fan","output_request_oxygen_heater1","output_request_vis1",
        "output_request_vis2","output_request_engine_bay_fan","output_request_cruise_disable"};
    for(int bit=0;bit<16;++bit){
        QVariantMap sample;
        const unsigned mask=1u<<bit;
        QByteArray payload=QByteArray::fromHex("61150000");
        payload[2]=char(mask>>8);payload[3]=char(mask&255);
        ok&=require(decodeMeasurement(0x15,payload,&sample)&&sample.value("output_status_raw").toUInt()==mask,
            "2J every output bit retained without firmware identity");
        for(int k=0;k<11;++k)
            ok&=require(sample.contains(QString::fromLatin1(requestKeys[k]))&&
                sample.value(QString::fromLatin1(requestKeys[k])).toBool()==(k==bit),
                "2J one-hot request bit or reserved bit does not affect other flags");
        decodeMeasurement(0x15,QByteArray::fromHex("61150000"),&sample);
        for(const char *key:requestKeys)
            ok&=require(sample.contains(QString::fromLatin1(key))&&!sample.value(QString::fromLatin1(key)).toBool(),
                "2J cleared request remains present as a real zero");
    }
    QVariantMap shortOutputs;
    decodeMeasurement(0x15,QByteArray::fromHex("611501"),&shortOutputs);
    ok&=require(shortOutputs.value("output_request_vis2").toBool()&&
        shortOutputs.contains("output_request_engine_bay_fan")&&!shortOutputs.value("output_request_engine_bay_fan").toBool()&&
        !shortOutputs.contains("output_request_fuel_pump")&&!shortOutputs.contains("output_status_raw"),
        "2J short output block decodes only bits actually present");
    // A partial reply after a complete one must not qualify missing bits
    // as current, nor erase the last observed values used for history.
    QVariantMap partialAfterFull;
    decodeMeasurement(0x15,QByteArray::fromHex("61150442"),&partialAfterFull);
    decodeMeasurement(0x15,QByteArray::fromHex("611501"),&partialAfterFull);
    const auto partialAt=QDateTime::currentMSecsSinceEpoch();
    ok&=require(partialAfterFull.value("output_request_fuel_pump").toBool()&&
        !MemsStructuredSample::fieldAvailableForDisplay(partialAfterFull,QStringLiteral("output_request_fuel_pump"),partialAt)&&
        !MemsStructuredSample::fieldAvailableForDisplay(partialAfterFull,QStringLiteral("output_status_raw"),partialAt)&&
        MemsStructuredSample::fieldAvailableForDisplay(partialAfterFull,QStringLiteral("output_request_vis2"),partialAt)&&
        partialAfterFull.value("output_request_vis2").toBool()&&
        MemsStructuredSample::fieldAvailableForDisplay(partialAfterFull,QStringLiteral("output_request_cruise_disable"),partialAt)&&
        !partialAfterFull.value("output_request_cruise_disable").toBool(),
        "2J partial reply updates only received high-byte flags and preserves historical low byte");
    beginMeasurementAttempt(&outputs,0x15);
    ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(outputs,QStringLiteral("output_request_fuel_pump"),QDateTime::currentMSecsSinceEpoch()),
        "failed read does not qualify an old output request as a new state");
    const QStringList extendedHeaders{QStringLiteral("time"),QStringLiteral("rpm"),
        QStringLiteral("injection_calculated1_ms"),QStringLiteral("injection_calculated1_ms_received_at")};
    const auto restoredPulse=MemsStructuredSample::restoreRecordedFields(extendedHeaders,
        QStringList{QStringLiteral("2026-12-03T17:24:00.000+01:00"),QStringLiteral("1250")},pulses);
    ok&=require(restoredPulse.size()==4&&restoredPulse.at(1)==QStringLiteral("1250")&&
        qAbs(restoredPulse.at(2).toDouble()-14.124)<1e-9&&restoredPulse.at(3).toLongLong()>0,
        "older log recovers appended 2J pulse from same receipt");
    beginMeasurementAttempt(&pulses,0x0c);
    ok&=require(!MemsStructuredSample::calculatedInjection2J(pulses,1,QDateTime::currentMSecsSinceEpoch(),&pulse),"failed read not a new pulse");
    QVariantMap captured;
    noteFaultReadSuccess(&captured,capturedFaults,faultReadComplete(capturedFaults));
    ok&=require(captured.value("_faults_complete").toBool()&&captured.value("faults_raw").toString().size()==83,"real complete reply retains all bytes");
    ok&=require(MemsStructuredSample::faultInterpretationComplete(captured),"all set bits of this captured reply now interpreted");
    QByteArray unknownFault=capturedFaults;unknownFault[11]=char(quint8(unknownFault.at(11))|0x02u);
    QVariantMap unknownState;noteFaultReadSuccess(&unknownState,unknownFault,true);
    ok&=require(!MemsStructuredSample::faultInterpretationComplete(unknownState)&&
        unknownState.value("_faults_uninterpreted").toStringList()==QStringList{QStringLiteral("61/19 [11] = 02")},
        "valid layout with an additional unknown bit still not fully interpreted");
    retainReadRefusal(&captured,QByteArray::fromHex("2119"),QByteArray::fromHex("7f2110"));
    noteFaultReadFailure(&captured);
    ok&=require(MemsStructuredSample::latest2JBlockRefusal(captured,QStringLiteral("61/19"))==QStringLiteral("7F2110"),"fault read refusal retained");
    noteFaultReadSuccess(&captured,capturedFaults,true);
    ok&=require(MemsStructuredSample::latest2JBlockRefusal(captured,QStringLiteral("61/19")).isEmpty(),"later DTC response supersedes refusal");
    QByteArray zeroFaults=capturedFaults;zeroFaults.fill(char(0));zeroFaults[0]=char(0x61);zeroFaults[1]=char(0x19);
    QVariantMap zeroState;noteFaultReadSuccess(&zeroState,zeroFaults,faultReadComplete(zeroFaults));
    ok&=require(MemsStructuredSample::faultInterpretationComplete(zeroState)&&decodeFaults(zeroFaults).isEmpty(),"complete actual zero fault response");
    beginMeasurementAttempt(&captured,0x25);
    retainReadRefusal(&captured,QByteArray::fromHex("2125"),QByteArray::fromHex("7f2110"));
    ok&=require(MemsStructuredSample::latest2JBlockRefusal(captured,QStringLiteral("61/25"))==QStringLiteral("7F2110"),"actual 21 25 refusal preserved");
    decodeMeasurement(0x25,QByteArray::fromHex("61250000"),&captured);
    ok&=require(MemsStructuredSample::latest2JBlockRefusal(captured,QStringLiteral("61/25")).isEmpty()&&captured.value("cam_raw").toInt()==0,"later positive zero supersedes refusal");
    beginMeasurementAttempt(&captured,0x25);
    retainReadRefusal(&captured,QByteArray::fromHex("2125"),QByteArray::fromHex("7f2110"));
    ok&=require(MemsStructuredSample::latest2JBlockRefusal(captured,QStringLiteral("61/25"))==QStringLiteral("7F2110"),"new refusal after positive receipt");
    // Lot 61: all combinations of the three independent 61/11 status bits.
    {
        const auto key=QStringLiteral("sync_loss_logged");
        QVariantMap sync;
        for(unsigned bits=0;bits<8;++bits){
            QByteArray packet=QByteArray::fromHex("611100");
            packet[2]=char(bits);
            const bool decodedSync=decodeMeasurement(0x11,packet,&sync);
            ok&=require(decodedSync&&sync.value(key).toBool()==bool(bits&4u)&&
                sync.value("primary_sync").toBool()==!(bits&1u)&&
                sync.value("secondary_sync").toBool()==!(bits&2u)&&
                sync.value("_received").toMap().value(key).toUInt()==bits&&
                sync.value("_measurement_sources").toMap().value(key).toUInt()==0x11u&&
                MemsStructuredSample::fieldAvailableForDisplay(sync,key,QDateTime::currentMSecsSinceEpoch())&&
                !sync.contains("faults_raw")&&!sync.contains("_faults_current"),
                "historical synchronization bit independent of current synchronization and DTC reception");
        }
        const auto rows=MemsStructuredSample::received2JDisplayRows(sync,QDateTime::currentMSecsSinceEpoch());
        bool displayed=false;
        for(const auto &row:rows)
            if(row.address==QStringLiteral("61/11")&&row.current&&
               row.description==QStringLiteral("Perte de synchronisation moteur mémorisée")&&
               row.hex==QStringLiteral("Oui")&&row.received==QStringLiteral("7"))
                displayed=true;
        ok&=require(displayed,"synchronization history available in existing decoded data rows");
        ok&=require(!decodeMeasurement(0x11,QByteArray::fromHex("6111"),&sync)&&
            sync.value(key).toBool()&&!MemsStructuredSample::fieldAvailableForDisplay(sync,key,QDateTime::currentMSecsSinceEpoch()),
            "truncated synchronization reply retains last value as historical evidence only");
        ok&=require(decodeMeasurement(0x11,QByteArray::fromHex("611103fffffffa"),&sync)&&
            sync.contains(key)&&!sync.value(key).toBool()&&
            !sync.value("primary_sync").toBool()&&!sync.value("secondary_sync").toBool(),
            "actual captured 61/11 status 03 is a received zero for history, not a missing value");
        beginMeasurementAttempt(&sync,0x11);
        retainReadRefusal(&sync,QByteArray::fromHex("2111"),QByteArray::fromHex("7f2110"));
        ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(sync,key,QDateTime::currentMSecsSinceEpoch()),
            "refused synchronization read cannot supply a current history flag");
    }
    // Actual positive payloads from the 337 capture (21 record IDs).
    // No invented physical interpretation: check every byte and zero.
    {
        const QList<QByteArray> payloads={
            QByteArray::fromHex("61000ba10ba10ba108b80b900b900251108800fc08b8"),
            QByteArray::fromHex("61010ba1"),
            QByteArray::fromHex("61020ba1"),
            QByteArray::fromHex("61030b8f"),
            QByteArray::fromHex("610500fc"),
            QByteArray::fromHex("6106280b2820019f021a0000"),
            QByteArray::fromHex("61072820"),
            QByteArray::fromHex("6108019f"),
            QByteArray::fromHex("61090000"),
            QByteArray::fromHex("610a271007b007bb2710000000000000"),
            QByteArray::fromHex("610bc034c0341c1b151307030e0b0f"),
            QByteArray::fromHex("610c07080000372c0000372c0000372c0000372c0211"),
            QByteArray::fromHex("610d00"),
            QByteArray::fromHex("610f22"),
            QByteArray::fromHex("61102f822f3b"),
            QByteArray::fromHex("611103fffffffa"),
            QByteArray::fromHex("61120115"),
            QByteArray::fromHex("611300"),
            QByteArray::fromHex("6119000042800000180000005a000000000000000000000000000000"),
            QByteArray::fromHex("61210000"),
            QByteArray::fromHex("613a00000000ff10")
        };
        QVariantMap actual;
        for(const auto &packet:payloads){
            const quint8 id=Mems2JProtocol::byte(packet,1);
            if(id==0x19)noteFaultReadSuccess(&actual,packet,faultReadComplete(packet));
            else decodeMeasurement(id,packet,&actual);
        }
        ok&=require(qAbs(actual.value("coolant_acquired_c").toDouble()-24.5)<1e-9&&
            qAbs(actual.value("map_acquired_kpa").toDouble()-102.72)<1e-9&&
            qAbs(actual.value("throttle_voltage_v").toDouble()-0.538)<1e-9&&
            actual.value("lambda_mv").toDouble()==1968&&
            qAbs(actual.value("injection_calculated4_ms").toDouble()-14.124)<1e-9&&
            qAbs(actual.value("injection_deadtime_ms").toDouble()-0.529)<1e-9&&
            !actual.contains("coil1_ms")&&!actual.contains("coil2_ms")&&
            !MemsStructuredSample::plotColumn("_measurement_projection")&&
            actual.value("injection_adaptation_us").toDouble()==-240&&
            actual.value("crank_position_deg").toDouble()==-60&&
            qAbs(actual.value("battery_v").toDouble()-12.162)<1e-9,"captured XF3 physical conversions");
        retainReadRefusal(&actual,QByteArray::fromHex("2125"),QByteArray::fromHex("7f2110"));
        const auto rows=MemsStructuredSample::received2JRows(actual,QDateTime::currentMSecsSinceEpoch());
        ok&=require(rows.size()==140,"all 139 received data bytes and real negative response displayed");
        int index=0;
        for(const auto &packet:payloads)for(int pos=2;pos<packet.size();++pos){
            const QString address=QStringLiteral("61/%1 [%2]").arg(Mems2JProtocol::byte(packet,1),2,16,QLatin1Char('0')).toUpper().arg(pos,2,10,QLatin1Char('0'));
            ok&=require(index<rows.size()&&rows.at(index).address==address&&rows.at(index).received.toUInt()==Mems2JProtocol::byte(packet,pos),"exact byte identity, order and value");
            ++index;
        }
        ok&=require(index==139&&rows.last().refused&&rows.last().received==QStringLiteral("7F 21 10"),"refusal is not a measurement");
        const auto replay=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(actual));
        const auto replayRows=MemsStructuredSample::received2JRows(replay,QDateTime::currentMSecsSinceEpoch());
        ok&=require(replayRows.size()==rows.size()&&
            replay.value("_measurement_projection").toMap()==actual.value("_measurement_projection").toMap()&&
            replayRows.at(0).hex.contains(QStringLiteral("ms_coolant_temp")),"JSON evidence retains bytes and decoded projection");
        beginMeasurementAttempt(&actual,0x06);
        const auto stale=MemsStructuredSample::received2JRows(actual,QDateTime::currentMSecsSinceEpoch());
        bool historical=false;
        for(const auto &entry:stale)if(entry.address==QStringLiteral("61/06 [02]"))historical=!entry.current&&entry.received==QStringLiteral("40");
        ok&=require(historical,"failed block read retains last real byte but not its current status");
    }
    QByteArray faults(28,char(0));
    faults[0]=char(0x61); faults[1]=char(0x19);
    faults[12]=char(0x04);
    faults[25]=char(0x08);
    const QStringList parsed=decodeFaults(faults);
    ok &= require(parsed.size()==2 &&
                  parsed.at(0)==QStringLiteral("Température liquide : présent") &&
                  parsed.at(1).contains(QStringLiteral("historique")),
                  "documented coolant flag and existing historical flag");
    QByteArray coolantOnly(13,char(0));coolantOnly[0]=char(0x61);coolantOnly[1]=char(0x19);
    coolantOnly[12]=char(0x04);
    const auto coolantFaults=decodeFaults(coolantOnly);
    ok&=require(coolantFaults.size()==1&&coolantFaults.at(0)==QStringLiteral("Température liquide : présent")&&
                unassignedFaultBits(coolantOnly).isEmpty(),
                "documented coolant fault without firmware identity or full packet");
    coolantOnly[12]=char(0);coolantOnly[11]=char(0x02);
    const auto unknownCoolantBits=unassignedFaultBits(coolantOnly);
    ok&=require(decodeFaults(coolantOnly).isEmpty()&&
                unknownCoolantBits.size()==1&&unknownCoolantBits.at(0)==QStringLiteral("61/19 [11] = 02"),
                "adjacent undocumented channel remains raw evidence");
    // Lot 53: identical active/low/high analog channel index in nine ROMs.
    // These are protocol offsets, not firmware authorization or RAM reads.
    const struct { int offset; int mask; const char *label; } addedAnalogFaults[]={
        {4,0x02,"Pression atmosphérique : tension basse"},
        {8,0x02,"Pression atmosphérique : tension haute"},
        {12,0x02,"Pression atmosphérique : présent"},
        {12,0x01,"Système : présent"},
        {11,0x01,"VIS 1 : présent"},
        {12,0x80,"Purge : présent"},
        {13,0x08,"Cliquetis : présent"},
        {13,0x20,"Lambda banc 2 : présent"},
        {13,0x40,"Potentiomètre EGR : présent"}
    };
    for(const auto &entry:addedAnalogFaults){
        QByteArray partial(entry.offset+1,char(0));
        partial[0]=char(0x61);partial[1]=char(0x19);
        partial[entry.offset]=char(entry.mask);
        const auto decoded=decodeFaults(partial);
        ok&=require(decoded.size()==1&&decoded.value(0)==QString::fromUtf8(entry.label)&&
                    unassignedFaultBits(partial).isEmpty()&&decodeFaults(partial.left(entry.offset)).isEmpty(),
                    "2J additional active analog fault, partial response and no firmware identity");
        partial.resize(28);
        for(int i=entry.offset+1;i<partial.size();++i)partial[i]=char(0);
        QVariantMap actualFault;
        noteFaultReadSuccess(&actualFault,partial,faultReadComplete(partial));
        ok&=require(decodeFaults(partial)==decoded&&actualFault.value("_faults_uninterpreted").toStringList().isEmpty(),
                    "2J new analog fault retained in complete DTC receipt");
    }
    // Lot 59: the same system channel is independent in all three masks.
    QByteArray systemFault(13,char(0));systemFault[0]=char(0x61);systemFault[1]=char(0x19);
    systemFault[4]=char(1);systemFault[8]=char(1);systemFault[12]=char(1);
    ok&=require(decodeFaults(systemFault)==QStringList({QStringLiteral("Système : tension basse"),QStringLiteral("Système : tension haute"),QStringLiteral("Système : présent")})&&
                unassignedFaultBits(systemFault).isEmpty(),"2J system fault current and both historic states");
    systemFault[12]=char(0);
    ok&=require(decodeFaults(systemFault).size()==2,"2J system history is not a current fault");
    // Lot 54: historical drive faults, and VIS/VVT mismatch, no firmware identity.
    const struct { int offset; int mask; const char *label; } addedDriveFaults[]={
        {15,0x01,"VIS/VVT : incohérence détectée"},
        {15,0x02,"Étage de commande : déclenchement détecté (bit 1)"},
        {19,0x01,"VIS/VVT : historique (incohérence)"},
        {19,0x02,"Étage de commande : historique (bit 1)"},
        {19,0x04,"Étage de commande : historique (bit 2)"},
        {19,0x08,"Étage de commande : historique (bit 3)"},
        {19,0x10,"Étage de commande : historique (bit 4)"}
    };
    for(const auto &entry:addedDriveFaults){
        QByteArray partial(entry.offset+1,char(0));
        partial[0]=char(0x61);partial[1]=char(0x19);
        partial[entry.offset]=char(entry.mask);
        const auto decoded=decodeFaults(partial);
        ok&=require(decoded.size()==1&&decoded.value(0)==QString::fromUtf8(entry.label)&&
                    unassignedFaultBits(partial).isEmpty()&&decodeFaults(partial.left(entry.offset)).isEmpty(),
                    "2J drive fault decoded only from received bytes");
        QByteArray full(28,char(0));
        for(int i=0;i<partial.size();++i)full[i]=partial.at(i);
        QVariantMap actualFault;
        noteFaultReadSuccess(&actualFault,full,faultReadComplete(full));
        ok&=require(decodeFaults(full)==decoded&&actualFault.value("_faults_uninterpreted").toStringList().isEmpty(),
                    "2J drive fault in complete receipt");
    }
    QByteArray driveEvidence(28,char(0));
    driveEvidence[0]=char(0x61);driveEvidence[1]=char(0x19);
    driveEvidence[15]=char(0x02);driveEvidence[19]=char(0x20);
    ok&=require(decodeFaults(driveEvidence)==QStringList{QStringLiteral("Étage de commande : déclenchement détecté (bit 1)")}&&
                unassignedFaultBits(driveEvidence)==QStringList{QStringLiteral("61/19 [19] = 20")},
                "2J fourth latched input decoded, neighbouring unknown bit retained");
    driveEvidence[19]=char(0x02);
    ok&=require(decodeFaults(driveEvidence)==QStringList({QStringLiteral("Étage de commande : déclenchement détecté (bit 1)"),QStringLiteral("Étage de commande : historique (bit 1)")}),
                "2J fourth input and historical bit independently decoded");
    driveEvidence[15]=char(0x01);driveEvidence[19]=char(0x1F);
    ok&=require(decodeFaults(driveEvidence).size()==6&&unassignedFaultBits(driveEvidence).isEmpty(),
                "2J simultaneous VIS/VVT and historical drive bits retained");
    // Lot 55: confirmed bank-specific stored feedback faults. No firmware ID.
    for(int bank=0;bank<2;++bank){
        const quint8 mask=quint8(0x10u<<bank);
        const QString label=QStringLiteral("Correction carburant banc %1 : historique").arg(bank+1);
        QByteArray historic(28,char(0));
        historic[0]=char(0x61);historic[1]=char(0x19);
        historic[27]=char(mask);
        ok&=require(decodeFaults(historic)==QStringList{label}&&
                    unassignedFaultBits(historic).isEmpty()&&decodeFaults(historic.left(27)).isEmpty(),
                    "2J stored feedback fault independent of current flag");
        QVariantMap receipt;
        noteFaultReadSuccess(&receipt,historic,faultReadComplete(historic));
        ok&=require(receipt.value("_faults_uninterpreted").toStringList().isEmpty()&&
                    receipt.value("_faults_current").toBool(),
                    "2J stored feedback fault retained in received evidence");
        historic[26]=char(mask);
        ok&=require(decodeFaults(historic).contains(label)&&
                    decodeFaults(historic).contains(QStringLiteral("Correction carburant banc %1 : présent").arg(bank+1))&&
                    decodeFaults(historic).size()==2,
                    "2J current and stored feedback fault independently decoded");
    }
    QByteArray storedBanks(28,char(0));
    storedBanks[0]=char(0x61);storedBanks[1]=char(0x19);storedBanks[27]=char(0x34);
    ok&=require(decodeFaults(storedBanks).size()==2&&
                unassignedFaultBits(storedBanks)==QStringList{QStringLiteral("61/19 [27] = 04")},
                "2J both stored bank faults and neighbouring unknown bit retained");
    // Lot 56: named drive groups from their shared hardware trip inputs.
    for(int group=0;group<3;++group){
        const quint8 mask=quint8(0x04u<<group);
        const QString label=QStringLiteral("Étage de commande groupe %1 : déclenchement détecté").arg(QChar(ushort('A'+group)));
        const QString historical=QStringLiteral("Étage de commande : historique (bit %1)").arg(group+2);
        QByteArray partial(16,char(0));
        partial[0]=char(0x61);partial[1]=char(0x19);partial[15]=char(mask);
        ok&=require(decodeFaults(partial)==QStringList{label}&&
                    unassignedFaultBits(partial).isEmpty()&&decodeFaults(partial.left(15)).isEmpty(),
                    "2J named group trip from received byte, without firmware ID");
        QByteArray full(28,char(0));
        for(int i=0;i<partial.size();++i)full[i]=partial.at(i);
        full[19]=char(mask);
        ok&=require(decodeFaults(full)==QStringList({label,historical})&&
                    unassignedFaultBits(full).isEmpty(),
                    "2J group trip and legacy historical label both preserved");
        full[15]=char(0);
        ok&=require(decodeFaults(full)==QStringList{historical},
                    "2J stored group fault remains independent of internal register");
    }
    QByteArray groupTrips(16,char(0));
    groupTrips[0]=char(0x61);groupTrips[1]=char(0x19);groupTrips[15]=char(0x3E);
    ok&=require(decodeFaults(groupTrips).size()==4&&
                unassignedFaultBits(groupTrips)==QStringList{QStringLiteral("61/19 [15] = 20")},
                "2J three named groups and fourth input, neighbouring unknown bit retained");
    noteFaultReadSuccess(&v,faults,true);
    const auto oldStamp=v.value("_received_at").toMap().value("faults_raw");
    const auto oldBytes=v.value("faults_raw");
    noteFaultReadFailure(&v);
    ok &= require(!v.value("_faults_current").toBool()&&!v.value("_faults_complete").toBool()
        &&v.value("faults_raw")==oldBytes&&v.value("_received_at").toMap().value("faults_raw")==oldStamp,"failed read keeps history but invalidates current state");
    noteFaultReadSuccess(&v,QByteArray::fromHex("6119"),false);
    ok &= require(v.value("_faults_current").toBool()&&!v.value("_faults_complete").toBool(),"partial response is current but incomplete");
    noteFaultReadSuccess(&v,faults,true);
    ok &= require(v.value("_faults_current").toBool()&&v.value("_faults_complete").toBool(),"recovery after failed read");
    const QVariantMap beforeClear=v;
    archiveFaultReadBeforeClear(&v);
    const auto archived=v.value(QStringLiteral("_previous_fault_read")).toMap();
    ok &= require(archived.value("raw")==beforeClear.value("faults_raw")&&
        archived.value("received_at")==beforeClear.value("_received_at").toMap().value("faults_raw")&&
        !v.contains("faults_raw")&&!v.value("_faults_current").toBool(),"clear retains historical receipt, invalidates live faults");
    archiveFaultReadBeforeClear(&v);
    ok &= require(v.value("_previous_fault_read").toMap()==archived,"second clear without read retains previous evidence");
    const auto archivedJson=QJsonDocument::fromJson(MemsStructuredSample::receivedEvidenceJson(v)).toVariant().toMap();
    ok &= require(archivedJson.value("_previous_fault_read").toMap().value("raw")==archived.value("raw"),"pre-clear bytes retained in evidence JSON");
    QVariantMap historical, times;
    historical.insert("rpm",1000);historical.insert("coolant_c",80);
    times.insert("rpm",10000);times.insert("coolant_c",6000);times.insert("absent",20000);
    historical.insert("_received_at",times);
    ok &= require(MemsStructuredSample::latestReceived(historical)==10000,"latest actual field not orphan timestamp");
    ok &= require(MemsStructuredSample::fresh(MemsStructuredSample::receivedAt(historical,"rpm"),11000),"recent rpm");
    ok &= require(!MemsStructuredSample::fresh(MemsStructuredSample::receivedAt(historical,"coolant_c"),11000),"old temperature not refreshed by rpm");
    ok &= require(MemsStructuredSample::latestReceived(QVariantMap())==0,"empty sample has no receipt time");
    ok &= require(MemsStructuredSample::fieldFresh(historical,"rpm",11000),"fresh field visible");
    ok &= require(!MemsStructuredSample::fieldFresh(historical,"coolant_c",11000),"cached field no longer live");
    ok &= require(!MemsStructuredSample::fieldFresh(historical,"absent",20000),"orphan timestamp not a measurement");
    ok &= require(!MemsStructuredSample::fieldFresh(historical,"rpm",9999),"future timestamp not current");
    const auto reference=MemsStructuredSample::freshReference(historical,11000);
    ok &= require(reference.size()==1&&reference.value("rpm").toInt()==1000,"reference excludes stale fields and orphan metadata");
    ok &= require(MemsStructuredSample::freshReference(historical,20000).isEmpty(),"expired reference cannot be captured");
    QVariantMap dtc,dtcTimes;
    dtc.insert("faults_raw",QStringLiteral("61 19"));
    dtc.insert("_faults_current",true);
    dtcTimes.insert("faults_raw",10000);
    dtc.insert("_received_at",dtcTimes);
    ok &= require(MemsStructuredSample::currentFaultRead(dtc,13000),"fault read at former freshness boundary");
    ok &= require(MemsStructuredSample::currentFaultRead(dtc,13001)&&
        MemsStructuredSample::currentFaultRead(dtc,30000)&&
        MemsStructuredSample::fieldCurrentForReport(dtc,"faults_raw",30000)&&
        !MemsStructuredSample::fieldFresh(dtc,"faults_raw",30000),
        "last accepted DTC read survives a long polling cycle without changing safety freshness");
    ok &= require(!MemsStructuredSample::currentFaultRead(dtc,9999),"future receipt is not a current DTC read");
    auto terminalDtc=dtc;terminalDtc.insert("_terminal_receipt",true);
    ok &= require(!MemsStructuredSample::currentFaultRead(terminalDtc,10001),"terminal receipt not current");
    auto clearedDtc=dtc;clearedDtc.insert("_clear_acknowledged",true);
    ok &= require(!MemsStructuredSample::currentFaultRead(clearedDtc,10001),"clear acknowledgement not current");
    auto emptyDtc=dtc;emptyDtc.insert("faults_raw",QString());
    ok &= require(!MemsStructuredSample::currentFaultRead(emptyDtc,10001),"empty fault bytes not a receipt");
    dtc.insert("_faults_current",false);
    ok &= require(!MemsStructuredSample::currentFaultRead(dtc,10001),"failed recent fault request is not current");
    dtc.remove("faults_raw");dtc.insert("_faults_current",true);
    ok &= require(!MemsStructuredSample::currentFaultRead(dtc,10001),"fault timestamp alone is not a reply");
    // Independent packet receipts can share a millisecond with existing data.
    QVariantMap previous,current,packetTimes,packetData;
    packetTimes.insert(QStringLiteral("09"),qint64(10000));
    packetData.insert(QStringLiteral("09"),QByteArray::fromHex("610901"));
    previous.insert(QStringLiteral("_measurement_packets_at"),packetTimes);
    previous.insert(QStringLiteral("_measurement_packets"),packetData);
    current=previous;
    ok&=require(!MemsStructuredSample::hasNewEvidence(current,previous),"unchanged cache is not a new receipt");
    packetData.insert(QStringLiteral("09"),QByteArray::fromHex("610902"));
    current.insert(QStringLiteral("_measurement_packets"),packetData);
    ok&=require(MemsStructuredSample::hasNewEvidence(current,previous),"changed packet at same timestamp retained");
    current=previous;current.insert(QStringLiteral("_faults_current"),false);
    ok&=require(!MemsStructuredSample::hasNewEvidence(current,previous),"status alone does not invent a receipt");
    packetData.insert(QStringLiteral("19"),QByteArray::fromHex("611900"));
    packetTimes.insert(QStringLiteral("19"),qint64(10000));
    current.insert(QStringLiteral("_measurement_packets"),packetData);
    current.insert(QStringLiteral("_measurement_packets_at"),packetTimes);
    ok&=require(MemsStructuredSample::hasNewEvidence(current,previous),"different packet at same timestamp retained");
    ok&=require(MemsStructuredSample::newNumericReceipt(10000,10000,true),"same millisecond different numeric receipt retained");
    ok&=require(!MemsStructuredSample::newNumericReceipt(10000,10000,false),"unchanged numeric receipt not duplicated");
    ok&=require(!MemsStructuredSample::newNumericReceipt(9999,10000,true),"older numeric receipt is not a live replacement");
    ok&=require(!MemsStructuredSample::newNumericReceipt(0,0,true),"absent timestamp does not invent a receipt");
    // A missing intervening field must not erase the last accepted receipt.
    // Test the same sequence used by live analysis, CSV replay and IA.
    qint64 lastReceipt=0;double lastValue=0;bool haveValue=false;int accepted=0;
    for(const auto &item:QList<QPair<qint64,double>>{{10000,1.0},{0,0.0},{10000,2.0},{10000,2.0},{9999,3.0},{10001,2.0}}){
        if(!MemsStructuredSample::newNumericReceipt(item.first,lastReceipt,haveValue&&lastValue!=item.second))continue;
        lastReceipt=item.first;lastValue=item.second;haveValue=true;++accepted;
    }
    ok&=require(accepted==3&&lastReceipt==10001&&lastValue==2.0,"numeric receipt sequence preserves same-time changes without stale or duplicate values");
    QVariantMap historicalClear{{QStringLiteral("faults_raw"),QStringLiteral("61 19")},
        {QStringLiteral("_received_at"),QVariantMap{{QStringLiteral("faults_raw"),qint64(10000)}}},
        {QStringLiteral("_terminal_receipt"),true},{QStringLiteral("_clear_acknowledged"),true},
        {QStringLiteral("_clear_acknowledged_at"),qint64(12000)}};
    ok&=require(MemsStructuredSample::recordTime(historicalClear,QStringLiteral("MEMS2J"),13000)==12000&&
        MemsStructuredSample::receivedAt(historicalClear,QStringLiteral("faults_raw"))==10000,
        "historical DTC keeps receipt time and is journaled at actual clear event");
    const auto ackOnly=MemsStructuredSample::clearAcknowledgementEvidence({},QByteArray::fromHex("71cb"),12000);
    ok&=require(!ackOnly.contains("faults_raw")&&
        MemsStructuredSample::latestEvidenceReceived(ackOnly)==0&&
        MemsStructuredSample::latestJournalEvidence(ackOnly)==12000&&
        MemsStructuredSample::recordTime(ackOnly,QStringLiteral("MEMS2J"),13000)==12000&&
        ackOnly.value("_clear_acknowledgement_raw").toString()==QStringLiteral("71 CB"),
        "acknowledgement without prior DTC read is recorded without inventing a measurement");
    ok&=require(MemsStructuredSample::clearAcknowledgementEvidence({},QByteArray(),12000).isEmpty(),
        "no acknowledgement evidence without actual reply");
    QVariantMap priorComplete;
    noteFaultReadSuccess(&priorComplete,QByteArray::fromHex("611900"),true);
    noteFaultReadFailure(&priorComplete);
    const auto preserved=MemsStructuredSample::clearAcknowledgementEvidence(priorComplete,QByteArray::fromHex("540000"),QDateTime::currentMSecsSinceEpoch());
    ok&=require(preserved.value("_faults_complete").toBool()&&!preserved.value("_faults_current").toBool()&&
        preserved.value("faults_raw")==priorComplete.value("faults_raw"),
        "failed later read cannot erase completeness of historical DTC receipt");
    archiveFaultReadBeforeClear(&priorComplete);
    ok&=require(priorComplete.value("_previous_fault_read").toMap().value("complete").toBool(),
        "archived DTC preserves completeness of the actual receipt");
    QVariantMap initialReceipt;
    decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&initialReceipt);
    const QVariantMap immutableReceipt=initialReceipt;
    initialReceipt.clear();
    ok&=require(MemsStructuredSample::hasRecordedReceipt(immutableReceipt)&&
        immutableReceipt.value("rpm").toInt()==900&&!MemsStructuredSample::hasRecordedReceipt(initialReceipt),
        "initial positive receipt survives transport cache closure");
    const QVariantMap rawMode4{{QStringLiteral("ram_0000_word"),0},
        {QStringLiteral("_received_at"),QVariantMap{{QStringLiteral("ram_0000_word"),qint64(10000)}}}};
    ok&=require(MemsStructuredSample::hasRecordedReceipt(rawMode4)&&
        !MemsStructuredSample::hasRecordedReceipt(QVariantMap{{QStringLiteral("ram_0000_word"),0}}),
        "mode 4 zero value is retained only with actual receipt evidence");
    // Simulate two identical positive packets received at the same instant,
    // and a subsequent clock adjustment. Failed packets do not advance it.
    QVariantMap firstPositive;
    decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&firstPositive);
    QVariantMap secondPositive=firstPositive;
    decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&secondPositive);
    secondPositive.insert("_received_at",firstPositive.value("_received_at"));
    secondPositive.insert("_measurement_packets_at",firstPositive.value("_measurement_packets_at"));
    ok&=require(MemsStructuredSample::hasNewEvidence(secondPositive,firstPositive)&&
        !MemsStructuredSample::hasNewEvidence(firstPositive,firstPositive),
        "equal bytes and timestamp are independent when the transport received a second packet");
    QVariantMap earlierClock=secondPositive;
    earlierClock.insert("_received_at",QVariantMap{{QStringLiteral("rpm"),qint64(1)}});
    earlierClock.insert("_measurement_packets_at",QVariantMap{{QStringLiteral("09"),qint64(1)}});
    ok&=require(MemsStructuredSample::hasNewEvidence(earlierClock,firstPositive),
        "actual packet retained after a wall clock adjustment");
    const auto fieldSequence=MemsStructuredSample::fieldReceiptSequence(firstPositive,"rpm");
    const auto secondSequence=MemsStructuredSample::fieldReceiptSequence(secondPositive,"rpm");
    const auto stamp=MemsStructuredSample::receivedAt(firstPositive,"rpm");
    ok&=require(fieldSequence>0&&secondSequence>fieldSequence&&
        MemsStructuredSample::newFieldReceipt(stamp,stamp,false,secondSequence,fieldSequence)&&
        !MemsStructuredSample::newFieldReceipt(stamp,stamp,false,secondSequence,secondSequence)&&
        MemsStructuredSample::newFieldReceipt(1,stamp,false,secondSequence,fieldSequence),
        "per-field receipt sequence distinguishes identical values and clock changes");
    // Lot 161: a normal interleaved cycle is not a failed read.
    {
        const double point=MemsStructuredSample::plotReceipt2J(13.9,true,true,true,false);
        using MemsStructuredSample::plotEventTime2J;
        ok&=require(plotEventTime2J(0,1250,1000,1.0,0)==0.25&&
            plotEventTime2J(7,1500,1000,1.0,0)==0.5&&
            plotEventTime2J(7,750,1000,1.0,0)==-0.25&&
            plotEventTime2J(MemsStructuredSample::noNewPlotReceipt(),1250,1000,3.0,0.25)==0.25&&
            plotEventTime2J(std::numeric_limits<double>::quiet_NaN(),1250,1000,3.0,0.25)==3.0&&
            plotEventTime2J(7,1500,0,1.0,0)==1.0,
            "2J individual receipt time, cached observation, gap and legacy row fallback");
        const double repeat=MemsStructuredSample::plotReceipt2J(13.9,true,true,false,true);
        // The last measured point at 0 s has left the rolling window.
        // A retained cache marker must not extend the range back to it.
        MemsStructuredSample::ReplayTimeRange range;
        const QVector<double> eventTimes{0.0,121.0,122.0};
        const QVector<double> eventValues{repeat,0.0,std::numeric_limits<double>::quiet_NaN()};
        ok&=require(MemsStructuredSample::plotEventRange2J(eventTimes,eventValues,range)&&
            range.minimum==121.0&&range.maximum==122.0&&
            !MemsStructuredSample::plotEventRange2J(QVector<double>{0.0},QVector<double>{repeat},range)&&
            range.minimum==121.0&&range.maximum==122.0,
            "2J rolling plot excludes evicted cache time but retains real zero and gap");
        const double failed=MemsStructuredSample::plotReceipt2J(13.9,true,false,false,true);
        const double absent=MemsStructuredSample::plotReceipt2J(13.9,false,true,false,true);
        ok&=require(point==13.9&&MemsStructuredSample::isNoNewPlotReceipt(repeat)&&
            !qIsFinite(repeat)&&std::isnan(failed)&&std::isnan(absent)&&
            !MemsStructuredSample::isNoNewPlotReceipt(failed),
            "2J cached field is skipped without drawing a false gap or new measurement");
        ok&=require(MemsStructuredSample::plotCacheUnchanged(stamp,stamp,false,fieldSequence,fieldSequence)&&
            !MemsStructuredSample::plotCacheUnchanged(stamp,stamp,true,fieldSequence,fieldSequence)&&
            !MemsStructuredSample::plotCacheUnchanged(stamp,stamp,false,secondSequence,fieldSequence)&&
            !MemsStructuredSample::plotCacheUnchanged(0,0,false,0,0),
            "2J cache marker requires the same actual receipt");
        ok&=require(std::isnan(MemsStructuredSample::plotReceipt2J(13.9,true,true,false,false))&&
            MemsStructuredSample::plotReceipt2J(0,true,true,true,false)==0,
            "2J unproven repeat remains a gap; measured zero is retained");
        QVariantMap mixed=secondPositive;
        decodeMeasurement(0x07,QByteArray::fromHex("61072710"),&mixed);
        const auto oldStamp=MemsStructuredSample::receivedAt(mixed,"rpm");
        const auto oldSequence=MemsStructuredSample::fieldReceiptSequence(mixed,"rpm");
        const double oldValue=mixed.value("rpm").toDouble();
        ok&=require(MemsStructuredSample::isNoNewPlotReceipt(MemsStructuredSample::plotReceipt2J(
            oldValue,true,MemsStructuredSample::fieldAvailableForDisplay(mixed,"rpm",QDateTime::currentMSecsSinceEpoch()),
            false,MemsStructuredSample::plotCacheUnchanged(oldStamp,oldStamp,false,oldSequence,oldSequence))),
            "2J unrelated MAP receipt does not break the RPM curve");
        beginMeasurementAttempt(&mixed,0x09);
        ok&=require(std::isnan(MemsStructuredSample::plotReceipt2J(oldValue,true,
            MemsStructuredSample::fieldAvailableForDisplay(mixed,"rpm",QDateTime::currentMSecsSinceEpoch()),false,true)),
            "2J actual RPM read failure still breaks the curve");
    }
    QVariantMap otherBlock=secondPositive;
    decodeMeasurement(0x07,QByteArray::fromHex("61072710"),&otherBlock);
    ok&=require(MemsStructuredSample::fieldReceiptSequence(otherBlock,"rpm")==secondSequence&&
        MemsStructuredSample::fieldReceiptSequence(otherBlock,"map_kpa")>secondSequence,
        "an unrelated block cannot refresh cached RPM history");
    const auto restored=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(otherBlock));
    ok&=require(MemsStructuredSample::fieldReceiptSequence(restored,"rpm")==secondSequence&&
        MemsStructuredSample::fieldReceiptSequence(restored,"map_kpa")==MemsStructuredSample::fieldReceiptSequence(otherBlock,"map_kpa"),
        "per-field receipt sequence retained by journal");
    const auto priorSequence=secondPositive.value("_receipt_sequence");
    decodeMeasurement(0x09,QByteArray::fromHex("61080384"),&secondPositive);
    noteFaultReadFailure(&secondPositive);
    ok&=require(secondPositive.value("_receipt_sequence")==priorSequence&&
        !MemsStructuredSample::plotColumn("_receipt_sequence"),
        "bad packets and status changes do not create receipts or plot channels");
    QVariantMap queuedCycle{{QStringLiteral("rpm"),900},
        {QStringLiteral("_received_at"),QVariantMap{{QStringLiteral("rpm"),qint64(10000)}}},
        {QStringLiteral("_cycle_received_at"),qint64(10005)}};
    ok&=require(MemsStructuredSample::recordTime(queuedCycle,QStringLiteral("MEMS2J"),30000)==10005,
        "delayed GUI processing cannot change the worker acquisition timeline");
    historicalClear.remove(QStringLiteral("_clear_acknowledged_at"));
    ok&=require(MemsStructuredSample::recordTime(historicalClear,QStringLiteral("MEMS2J"),13000)==10000,
        "terminal data retains receipt time without inventing acknowledgement time");
    {
        int primary=0,extra=0;
        QList<quint8> first;
        QList<quint8> scheduled;
        for(int round=0;round<207;++round){
            const auto plan=pollPlan(primary,extra);
            auto unique=plan;std::sort(unique.begin(),unique.end());
            ok&=require(plan.size()==34&&std::adjacent_find(unique.begin(),unique.end())==unique.end(),
                "all established blocks covered without duplicates");
            ok&=require(plan.at(0)==0x06&&plan.at(1)==0x0C&&plan.at(2)==0x0A&&primary>=0&&primary<7&&extra>=0&&extra<24,
                "usual leading requests and bounded rotation");
            for(int i=0;i<scheduledPollCount();++i)if(!scheduled.contains(plan.at(i)))scheduled.append(plan.at(i));
            if(round==0)first=plan;
        }
        ok&=require(scheduled.size()==34,"all 34 read IDs actually scheduled including variant 17");
        PollCoverage coverage;
        int attempted=0;
        for(int i=0;i<first.size()&&coverage.shouldRequest(i,scheduledPollCount());++i){
            ++attempted;
            coverage.observe(first.at(i)==0x3a,false);
        }
        ok&=require(coverage.responded&&attempted>scheduledPollCount(),"sparse unknown ECU discovered outside first subset");
        PollCoverage refused;refused.observe(false,true);
        ok&=require(refused.responded&&!refused.shouldRequest(scheduledPollCount(),scheduledPollCount()),
            "actual service refusal proves link, not lost ECU");
        PollCoverage silent;
        ok&=require(!silent.responded&&silent.shouldRequest(33,scheduledPollCount()),"no response scans remaining established services");
        QVariantMap negative;
        ok&=require(retainReadRefusal(&negative,QByteArray::fromHex("2109"),QByteArray::fromHex("7f2131")),
            "retain validated ECU refusal");
        const qint64 at=MemsStructuredSample::latestRefusalReceived(negative);
        ok&=require(at>0&&MemsStructuredSample::latestJournalEvidence(negative)==at&&
            MemsStructuredSample::latestEvidenceReceived(negative)==0&&!negative.contains("rpm"),
            "refusal is journal evidence, never a measurement");
        const auto old=negative;
        ok&=require(!retainReadRefusal(&negative,QByteArray::fromHex("2109"),QByteArray::fromHex("7f2231"))&&
            !retainReadRefusal(&negative,QByteArray::fromHex("2109"),QByteArray::fromHex("7f2178"))&&negative==old,
            "wrong service and pending response are not final refusal");
        ok&=require(MemsStructuredSample::hasNewEvidence(negative,{})&&!MemsStructuredSample::hasNewEvidence(negative,old),
            "terminal refusal retained only on actual receipt");
        const auto recorded=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(negative));
        ok&=require(recorded.value("_read_refusals").toMap().value("2109").toString()=="7F2131",
            "refusal survives existing journal metadata");
    }
    // Lot 172: one current/historical decision for the existing data pages.
    {
        using namespace MemsStructuredSample;
        QVariantMap data;
        decodeMeasurement(0x06,QByteArray::fromHex("61061557156201ce02300397"),&data);
        const auto at=receivedAt(data,"rpm");
        ok&=require(dataRowPacket2J(data,"rpm","61/09")=="61/06"&&
            dataRowPacket2J(data,"battery_v","61/10")=="61/10"&&
            currentDataRow2J(data,"rpm",at+20000)&&!fieldCurrentForReport(data,"rpm",at+20000),
            "actual grouped source and passive rotation independent of strict diagnostic age");
        retainReadRefusal(&data,QByteArray::fromHex("2109"),QByteArray::fromHex("7f2110"));
        ok&=require(currentDataRow2J(data,"rpm",at+20000)&&
            latest2JBlockRefusal(data,dataRowPacket2J(data,"rpm","61/09")).isEmpty(),
            "a different refused block is not the source of the accepted field");
        beginMeasurementAttempt(&data,0x06);
        ok&=require(!currentDataRow2J(data,"rpm",at+20000)&&data.contains("rpm")&&receivedAt(data,"rpm")==at,
            "failed actual source retains evidence but is not current");
        decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&data);
        ok&=require(currentDataRow2J(data,"rpm",QDateTime::currentMSecsSinceEpoch())&&
            data.value("rpm").toDouble()==0&&dataRowPacket2J(data,"rpm","61/09")=="61/09",
            "real zero and new individual source remain valid");
        const auto snapshot=readReceivedEvidenceJson(receivedEvidenceJson(data));
        ok&=require(currentDataRow2J(snapshot,"rpm",QDateTime::currentMSecsSinceEpoch())&&
            dataRowPacket2J(snapshot,"rpm","61/09")=="61/09","recorded provenance preserved");
        data.insert("_terminal_receipt",true);
        ok&=require(!currentDataRow2J(data,"rpm",QDateTime::currentMSecsSinceEpoch()),
            "terminal evidence is not current passive data");
    }
    // Lot 171: stable row identity, independent of arrival order or count.
    {
        using namespace MemsStructuredSample;
        QVariantMap data;
        decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&data);
        auto rows=received2JDisplayRows(data,QDateTime::currentMSecsSinceEpoch());
        Stable2JColumns columns;
        updateStable2JColumns(columns,rows,{0,0});
        ok&=require(!columns.at(0).isEmpty(),"initial actual 2J rows");
        const auto first=stable2JRowIdentity(columns.at(0).at(0));
        const auto originalValue=columns.at(0).at(0).received;
        decodeMeasurement(0x00,QByteArray::fromHex("61000db10db1"),&data);
        rows=received2JDisplayRows(data,QDateTime::currentMSecsSinceEpoch());
        updateStable2JColumns(columns,rows,{0,0});
        ok&=require(stable2JRowIdentity(columns.at(0).at(0))==first&&
            columns.at(0).at(0).received==originalValue&&
            columns.at(0).size()+columns.at(1).size()==rows.size(),
            "new earlier-numbered block never moves existing rows");
        const int count=columns.at(0).size()+columns.at(1).size();
        updateStable2JColumns(columns,{}, {0,0});
        ok&=require(columns.at(0).size()+columns.at(1).size()==count&&
            stable2JRowIdentity(columns.at(0).at(0))==first&&columns.at(0).at(0).received=="--"&&
            !columns.at(0).at(0).current&&columns.at(0).at(0).at==0,
            "missing snapshot keeps labelled rows without stale data");
        updateStable2JColumns(columns,rows,{0,0});
        ok&=require(columns.at(0).at(0).received==originalValue,"returning receipt restores same position");
        Received2JRow a{"63/0010 [00]","1","0x01",1,true,false,{},{},{},"ram:2300001002:0"};
        Received2JRow d=a;d.rowIdentity="ram:2300001004:0";d.received="2";
        Stable2JColumns overlapping;
        updateStable2JColumns(overlapping,{a,d},{0,0,0});
        int distinct=0;for(const auto &col:overlapping)distinct+=col.size();
        ok&=require(distinct==2,"overlapping RAM windows and same displayed address remain distinct");
    }
    // Lot 170: stable passive bounds, independent of physical limits.
    {
        using namespace MemsStructuredSample;
        const double expanded=expandedDisplayMax2J(20,20,20.001,20,true);
        ok&=require(expanded==40&&expandedDisplayMax2J(20,expanded,19,20,true)==40&&
            expandedDisplayMax2J(20,expanded,0,20,false)==40,
            "injection scale grows once, no contraction on lower or absent reading");
        const double lower=expandedDisplayMin2J(0,0,-67,200,true);
        ok&=require(lower==-200&&expandedDisplayMin2J(0,lower,-137,200,true)==-200&&
            expandedDisplayMin2J(0,lower,1,200,true)==-200&&
            expandedDisplayMin2J(0,0,-137,200,false)==0&&
            expandedDisplayMax2J(200,200,200.5,200,true)==400,
            "signed IAC range preserves real negatives and expands only for valid readings");
        QVariantMap data;
        decodeMeasurement(0x12,QByteArray::fromHex("6112ff7a"),&data);
        double value=0;
        ok&=require(numeric2J(data,QStringLiteral("idle_steps"),QDateTime::currentMSecsSinceEpoch(),&value)&&value==-67,
            "negative IAC observation remains signed, not a fabricated zero");
    }
    // P04: common measurements require a real finite receipt; a genuine
    // zero and signed values stay valid. A failed read is not zero.
    {
        using namespace MemsStructuredSample;
        QVariantMap data;
        decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&data);
        const auto now=QDateTime::currentMSecsSinceEpoch();
        double v=42;
        ok&=require(numeric2J(data,"rpm",now,&v)&&v==0&&
            drawMeasurementNeedle(true,false),"P04 real zero remains a measured zero");
        beginMeasurementAttempt(&data,0x09);
        ok&=require(!numeric2J(data,"rpm",now,&v)&&!drawMeasurementNeedle(true,true)&&
            drawMeasurementNeedle(false,true),"P04 failed 2J read no false zero needle; legacy rendering unchanged");
        decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&data);
        data.insert("rpm",QStringLiteral("not a number"));
        ok&=require(!numeric2J(data,"rpm",now,&v),"P04 nonnumeric receipt cannot become zero");
        data.insert("rpm",std::numeric_limits<double>::infinity());
        ok&=require(!numeric2J(data,"rpm",now,&v),"P04 nonfinite receipt unavailable");
        data.insert("rpm",QVariant());
        ok&=require(!numeric2J(data,"rpm",now,&v),"P04 null receipt unavailable");
        decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&data);
        data.insert("_terminal_receipt",true);
        ok&=require(!numeric2J(data,"rpm",now,&v),"P04 terminal receipt is not a live gauge reading");
        const auto feedback=expandedDisplayMax2J(200,200,210,200,true);
        const auto error=expandedDisplayMax2J(200,200,350,200,true);
        const auto throttle=expandedDisplayMax2J(90,90,92,90,true);
        ok&=require(feedback==400&&expandedDisplayMax2J(200,feedback,100,200,true)==400&&
            error==400&&expandedDisplayMax2J(200,error,0,200,false)==400&&
            throttle==180&&expandedDisplayMax2J(90,throttle,5,90,true)==180,
            "P04 feedback RPM-error and throttle bounds never contract between samples");
        ok&=require(expandedDisplayMax2J(90,90,5000,90,false)==90,
            "P04 absent throttle must not acquire a different unit or scale");
    }
    // Lot 222: same passive presentation controls for Injection and
    // Diagnostic automatique, no changes to the decoded measurement.
    {
        using namespace MemsStructuredSample;
        const double temperature=21.100000000000023;
        const QVariant original(temperature);
        ok&=require(diagnosticNumberText2J(original)==QStringLiteral("21.1")&&
            original.toDouble()==temperature&&
            diagnosticNumberText2J(QVariant(-248.0))==QStringLiteral("-248")&&
            diagnosticNumberText2J(QVariant(0.001))==QStringLiteral("0.001")&&
            diagnosticNumberText2J(QVariant(quint32(4294967295u)))==QStringLiteral("4294967295")&&
            diagnosticNumberText2J(QVariant(QStringLiteral("610C00")))==QStringLiteral("610C00"),
            "222 report removes floating point artifacts without changing original evidence");
        const auto upper=expandedDisplayMax2J(100,100,125,100,true);
        const auto lower=expandedDisplayMin2J(-100,-100,-125,100,true);
        ok&=require(upper==200&&lower==-200&&
            expandedDisplayMax2J(100,upper,0,100,false)==200&&
            expandedDisplayMin2J(-100,lower,0,100,false)==-200&&
            expandedDisplayMax2J(100,upper,50,100,true)==200&&
            expandedDisplayMin2J(-100,lower,50,100,true)==-200,
            "222 transient gauge bounds remain stable on missing or smaller readings");
    }
    // P04: reproduce the exact reference backup words at their temperature
    // destinations, not ADC input values. This synthetic block is NOT a
    // capture, and proves no equipment state or calibration identity.
    {
        using namespace MemsStructuredSample;
        const auto reference=miniMpiAnalogReference2J();
        ok&=require(reference.at(11).backup==252&&reference.at(14).backup==593,
            "P04 both archived calibration backup words");
        QVariantMap temperatures;
        decodeMeasurement(0x00,QByteArray::fromHex("61000b100b100b1008b80b140b140251108800fc08b8"),&temperatures);
        const auto at=QDateTime::currentMSecsSinceEpoch();
        double v=0;
        ok&=require(numeric2J(temperatures,"coolant_c",at,&v)&&qAbs(v-10.0)<1e-8&&
            numeric2J(temperatures,"ambient_c",at,&v)&&qAbs(v+213.9)<1e-8&&
            numeric2J(temperatures,"ambient_acquired_c",at,&v)&&qAbs(v-150.0)<1e-8&&
            numeric2J(temperatures,"fuel_temp_c",at,&v)&&qAbs(v+248.0)<1e-8&&
            numeric2J(temperatures,"oil_acquired_c",at,&v)&&qAbs(v+50.0)<1e-8&&
            temperatures.value("_received").toMap().value("fuel_temp_c").toUInt()==252&&
            temperatures.value("_received").toMap().value("ambient_c").toUInt()==593,
            "P04 processed and acquired temperature words stay separate, including extreme reference substitutions");
        ok&=require(ramIdentity2J(temperatures).isEmpty(),
            "P04 reference match does not infer a firmware or authorize RAM access");
        // Third-coil layout: 3 charge words, 6 angle words, 1 final byte.
        const QByteArray negative=QByteArray::fromHex("610bc034ffff800000000000000000000000000000");
        const QByteArray positive=QByteArray::fromHex("610b00010002000300000000000000000000000000");
        ok&=require(negative.size()==21&&positive.size()==21,"P04 extended coil fixtures");
        QVariantMap coils;
        decodeMeasurement(0x0b,negative,&coils);
        auto rows=received2JDisplayRows(coils,QDateTime::currentMSecsSinceEpoch());
        auto coil3=[&](){for(const auto &row:rows)if(row.translationKey=="coil3_ms")return row;
            return Received2JRow{};};
        auto third=coil3();
        ok&=require(third.received=="32768"&&third.hex.isEmpty()&&third.current&&third.at>0&&
            !coils.contains("coil3_ms")&&coilWordWithoutDuration(coils,"coil3_ms",at)=="32768",
            "P04 first negative third coil shown raw without inventing milliseconds");
        decodeMeasurement(0x0b,positive,&coils);
        ok&=require(numeric2J(coils,"coil3_ms",QDateTime::currentMSecsSinceEpoch(),&v)&&qAbs(v-.006)<1e-9,
            "P04 real third coil duration restored");
        decodeMeasurement(0x0b,negative,&coils);
        beginMeasurementAttempt(&coils,0x0b);
        rows=received2JDisplayRows(coils,QDateTime::currentMSecsSinceEpoch());
        third=coil3();
        ok&=require(third.received=="32768"&&third.hex.isEmpty()&&!third.current&&
            coilWordWithoutDuration(coils,"coil1_ms",at).isEmpty()&&
            coilWordWithoutDuration(coils,"coil1_ms",at,false)=="49204"&&
            !numeric2J(coils,"coil3_ms",at,&v),
            "P04 failed read keeps last actual raw word historical, never older positive duration as latest");
    }
    // Lot 165: actual overview channels are scheduled each cycle, not
    // every 11th/12th cycle. Grouped packets may be shorter or refused.
    {
        int position=0;
        QList<quint8> scheduled;
        const QList<quint8> core={0x06,0x19,0x00,0x0A,0x0B,0x0C,0x10,0x12,0x0F,0x13};
        for(int round=0;round<48;++round){
            const auto plan=overviewPollPlan(position);
            auto unique=plan;std::sort(unique.begin(),unique.end());
            ok&=require(plan.size()==34&&plan.mid(0,core.size())==core&&
                std::adjacent_find(unique.begin(),unique.end())==unique.end(),
                "overview schedules all gauge sources, no duplicate request IDs");
            for(int i=0;i<overviewScheduledPollCount();++i)
                if(!scheduled.contains(plan.at(i)))scheduled.append(plan.at(i));
        }
        ok&=require(scheduled.size()==34&&position==0,"overview retains complete ordinary service rotation");
        QVariantMap data;
        decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&data);
        auto before=data.value("_receipt_sequence").toULongLong();
        for(quint8 id:{0x01,0x03,0x07,0x08,0x09})
            ok&=require(overviewFallbackNeeded(id,data,before),"old data cannot replace a grouped read");
        decodeMeasurement(0x06,QByteArray::fromHex("61061557156201ce02300397"),&data);
        decodeMeasurement(0x00,QByteArray::fromHex("61000db10db10dc808b80c070c070251108800fc08b8"),&data);
        for(quint8 id:{0x01,0x03,0x07,0x08,0x09})
            ok&=require(!overviewFallbackNeeded(id,data,before),"captured complete groups need no individual fallback");
        before=data.value("_receipt_sequence").toULongLong();
        decodeMeasurement(0x06,QByteArray::fromHex("610615571562"),&data);
        decodeMeasurement(0x00,QByteArray::fromHex("61000db10db1"),&data);
        decodeMeasurement(0x0A,QByteArray::fromHex("610a23790de40c5f2411000000180396"),&data);
        ok&=require(!overviewFallbackNeeded(0x07,data,before)&&overviewFallbackNeeded(0x08,data,before)&&
            !overviewFallbackNeeded(0x09,data,before)&&!overviewFallbackNeeded(0x01,data,before)&&
            overviewFallbackNeeded(0x03,data,before),"partial groups use only missing individual fields; lambda supplies RPM");
        beginMeasurementAttempt(&data,0x06);
        ok&=require(overviewFallbackNeeded(0x07,data,before),"a failed source requires real fallback, not stale value");
    }
    // Lot 228: page demand and explicit recording select disjoint plans.
    {
        using namespace Mems2JAcquisition;
        ok&=require(requestedScope(Injection,false)==Injection&&requestedScope(Injection,true)==Full&&
            requestedScope(Settings,true)==Full&&ramRequired(Errors)&&ramRequired(Overview)&&ramRequired(Actuators),
            "228 page demand and explicit recording");
        for(unsigned i=0;i<12;++i){
            const auto injection=scopedPollPlan(Injection,i,false);
            ok&=require(injection.ids.contains(0x0C)&&injection.ids.size()==(i%4==0?2:1)&&
                !injection.ids.contains(0x00)&&!injection.ids.contains(0x06),
                "228 injection never polls unrelated ordinary blocks");
            const auto settings=scopedPollPlan(Settings,i,false);
            ok&=require(settings.ids.contains(0x21)&&settings.ids.contains(0x0A)&&!settings.ids.contains(0x0C),
                "228 settings reads its own parameters");
            const auto overview=scopedPollPlan(Overview,i,false);
            ok&=require(overview.scheduled==(i==0?7:6)&&overview.ids.size()<=(i==0?12:11)&&!overview.ids.contains(0x32)&&
                overview.ids.count(0x20)==(i==0?1:0)&&!scopedPollPlan(Overview,i,false,false).ids.contains(0x20),
                "228 overview reduces scheduled requests and avoids background scan");
            const auto errors=scopedPollPlan(Errors,i,false);
            ok&=require(errors.ids.size()==4&&errors.ids.contains(0x19)&&!errors.ids.contains(0x0C),
                "228 faults read only required ordinary blocks");
        }
        const auto plan=documentedRam2JReads(QStringLiteral("ADJMP002"));
        int fuel=0,advance=0,idle=0,backupWindows=0;
        for(const auto &window:plan){
            if(ramWindowNeededByScope(window,Injection))++fuel;
            if(ramWindowNeededByScope(window,Settings))++advance;
            if(ramWindowNeededByScope(window,Actuators)){
                ++idle;
                ok&=require(window.count==3||window.count==6||window.count==14||window.count==21,"only the four proven idle windows");
            }
            ok&=require(ramWindowNeededByScope(window,Full),"228 full RAM coverage retained");
            if(ramWindowNeededByScope(window,Overview)){
                ++backupWindows;
                QSet<QString> keys;
                for(const auto &field:window.fields)if(ramFieldNeededByScope(field.key,Overview))keys.insert(field.key);
                ok&=require(window.count==21&&keys.size()==2&&keys.contains(QStringLiteral("map_backup_active"))&&
                    keys.contains(QStringLiteral("intake_air_backup_active")),"overview only monitors current backup flags");
            }
        }
        ok&=require(backupWindows==1,"one shared overview backup read");
        ok&=require(fuel==4&&advance==2&&idle==4,"228 only relevant injection, advance, learned hot idle and idle windows selected");
        Ram2JTracker tracker;QVariantMap values;
        const QString identity=QStringLiteral("ADJMP002");
        const auto first=tracker.beginBackground(identity,&values,true,Settings);
        ok&=require(!first.isEmpty()&&tracker.waiting()&&
            tracker.beginBackground(identity,&values,true,Injection).isEmpty(),
            "228 changing page cannot replace an outstanding RAM request");
        ok&=require(first==ram2JReadPayload(plan.at(2)),"228 settings requests actual advance window");
    }
    // Lot 229: replay does not request live measurement groups or RAM.
    {
        using namespace Mems2JAcquisition;
        ok&=require(!ramRequired(AnalysisFile)&&requestedScope(AnalysisFile,false)==AnalysisFile&&
            requestedScope(AnalysisFile,true)==Full,"229 file playback remains passive except connection/fault monitoring");
        for(unsigned i=0;i<12;++i){
            const auto file=scopedPollPlan(AnalysisFile,i,false);
            ok&=require(file.ids==QList<quint8>({0x09,0x19})&&file.scheduled==2,
                "229 file playback does not scan measurement blocks");
            const auto unidentified=scopedPollPlan(AnalysisFile,i,true);
            ok&=require(unidentified.ids.size()==(i%4==0?3:2)&&unidentified.ids.mid(0,2)==file.ids,
                "229 file playback preserves existing identity discovery cadence");
        }
        for(const auto &window:documentedRam2JReads(QStringLiteral("ADJMP002")))
            ok&=require(!ramWindowNeededByScope(window,AnalysisFile),"229 no automatic RAM during file playback");
    }
    // Lot 230: repeated navigation never restarts the page rotation.
    {
        using namespace Mems2JAcquisition;
        ScopedPollCursor cursor;
        QSet<quint8> overviewIds,settingsIds,injectionIds;
        for(unsigned i=0;i<12;++i){
            const auto o=scopedPollPlan(Overview,cursor.next(Overview),true);
            const auto s=scopedPollPlan(Settings,cursor.next(Settings),true);
            const auto f=scopedPollPlan(Injection,cursor.next(Injection),true);
            for(quint8 id:o.ids)overviewIds.insert(id);
            for(quint8 id:s.ids)settingsIds.insert(id);
            for(quint8 id:f.ids)injectionIds.insert(id);
            // File replay/recording selection never consumes these cursors.
            const auto passive=scopedPollPlan(PassivePage,cursor.next(PassivePage),false);
            ok&=require(passive.ids==QList<quint8>({0x09,0x19})&&passive.scheduled==2&&
                !ramRequired(PassivePage)&&requestedScope(PassivePage,true)==Full,
                "230 passive pages retain monitoring and recording override");
        }
        ok&=require(overviewIds==scopedOrdinarySources(Overview)&&overviewIds.contains(0x12)&&overviewIds.contains(0x13)&&
            settingsIds.contains(0x3A)&&settingsIds.contains(0x19)&&injectionIds.contains(0x19)&&
            injectionIds.contains(0x0e)&&injectionIds.contains(0x32)&&injectionIds.contains(0x33),
            "230 every page progresses despite intervening page changes");
        cursor.reset();ok&=require(cursor.next(Overview)==0&&cursor.next(Settings)==0,"230 new connection resets rotation");
        QVariantMap v;
        decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&v);
        decodeMeasurement(0x10,QByteArray::fromHex("61102ee0"),&v);
        decodeMeasurement(0x3A,QByteArray::fromHex("613a000a00000001"),&v);
        const auto previous=v;
        retireUnpolledOrdinaryOnScopeChange(&v,PassivePage);
        const auto now=QDateTime::currentMSecsSinceEpoch();double n=0;
        ok&=require(MemsStructuredSample::numeric2J(v,"rpm",now,&n)&&n==0&&
            !MemsStructuredSample::numeric2J(v,"battery_v",now,&n)&&
            !MemsStructuredSample::numeric2J(v,"ignition_correction_deg",now,&n)&&
            v.value("battery_v")==previous.value("battery_v")&&
            v.value("_received_at")==previous.value("_received_at")&&
            v.value("_measurement_field_sequence")==previous.value("_measurement_field_sequence")&&
            v.value("_measurement_packets")==previous.value("_measurement_packets"),
            "230 unpolled values remain historical without inventing a receipt");
        retireUnpolledOrdinaryOnScopeChange(&v,Full);
        ok&=require(!MemsStructuredSample::numeric2J(v,"battery_v",now,&n),"230 full scope cannot revive old samples");
        decodeMeasurement(0x10,QByteArray::fromHex("611032c8"),&v);
        ok&=require(MemsStructuredSample::numeric2J(v,"battery_v",QDateTime::currentMSecsSinceEpoch(),&n)&&qAbs(n-13.0)<1e-8,
            "230 only an actual renewed reply restores ordinary availability");
    }
    // Lot 231: guide reads only its displayed fields. An ECU that ignores
    // a page-specific ID must not be disconnected before a link check.
    {
        using namespace Mems2JAcquisition;
        for(unsigned cycle=0;cycle<12;++cycle){
            const auto test=scopedPollPlan(ConnectionTest,cycle,false);
            ok&=require(test.scheduled==3&&test.ids==QList<quint8>({0x06,0x10,0x19,0x07,0x09})&&
                !ramRequired(ConnectionTest)&&requestedScope(ConnectionTest,true)==Full,
                "231 connection test requests only RPM/MAP/battery/faults with grouped fallbacks");
            const auto injection=scopedPollPlan(Injection,cycle,false);
            const auto ids=scopedCycleIds(injection,0x06);
            QSet<quint8> distinct;for(quint8 id:ids)distinct.insert(id);
            ok&=require(distinct.size()==ids.size()&&ids.contains(0x06)&&ids.contains(0x09)&&ids.contains(0x19),
                "231 silent-page probes include actual responsive ID without duplicate requests");
            PollCoverage silent,positive,negative;
            positive.observe(true,false);negative.observe(false,true);
            for(int i=injection.ids.size();i<ids.size();++i)
                ok&=require(scopedCycleRequired(injection,i,silent,{},0)&&
                    !scopedCycleRequired(injection,i,positive,{},0)&&!scopedCycleRequired(injection,i,negative,{},0),
                    "231 probes only on total silence, stop on a positive or terminal refusal");
            ok&=require(scopedCycleIds(test,0x06)==test.ids,"231 do not repeat already planned link probes");
        }
        QVariantMap v;
        decodeMeasurement(0x06,QByteArray::fromHex("610600640064000000000000"),&v);
        const auto test=scopedPollPlan(ConnectionTest,0,false);
        PollCoverage linked;linked.observe(true,false);
        ok&=require(!scopedCycleRequired(test,3,linked,v,0)&&!scopedCycleRequired(test,4,linked,v,0),
            "231 grouped MAP/RPM answer avoids both individual fallback reads");
        const auto partial=scopedPollPlan(Injection,1,false);
        const auto ids=scopedCycleIds(partial,0x0C);
        ok&=require(ids==QList<quint8>({0x0C,0x09,0x19}),"231 silent injection never blindly repeats its own request");
    }
    // Lot 232: the mechanic projection is not a filter on ECU acquisition
    // or on the complete technical evidence.
    {
        using namespace MemsStructuredSample;
        QVariantMap v;
        decodeMeasurement(0x00,QByteArray::fromHex("61000b100b100b1008b80b140b140251108800fc08b8"),&v);
        decodeMeasurement(0x0d,QByteArray::fromHex("610d00"),&v);
        decodeMeasurement(0x14,QByteArray::fromHex("611420"),&v);
        const auto before=v;const auto now=QDateTime::currentMSecsSinceEpoch();
        const auto technical=received2JDisplayRows(v,now);
        const auto mechanic=received2JDisplayRows(v,now,false);
        bool speed=false,stopped=false,temperature=false,technicalByte=false,rawStatus=false;
        QSet<QString> keys;
        for(const auto &row:mechanic){
            ok&=require(!row.translationKey.isEmpty()&&mechanic2JField(row.translationKey)&&!keys.contains(row.translationKey),"232 one mechanic row per decoded field");
            keys.insert(row.translationKey);
            speed|=row.translationKey=="vehicle_speed_kmh"&&row.received=="0";
            stopped|=row.translationKey=="engine_stopped"&&row.hex=="Oui";
            temperature|=row.translationKey=="coolant_acquired_c";
        }
        for(const auto &row:technical){technicalByte|=row.rowIdentity.startsWith("ordinary:");rawStatus|=row.translationKey=="engine_status_raw";}
        ok&=require(speed&&stopped&&temperature&&technicalByte&&rawStatus&&v==before,"232 decoded zero, states and temperatures preserved; all raw evidence unchanged");
        for(const auto &field:mechanic2JBaseFields())ok&=require(mechanic2JField(QString::fromLatin1(field.key)),"232 no raw-only base row");
        for(const auto &row:catalogue2JDisplayRows(false))ok&=require(mechanic2JField(row.translationKey),"232 same mechanic policy offline");
    }
    // Lot 226: full acquisition prioritizes rapidly changing quantities.
    // Complete grouped responses limit the normal cycle to seven requests.
    // Individual measurements remain reachable on incomplete groups, and
    // all distinct raw service blocks still occur in the periodic schedule.
    {
        int primary=0,extra=0;
        QSet<quint8> scheduledIds;
        QHash<quint8,int> counts;
        for(int round=0;round<84;++round){
            const auto plan=pollPlan(primary,extra);
            const auto scheduled=plan.mid(0,scheduledPollCount());
            const bool temperatures=scheduled.contains(0x00);
            QVariantMap complete,partial;
            decodeMeasurement(0x06,QByteArray::fromHex("61061557156201ce02300397"),&complete);
            decodeMeasurement(0x00,QByteArray::fromHex("61000db10db10dc808b80c070c070251108800fc08b8"),&complete);
            decodeMeasurement(0x06,QByteArray::fromHex("610615571562"),&partial);
            decodeMeasurement(0x0A,QByteArray::fromHex("610a23790de40c5f2411000000180396"),&partial);
            PollCoverage linked;linked.observe(true,false);
            QList<quint8> actual,expected=scheduled;
            for(int i=0;i<plan.size();++i){
                const auto id=plan.at(i);
                if(i<scheduledPollCount()){scheduledIds.insert(id);++counts[id];}
                if(i>=scheduledPollCount()&&(id==0x08||(temperatures&&(id==0x01||id==0x03))))expected<<id;
                if(ordinaryPollRequired(linked,i,scheduledPollCount(),false,id,partial,0,temperatures))actual<<id;
                ok&=require(ordinaryPollRequired(linked,i,scheduledPollCount(),false,id,complete,0,temperatures)==(i<scheduledPollCount()),
                    "226 full-page complete groups avoid extra fallbacks");
            }
            ok&=require(actual==expected,"226 partial groups request only missing fast fields and due temperatures");
            const auto prior=complete.value("_receipt_sequence").toULongLong();
            ok&=require(ordinaryPollRequired(linked,33,scheduledPollCount(),false,0x09,complete,prior,false)&&
                !ordinaryPollRequired(linked,33,scheduledPollCount(),false,0x01,complete,prior,false)&&
                ordinaryPollRequired(linked,33,scheduledPollCount(),false,0x01,complete,prior,true),
                "226 stale fast readings require fallback; temperatures only when due");
        }
        ok&=require(scheduledIds.size()==34&&counts[0x06]==84&&counts[0x0C]==84&&counts[0x0A]==84&&
            counts[0x00]==24&&counts[0x19]==24&&counts[0x09]==7&&primary==0&&extra==0,
            "226 all 34 blocks retained; fast groups prioritized over temperatures and faults");
    }
    // P01: exercise exactly the request decision used by Session::readCycle,
    // not just the list generator or the fallback predicate independently.
    {
        int position=0;
        for(int round=0;round<24;++round){
            const auto plan=overviewPollPlan(position);
            QVariantMap complete,partial;
            // Grouped replies supply every ordinary fallback field.
            decodeMeasurement(0x06,QByteArray::fromHex("61061557156201ce02300397"),&complete);
            decodeMeasurement(0x00,QByteArray::fromHex("61000db10db10dc808b80c070c070251108800fc08b8"),&complete);
            // Partial groups really supply MAP, coolant and RPM, not
            // throttle or intake. 0A is an alternate RPM source.
            decodeMeasurement(0x06,QByteArray::fromHex("610615571562"),&partial);
            decodeMeasurement(0x00,QByteArray::fromHex("61000db10db1"),&partial);
            decodeMeasurement(0x0A,QByteArray::fromHex("610a23790de40c5f2411000000180396"),&partial);
            PollCoverage linked,refused,silent;
            linked.observe(true,false);refused.observe(false,true);
            QList<quint8> normal,missing,negative,noLink;
            for(int i=0;i<plan.size();++i){
                const auto id=plan.at(i);
                if(ordinaryPollRequired(linked,i,overviewScheduledPollCount(),true,id,complete,0))normal<<id;
                if(ordinaryPollRequired(linked,i,overviewScheduledPollCount(),true,id,partial,0))missing<<id;
                if(ordinaryPollRequired(refused,i,overviewScheduledPollCount(),true,id,complete,0))negative<<id;
                if(ordinaryPollRequired(silent,i,overviewScheduledPollCount(),true,id,{},0))noLink<<id;
            }
            const auto scheduled=plan.mid(0,overviewScheduledPollCount());
            ok&=require(normal==scheduled&&negative==scheduled&&noLink==plan,
                "P01 grouped data needs exactly eleven scheduled reads; silence retains discovery");
            QList<quint8> expected=scheduled;
            for(int i=overviewScheduledPollCount();i<plan.size();++i)
                if(plan.at(i)==0x08||plan.at(i)==0x03)expected<<plan.at(i);
            ok&=require(missing==expected,
                "P01 partial reply adds only missing individual fields once, in all rotations");
            // A refused or failed group does not fabricate current data:
            // a previously received RPM must not suppress a new fallback.
            const auto before=complete.value("_receipt_sequence").toULongLong();
            ok&=require(ordinaryPollRequired(linked,33,overviewScheduledPollCount(),true,0x09,complete,before)&&
                ordinaryPollRequired(linked,33,scheduledPollCount(),false,0x09,complete,before),
                "P01/226 stale cache cannot substitute for a fast read on either page policy");
        }
    }
    {
        QVariantMap samples;
        decodeMeasurement(0x0a,QByteArray::fromHex("610a27100000"),&samples);
        decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&samples);
        const auto at=MemsStructuredSample::receivedAt(samples,"lambda_feedback_percent");
        ok&=require(MemsStructuredSample::fieldAvailableForDisplay(samples,"lambda_o2_raw",at+20000)&&
            !MemsStructuredSample::fieldFresh(samples,"lambda_feedback_percent",at+20000),
            "passive received value survives rotation, not fresh for diagnosis");
        decodeMeasurement(0x0a,QByteArray::fromHex("610a2710"),&samples);
        ok&=require(samples.contains("lambda_o2_raw")&&
            !MemsStructuredSample::fieldAvailableForDisplay(samples,"lambda_o2_raw",at+20000)&&
            !MemsStructuredSample::fieldFresh(samples,"lambda_o2_raw",at),
            "shorter reply invalidates only omitted fields, preserves history");
        ok&=require(MemsStructuredSample::fieldAvailableForDisplay(samples,"lambda_feedback_percent",at+20000)&&
            MemsStructuredSample::fieldAvailableForDisplay(samples,"rpm",at+20000),
            "other fields remain independent");
        const auto sequence=samples.value("_receipt_sequence"),stamp=samples.value("_received_at");
        beginMeasurementAttempt(&samples,0x0a);
        ok&=require(!MemsStructuredSample::fieldAvailableForDisplay(samples,"lambda_feedback_percent",at+20000)&&
            MemsStructuredSample::fieldAvailableForDisplay(samples,"rpm",at+20000)&&
            samples.value("_receipt_sequence")==sequence&&samples.value("_received_at")==stamp,
            "timeout or refusal changes availability, never receipt timestamp");
        decodeMeasurement(0x0a,QByteArray::fromHex("610a27100000"),&samples);
        ok&=require(MemsStructuredSample::fieldAvailableForDisplay(samples,"lambda_o2_raw",at+20000)&&
            samples.value("lambda_o2_raw").toInt()==0,"zero restored on actual reply");
        const auto record=MemsStructuredSample::readReceivedEvidenceJson(MemsStructuredSample::receivedEvidenceJson(samples));
        ok&=require(record.value("_measurement_available").toMap()==samples.value("_measurement_available").toMap(),
            "acquisition metadata retained in existing journal");
    }
    {
        using namespace TestBook2JSensors;
        ok&=require(coilOrder(4)==QList<int>({1,2})&&coilOrder(6)==QList<int>({3,1,2})&&coilOrder(5).isEmpty(),
            "DDBR5913 two/three coil sequence");
        QVariantMap coilReport{{"routine_return_confirmed",true}};
        for(int charge:{-1,0,1299,1300,1301,8399,8400,8401}){
            coilReport.insert("coil_testbook_result",QVariantMap{{"read_state","received"},{"charge_testbook_us",charge}});
            int observed=0;
            ok&=require(coilChargeVerdict(coilReport,&observed)==(charge>=1300&&charge<=8400?Verdict::Within:Verdict::Outside)&&observed==charge,
                "DDBR5913 exact constructor charge limits");
        }
        coilReport.insert("coil_testbook_result",QVariantMap{{"read_state","no_response"},{"charge_testbook_us",3000}});
        ok&=require(coilChargeVerdict(coilReport)==Verdict::Incomplete,"DDBR5913 missing result cannot pass");
        coilReport.insert("coil_testbook_result",QVariantMap{{"read_state","received"},{"charge_testbook_us",3000}});
        coilReport.insert("interrupted",true);
        ok&=require(coilChargeVerdict(coilReport)==Verdict::Incomplete,"DDBR5913 interrupted result cannot pass");
        Series s;s.begin(10);
        s.add({99,1000,10});
        for(int i=0;i<=10;++i)s.add({40,1000+i*1000,qulonglong(11+i)});
        s.add({99,11000,21});
        ok&=require(s.count==11&&s.mean()==40&&mapVerdict(s,Vehicle::Mini,MapFault::Clear,11000)==Verdict::Within,"TestBook MAP: fresh distinct receipts, 10 seconds, Mini limits");
        ok&=require(mapVerdict(s,Vehicle::Mini,MapFault::Present,11000)==Verdict::Incomplete&&mapVerdict(s,Vehicle::Mini,MapFault::Clear,15000)==Verdict::Incomplete,"TestBook MAP: fault or stale result inhibits");
        Series wide;wide.add({46,1000,1});for(int i=1;i<=10;++i)wide.add({46,1000+i*1000,qulonglong(i+1)});
        ok&=require(mapVerdict(wide,Vehicle::Mini,MapFault::Clear,11000)==Verdict::Within&&mapVerdict(wide,Vehicle::R3R8,MapFault::Clear,11000)==Verdict::Outside,"TestBook MAP: vehicle-dependent reference");
        // DDBR3902 mileage-specific MAP limits: exact inclusive boundaries.
        const auto checkMapBand=[&](Vehicle vehicle,MileageBand band,double low,double high){
            double actualLow=0,actualHigh=0;mapLimits(vehicle,actualLow,actualHigh,band);
            bool pass=actualLow==low&&actualHigh==high;
            for(double value : {low-1,low,low+1,high-1,high,high+1}){
                Series sample;
                for(int i=0;i<=10;++i)sample.add({value,1000+i*1000,qulonglong(i+1)});
                pass=pass&&mapVerdict(sample,vehicle,MapFault::Clear,11000,band)==
                    (value>=low&&value<=high?Verdict::Within:Verdict::Outside);
            }
            return pass;
        };
        ok&=require(checkMapBand(Vehicle::Mini,MileageBand::Under100,32,48)&&
            checkMapBand(Vehicle::Mini,MileageBand::From100To500,32,48)&&
            checkMapBand(Vehicle::Mini,MileageBand::Over500,29,44),"DDBR3902 Mini mileage MAP bands");
        ok&=require(checkMapBand(Vehicle::PR3,MileageBand::Under100,34,44)&&
            checkMapBand(Vehicle::PR3,MileageBand::From100To500,32,42)&&
            checkMapBand(Vehicle::PR3,MileageBand::Over500,30,40),"DDBR3902 PR3 mileage MAP bands");
        ok&=require(checkMapBand(Vehicle::R17KV6,MileageBand::Over500,30,50)&&
            checkMapBand(Vehicle::R3R8,MileageBand::Over500,34,44),"DDBR5101 preserves existing KV6 and R3R8 limits");
        ThrottleSweep t;t.add({0,1000,1});t.add({84.5,2000,2});t.add({0,2500,3});
        ok&=require(throttleVerdict(t,true,2500)==Verdict::Outside&&throttleVerdict(t,false,2500)==Verdict::Incomplete&&
            throttleObservation(t,true,2500)==ThrottleObservation::NotFullyOpened,"DDBR5704 documented minimum 85 degrees and incomplete cycle");
        ThrottleSweep fixed;fixed.add({90,1000,1});fixed.add({90,2000,2});
        ok&=require(throttleObservation(fixed,true,2000)==ThrottleObservation::NoMovement&&
            throttleVerdict(fixed,true,2000)==Verdict::Outside,"DDBR5704 fixed high angle cannot pass");
        ok&=require(throttleObservation(fixed,false,2000)==ThrottleObservation::Incomplete&&
            throttleObservation(fixed,true,6000)==ThrottleObservation::Incomplete,"DDBR5704 unconfirmed or stale sweep cannot diagnose no movement");
        ThrottleSweep fixedLow;fixedLow.add({0,1000,1});fixedLow.add({0,2000,2});
        ok&=require(throttleObservation(fixedLow,true,2000)==ThrottleObservation::NoMovement,"DDBR5704 fixed low angle is distinct from limited travel");
        ThrottleSweep nearLimit;nearLimit.add({0,1000,1});nearLimit.add({84.99,2000,2});nearLimit.add({0,2500,3});
        ok&=require(throttleObservation(nearLimit,true,2500)==ThrottleObservation::NotFullyOpened,"DDBR5704 84.99 is below documented 85 degree minimum");
        t.add({85,3000,4});
        ok&=require(throttleVerdict(t,true,3000)==Verdict::Incomplete,"DDBR5704 new opening requires subsequent release");
        t.add({0,4000,5});
        ok&=require(throttleVerdict(t,true,4000)==Verdict::Within,"TestBook TPS: maximum 85 degrees");
        t.add({90,8000,6});ok&=require(t.interrupted&&throttleVerdict(t,true,8000)==Verdict::Incomplete,"TestBook TPS: acquisition gap rejected");
        ThrottleSweep up;up.begin(10);up.add({0,1000,11});up.add({90,2000,12});
        up.add({0,2200,12});
        ok&=require(throttleVerdict(up,true,2200)==Verdict::Incomplete&&!up.releaseObserved,"DDBR5704 opening only and duplicate release cannot pass");
        up.add({90,2500,13});up.add({0,3000,14});
        ok&=require(throttleVerdict(up,true,3000)==Verdict::Within,"DDBR5704 opening plateau followed by release");
        up.begin(14);up.add({90,4000,15});up.add({0,4500,16});
        ok&=require(throttleVerdict(up,true,4500)==Verdict::Incomplete&&!up.openingObserved,"DDBR5704 reset and release-only capture cannot pass");
        up.add({90,5000,17});up.add({0,5500,18});
        ok&=require(throttleVerdict(up,true,5500)==Verdict::Within,"DDBR5704 complete later sweep after initial release");
        ThrottleSweep initialHigh;initialHigh.add({90,1000,1});initialHigh.add({0,1500,2});initialHigh.add({30,2000,3});initialHigh.add({0,2500,4});
        ok&=require(initialHigh.maximum==90&&initialHigh.openingMaximum==30&&throttleObservation(initialHigh,true,2500)==ThrottleObservation::Incomplete,"DDBR5704 initial high value cannot validate a limited observed opening");
        initialHigh.add({85,3000,5});initialHigh.add({0,3500,6});
        ok&=require(initialHigh.openingMaximum==85&&throttleVerdict(initialHigh,true,3500)==Verdict::Within,"DDBR5704 later observed full opening resolves initial high ambiguity");
        initialHigh.begin(6);initialHigh.add({0,4000,7});initialHigh.add({90,4500,7});initialHigh.add({40,5000,8});initialHigh.add({0,5500,9});
        ok&=require(initialHigh.openingMaximum==40&&throttleObservation(initialHigh,true,5500)==ThrottleObservation::NotFullyOpened,"DDBR5704 reset and duplicate high receipt cannot contaminate the opening maximum");
    }
    {
        QVariantMap v;
        decodeMeasurement(0x0c,QByteArray::fromHex("610c0000000003e8000007d000000000000003e80000"),&v);
        auto now=QDateTime::currentMSecsSinceEpoch();
        auto spread=Mems2JWorkshop::compare(v,now,true);
        ok&=require(spread.complete&&spread.count==4&&spread.minimum==0&&spread.maximum==2&&spread.difference()==2,"workshop: four same-packet injection slots, real zero");
        beginMeasurementAttempt(&v,0x0c);
        ok&=require(!Mems2JWorkshop::compare(v,now,true).complete,"workshop: failed group not reused");
        QByteArray six=QByteArray::fromHex("610c0000000003e8000007d000000000000003e800000bb800000fa00000");
        decodeMeasurement(0x0c,six,&v);
        now=QDateTime::currentMSecsSinceEpoch();
        spread=Mems2JWorkshop::compare(v,now,true);
        ok&=require(six.size()==30&&spread.complete&&spread.count==6&&spread.maxSlot==6&&spread.maximum==4,"workshop: six logical injection slots");
        decodeMeasurement(0x0c,six.left(22),&v);
        now=QDateTime::currentMSecsSinceEpoch();
        ok&=require(Mems2JWorkshop::compare(v,now,true).count==4,"workshop: no mixing former six-slot values");
        decodeMeasurement(0x0b,QByteArray::fromHex("610b03e807d0000000000000000000"),&v);
        now=QDateTime::currentMSecsSinceEpoch();
        spread=Mems2JWorkshop::compare(v,now,false);
        ok&=require(spread.complete&&spread.count==2&&spread.difference()==2,"workshop: two charge channels");
        ok&=require(!Mems2JWorkshop::compare(v,now+4000,false).complete,"workshop: stale comparison rejected");
        decodeMeasurement(0x14,QByteArray::fromHex("611408"),&v);
        decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&v);
        now=QDateTime::currentMSecsSinceEpoch();
        ok&=require(Mems2JWorkshop::starting(v,now)==Mems2JWorkshop::StartEvidence::RpmZero,"workshop: cranking with zero received speed");
        decodeMeasurement(0x14,QByteArray::fromHex("611408"),&v);
        decodeMeasurement(0x09,QByteArray::fromHex("610900c8"),&v);
        decodeMeasurement(0x11,QByteArray::fromHex("611101"),&v);
        now=QDateTime::currentMSecsSinceEpoch();
        ok&=require(Mems2JWorkshop::starting(v,now)==Mems2JWorkshop::StartEvidence::PrimaryNotSynchronized,"workshop: missing primary sync");
        decodeMeasurement(0x14,QByteArray::fromHex("611408"),&v);
        decodeMeasurement(0x09,QByteArray::fromHex("610900c8"),&v);
        decodeMeasurement(0x11,QByteArray::fromHex("611100"),&v);
        now=QDateTime::currentMSecsSinceEpoch();
        ok&=require(Mems2JWorkshop::starting(v,now)==Mems2JWorkshop::StartEvidence::PrimarySynchronized,"workshop: sync received");
        Mems2JWorkshop::StartHistory history;history.observe(v,now);
        const auto previous=history.sequence;
        decodeMeasurement(0x14,QByteArray::fromHex("611400"),&v);
        history.observe(v,QDateTime::currentMSecsSinceEpoch());
        ok&=require(history.sequence==previous&&history.evidence==Mems2JWorkshop::StartEvidence::PrimarySynchronized,"workshop: preserve last starting observation after release");
        decodeMeasurement(0x14,QByteArray::fromHex("611408"),&v);
        ok&=require(Mems2JWorkshop::starting(v,QDateTime::currentMSecsSinceEpoch())==Mems2JWorkshop::StartEvidence::Unavailable,"workshop: refuse prior RPM");
        history.reset();ok&=require(!history.at&&!history.sequence,"workshop: session history reset");
        using namespace Mems2JAcquisition;
        QSet<quint8> coverage;
        for(unsigned cycle=0;cycle<12;++cycle){
            const auto plan=scopedPollPlan(Workshop,cycle,true);
            QSet<quint8> unique;
            for(quint8 id:plan.ids){unique.insert(id);coverage.insert(id);}
            ok&=require(plan.ids.mid(plan.ids.size()-3)==QList<quint8>({0x14,0x09,0x11})&&plan.ids.contains(0x0B)&&plan.ids.contains(0x0C)&&plan.ids.contains(0x19)&&plan.scheduled==plan.ids.size()&&unique.size()==plan.ids.size(),"workshop: complete sequential starting reads and both channel groups");
        }
        int p=0,e=0;for(quint8 id:pollPlan(p,e))ok&=require(coverage.contains(id),"workshop: no loss of full ordinary coverage");
        ok&=require(requestedScope(Workshop,true)==Workshop&&ramRequired(Workshop)&&coverage==scopedOrdinarySources(Workshop),"workshop: page and recording keep full coverage");
    }
    {
        using namespace TestBook2JSensors;
        QVariantMap v;CrankObservation test;
        test.begin(0);
        const auto sample=[&](const char *state,const char *speed,const char *sync){
            decodeMeasurement(0x14,QByteArray::fromHex(state),&v);
            decodeMeasurement(0x09,QByteArray::fromHex(speed),&v);
            decodeMeasurement(0x11,QByteArray::fromHex(sync),&v);
            test.observe(v,QDateTime::currentMSecsSinceEpoch());
        };
        sample("611400","61090000","611101");
        ok&=require(test.verdict(true)==CrankVerdict::Incomplete,"CKP: stopped engine is not a failure");
        sample("611408","61090000","611101");
        sample("611408","61090000","611101");
        ok&=require(test.verdict(true)==CrankVerdict::NoSpeed&&test.verdict(false)==CrankVerdict::Incomplete,"CKP: repeated zero with confirmed rotation");
        test.begin(v.value("_receipt_sequence").toULongLong());
        sample("611408","610900c8","611101");
        sample("611408","610900c8","611101");
        ok&=require(test.verdict(true)==CrankVerdict::NoPrimarySync,"CKP: speed without primary sync");
        sample("611410","61090384","611100");
        ok&=require(test.verdict(true)==CrankVerdict::SyncObserved,"CKP: speed and sync observed");
        sample("611410","61090384","611101");
        ok&=require(test.verdict(true)==CrankVerdict::SyncLossObserved,"CKP: loss during rotation");
        const int before=test.samples;
        test.observe(v,QDateTime::currentMSecsSinceEpoch());
        ok&=require(test.samples==before,"CKP: cached sample not counted twice");
        test.begin(v.value("_receipt_sequence").toULongLong());
        for(int i=0;i<4;++i)sample("611408","610900c8","611102");
        ok&=require(test.constructorSamples==4&&test.constructorMinimum==1&&
            constructorCrankVerdict(false,test.constructorSamples,test.constructorMinimum,false,0)==ConstructorCrankVerdict::CrankPassed,
            "CKP: four distinct cranking receipts select manufacturer branch");
        sample("611410","61090384","611104");
        sample("611410","61090384","611100");
        ok&=require(test.constructorReceived4052&&test.constructorLast4052==1&&
            constructorCrankVerdict(test.engineStartedObserved,test.constructorSamples,test.constructorMinimum,
                test.constructorReceived4052,test.constructorLast4052)==ConstructorCrankVerdict::CrankPassed,
            "CKP: CHECKSYNC preserves first started receipt");
        test.begin(v.value("_receipt_sequence").toULongLong());
        sample("611410","61090384","611100");
        sample("611410","61090384","611104");
        ok&=require(test.constructorReceived4052&&test.constructorLast4052==0&&
            constructorCrankVerdict(true,0,0,true,test.constructorLast4052)==ConstructorCrankVerdict::IntermittentFault,
            "CKP: later positive receipt cannot erase initial constructor fault");
    }
    {
        using namespace TestBook2JSensors;
        ok&=require(constructorCrankVerdict(false,4,1,false,0)==ConstructorCrankVerdict::CrankPassed&&
            constructorCrankVerdict(false,4,0,false,0)==ConstructorCrankVerdict::CrankFailed&&
            constructorCrankVerdict(false,3,1,false,0)==ConstructorCrankVerdict::Incomplete&&
            constructorCrankVerdict(true,0,0,true,1)==ConstructorCrankVerdict::CrankPassed&&
            constructorCrankVerdict(true,0,0,true,0)==ConstructorCrankVerdict::IntermittentFault,
            "DDBR5305 exact branch table and minimum sample count");
        for(int raw=0;raw<8;++raw){
            QVariantMap sample;
            QByteArray packet=QByteArray::fromHex("611100");packet[2]=char(raw);
            decodeMeasurement(0x11,packet,&sample);
            int a=-1,b=-1;qulonglong seq=0;
            ok&=require(constructorCrankRaw(sample,QDateTime::currentMSecsSinceEpoch(),a,b,seq)&&
                a==((raw&2)?1:0)&&b==((raw&4)?1:0),"DDBR5305 4051/4052 exact raw masks");
        }
        {
            QVariantMap sample;
            decodeMeasurement(0x11,QByteArray::fromHex("611106"),&sample);
            const auto now=QDateTime::currentMSecsSinceEpoch();
            int a=-1,b=-1;qulonglong seq=0;
            ok&=require(constructorCrankRaw(sample,now,a,b,seq)&&a==1&&b==1,
                "DDBR5305 coherent raw receipt accepted");
            const auto reject=[&](const QVariantMap &bad,const char *label){
                int first=-1,second=-1;qulonglong receipt=0;
                ok&=require(!constructorCrankRaw(bad,now,first,second,receipt)&&
                    first==-1&&second==-1&&receipt==0,label);
            };
            const auto changed=[&](const QString &mapKey,const QString &key,const QVariant &value){
                QVariantMap bad=sample;
                auto fields=bad.value(mapKey).toMap();
                fields.insert(key,value);bad.insert(mapKey,fields);return bad;
            };
            reject(changed("_measurement_block_available","11",false),"DDBR5305 unavailable retained block rejected");
            reject(changed("_measurement_packets_at","11",now-60000),"DDBR5305 expired raw packet rejected");
            reject(changed("_measurement_packets_at","11",now+60000),"DDBR5305 future raw packet rejected");
            reject(changed("_measurement_packets_sequence","11",qulonglong(seq+1)),"DDBR5305 mismatched raw receipt rejected");
            reject(changed("_measurement_sources","secondary_sync",0x09),"DDBR5305 wrong secondary source rejected");
            reject(changed("_measurement_sources","sync_loss_logged",0x09),"DDBR5305 wrong loss source rejected");
            reject(changed("_measurement_packets","11",QByteArray::fromHex("611100")),"DDBR5305 inconsistent raw bits rejected");
        }
        // DDBR4301: exact vehicle references and new consecutive receipts.
        {
            int coolant=0,oil=0;
            ok&=require(warmupTargets(0,coolant,oil)&&coolant==85&&oil==88&&
                warmupTargets(1,coolant,oil)&&coolant==88&&oil==70&&
                warmupTargets(2,coolant,oil)&&coolant==85&&oil==80&&
                !warmupTargets(-1,coolant,oil),"DDBR4301 vehicle references");
            const auto start=QDateTime::currentMSecsSinceEpoch();
            QVariantMap sample;
            decodeMeasurement(0x14,QByteArray::fromHex("611410"),&sample);
            decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&sample);
            decodeMeasurement(0x01,QByteArray::fromHex("61010dfe"),&sample); // 85.0 C
            decodeMeasurement(0x02,QByteArray::fromHex("61020e1c"),&sample); // 88.0 C
            const auto now=QDateTime::currentMSecsSinceEpoch();
            WarmupObservation observation;
            ok&=require(warmupCycle(sample,now,0,start,observation)&&observation.targetsReached(85,88)&&
                !observation.targetsReached(88,88),"DDBR4301 exact inclusive thresholds");
            ok&=require(!warmupCycle(sample,now,sample.value("_receipt_sequence").toULongLong(),start,observation),
                "DDBR4301 stale pre-test cycle rejected");
            auto partial=sample;auto availability=partial.value("_measurement_available").toMap();
            availability.insert("oil_c",false);partial.insert("_measurement_available",availability);
            ok&=require(warmupCycle(partial,now,0,start,observation)&&observation.coolantReceived&&
                !observation.oilReceived&&!observation.targetsReached(85,88),"DDBR4301 missing oil cannot pass");
            partial=sample;partial.insert("coolant_c",90.0);
            ok&=require(warmupCycle(partial,now,0,start,observation)&&!observation.coolantReceived&&
                !observation.targetsReached(85,88),"DDBR4301 inconsistent decoded word cannot pass");
            partial=sample;auto packets=partial.value("_measurement_packets").toMap();
            packets.insert("14",QByteArray::fromHex("611400"));partial.insert("_measurement_packets",packets);
            ok&=require(!warmupCycle(partial,now,0,start,observation),"DDBR4301 contradictory engine-running packet rejected");
            partial=sample;partial.insert("_terminal_receipt",true);
            ok&=require(!warmupCycle(partial,now,0,start,observation),"DDBR4301 terminal evidence rejected");
            partial=sample;decodeMeasurement(0x02,QByteArray::fromHex("61020e1b"),&partial);
            ok&=require(warmupCycle(partial,now,0,start,observation)&&!observation.oilReceived&&
                !observation.targetsReached(85,88),"DDBR4301 oil from another cycle rejected");
            WarmupProgress progress;
            WarmupObservation cold; cold.coolantReceived=true;cold.oilReceived=true;
            cold.coolant={84.9,now,1};cold.oil={90.0,now,2};
            ok&=require(!progress.observe(cold,85,88,0,now)&&!progress.coolantReached,"DDBR4301 coolant first");
            cold.coolant.value=85.0;cold.oil.value=87.9;
            ok&=require(!progress.observe(cold,85,88,1000,now)&&progress.coolantReached&&progress.oilReadAfterMs==241000,
                "DDBR4301 cold oil starts 240-second interval");
            cold.oil.value=88.0;cold.oil.sequence=3;
            ok&=require(!progress.observe(cold,85,88,240999,now),"DDBR4301 no early acceptance");
            cold.oil.sequence=2;
            ok&=require(!progress.observe(cold,85,88,241000,now),"DDBR4301 old oil receipt rejected");
            cold.oil.sequence=3;cold.oilReceived=false;
            ok&=require(!progress.observe(cold,85,88,241000,now),"DDBR4301 missing post-wait oil cannot pass");
            cold.oilReceived=true;cold.oil.at=now-1;
            ok&=require(!progress.observe(cold,85,88,241000,now),"DDBR4301 queued pre-deadline oil rejected");
            cold.oil.at=now+1;
            ok&=require(!progress.observe(cold,85,88,241000,now),"DDBR4301 future oil timestamp rejected");
            cold.oil.at=now;
            ok&=require(progress.observe(cold,85,88,241000,now),"DDBR4301 exact delay boundary");
            ok&=require(!warmupMissingData(15000,0,0,false),"DDBR4301 no timeout at exact coolant boundary");
            ok&=require(QByteArray(warmupMissingData(15001,0,15001,false))=="coolant_receipt_timeout","DDBR4301 missing coolant guard");
            ok&=require(!warmupMissingData(250000,249999,0,false),"DDBR4301 oil guard not armed before coolant target");
            ok&=require(!warmupMissingData(250000,249999,235000,true),"DDBR4301 exact oil guard boundary");
            ok&=require(QByteArray(warmupMissingData(250001,250000,235000,true))=="oil_receipt_timeout","DDBR4301 missing oil guard");
            ok&=require(!warmupMissingData(900000,899999,899998,true),"DDBR4301 no global warm-up timeout");
            WarmupProgress alreadyHot;
            ok&=require(alreadyHot.observe(cold,85,88,0,now)&&alreadyHot.oilReadAfterMs<0,"DDBR4301 already hot no artificial delay");
            const auto plan=scopedPollPlan(Mems2JAcquisition::WorkshopWarmup,1,true);
            ok&=require(plan.ids==QList<quint8>({0x14,0x09,0x01,0x02})&&
                !Mems2JAcquisition::ramRequired(Mems2JAcquisition::WorkshopWarmup),"DDBR4301 targeted warmup acquisition");
        }
        // DDBR5300: global 4050 is the raw bit, not inverted primary_sync.
        for(int raw=0;raw<8;++raw){
            QVariantMap sample;
            const auto start=QDateTime::currentMSecsSinceEpoch();
            decodeMeasurement(0x14,QByteArray::fromHex("611410"),&sample);
            decodeMeasurement(0x09,QByteArray::fromHex("61090384"),&sample);
            QByteArray packet=QByteArray::fromHex("611100");packet[2]=char(raw);
            decodeMeasurement(0x11,packet,&sample);
            int cam=-1;double rpm=0;
            const auto now=QDateTime::currentMSecsSinceEpoch();
            ok&=require(constructorCamCycle(sample,now,0,start,cam,rpm)&&cam==(raw&1)&&rpm==900,
                "DDBR5300: fresh 4050 raw bit and running RPM");
            ok&=require(!constructorCamCycle(sample,now,sample.value("_receipt_sequence").toULongLong(),start,cam,rpm),
                "DDBR5300: pre-test sample rejected");
            decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&sample);
            ok&=require(!constructorCamCycle(sample,now,0,start,cam,rpm),"DDBR5300: stopped or nonconsecutive cycle rejected");
        }
        // Independently exercise valid consecutive cycles at the RPM
        // boundary and inconsistent/invalid retained packet evidence.
        {
            const auto start=QDateTime::currentMSecsSinceEpoch();
            const auto makeCycle=[](const char *state,const char *speed){
                QVariantMap sample;
                decodeMeasurement(0x14,QByteArray::fromHex(state),&sample);
                decodeMeasurement(0x09,QByteArray::fromHex(speed),&sample);
                decodeMeasurement(0x11,QByteArray::fromHex("611100"),&sample);
                return sample;
            };
            const auto valid=makeCycle("611410","61090258");
            const auto low=makeCycle("611410","61090257");
            const auto stopped=makeCycle("611400","61090384");
            const auto now=QDateTime::currentMSecsSinceEpoch();
            int cam=-1;double rpm=0;
            const auto accepts=[&](const QVariantMap &s){return constructorCamCycle(s,now,0,start,cam,rpm);};
            ok&=require(accepts(valid)&&cam==0&&rpm==600,"DDBR5300: 600 RPM boundary accepted");
            ok&=require(!accepts(low),"DDBR5300: consecutive 599 RPM cycle rejected");
            ok&=require(!accepts(stopped),"DDBR5300: consecutive non-running cycle rejected");
            // DDBR3906 CHECKSPEED1 is distinct from the standalone cam observation.
            const auto above=makeCycle("611410","61090259");
            int runningCam=-1;double runningRpm=0;
            const auto acceptsRunning=[&](const QVariantMap &s){return constructorRunningCycle(s,QDateTime::currentMSecsSinceEpoch(),0,start,runningCam,runningRpm);};
            ok&=require(!acceptsRunning(low)&&!acceptsRunning(valid)&&runningCam==-1&&runningRpm==0,
                "DDBR3906: 599 and 600 RPM do not qualify or latch a result");
            ok&=require(acceptsRunning(above)&&runningCam==0&&runningRpm==601,
                "DDBR3906: 601 RPM and fresh synchronization qualify");
            ok&=require(!acceptsRunning(stopped),"DDBR3906: stopped state still rejected");
            auto terminalRunning=above;terminalRunning.insert("_terminal_receipt",true);
            ok&=require(!acceptsRunning(terminalRunning),"DDBR3906: terminal receipt still rejected");
            for(const auto &key:QStringList{"14","09","11"}){
                auto sample=valid;
                auto blocks=sample.value("_measurement_block_available").toMap();
                blocks.insert(key,false);sample.insert("_measurement_block_available",blocks);
                ok&=require(!accepts(sample),"DDBR5300: unavailable raw block rejected");
                sample=valid;
                auto sequences=sample.value("_measurement_packets_sequence").toMap();
                sequences.insert(key,0);sample.insert("_measurement_packets_sequence",sequences);
                ok&=require(!accepts(sample),"DDBR5300: unrelated raw receipt rejected");
                sample=valid;
                auto times=sample.value("_measurement_packets_at").toMap();
                times.insert(key,start-1);sample.insert("_measurement_packets_at",times);
                ok&=require(!accepts(sample),"DDBR5300: pre-test raw packet rejected");
                sample=valid;
                auto packets=sample.value("_measurement_packets").toMap();
                packets.insert(key,QByteArray::fromHex("6100"));sample.insert("_measurement_packets",packets);
                ok&=require(!accepts(sample),"DDBR5300: wrong or truncated raw packet rejected");
            }
            auto inconsistent=valid;inconsistent.insert("primary_sync",0);
            ok&=require(!accepts(inconsistent),"DDBR5300: inconsistent decoded synchronization rejected");
            auto terminal=valid;terminal.insert("_terminal_receipt",true);
            ok&=require(!accepts(terminal),"DDBR5300: terminal receipt rejected");
        }
        for(int raw=0;raw<256;++raw){
            QVariantMap result;QByteArray packet=QByteArray::fromHex("73c800");packet[2]=char(raw);
            const auto expected=raw==0?"TESTPASSED":raw==1?"ROMFAULT":raw==4?"ADCFAULT":raw==5?"BOTHFAULTS":"DISPFAULT";
            ok&=require(appendEcuSelfTest2JReply(packet,&result)&&result.value("ecu_self_test_testbook_result").toString()==QString::fromLatin1(expected),
                "DDBR4406 all result bytes select original branches");
        }
    }
    {
        using namespace Mems2JAcquisition;
        for(unsigned c=0;c<12;++c){
            const auto p=scopedPollPlan(WorkshopCrank,c,true);
            ok&=require(p.ids.mid(p.ids.size()-3)==QList<quint8>({0x14,0x09,0x11})&&p.scheduled==p.ids.size()&&
                p.ids.size()==(c%4==0?4:3)&&!ramRequired(WorkshopCrank),"CKP transient scope provides ordered starting reads");
        }
        ok&=require(iacForceRequest(102,360)==QByteArray::fromHex("30b2ff0066")&&
            iacForceRequest(362,360).isEmpty()&&iacReleaseRequest()==QByteArray::fromHex("30b2000000"),
            "DDBR5201 absolute half-step word and explicit release");
    }
    {
        using namespace TestBook2JSensors;
        {
            for(int raw: {0,2,8,10}){
                QVariantMap sample;
                QByteArray packet=QByteArray::fromHex("610f00");packet[2]=char(raw);
                Mems2JProtocol::decodeMeasurement(0x0f,packet,&sample);
                const auto now=QDateTime::currentMSecsSinceEpoch();
                for(bool ignition: {false,true}){
                    Reading actual;
                    const QString key=ignition?QStringLiteral("ignition_on"):QStringLiteral("ac_requested");
                    ok&=require(switchReading(sample,ignition,now,actual)&&
                        actual.value==((raw&(ignition?2:8))?1:0),"TestBook switch coherent bit");
                    const auto reject=[&](const QString &mapKey,const QString &field,const QVariant &value){
                        auto bad=sample;
                        auto fields=bad.value(mapKey).toMap();
                        fields.insert(field,value);bad.insert(mapKey,fields);
                        Reading untouched{7,42,99};
                        return !switchReading(bad,ignition,now,untouched)&&
                            untouched.value==7&&untouched.at==42&&untouched.sequence==99;
                    };
                    ok&=require(reject("_measurement_sources",key,0x14),"TestBook switch wrong source");
                    ok&=require(reject("_measurement_block_available","0F",false),"TestBook switch unavailable block");
                    ok&=require(reject("_measurement_packets_at","0F",now-60000),"TestBook switch stale packet");
                    ok&=require(reject("_measurement_packets_at","0F",actual.at+1),"TestBook switch later packet");
                    ok&=require(reject("_measurement_packets_sequence","0F",qulonglong(actual.sequence+1)),"TestBook switch wrong sequence");
                    QByteArray different=packet;different[2]=char(raw^(ignition?2:8));
                    ok&=require(reject("_measurement_packets","0F",different),"TestBook switch inconsistent bit");
                    ok&=require(reject("_measurement_packets","0F",QByteArray::fromHex("610f")),"TestBook switch short packet");
                }
            }
        }
        Series one;one.begin(1);one.add({0,1000,2});
        ok&=require(switchVerdict(one,false,1)==Verdict::Within&&switchVerdict(one,false,2)==Verdict::Incomplete,"TestBook 5702/4702 distinct receipt count");
        one.add({1,2000,3});
        ok&=require(switchVerdict(one,false,2)==Verdict::Indeterminate,"TestBook 4702 intermittent state");
        Series wrong;wrong.begin(0);wrong.add({1,1000,1});wrong.add({1,1500,2});
        ok&=require(switchVerdict(wrong,false,2)==Verdict::Outside,"TestBook switch incorrect state");
        ok&=require(!switchWindowContains({0,999,1},1000,1000)&&switchWindowContains({0,1000,2},1000,1000)&&
            switchWindowContains({0,2000,3},1000,1000)&&!switchWindowContains({0,2001,4},1000,1000),
            "TestBook switch receipt window boundaries");
        Series switchTimed;switchTimed.begin(5);switchTimed.add({0,1100,6});switchTimed.add({0,1200,6});
        ok&=require(!switchWindowComplete(switchTimed,1000,1000),"TestBook switch duplicate cannot complete window");
        switchTimed.add({0,1600,7});
        ok&=require(switchWindowComplete(switchTimed,1000,1000),"TestBook switch fresh receipts span window");
        Series late;late.begin(0);late.add({0,1600,1});late.add({0,1900,2});
        ok&=require(!switchWindowComplete(late,1000,1000),"TestBook switch late start incomplete");
        switchTimed.interrupted=true;
        ok&=require(!switchWindowComplete(switchTimed,1000,1000),"TestBook switch interrupted window incomplete");
        QVariantMap restarted{{"link_closed",true},{"link_reinitialized",true},{"engine_stopped",true},
            {"phase2_complete",true},{"count",2},{"minimum",1},{"maximum",1}};
        {
            const auto plan=Mems2JProtocol::scopedPollPlan(Mems2JAcquisition::WorkshopPowerdownRead,4,true);
            ok&=require(plan.ids==QList<quint8>({0x15})&&plan.scheduled==1&&!Mems2JAcquisition::ramRequired(Mems2JAcquisition::WorkshopPowerdownRead),"DDBR7910 passive request read only");
            QVariantMap sample;
            Reading req;
            const auto since=QDateTime::currentMSecsSinceEpoch();
            Mems2JProtocol::decodeMeasurement(0x15,QByteArray::fromHex("61150001"),&sample);
            const auto base=sample.value("_receipt_sequence").toULongLong();
            ok&=require(powerdownRequestReading(sample,QDateTime::currentMSecsSinceEpoch(),0,since,req)&&req.value==1,"21/15 powerdown request active");
            ok&=require(!powerdownRequestReading(sample,QDateTime::currentMSecsSinceEpoch(),base,since,req),"21/15 cached request rejected");
            Mems2JProtocol::decodeMeasurement(0x15,QByteArray::fromHex("61150000"),&sample);
            ok&=require(powerdownRequestReading(sample,QDateTime::currentMSecsSinceEpoch(),base,since,req)&&req.value==0,"21/15 powerdown request inactive");
            const auto rejectChanged=[&](const QString &meta,const QString &key,const QVariant &value){
                auto changed=sample;
                auto fields=changed.value(meta).toMap();
                fields.insert(key,value);changed.insert(meta,fields);
                Reading untouched{7,42,99};
                return !powerdownRequestReading(changed,QDateTime::currentMSecsSinceEpoch(),base,since,untouched)&&
                    untouched.value==7&&untouched.at==42&&untouched.sequence==99;
            };
            ok&=require(rejectChanged("_measurement_sources","output_request_extended_powerdown",0x14),"21/15 wrong source rejected");
            ok&=require(rejectChanged("_measurement_block_available","15",false),"21/15 invalidated block rejected");
            ok&=require(rejectChanged("_measurement_packets_at","15",since-1),"21/15 old packet timestamp rejected");
            ok&=require(rejectChanged("_measurement_packets_at","15",req.at+1),"21/15 packet newer than field rejected");
            ok&=require(rejectChanged("_measurement_packets_sequence","15",QVariant::fromValue(base)),"21/15 mismatched packet sequence rejected");
            ok&=require(rejectChanged("_measurement_packets","15",QByteArray::fromHex("611500")),"21/15 partial packet rejected");
            ok&=require(rejectChanged("_measurement_packets","15",QByteArray::fromHex("61150001")),"21/15 inconsistent bit rejected");
            sample.insert("_terminal_receipt",true);
            ok&=require(!powerdownRequestReading(sample,QDateTime::currentMSecsSinceEpoch(),base,since,req),"21/15 terminal request rejected");
        }
        QVariantMap linkOnly{{"link_recovery_only",true},{"link_closed",true},{"link_reinitialized",true},{"link_recovery_complete",true},{"interrupted",false}};
        ok&=require(linkRestartConfirmed(linkOnly)&&!linkRestartConfirmed(restarted),"DDBR3904/2905 independent link result");
        for(const auto &key:QStringList{"link_recovery_only","link_closed","link_reinitialized","link_recovery_complete"}){
            auto rejected=linkOnly;rejected.insert(key,false);
            ok&=require(!linkRestartConfirmed(rejected),"DDBR3904/2905 missing stage rejected");
        }
        linkOnly.insert("interrupted",true);
        ok&=require(!linkRestartConfirmed(linkOnly),"DDBR3904/2905 cancelled restart rejected");
        Series resumed;
        ok&=require(switchRestartSeries(restarted,resumed)&&switchVerdict(resumed,true,2)==Verdict::Within,
            "DDBR4702 restarted link and qualified second phase");
        ok&=require(!ignitionCycleDelayComplete(-1)&&!ignitionCycleDelayComplete(9999)&&ignitionCycleDelayComplete(10000)&&ignitionCycleDelayComplete(10001),
            "DDBR3908 monotonic ten-second threshold");
        ok&=require(!switchRestartSeries(restarted,resumed,true),"DDBR3908 missing closed-link delay rejected");
        restarted.insert("off_wait_ms",9999);
        ok&=require(!switchRestartSeries(restarted,resumed,true)&&switchRestartSeries(restarted,resumed),"DDBR3908 early restart rejected without changing DDBR4702");
        restarted.insert("off_wait_ms",10000);
        ok&=require(switchRestartSeries(restarted,resumed,true)&&switchVerdict(resumed,true,2)==Verdict::Within,"DDBR3908 qualified restart at delay boundary");
        for(const auto &flag:QStringList{"interrupted","recovery_required"}){
            auto bad=restarted;bad.insert(flag,true);
            Series untouched;untouched.count=7;
            ok&=require(!switchRestartSeries(bad,untouched)&&!switchRestartSeries(bad,untouched,true)&&
                untouched.count==7,"TestBook switch interrupted or unresolved restart rejected");
        }
        restarted.insert("link_reinitialized",false);
        ok&=require(!switchRestartSeries(restarted,resumed),"DDBR4702 no success without reinitialization");
        restarted.insert("link_reinitialized",true);restarted.insert("engine_stopped",false);
        ok&=require(!switchRestartSeries(restarted,resumed),"DDBR4702 stopped engine required");
        restarted.insert("engine_stopped",true);restarted.insert("phase2_complete",false);
        ok&=require(!switchRestartSeries(restarted,resumed),"DDBR4702 incomplete acquisition rejected");
        restarted.insert("phase2_complete",true);restarted.insert("minimum",0);
        ok&=require(switchRestartSeries(restarted,resumed)&&switchVerdict(resumed,true,2)==Verdict::Indeterminate,
            "DDBR4702 intermittent state retained after restart");
        restarted.insert("maximum",2);
        ok&=require(!switchRestartSeries(restarted,resumed),"DDBR4702 invalid report rejected");
        QVariantMap lambdaFaults;
        QByteArray faultPacket(28,char(0));faultPacket[0]=char(0x61);faultPacket[1]=char(0x19);
        const auto faultStart=QDateTime::currentMSecsSinceEpoch();
        ok&=require(constructorLambdaPreflight(lambdaFaults,faultStart,0,faultStart)==LambdaPreflight::Unavailable,
            "DDBR5405 READFAULTS requires actual new receipt");
        faultPacket[27]=char(0x30);
        Mems2JProtocol::noteFaultReadSuccess(&lambdaFaults,faultPacket,true);
        const auto faultNow=QDateTime::currentMSecsSinceEpoch();
        const auto faultSeq=lambdaFaults.value("_faults_receipt_sequence").toULongLong();
        ok&=require(constructorLambdaPreflight(lambdaFaults,faultNow,0,faultStart)==LambdaPreflight::Clear&&
            constructorLambdaPreflight(lambdaFaults,faultNow,faultSeq,faultStart)==LambdaPreflight::Unavailable,
            "DDBR5405 historical bits do not stop test and old receipt is rejected");
        faultPacket[26]=char(0x10);Mems2JProtocol::noteFaultReadSuccess(&lambdaFaults,faultPacket,true);
        ok&=require(constructorLambdaPreflight(lambdaFaults,QDateTime::currentMSecsSinceEpoch(),faultSeq,faultStart)==LambdaPreflight::Bank1Clamped,
            "DDBR5405 current bank 1 clamp");
        faultPacket[26]=char(0x20);Mems2JProtocol::noteFaultReadSuccess(&lambdaFaults,faultPacket,true);
        ok&=require(constructorLambdaPreflight(lambdaFaults,QDateTime::currentMSecsSinceEpoch(),faultSeq,faultStart)==LambdaPreflight::Bank2Clamped,
            "DDBR5405 current bank 2 clamp");
        faultPacket[26]=char(0x30);Mems2JProtocol::noteFaultReadSuccess(&lambdaFaults,faultPacket,true);
        ok&=require(constructorLambdaPreflight(lambdaFaults,QDateTime::currentMSecsSinceEpoch(),faultSeq,faultStart)==LambdaPreflight::Bank1Clamped,
            "DDBR5405 EVALFC1 before EVALFC2");
        Mems2JProtocol::noteFaultReadFailure(&lambdaFaults);
        ok&=require(constructorLambdaPreflight(lambdaFaults,QDateTime::currentMSecsSinceEpoch(),faultSeq,faultStart)==LambdaPreflight::Unavailable,
            "DDBR5405 failed read cannot reuse stored clamp");
        Mems2JProtocol::noteFaultReadSuccess(&lambdaFaults,faultPacket.left(26),false);
        ok&=require(constructorLambdaPreflight(lambdaFaults,QDateTime::currentMSecsSinceEpoch(),faultSeq,faultStart)==LambdaPreflight::Unavailable,
            "DDBR5405 truncated fault packet cannot establish clear status");
        QVariantMap exactMap;
        const auto mapStart=QDateTime::currentMSecsSinceEpoch();
        Reading exactMapValue;
        Mems2JProtocol::decodeMeasurement(0x06,QByteArray::fromHex("61060fa0"),&exactMap);
        ok&=require(!constructorMapReading(exactMap,QDateTime::currentMSecsSinceEpoch(),exactMapValue),
            "DDBR5101 4010 cannot use 61/06 substitute");
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090320"),&exactMap);
        Mems2JProtocol::decodeMeasurement(0x07,QByteArray::fromHex("61070fa0"),&exactMap);
        const auto mapNow=QDateTime::currentMSecsSinceEpoch();
        ok&=require(constructorMapQualified(exactMap,mapNow,0,mapStart,exactMapValue)&&qAbs(exactMapValue.value-40.0)<0.00001,
            "DDBR5101 4010 first word of 61/07 in kPa with new RPM");
        ok&=require(!constructorMapQualified(exactMap,mapNow,exactMapValue.sequence,mapStart,exactMapValue),
            "DDBR5101 reject receipt before test baseline");
        Mems2JProtocol::decodeMeasurement(0x07,QByteArray::fromHex("6107"),&exactMap);
        ok&=require(!constructorMapReading(exactMap,QDateTime::currentMSecsSinceEpoch(),exactMapValue),
            "DDBR5101 truncated MAP response rejected");
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&exactMap);
        Mems2JProtocol::decodeMeasurement(0x07,QByteArray::fromHex("61070fa0"),&exactMap);
        ok&=require(!constructorMapQualified(exactMap,QDateTime::currentMSecsSinceEpoch(),0,mapStart,exactMapValue),
            "DDBR5101 engine stopped cannot qualify");
        QVariantMap mapCycle;
        QByteArray mapDtc(28,char(0));mapDtc[0]=char(0x61);mapDtc[1]=char(0x19);
        Mems2JProtocol::noteFaultReadSuccess(&mapCycle,mapDtc,true);
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090320"),&mapCycle);
        Mems2JProtocol::decodeMeasurement(0x07,QByteArray::fromHex("61070fa0"),&mapCycle);
        ok&=require(constructorMapCycle(mapCycle,QDateTime::currentMSecsSinceEpoch(),0,mapStart,exactMapValue),
            "DDBR5101 full clear DTC and consecutive RPM and pressure");
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090320"),&mapCycle);
        Mems2JProtocol::decodeMeasurement(0x07,QByteArray::fromHex("61070fa0"),&mapCycle);
        ok&=require(!constructorMapCycle(mapCycle,QDateTime::currentMSecsSinceEpoch(),0,mapStart,exactMapValue),
            "DDBR5101 do not reuse prior cycle DTC");
        mapDtc[13]=char(1);Mems2JProtocol::noteFaultReadSuccess(&mapCycle,mapDtc,true);
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090320"),&mapCycle);
        Mems2JProtocol::decodeMeasurement(0x07,QByteArray::fromHex("61070fa0"),&mapCycle);
        ok&=require(!constructorMapCycle(mapCycle,QDateTime::currentMSecsSinceEpoch(),0,mapStart,exactMapValue),
            "DDBR5101 active MAP DTC inhibits sample");
        const auto mapPlan=Mems2JProtocol::scopedPollPlan(Mems2JAcquisition::WorkshopMap,4,true);
        ok&=require(mapPlan.ids==QList<quint8>({0x19,0x09,0x07})&&mapPlan.scheduled==3&&
            !Mems2JAcquisition::ramRequired(Mems2JAcquisition::WorkshopMap),"DDBR5101 targeted fault RPM and MAP reads");
        QVariantMap tpsCycle;
        const auto tpsStarted=QDateTime::currentMSecsSinceEpoch();
        Reading tpsValue;
        QByteArray tpsDtc(28,char(0));tpsDtc[0]=char(0x61);tpsDtc[1]=char(0x19);
        Mems2JProtocol::noteFaultReadSuccess(&tpsCycle,tpsDtc,true);
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&tpsCycle);
        Mems2JProtocol::decodeMeasurement(0x06,QByteArray::fromHex("6106000000002134"),&tpsCycle);
        ok&=require(!constructorThrottleCycle(tpsCycle,QDateTime::currentMSecsSinceEpoch(),0,tpsStarted,tpsValue),
            "DDBR5704 4012 cannot use block 06");
        const auto tpsRead=[&](const QByteArray &faults,const char *rpm,const char *angle){
            Mems2JProtocol::noteFaultReadSuccess(&tpsCycle,faults,true);
            Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex(rpm),&tpsCycle);
            Mems2JProtocol::decodeMeasurement(0x08,QByteArray::fromHex(angle),&tpsCycle);
            return constructorThrottleCycle(tpsCycle,QDateTime::currentMSecsSinceEpoch(),0,tpsStarted,tpsValue);
        };
        ok&=require(tpsRead(tpsDtc,"61090000","61082134")&&qAbs(tpsValue.value-85.0)<0.00001,
            "DDBR5704 4012 reads 85 degrees from same-cycle 61/08");
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090000"),&tpsCycle);
        Mems2JProtocol::decodeMeasurement(0x08,QByteArray::fromHex("61082134"),&tpsCycle);
        ok&=require(!constructorThrottleCycle(tpsCycle,QDateTime::currentMSecsSinceEpoch(),0,tpsStarted,tpsValue),
            "DDBR5704 previous cycle faults cannot qualify");
        ok&=require(!tpsRead(tpsDtc,"61090320","61082134"),"DDBR5704 rejects running engine");
        ok&=require(!tpsRead(tpsDtc,"61090000","6108"),"DDBR5704 rejects truncated angle");
        tpsDtc[13]=char(4);
        ok&=require(!tpsRead(tpsDtc,"61090000","61082134"),"DDBR5704 M2JBit9_2 inhibits");
        tpsDtc[13]=char(0);tpsDtc[23]=char(16);
        ok&=require(!tpsRead(tpsDtc,"61090000","61082134"),"DDBR5704 M2JBit21_4 inhibits");
        const auto tpsPlan=Mems2JProtocol::scopedPollPlan(Mems2JAcquisition::WorkshopThrottle,4,true);
        ok&=require(tpsPlan.ids==QList<quint8>({0x19,0x09,0x08})&&tpsPlan.scheduled==3&&
            !Mems2JAcquisition::ramRequired(Mems2JAcquisition::WorkshopThrottle),"DDBR5704 targeted DTC RPM TPS reads");
        QVariantMap electrical;
        Mems2JProtocol::decodeMeasurement(0x10,QByteArray::fromHex("61102af82ee0"),&electrical);
        Reading actual;
        const auto electricalNow=QDateTime::currentMSecsSinceEpoch();
        ok&=require(constructorBatteryReading(electrical,electricalNow,actual)&&qAbs(actual.value-12.0)<0.00001&&
            batteryVerdict(actual,electricalNow)==Verdict::Within,"DDBR3907 4048 second word not first");
        Mems2JProtocol::decodeMeasurement(0x10,QByteArray::fromHex("61102ee0"),&electrical);
        ok&=require(!constructorBatteryReading(electrical,QDateTime::currentMSecsSinceEpoch(),actual),"DDBR3907 missing acquired word rejected");
        Mems2JProtocol::decodeMeasurement(0x0a,QByteArray::fromHex("610a2710057800002710096000000320"),&electrical);
        const auto lambdaNow=QDateTime::currentMSecsSinceEpoch();
        ok&=require(constructorLambdaReading(electrical,0,false,lambdaNow,actual)&&qAbs(actual.value-1.4)<0.00001,
            "DDBR5405 4016 first bank raw word");
        ok&=require(constructorLambdaReading(electrical,1,true,lambdaNow,actual)&&qAbs(actual.value-2.4)<0.00001&&
            !constructorLambdaReading(electrical,1,false,lambdaNow,actual),"DDBR5405 4019 second bank only selected six cylinders");
        Mems2JProtocol::decodeMeasurement(0x13,QByteArray::fromHex("611302"),&electrical);
        const auto loopNow=QDateTime::currentMSecsSinceEpoch();
        ok&=require(constructorLambdaActive(electrical,0,true,loopNow,actual)&&actual.value==0&&
            constructorLambdaActive(electrical,1,true,loopNow,actual)&&actual.value==1,"DDBR5405 4056/4057 independent bits");
        Reading status;
        ok&=require(freshLambdaFeedback(electrical,0,true,loopNow,0,0,status)&&
            lambdaFeedbackState(status,loopNow)==LambdaFeedbackState::Inactive,
            "DDBR5405 FBK6INACTIVE explicit bank 1 zero");
        ok&=require(freshLambdaFeedback(electrical,1,true,loopNow,0,0,status)&&
            lambdaFeedbackState(status,loopNow)==LambdaFeedbackState::Active,
            "DDBR5405 bank 2 active independent of bank 1");
        const auto statusSeq=status.sequence;
        const auto statusAt=status.at;
        ok&=require(lambdaFeedbackState(status,statusAt+3001)==LambdaFeedbackState::Unavailable,
            "DDBR5405 stale status cannot establish inactive or active");
        ok&=require(!freshLambdaFeedback(electrical,1,true,loopNow,statusSeq,0,status)&&
            lambdaFeedbackState(status,loopNow)==LambdaFeedbackState::Unavailable,
            "DDBR5405 status before preflight rejected and cleared");
        ok&=require(!freshLambdaFeedback(electrical,1,true,loopNow,0,statusAt+1,status)&&
            !freshLambdaFeedback(electrical,1,false,loopNow,0,0,status),
            "DDBR5405 pre-start and nonexistent bank rejected");
        Mems2JProtocol::decodeMeasurement(0x13,QByteArray::fromHex("6113"),&electrical);
        ok&=require(!freshLambdaFeedback(electrical,0,false,QDateTime::currentMSecsSinceEpoch(),0,0,status)&&
            lambdaFeedbackState(status,loopNow)==LambdaFeedbackState::Unavailable,
            "DDBR5405 missing status is not inactive");
        QVariantMap shortLambda;
        const auto startedAt=QDateTime::currentMSecsSinceEpoch();
        Mems2JProtocol::decodeMeasurement(0x00,QByteArray::fromHex("61000c9c"),&shortLambda);
        Mems2JProtocol::decodeMeasurement(0x09,QByteArray::fromHex("61090320"),&shortLambda);
        Mems2JProtocol::decodeMeasurement(0x0a,QByteArray::fromHex("610a27100578"),&shortLambda);
        Mems2JProtocol::decodeMeasurement(0x13,QByteArray::fromHex("611301"),&shortLambda);
        const auto shortNow=QDateTime::currentMSecsSinceEpoch();
        ok&=require(constructorLambdaQualified(shortLambda,0,false,shortNow,0,startedAt,actual)&&qAbs(actual.value-1.4)<0.00001,
            "DDBR5405 short voltage packet uses fresh independent RPM");
        ok&=require(!constructorLambdaQualified(shortLambda,1,true,shortNow,0,startedAt,actual),
            "DDBR5405 absent second voltage is not zero");
        Mems2JProtocol::decodeMeasurement(0x13,QByteArray::fromHex("611300"),&shortLambda);
        ok&=require(!constructorLambdaQualified(shortLambda,0,false,QDateTime::currentMSecsSinceEpoch(),0,startedAt,actual),
            "DDBR5405 inactive or nonadjacent feedback cannot qualify");
        LambdaObservation resumedLambda;resumedLambda.begin(0);
        resumedLambda.add({1.0,1000,1},false);
        resumedLambda.add({2.5,1500,2},false);
        ok&=require(resumedLambda.switching(1500),"DDBR5405 initial qualified switching");
        resumedLambda.add({1.0,4501,3},false);
        ok&=require(resumedLambda.samples.count==1&&resumedLambda.samples.minimum==1.0&&
            resumedLambda.samples.maximum==1.0&&resumedLambda.transitions==0&&
            !resumedLambda.switching(4501)&&!resumedLambda.samples.interrupted,
            "DDBR5405 new series after acquisition gap without inherited extremes");
        resumedLambda.add({2.5,4600,3},false);
        ok&=require(resumedLambda.samples.count==1&&resumedLambda.transitions==0,
            "DDBR5405 duplicate after gap does not qualify");
        resumedLambda.add({2.5,5000,4},false);
        ok&=require(resumedLambda.samples.count==2&&resumedLambda.switching(5000),
            "DDBR5405 qualified switching recovers after gap");
        resumedLambda.add({1.0,4900,5},false);
        ok&=require(resumedLambda.samples.interrupted&&!resumedLambda.switching(5000),
            "DDBR5405 out of order receipt invalidates the interval");
        resumedLambda.add({1.0,5100,6},false);
        ok&=require(resumedLambda.samples.count==1&&resumedLambda.transitions==0&&
            !resumedLambda.switching(5100),"DDBR5405 valid receipt starts new interval after interruption");
        LambdaObservation boundaryLambda;boundaryLambda.begin(0);
        boundaryLambda.add({1.0,1000,1},false);boundaryLambda.add({2.5,4000,2},false);
        ok&=require(boundaryLambda.switching(4000),"DDBR5405 existing 3000 ms inclusive continuity limit");
        electrical.insert("_terminal_receipt",true);
        ok&=require(!constructorLambdaReading(electrical,0,true,loopNow,actual),"DDBR5405 terminal evidence excluded");
        const auto batteryPlan=Mems2JProtocol::scopedPollPlan(Mems2JAcquisition::WorkshopBattery,1,true);
        const auto lambdaPlan=Mems2JProtocol::scopedPollPlan(Mems2JAcquisition::WorkshopLambda,1,true);
        ok&=require(batteryPlan.ids==QList<quint8>{0x10}&&lambdaPlan.ids==QList<quint8>({0x00,0x09,0x0a,0x13})&&
            !Mems2JAcquisition::ramRequired(Mems2JAcquisition::WorkshopBattery)&&!Mems2JAcquisition::ramRequired(Mems2JAcquisition::WorkshopLambda),
            "DDBR3907/5405 targeted acquisition without RAM");
        ok&=require(lastPostMeasurementVerdict(true,11.699)==Verdict::Outside&&
            lastPostMeasurementVerdict(true,11.7)==Verdict::Within&&
            lastPostMeasurementVerdict(true,12.0)==Verdict::Within&&
            lastPostMeasurementVerdict(true,-12.0)==Verdict::Outside,"LASTPOST supply minimum inclusive and polarity");
        ok&=require(lastPostMeasurementVerdict(false,9.999)==Verdict::Outside&&
            lastPostMeasurementVerdict(false,10.0)==Verdict::Within&&
            lastPostMeasurementVerdict(false,100.0)==Verdict::Within&&
            lastPostMeasurementVerdict(false,-1.0)==Verdict::Incomplete,"LASTPOST isolation minimum inclusive and valid resistance");
        ok&=require(lastPostMeasurementVerdict(true,std::nan(""))==Verdict::Incomplete&&
            lastPostMeasurementVerdict(false,std::nan(""))==Verdict::Incomplete,"LASTPOST invalid measurements cannot pass");
        double low=0,high=0;
        ok&=require(currentReference(0,0xa1,low,high)&&low==1&&high==12&&measuredCurrentVerdict(2,3,low,high)==Verdict::Within&&measuredCurrentVerdict(2,14,low,high)==Verdict::Within&&measuredCurrentVerdict(2,14.01,low,high)==Verdict::Outside,"TestBook current inclusive pump limits");
        ok&=require(!currentReference(2,0xa6,low,high)&&!currentReference(0,0xa9,low,high)&&currentReference(1,0xa9,low,high)&&low==0.5&&high==5,"TestBook current profile evidence");
        for(int profile=0;profile<3;++profile)
            ok&=require(currentReference(profile,0xaa,low,high)&&low==0.5&&high==5&&
                measuredCurrentVerdict(1,1.5,low,high)==Verdict::Within&&
                measuredCurrentVerdict(1,6,low,high)==Verdict::Within&&
                measuredCurrentVerdict(1,1.49,low,high)==Verdict::Outside&&
                measuredCurrentVerdict(1,6.01,low,high)==Verdict::Outside,
                "DDBR5604 current reference and inclusive limits");
        ok&=require(!currentReference(3,0xaa,low,high),"DDBR5604 unknown vehicle has no invented reference");
        ok&=require(measuredCurrentVerdict(4,3,1,12)==Verdict::Incomplete&&measuredCurrentVerdict(-1,4,1,12)==Verdict::Incomplete,"TestBook current invalid clamp input");
        {
            const QString dependencyMask=QStringLiteral("BKKBBBBBBKBBBBBBKKKKKKKKLLLLLZLJJJKKKKKJJZZZKNZJ");
            for(int kind:{0,6,8,9}){
                const int id=schedulerWarmTestId(kind);
                const int expected=kind==0?32:kind==6?34:kind==8?33:48;
                ok&=require(id==expected&&dependencyMask.at(id-1)==QLatin1Char('J'),"DDBR8002 J host dispatch matches original MDOTEST ID");
                for(int profile=0;profile<3;++profile)
                    ok&=require(schedulerWarmProfileAllowed(kind,profile)==!(kind==9&&profile==2),"DDBR8002 J profile compatibility");
            }
            ok&=require(schedulerWarmTestId(17)==0&&!schedulerWarmProfileAllowed(17,0)&&
                !schedulerWarmProfileAllowed(0,-1)&&!schedulerWarmProfileAllowed(6,3),"DDBR8002 no invented J route or profile");
        }
        ok&=require(throttleStopNominal(0,0)==20&&throttleStopNominal(0,1)==30&&throttleStopNominal(0,2)==30&&throttleStopNominal(1,0)==20&&throttleStopNominal(1,1)==25&&throttleStopNominal(1,2)==30&&throttleStopNominal(2,0)==-1&&throttleStopNominal(0,-1)==-1,"DDBR5203 nominal vehicle and descending mileage choices");
        const auto checkSteps=[&](Vehicle vehicle,MileageBand band,int low,int high,int nominal){
            const auto ref=stepperReference(vehicle,band);
            bool pass=ref.low==low&&ref.high==high&&ref.nominal==nominal;
            QVariantMap report{{"complete",true},{"release_verified",true}};
            for(double value : {low-0.5,double(low),low+0.5,high-0.5,double(high),high+0.5}){
                report.insert("initial",QVariantMap{{"complete",true},{"idle_steps",value}});
                pass=pass&&initialStepperReferenceVerdict(report,ref)==(value>=low&&value<=high?Verdict::Within:Verdict::Outside);
            }
            report.insert("release_verified",false);
            return pass&&initialStepperReferenceVerdict(report,ref)==Verdict::Incomplete;
        };
        ok&=require(checkSteps(Vehicle::Mini,MileageBand::Under100,15,50,30)&&
            checkSteps(Vehicle::Mini,MileageBand::From100To500,15,50,30)&&checkSteps(Vehicle::Mini,MileageBand::Over500,10,45,20),"DDBR3902 Mini stepper references");
        ok&=require(checkSteps(Vehicle::PR3,MileageBand::Under100,20,65,30)&&
            checkSteps(Vehicle::PR3,MileageBand::From100To500,15,60,25)&&checkSteps(Vehicle::PR3,MileageBand::Over500,10,55,20),"DDBR3902 PR3 stepper references");
        ok&=require(checkSteps(Vehicle::R17KV6,MileageBand::Under100,15,45,30)&&
            checkSteps(Vehicle::R17KV6,MileageBand::From100To500,10,40,25)&&checkSteps(Vehicle::R17KV6,MileageBand::Over500,10,40,20),"DDBR3902 KV6 stepper references");
        ok&=require(stepperReference(Vehicle::R3R8,MileageBand::Under100).nominal==-1&&stepperReference(Vehicle::Mini,mileageFromDescendingChoice(3)).nominal==-1,"No invented stepper reference for unknown vehicle or band");
        {
            QVariantMap passive{{"complete",true},{"rpm",850},{"rpm_error",0},{"idle_steps",25.0},
                {"throttle_closed",true},{"idle_control_closed_loop",true},{"idle_target_correction_rpm",0},
                {"ac_requested",false},{"output_request_ac",false},{"output_request_radiator_fan",false},
                {"output_request_auxiliary_fan",false},{"output_request_engine_bay_fan",false}};
            for(int error:{-51,-50,0,50,51}){
                passive.insert("rpm_error",error);
                ok&=require(idleErrorObservation(passive)==(error < -50?IdleErrorObservation::Below:
                    error > 50?IdleErrorObservation::Above:IdleErrorObservation::Within),"DDBR5201 passive signed error boundaries");
            }
            for(const auto &key:QStringList{"rpm_error","idle_steps","throttle_closed","idle_control_closed_loop",
                "idle_target_correction_rpm","ac_requested","output_request_ac","output_request_radiator_fan",
                "output_request_auxiliary_fan","output_request_engine_bay_fan"}){
                auto missing=passive;missing.remove(key);
                ok&=require(idleErrorObservation(missing)==IdleErrorObservation::Incomplete,"DDBR5201 missing passive evidence rejected");
            }
            for(const auto &key:QStringList{"interrupted","recovery_required","ac_requested","output_request_ac",
                "output_request_radiator_fan","output_request_auxiliary_fan","output_request_engine_bay_fan"}){
                auto changed=passive;changed.insert(key,true);
                ok&=require(idleErrorObservation(changed)==IdleErrorObservation::Incomplete,"DDBR5201 interrupted or loaded idle rejected");
            }
            auto stopped=passive;stopped.insert("rpm",0);
            ok&=require(idleErrorObservation(stopped)==IdleErrorObservation::Incomplete,"DDBR5201 stopped idle rejected");
            auto offset=passive;offset.insert("idle_target_correction_rpm",50);
            ok&=require(idleErrorObservation(offset)==IdleErrorObservation::Incomplete,"DDBR5201 nonzero correction rejected");
            passive.insert("rpm_error",0);
            for(int profile=0;profile<3;++profile){
                int coolant=0,oil=0;
                ok&=require(warmupTargets(profile,coolant,oil),"DDBR5201 thermal profile available");
                auto warm=passive;warm.insert("coolant_c",coolant);warm.insert("oil_c",oil);
                QByteArray thermalFaults(28,char(0));thermalFaults[0]=char(0x61);thermalFaults[1]=char(0x19);
                warm.insert("thermal_faults_current",true);
                warm.insert("thermal_faults_raw",QString::fromLatin1(thermalFaults.toHex()));
                ok&=require(warmIdleErrorObservation(warm,profile)==IdleErrorObservation::Within,"DDBR5201 both exact temperature targets qualify");
                for(int bitIndex:{0,1,2,3}){
                    auto fault=warm;auto raw=thermalFaults;
                    raw[bitIndex<2?12:23]=char(bitIndex==0?4:bitIndex==1?16:bitIndex==2?1:4);
                    fault.insert("thermal_faults_raw",QString::fromLatin1(raw.toHex()));
                    ok&=require(warmIdleErrorObservation(fault,profile)==IdleErrorObservation::Incomplete,"DDBR5201 active thermal fault prevents verdict");
                }
                auto historical=warm;auto logged=thermalFaults;
                logged[4]=char(0x14);logged[8]=char(0x14);logged[25]=char(0x05);
                historical.insert("thermal_faults_raw",QString::fromLatin1(logged.toHex()));
                ok&=require(warmIdleErrorObservation(historical,profile)==IdleErrorObservation::Within,"DDBR5201 historical temperature faults not treated as active");
                auto stale=warm;stale.insert("thermal_faults_current",false);
                ok&=require(warmIdleErrorObservation(stale,profile)==IdleErrorObservation::Incomplete,"DDBR5201 old fault read rejected");
                auto missingFault=warm;missingFault.remove("thermal_faults_raw");
                ok&=require(warmIdleErrorObservation(missingFault,profile)==IdleErrorObservation::Incomplete,"DDBR5201 missing fault packet rejected");
                auto partialFault=warm;partialFault.insert("thermal_faults_raw",QString::fromLatin1(thermalFaults.left(23).toHex()));
                ok&=require(warmIdleErrorObservation(partialFault,profile)==IdleErrorObservation::Incomplete,"DDBR5201 partial fault packet rejected");
                auto cold=warm;cold.insert("coolant_c",coolant-0.1);
                ok&=require(warmIdleErrorObservation(cold,profile)==IdleErrorObservation::Incomplete,"DDBR5201 coolant below target");
                cold=warm;cold.insert("oil_c",oil-0.1);
                ok&=require(warmIdleErrorObservation(cold,profile)==IdleErrorObservation::Incomplete,"DDBR5201 oil below target");
                auto missing=warm;missing.remove("oil_c");
                ok&=require(warmIdleErrorObservation(missing,profile)==IdleErrorObservation::Incomplete,"DDBR5201 missing oil rejected");
                missing=warm;missing.remove("coolant_c");
                ok&=require(warmIdleErrorObservation(missing,profile)==IdleErrorObservation::Incomplete,"DDBR5201 missing coolant rejected");
                auto invalid=warm;invalid.insert("oil_c",std::nan(""));
                ok&=require(warmIdleErrorObservation(invalid,profile)==IdleErrorObservation::Incomplete,"DDBR5201 invalid oil rejected");
                auto interrupted=warm;interrupted.insert("interrupted",true);
                ok&=require(warmIdleErrorObservation(interrupted,profile)==IdleErrorObservation::Incomplete,"DDBR5201 thermal interruption rejected");
                ok&=require(warmIdleErrorObservation(warm,3)==IdleErrorObservation::Incomplete,"DDBR5201 unknown profile no invented target");
                warm.insert("rpm_error",51);
                ok&=require(warmIdleErrorObservation(warm,profile)==IdleErrorObservation::Above,"DDBR5201 warm out-of-range error remains observable");
            }
        }
        QVariantMap sample{{"idle_steps",25.0},{"complete",true},{"b5_override_confirmed",true}};
        ok&=require(throttleStopPosition(sample,30)==StopPosition::InRange,"TestBook 5203 lower bound inclusive");
        sample.insert("idle_steps",24.5);ok&=require(throttleStopPosition(sample,30)==StopPosition::Low,"TestBook 5203 half-step low");
        sample.insert("idle_steps",35.0);ok&=require(throttleStopPosition(sample,30)==StopPosition::InRange,"TestBook 5203 upper bound inclusive");
        sample.insert("idle_steps",35.5);ok&=require(throttleStopPosition(sample,30)==StopPosition::High,"TestBook 5203 half-step high");
        sample.insert("b5_override_confirmed",false);ok&=require(throttleStopPosition(sample,30)==StopPosition::Unknown,"TestBook 5203 no stale unconfirmed position");
        sample.insert("b5_override_confirmed",true);sample.insert("idle_steps",30.0);
        QVariantMap adjustment{{"force_submitted",true},{"release_verified",true},{"idle_restored",true},{"reason",QStringLiteral("operator_stop")},{"last_confirmed",sample}};
        ok&=require(throttleStopFinished(adjustment,30),"TestBook 5203 target and normal idle verified");
        for(const auto &key:QStringList{"force_submitted","release_verified","idle_restored"}){
            auto missing=adjustment;missing.remove(key);
            ok&=require(!throttleStopFinished(missing,30),"TestBook 5203 missing proof cannot complete");
        }
        auto recovery=adjustment;recovery.insert("recovery_required",true);
        ok&=require(!throttleStopFinished(recovery,30),"TestBook 5203 recovery cannot complete");
        auto timed=adjustment;timed.insert("reason",QStringLiteral("time_limit"));
        ok&=require(!throttleStopFinished(timed,30),"TestBook 5203 expiration cannot complete");
        ok&=require(!throttleStopFinished(adjustment,-1)&&!throttleStopFinished(adjustment,20),"TestBook 5203 invalid or wrong target cannot complete");
        QVariantMap corrective{{"force_submitted",true},{"release_verified",true},{"reason",QStringLiteral("idle_conditions_lost_after_force")},
            {"last",QVariantMap{{"complete",true},{"throttle_closed",false}}}};
        ok&=require(throttleStopCorrectiveProcedureNeeded(corrective),"TestBook 5203 lost closed throttle after verified release");
        auto unsafe=corrective;unsafe.insert("release_verified",false);
        ok&=require(!throttleStopCorrectiveProcedureNeeded(unsafe),"TestBook 5203 never guide correction with unverified release");
        unsafe=corrective;unsafe.insert("recovery_required",true);
        ok&=require(!throttleStopCorrectiveProcedureNeeded(unsafe),"TestBook 5203 recovery overrides corrective advice");
        auto wrongCorrection=corrective;wrongCorrection.insert("last",QVariantMap{{"complete",true},{"throttle_closed",true}});
        ok&=require(!throttleStopCorrectiveProcedureNeeded(wrongCorrection),"TestBook 5203 different idle fault not a throttle correction");
        wrongCorrection=corrective;wrongCorrection.insert("last",QVariantMap{{"complete",true}});
        ok&=require(!throttleStopCorrectiveProcedureNeeded(wrongCorrection),"TestBook 5203 missing closed-throttle field not evidence");
        wrongCorrection=corrective;wrongCorrection.insert("last",QVariantMap{{"complete",false},{"throttle_closed",false}});
        ok&=require(!throttleStopCorrectiveProcedureNeeded(wrongCorrection),"TestBook 5203 incomplete observation not evidence");
        ok&=require(measuredCurrentVerdict(1.0,1.7,0.7,10)==Verdict::Within,"TestBook clamp decimal lower boundary");
        const auto scope=Mems2JProtocol::scopedPollPlan(Mems2JAcquisition::WorkshopSwitch,1,true);
        ok&=require(scope.ids.size()==1&&scope.ids.at(0)==0x0f&&!Mems2JAcquisition::ramRequired(Mems2JAcquisition::WorkshopSwitch),"TestBook switch targeted acquisition");
    }
    if(ok) {
        std::fprintf(stdout, "PASS MEMS 2J frames, authentication, measurements and Mini fault flags\n");
        std::fflush(stdout);
    }
    return ok?0:1;
}
