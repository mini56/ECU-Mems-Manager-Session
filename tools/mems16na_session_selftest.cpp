#include "mems16na_session_evidence.h"
#include "mems16na_received.h"
#include "mems80_reply.h"
#include "mems_sample_availability.h"
#include "overviewramlive.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>
#include <cstdlib>
using namespace Mems16Na;
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<": "<<#x<<'\n';return 1;} }while(0)
using Bytes=std::vector<std::uint8_t>;
static Bytes ident(){return {0xD0,0x98,0,2,2};}
static Bytes named(const std::string& name="AANMP002",unsigned repeats=3){
    Bytes b{0xD1};
    for(unsigned i=0;i<repeats;++i){b.insert(b.end(),name.begin(),name.end());b.insert(b.end(),{0x98,0,2,2});}
    return b;
}
static void transaction(SessionEvidence &s,unsigned c,const Bytes& b){
    s.tx({static_cast<std::uint8_t>(c)});s.rx(b);s.finish();
}
static Bytes packet(unsigned c,unsigned length){
    Bytes b(length+1,0); b[0]=static_cast<std::uint8_t>(c); b[1]=static_cast<std::uint8_t>(length);return b;
}
int main(int argc,char**argv){
    // Overview consumes the historical complete value or the actual
    // received word, without requiring the optional identity or trace.
    {
        SessionEvidence anonymous;
        mems_data complete{};complete.coil_time=1250;
        auto d=MemsOverview::ordinaryDwell(anonymous,&complete);
        CHECK(d.available&&std::abs(d.milliseconds-2.5)<1e-9);
        CHECK(!MemsOverview::ordinaryDwell(anonymous,nullptr).available);
        Bytes a(25,0),b(1,1);a[0]=25;a[23]=4;a[24]=226;
        CHECK(anonymous.observeRawPair(a.data(),a.size(),b.data(),b.size()));
        d=MemsOverview::ordinaryDwell(anonymous,nullptr);
        CHECK(d.available&&std::abs(d.milliseconds-2.5)<1e-9);
        a[23]=a[24]=0;
        CHECK(anonymous.observeRawPair(a.data(),a.size(),b.data(),b.size()));
        d=MemsOverview::ordinaryDwell(anonymous,&complete);
        CHECK(d.available&&d.milliseconds==0);
        a.resize(24);a[0]=24;
        CHECK(anonymous.observeRawPair(a.data(),a.size(),b.data(),b.size()));
        CHECK(!MemsOverview::ordinaryDwell(anonymous,&complete).available);
        CHECK(!MemsOverview::ordinaryDwell(anonymous,nullptr).available);
        // A copy received before optional identification remains usable
        // even after the mutable session is invalidated.
        a.resize(25);a[0]=25;a[23]=4;a[24]=226;
        CHECK(anonymous.observeRawPair(a.data(),a.size(),b.data(),b.size()));
        const auto receipt=anonymous;anonymous.discardPair();
        CHECK(MemsOverview::ordinaryDwell(receipt,nullptr).available);
        CHECK(!MemsOverview::ordinaryDwell(anonymous,nullptr).available);
    }
    // A missing firmware identifier cannot delay or deny the first
    // acquisition. Optional identification occurs only once after receipt.
    MemsOptionalIdentityRead discovery;
    CHECK(!discovery.takeIfEligible(true));
    discovery.noteDiagnosticReceipt();
    CHECK(!discovery.takeIfEligible(false));
    CHECK(discovery.takeIfEligible(true));
    CHECK(!discovery.takeIfEligible(true));
    for(bool kline:{false,true}){
        SessionEvidence generic;
        generic.setOrdinary19Transport(kline);
        Bytes short80(10,0),short7d(16,0);
        short80[0]=10;short80[9]=128;short7d[0]=16;short7d[15]=0;
        CHECK(generic.observeRawPair(short80.data(),short80.size(),short7d.data(),short7d.size(),1));
        CHECK(generic.ready()&&generic.partialPair()&&generic.readingProfile().generic());
        const auto m=receivedMeasurements(generic,nullptr);
        CHECK(m.throttleVoltage.availability==Availability::Available&&std::abs(m.throttleVoltage.calculated-2.56)<1e-9);
        CHECK(m.idleBase.availability==Availability::Available&&m.idleBase.calculated==0);
        CHECK(m.idleError.availability==Availability::Missing);
        generic.discardPair();
        mems_data legacy{};legacy.throttle_pot=128;legacy.idle_base_pos=107;
        const auto full=receivedMeasurements(generic,&legacy);
        CHECK(full.throttleVoltage.availability==Availability::Available&&std::abs(full.throttleVoltage.calculated-2.56)<1e-9);
        CHECK(full.idleBase.availability==Availability::Available&&full.idleBase.calculated==107);
        CHECK(receivedMeasurements(generic,nullptr).throttleVoltage.availability==Availability::Missing);
    }
    // Independent ordinary reply fields are available at any valid length.
    for(const unsigned length:{15u,28u,80u,128u,255u}){
        auto response=packet(0x80,length);
        response[2]=3;response[3]=0x84;response[9]=138;
        for(const bool adapterEcho:{false,true}){
            auto wire=response;
            if(adapterEcho)wire.insert(wire.begin(),0x80);
            std::uint16_t rpm=0;std::uint8_t battery=0;
            CHECK(Mems80Reply::decode(wire.data(),wire.size(),adapterEcho,&rpm,&battery));
            CHECK(rpm==900&&battery==138);
            wire[adapterEcho?2:1]=0;
            CHECK(!Mems80Reply::decode(wire.data(),wire.size(),adapterEcho,&rpm,&battery));
        }
    }
    // Minimum length is the last requested field, not the legacy full block.
    for(unsigned length=3;length<=255;++length){
        auto response=packet(0x80,length);response[2]=3;response[3]=0x84;
        if(length>=9)response[9]=138;
        for(bool adapterEcho:{false,true}){
            auto wire=response;if(adapterEcho)wire.insert(wire.begin(),0x80);
            std::uint16_t rpm=0;std::uint8_t battery=0;
            CHECK(Mems80Reply::decode(wire.data(),wire.size(),adapterEcho,&rpm)&&rpm==900);
            CHECK(Mems80Reply::decode(wire.data(),wire.size(),adapterEcho,&rpm,&battery)==(length>=9));
            if(length>=9)CHECK(battery==138);
        }
    }
    // Identical bytes can legitimately describe two different packets.
    // The independently proven echo mode selects the interpretation.
    auto ambiguous=packet(0x80,127);
    ambiguous[2]=3;ambiguous[3]=0x84;
    ambiguous.insert(ambiguous.begin(),0x80);
    std::uint16_t decoded=0;
    CHECK(Mems80Reply::decode(ambiguous.data(),ambiguous.size(),true,&decoded)&&decoded==900);
    CHECK(Mems80Reply::decode(ambiguous.data(),ambiguous.size(),false,&decoded)&&decoded==0x7f03);
    auto shortReply=packet(0x80,3);
    shortReply[2]=3;shortReply[3]=0x84;
    decoded=1234;std::uint8_t untouched=77;
    CHECK(!Mems80Reply::decode(shortReply.data(),shortReply.size(),true,&decoded)&&decoded==1234);
    CHECK(!Mems80Reply::decode(shortReply.data(),shortReply.size(),false,&decoded,&untouched)&&decoded==1234&&untouched==77);
    // SESSION 230: every known NA firmware, including duplicate PETA IDs.
    std::size_t profileCount=0;
    const auto *profiles=catalog(profileCount);
    CHECK(profileCount==123);
    for(std::size_t i=0;i<profileCount;++i) {
        const auto &p=profiles[i];
        SessionEvidence each;
        const Bytes id{static_cast<std::uint8_t>(p.petaId>>16),
                       static_cast<std::uint8_t>(p.petaId>>8),
                       static_cast<std::uint8_t>(p.petaId),2};
        Bytes d0{0xD0};d0.insert(d0.end(),id.begin(),id.end());
        Bytes d1{0xD1};
        const std::string name(p.firmware);
        d1.insert(d1.end(),name.begin(),name.end());
        d1.insert(d1.end(),id.begin(),id.end());
        each.observeCoolantFault(true,500);
        CHECK(!each.coolantFaultAtFirstSample()&&!each.coolantFaultSeenAt());
        transaction(each,0xD0,d0);
        transaction(each,0xD1,d1);
        CHECK(each.identifiedProfile()==&p);
        auto a=packet(0x80,28),b=packet(0x7D,32);
        a[14]=1; // response echo precedes frame byte 13 (DTC0)
        transaction(each,0x80,a);transaction(each,0x7D,b);
        CHECK(each.ready());
        const auto dtc=each.dtc(Group::Dtc0);
        CHECK(dtc.availability==Availability::Available && dtc.faultBits==1);
        CHECK(circuit(&p,Group::Dtc0,1)==Circuit::CoolantSensor);
        each.observeCoolantFault(true,1000);
        CHECK(each.coolantFaultAtFirstSample()&&!each.coolantFaultSeenAt());
        each.observeCoolantFault(true,2000);
        CHECK(!each.coolantFaultSeenAt());
        each.observeCoolantFault(false,3000);
        each.observeCoolantFault(true,4000);
        each.observeCoolantFault(false,5000);
        each.observeCoolantFault(true,6000);
        CHECK(each.coolantFaultSeenAt()==4000);
        each.reset();
        CHECK(!each.coolantFaultSeenAt()&&!each.coolantFaultAtFirstSample());
        transaction(each,0xD0,d0);transaction(each,0xD1,d1);
        each.observeCoolantFault(false,7000);
        each.observeCoolantFault(true,8000);
        CHECK(!each.coolantFaultAtFirstSample()&&each.coolantFaultSeenAt()==8000);
        transaction(each,0xD0,d0);
        CHECK(!each.coolantFaultSeenAt()&&!each.coolantFaultAtFirstSample());
        d1.back()=3; // mismatched D0/D1 calibration identity
        transaction(each,0xD1,d1);
        CHECK(!each.identifiedProfile());
        each.observeCoolantFault(true,9000);
        CHECK(!each.coolantFaultAtFirstSample()&&!each.coolantFaultSeenAt());
    }
    std::cout<<"MEMS16NA_COOLANT_HISTORY_123_PROFILES_PASS\n";
    SessionEvidence s;
    transaction(s,0xD0,ident());
    CHECK(!s.identifiedProfile());
    transaction(s,0xD1,named());
    CHECK(s.identifiedProfile() && std::string(s.identifiedProfile()->firmware)=="AANMP002");
    CHECK(!s.ready());
    s.observeCoolantFault(true,1000);
    CHECK(s.coolantFaultAtFirstSample() && !s.coolantFaultSeenAt());
    s.observeCoolantFault(true,2000);
    CHECK(!s.coolantFaultSeenAt());
    s.observeCoolantFault(false,3000);
    s.observeCoolantFault(true,4000);
    s.observeCoolantFault(false,5000);
    s.observeCoolantFault(true,6000);
    CHECK(s.coolantFaultSeenAt()==4000);
    s.reset();
    CHECK(!s.coolantFaultSeenAt() && !s.coolantFaultAtFirstSample());
    transaction(s,0xD0,ident()); transaction(s,0xD1,named());
    s.observeCoolantFault(false,7000); s.observeCoolantFault(true,8000);
    CHECK(!s.coolantFaultAtFirstSample() && s.coolantFaultSeenAt()==8000);
    auto a=packet(0x80,28),b=packet(0x7D,32);
    transaction(s,0x80,a);transaction(s,0x7D,b);CHECK(s.ready());
    CHECK(s.dtc(Group::Dtc0).noFault());
    // A current complete decoded sample is sufficient even without a trace.
    SessionEvidence completeOnly;
    completeOnly.observeCompleteCoolantFault(0,100);
    CHECK(completeOnly.coolantFaultObserved()&&!completeOnly.coolantFaultAtFirstSample());
    completeOnly.observeCompleteCoolantFault(1,200);
    CHECK(completeOnly.coolantFaultSeenAt()==200);
    SessionEvidence shortCapture;
    shortCapture.observeCompleteCoolantFault(0,100);
    shortCapture.setExtended80(Bytes{1});
    shortCapture.observeCompleteCoolantFault(1,200);
    CHECK(shortCapture.coolantFaultSeenAt()==200);
    SessionEvidence conflicting;
    conflicting.observeCompleteCoolantFault(0,100);
    Bytes conflict(14,0);conflict[0]=14;
    conflicting.setExtended80(conflict);
    conflicting.observeCompleteCoolantFault(1,200);
    CHECK(!conflicting.coolantFaultSeenAt());
    // Raw-only callers must still supply an actual matching frame.
    SessionEvidence liveHistory;
    transaction(liveHistory,0xD0,ident());transaction(liveHistory,0xD1,named());
    liveHistory.observeOrdinaryCoolantFault(1,100);
    CHECK(!liveHistory.coolantFaultAtFirstSample());
    transaction(liveHistory,0x80,a);transaction(liveHistory,0x7D,b);
    liveHistory.observeOrdinaryCoolantFault(0,200);
    liveHistory.discardPair();liveHistory.observeOrdinaryCoolantFault(1,300);
    CHECK(!liveHistory.coolantFaultSeenAt());
    auto faulty=a;faulty[14]=1;
    transaction(liveHistory,0x80,faulty);transaction(liveHistory,0x7D,b);
    liveHistory.observeOrdinaryCoolantFault(0,400);
    CHECK(!liveHistory.coolantFaultSeenAt());
    liveHistory.observeOrdinaryCoolantFault(1,500);
    CHECK(liveHistory.coolantFaultSeenAt()==500);
    // A valid short 80 frame still carries DTC0; no full-length profile gate.
    liveHistory.clearRecordedCoolantAnomaly();
    Bytes shortA(15,0),shortB(14,0);shortA[0]=15;shortB[0]=14;
    CHECK(liveHistory.observeRawPair(shortA.data(),shortA.size(),shortB.data(),shortB.size()));
    liveHistory.observeOrdinaryCoolantFault(0,600);
    shortA[13]=1;
    CHECK(liveHistory.observeRawPair(shortA.data(),shortA.size(),shortB.data(),shortB.size()));
    liveHistory.observeOrdinaryCoolantFault(1,700);
    CHECK(liveHistory.coolantFaultSeenAt()==700);
    // Alert independently across valid changes in size.
    {
        FaultAlertHistory history;
        SessionEvidence same;
        Bytes aa(15,0),bb(6,0);aa[0]=15;bb[0]=6;
        CHECK(same.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(!history.observe(same));
        aa[13]=1;
        CHECK(same.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(history.observe(same));
        CHECK(!history.observe(same));
        aa.resize(1);aa[0]=1;
        CHECK(same.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(!history.observe(same));
        aa.resize(15,0);aa[0]=15;aa[13]=1;
        CHECK(same.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(!history.observe(same));
        aa[13]=0;
        CHECK(same.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(!history.observe(same));
        aa[13]=1;
        CHECK(same.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(history.observe(same));
        history.reset();CHECK(!history.observe(same));
        SessionEvidence known19;
        transaction(known19,0xd0,{0xd0,0x90,0,9,1});
        Bytes name{0xd1,'K','B','H','B','G','0','0','9',0x90,0,9,1};
        transaction(known19,0xd1,name);
        // Exhaust the byte domain with and without the proven DTC0/04
        // mapping. No other unknown bit may gain a circuit assignment.
        SessionEvidence anonymous;
        for(unsigned raw=0;raw<256;++raw){
            aa[13]=static_cast<std::uint8_t>(raw);
            const auto known=known19.receivedDtcByte(Group::Dtc0,aa[13]);
            const auto generic=anonymous.receivedDtcByte(Group::Dtc0,aa[13]);
            CHECK(known.raw==raw&&known.faultBits==(raw&7u)&&known.unknownBits==(raw&~7u));
            CHECK(generic.raw==raw&&generic.faultBits==(raw&3u)&&generic.unknownBits==(raw&~3u));
            CHECK(!known19.observeRawPair(aa.data(),aa.size(),nullptr,0));
            const auto isolated=known19.dtc(Group::Dtc0);
            CHECK(isolated.raw==known.raw&&isolated.faultBits==known.faultBits&&isolated.unknownBits==known.unknownBits);
            mems_data legacy{};legacy.dtc0=aa[13];known19.discardPair();
            const auto fallback=receivedDtc(known19,Group::Dtc0,&legacy);
            CHECK(fallback.raw==known.raw&&fallback.faultBits==known.faultBits&&fallback.unknownBits==known.unknownBits);
        }
        aa[13]=0;
        history.reset();
        CHECK(!known19.observeRawPair(aa.data(),aa.size(),nullptr,0));
        CHECK(!history.observe(known19));
        aa[13]=4;
        CHECK(!known19.observeRawPair(aa.data(),aa.size(),nullptr,0));
        CHECK(history.observe(known19));
        CHECK(!history.observe(known19));
        aa[13]=1;
        history.reset();
        bb.resize(15,0);bb[0]=15;
        CHECK(known19.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(!history.observe(known19));
        bb[14]=1;
        CHECK(known19.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(history.observe(known19));
        history.reset();
        bb.resize(23,0);bb[0]=23;bb[14]=0;
        CHECK(known19.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(!history.observe(known19));
        bb[22]=4;
        CHECK(known19.observeRawPair(aa.data(),aa.size(),bb.data(),bb.size()));
        CHECK(history.observe(known19));
    }
    // A long but valid frame is raw evidence, with or without a known name.
    for(const bool identified:{false,true}){
        SessionEvidence longFrames=identified?s:SessionEvidence{};
        auto longA=packet(0x80,80),longB=packet(0x7D,255);
        longA[10]=37;longB[32]=0;
        transaction(longFrames,0x80,longA);transaction(longFrames,0x7D,longB);
        CHECK(longFrames.rawPairValid()&&longFrames.ready()&&longFrames.qualifiedPair()==identified);
        CHECK(longFrames.extended80().size()==80&&longFrames.extended7d().size()==255);
        CHECK(longFrames.frame80().size==80&&longFrames.frame7d().size==255);
        CHECK(longFrames.frame80().bytes[9]==37&&longFrames.frame7d().bytes[31]==0);
        CHECK(longFrames.measurements().throttleVoltage.raw==37);
        CHECK(longFrames.measurements().learnCount.raw==0);
        longB.push_back(0);
        transaction(longFrames,0x80,longA);transaction(longFrames,0x7D,longB);
        CHECK(!longFrames.rawPairValid());
        CHECK(longFrames.frame80().size==80&&!longFrames.frame7d().bytes);
        CHECK(!longFrames.ready()&&longFrames.hasReceivedFrame());
    }
    SessionEvidence anonymousAccess;
    transaction(anonymousAccess,0x80,a);transaction(anonymousAccess,0x7D,b);
    CHECK(anonymousAccess.ready()&&anonymousAccess.rawPairValid()&&!anonymousAccess.qualifiedPair());
    CHECK(anonymousAccess.readingProfile().generic());
    CHECK(anonymousAccess.frame80().size==28&&anonymousAccess.frame7d().size==32);
    CHECK(anonymousAccess.frame80().bytes[0]==28&&anonymousAccess.frame7d().bytes[0]==32);
    CHECK(anonymousAccess.measurements().idleHot.availability==Availability::Unverified);
    CHECK(anonymousAccess.measurements().lambdaFault.availability==Availability::Available);
    CHECK(anonymousAccess.measurements().closedLoop.availability==Availability::Available);
    const auto anonDtc0=anonymousAccess.dtc(Group::Dtc0);
    CHECK(anonDtc0.availability==((anonDtc0.raw&~ordinaryFaultMask(Group::Dtc0))?Availability::Unverified:Availability::Available));
    CHECK(anonymousAccess.observeRawPair(a.data()+1,a.size()-1,b.data()+1,b.size()-1));
    CHECK(anonymousAccess.ready()&&!anonymousAccess.qualifiedPair());
    transaction(anonymousAccess,0x91,{0x91,1});
    CHECK(!anonymousAccess.ready()&&!anonymousAccess.rawPairValid());
    CHECK(!anonymousAccess.frame80().bytes&&!anonymousAccess.frame7d().bytes);
    anonymousAccess.discardPair();
    CHECK(!anonymousAccess.frame80().bytes&&!anonymousAccess.frame7d().bytes);
    CHECK(!anonymousAccess.observeRawPair(a.data()+1,a.size()-1,nullptr,0,123));
    CHECK(anonymousAccess.hasReceivedFrame()&&anonymousAccess.frame80().size==28&&!anonymousAccess.frame7d().bytes);
    CHECK(!anonymousAccess.rawPairValid()&&!anonymousAccess.ready()&&anonymousAccess.rawPairReceivedAt()==123);
    CHECK(anonymousAccess.incompleteReceipt());
    CHECK(!anonymousAccess.observeRawPair(nullptr,0,b.data()+1,b.size()-1,124));
    CHECK(anonymousAccess.incompleteReceipt());
    CHECK(anonymousAccess.extendedDtc(2).status!=MemsExtendedDtc::Status::Missing);
    CHECK(anonymousAccess.frame80().bytes==nullptr);
    CHECK(!anonymousAccess.frame80().bytes&&anonymousAccess.frame7d().size==32&&!anonymousAccess.ready());
    anonymousAccess.discardPair();
    transaction(s,0x80,a);transaction(s,0x7D,packet(0x7D,14));CHECK(s.ready()&&s.partialPair()&&!s.qualifiedPair());
    transaction(s,0x80,a);transaction(s,0x7D,packet(0x7D,33));CHECK(s.ready()&&s.qualifiedPair());
    auto broken=b; broken[1]=14;
    transaction(s,0x80,a);transaction(s,0x7D,broken);CHECK(!s.ready());
    transaction(s,0x80,a);transaction(s,0x91,{0x91,1});transaction(s,0x7D,b);CHECK(!s.ready());
    auto corrupt=named();corrupt.back()=3;transaction(s,0xD1,corrupt);CHECK(!s.identifiedProfile());
    transaction(s,0xD1,named("AANMP000"));CHECK(!s.identifiedProfile());
    transaction(s,0xD1,named("TCF7X005"));CHECK(!s.identifiedProfile());
    transaction(s,0xD1,named("abc-1_ 2"));CHECK(s.firmwareName()=="abc-1_ 2"&&s.readingProfile().generic());
    CHECK(s.hasIdentity());
    transaction(s,0x80,a);transaction(s,0x7D,b);CHECK(s.ready());
    CHECK(s.measurements().idleHot.availability==Availability::Unverified);
    // All eight bytes, including NUL and non-ASCII, survive coherent D1.
    const std::string opaqueName{'a','-',char(0),char(0xE9),'\r','\n',' ','?'};
    // The 1024-record stress test is explicitly deferred until successful
    // compilation. Keep the ordinary integrity cases in the normal test.
    const char *stressEnv=std::getenv("MEMS_D1_POST_BUILD_STRESS");
    const bool stress=stressEnv&&std::string(stressEnv)=="1";
    for(unsigned repeats:{1u,2u,3u,4u,5u,6u,32u,1024u}){
        if(repeats==1024u&&!stress)continue;
        transaction(s,0xD1,named(opaqueName,repeats));
        CHECK(s.firmwareName()==opaqueName&&!s.identifiedProfile());
        transaction(s,0x80,a);transaction(s,0x7D,b);CHECK(s.ready());
    }
    // Fragmented repeats beyond both former 37/64-byte ceilings.
    const auto longReply=named(opaqueName,stress?1024u:32u);
    s.tx({0xD1});
    for(const auto byte:longReply)s.rx({byte});
    s.finish();CHECK(s.firmwareName()==opaqueName);
    auto lateMismatch=longReply;lateMismatch.back()^=1;
    transaction(s,0xD1,lateMismatch);CHECK(s.firmwareName().empty()&&!s.identifiedProfile());
    auto incomplete=longReply;incomplete.pop_back();
    transaction(s,0xD1,incomplete);CHECK(s.firmwareName().empty()&&!s.identifiedProfile());
    transaction(s,0xD1,named());CHECK(s.identifiedProfile());
    // Opaque first byte equal to the ECU echo must remain firmware data.
    std::string echoName=opaqueName;echoName[0]=char(0xD1);
    transaction(s,0xD1,named(echoName,6));CHECK(s.firmwareName()==echoName&&!s.identifiedProfile());
    auto nul=named();nul[3]=0;transaction(s,0xD1,nul);CHECK(!s.identifiedProfile()&&s.firmwareName().empty());
    auto extra=named();extra.push_back(0);transaction(s,0xD1,extra);CHECK(!s.identifiedProfile());
    transaction(s,0xD1,named());CHECK(s.identifiedProfile());
    s.reset();CHECK(!s.identifiedProfile()&&!s.ready());
    transaction(s,0xD1,named());CHECK(!s.identifiedProfile());
    transaction(s,0xD0,{0xD0,0x90,0,0,2});CHECK(!s.identifiedProfile());
    transaction(s,0xD1,named());CHECK(!s.identifiedProfile());
    // Non-NA observation: no identity restriction on raw evidence; qualification
    // is separate, and invalid, short or mismatching samples never set history.
    const struct Variant {const char *name;unsigned id;bool qualified;} variants[]={
        {"KBHBG009",0x900009,true},{"KBHBV002",0xc20002,true},
        {"KBHBV001",0xc20001,false},{"KBHBG010",0x900010,true},{"KBHBG010",0x90000a,false},
        {"KBHBG009",0x990009,false},{"UNKNOWN0",0x123456,false}};
    for(const auto &v:variants){
        SessionEvidence ordinary;
        const Bytes id{static_cast<std::uint8_t>(v.id>>16),static_cast<std::uint8_t>(v.id>>8),static_cast<std::uint8_t>(v.id),2};
        Bytes d0{0xd0};d0.insert(d0.end(),id.begin(),id.end());
        Bytes d1{0xd1};const std::string name(v.name);d1.insert(d1.end(),name.begin(),name.end());d1.insert(d1.end(),id.begin(),id.end());
        transaction(ordinary,0xd0,d0);transaction(ordinary,0xd1,d1);
        CHECK(!ordinary.identifiedProfile()&&ordinary.coolantFaultMappingQualified()==v.qualified);
        ordinary.observeOrdinaryCoolantFault(1,100);CHECK(!ordinary.coolantFaultAtFirstSample());
        Bytes f(28,0);f[0]=28;f[13]=0;ordinary.setExtended80(f);
        ordinary.observeOrdinaryCoolantFault(0,200);
        ordinary.observeOrdinaryCoolantFault(1,300);CHECK(!ordinary.coolantFaultSeenAt());
        f[13]=1;ordinary.setExtended80(f);ordinary.observeOrdinaryCoolantFault(1,400);CHECK(ordinary.coolantFaultSeenAt()==400&&ordinary.coolantFaultMappingQualified());
        ordinary.discardPair();ordinary.observeOrdinaryCoolantFault(0,500);CHECK(ordinary.coolantFaultSeenAt()==400);
        ordinary.reset();CHECK(!ordinary.coolantFaultSeenAt()&&!ordinary.coolantFaultAtFirstSample());
        // First observed stored bit, including unnamed ECU, is not a new fault.
        ordinary.setExtended80(f);ordinary.observeOrdinaryCoolantFault(1,600);
        CHECK(ordinary.coolantFaultAtFirstSample()&&!ordinary.coolantFaultSeenAt());
    }
    // Acquisition and coolant history belong to the negotiated session,
    // not to the result of an optional identification query.
    SessionEvidence discovered;
    discovered.setOrdinary19Transport(true);
    transaction(discovered,0xd0,ident());
    discovered.observeCompleteCoolantFault(0,100);
    discovered.observeCompleteCoolantFault(1,200);
    transaction(discovered,0xd1,{0xd1});
    CHECK(discovered.coolantFaultSeenAt()==200&&discovered.firmwareName().empty());
    transaction(discovered,0xd1,named());
    CHECK(discovered.coolantFaultSeenAt()==200&&discovered.ordinary19Transport());
    CHECK(discovered.readingProfile().generic()&&!discovered.identifiedProfile());
    transaction(discovered,0x80,a);transaction(discovered,0x7d,b);
    CHECK(discovered.ready()&&!discovered.qualifiedPair());
    CHECK(Mems217::ordinary19(discovered));
    transaction(discovered,0xd1,{0xd1});
    CHECK(discovered.coolantFaultSeenAt()==200);
    transaction(discovered,0xd1,named("ZZZZZ001"));
    CHECK(!discovered.coolantFaultSeenAt()&&discovered.firmwareName()=="ZZZZZ001");
    CHECK(discovered.ordinary19Transport()&&discovered.ordinaryTransportKnown());
    discovered.reset();
    CHECK(!discovered.ordinaryTransportKnown()&&!discovered.ordinary19Transport());
    SessionEvidence offline;
    transaction(offline,0xd0,{0xd0,0x90,0,9,1});
    transaction(offline,0xd1,{0xd1,'K','B','H','B','G','0','0','9',0x90,0,9,1});
    CHECK(Mems217::ordinary19(offline)&&!offline.ordinaryTransportKnown());
    offline.setOrdinary19Transport(false);
    CHECK(!Mems217::ordinary19(offline)&&offline.ordinaryTransportKnown());
    offline.setOrdinary19Transport(true);
    CHECK(Mems217::ordinary19(offline));
    // Identification transactions must not erase a valid acquisition just
    // because an unknown ECU does not implement D1.
    for(bool kline:{false,true}){
        SessionEvidence receipt;
        receipt.setOrdinary19Transport(kline);
        transaction(receipt,0xd0,ident());
        Bytes first(28,0),second(32,0);
        first[0]=28;first[1]=3;first[2]=0x84;
        second[0]=32;second[6]=168;
        CHECK(receipt.observeRawPair(first.data(),first.size(),second.data(),second.size(),1234));
        for(const Bytes &reply:{Bytes{},Bytes{0xd1},Bytes{0xd1,0x01}}){
            CHECK(!receipt.applyIdentificationReply(0xd1,reply));
            CHECK(receipt.ready()&&receipt.rawPairReceivedAt()==1234&&receipt.extended80()==first&&receipt.extended7d()==second);
            CHECK(receipt.firmwareName().empty());
        }
        // A newly established identity may change interpretation. Never
        // relabel the old receipt; wait for new frames.
        const SessionEvidence published=receipt;
        CHECK(receipt.applyIdentificationReply(0xd1,named("ZZZZZ001")));
        CHECK(!receipt.hasReceivedFrame()&&receipt.firmwareName()=="ZZZZZ001");
        // The queued acquisition still owns the original unnamed sample.
        CHECK(published.ready()&&published.firmwareName().empty()&&
              published.rawPairReceivedAt()==1234&&published.extended80()==first&&published.extended7d()==second);
        CHECK(receipt.observeRawPair(first.data(),first.size(),second.data(),second.size(),1235));
        CHECK(!receipt.applyIdentificationReply(0xd1,named("ZZZZZ001")));
        CHECK(receipt.ready()&&receipt.rawPairReceivedAt()==1235);
        // Silence or an echo alone cannot contradict a verified identity.
        for(const Bytes &reply:{Bytes{},Bytes{0xd1}}){
            CHECK(!receipt.applyIdentificationReply(0xd1,reply));
            CHECK(receipt.ready()&&receipt.rawPairReceivedAt()==1235&&receipt.firmwareName()=="ZZZZZ001");
            CHECK(receipt.extended80()==first&&receipt.extended7d()==second);
        }
        // A received contradictory calibration identity still invalidates attribution.
        Bytes contradictory=named("ZZZZZ001");
        contradictory.back()^=1;
        CHECK(receipt.applyIdentificationReply(0xd1,contradictory));
        CHECK(!receipt.hasReceivedFrame()&&receipt.firmwareName().empty());
        CHECK(receipt.observeRawPair(first.data(),first.size(),second.data(),second.size(),1236));
        CHECK(receipt.applyIdentificationReply(0xd0,ident()));
        CHECK(!receipt.hasReceivedFrame());
        first.resize(4);first[0]=4;second.resize(7);second[0]=7;
        CHECK(receipt.observeRawPair(first.data(),first.size(),second.data(),second.size(),1237));
        const SessionEvidence shortPublished=receipt;
        receipt.discardPair();
        CHECK(shortPublished.partialPair()&&shortPublished.rawPairReceivedAt()==1237&&
              shortPublished.extended80()==first&&shortPublished.extended7d()==second);
        CHECK(!receipt.hasReceivedFrame());
    }
    CHECK(argc==2);
    std::ifstream file(argv[1]);CHECK(file.good());
    s.reset();std::string line;int command=-1;Bytes reply;unsigned pairs=0,unidentified=0;
    // Capture transactions are finalized at the next TX or end of replay.
    auto close=[&](){
        if(command<0)return true;
        s.finish();
        if(command==0x7D){
            if(!s.identifiedProfile()){++unidentified;return s.ready()&&!s.qualifiedPair();}
            if(!s.qualifiedPair())return false;
            ++pairs;const auto m=s.measurements();
            if(m.ambient.availability!=Availability::NotUsed || m.fuel.availability!=Availability::NotUsed ||
               m.idleHot.calculated!=32 || std::abs(m.learnVoltage.calculated-13.4)>1e-9 ||
               m.throttleReference[0].calculated!=27 || m.throttleReference[1].calculated!=31.75 ||
               m.throttleReference[2].calculated!=39.75 || m.throttleReference[3].calculated!=55.5 ||
               m.learnCount.calculated!=1 || m.idleError.calculated!=int(m.idleError.raw)-32768 ||
               !s.dtc(Group::Dtc0).noFault() || !s.dtc(Group::Dtc1).noFault() ||
               !s.dtc(Group::Dtc2).noFault())return false;
        }
        return true;
    };
    while(std::getline(file,line)){
        std::istringstream in(line);std::string dir,hex;in>>dir;Bytes bytes;
        while(in>>hex){unsigned v=std::stoul(hex,nullptr,16);CHECK(v<=255);bytes.push_back(static_cast<std::uint8_t>(v));}
        if(dir=="TX"){CHECK(close());CHECK(bytes.size()==1);command=bytes[0];s.tx(bytes);}
        else if(dir=="RX")s.rx(bytes);
        else CHECK(false);
    }
    CHECK(close());CHECK(pairs==30 && unidentified==1);
    std::cout<<"MEMS16NA_SESSION_OK: real capture 31 pairs, 30 identified after D1, 1 unclassified; invalid frames and identities rejected\n";
}
