#include "rosco.h"
#include "mems_raw_decode.h"
#include "mems16na_session_evidence.h"
#include "mems_partial_state.h"
#include "mems_sample_availability.h"
#include "mems_structured_sample.h"
#include <iostream>
#define CHECK(c) do { if(!(c)){std::cerr<<"FAIL "<<__LINE__<<": "<<#c<<"\n"; return 1;} } while(0)
int main(){
    CHECK(!MemsStructuredSample::fresh(0,10000));
    CHECK(!MemsStructuredSample::fresh(10001,10000));
    CHECK(MemsStructuredSample::fresh(7000,10000));
    CHECK(!MemsStructuredSample::fresh(6999,10000));
    CHECK(!MemsStructuredSample::plotColumn("frame80_raw"));
    CHECK(!MemsStructuredSample::plotColumn("frame7d_raw"));
    CHECK(!MemsStructuredSample::plotColumn("rpm_received_at"));
    CHECK(MemsStructuredSample::plotColumn("rpm"));
    CHECK(MemsStructuredSample::plotColumn("dtc2_raw"));
    MemsSampleAvailability validity;
    CHECK(!validity.legacyAvailable(true));
    validity.publishComplete();
    CHECK(validity.legacyAvailable(true));
    CHECK(!validity.legacyAvailable(false));
    validity.invalidate();
    CHECK(!validity.legacyAvailable(true));
    validity.publishComplete();
    CHECK(validity.legacyAvailable(true));
    validity.invalidate();
    CHECK(!validity.legacyAvailable(true));
    mems_raw_frames raw{};
    raw.frame80[0]=28; raw.frame7d[0]=32;
    raw.frame80[1]=0x12; raw.frame80[2]=0x34;
    raw.frame80[13]=1; raw.frame80[14]=0x82;
    raw.frame7d[5]=0x42; raw.frame7d[31]=0x88;
    mems_data data{};
    Mems16Na::SessionEvidence evidence;
    CHECK(evidence.observeRawPair(raw.frame80,28,raw.frame7d,32));
    CHECK(evidence.ready()&&!evidence.qualifiedPair());
    CHECK(evidence.extended80().size()==28 && evidence.extended7d().size()==32);
    CHECK(mems_decode_raw_pair(&raw,&data));
    CHECK(data.engine_rpm==0x1234 && data.dtc2==0x42 && data.uk1C==0x88 && data.fault_codes==13);
    raw.frame7d[0]=14;
    CHECK(evidence.observeRawPair(raw.frame80,28,raw.frame7d,14));
    CHECK(evidence.extended7d().size()==14);
    CHECK(evidence.partialPair());
    using MemsPartial::Lamp;
    CHECK(MemsPartial::lamp(evidence.extended80(),25,1)==Lamp::Off);
    CHECK(MemsPartial::lamp(evidence.extended7d(),6,200)==Lamp::Off);
    CHECK(MemsPartial::zeroLamp(evidence.extended7d(),6)==Lamp::On);
    CHECK(MemsPartial::lamp(evidence.extended7d(),14,1)==Lamp::Unknown);
    CHECK(!mems_decode_raw_pair(&raw,&data));
    CHECK(data.uk1C==0x88); // Failure leaves caller output unchanged.
    // Reject the invalid pair, not the independently validated frame.
    CHECK(!evidence.observeRawPair(raw.frame80,28,raw.frame7d,32,12340));
    CHECK(evidence.extended80().size()==28 && evidence.extended7d().empty());
    CHECK(!evidence.ready() && !evidence.rawPairValid() && evidence.incompleteReceipt());
    CHECK(evidence.rawPairReceivedAt()==12340);
    CHECK(evidence.dtc(Mems16Na::Group::Dtc0).faultBits==1);
    CHECK(!evidence.observeRawPair(raw.frame80,27,raw.frame7d,14,12341));
    CHECK(evidence.extended80().empty() && evidence.extended7d().size()==14);
    CHECK(!evidence.ready() && !evidence.rawPairValid() && evidence.incompleteReceipt());
    CHECK(evidence.rawPairReceivedAt()==12341);
    CHECK(!evidence.observeRawPair(raw.frame80,27,raw.frame7d,32,12342));
    CHECK(evidence.extended80().empty() && evidence.extended7d().empty());
    CHECK(!evidence.ready() && !evidence.hasReceivedFrame() && evidence.rawPairReceivedAt()==0);
    CHECK(!evidence.partialPair());
    raw.frame80[0]=15; raw.frame7d[0]=14;
    CHECK(evidence.observeRawPair(raw.frame80,15,raw.frame7d,14));
    CHECK(MemsPartial::lamp(evidence.extended80(),25,1)==Lamp::Unknown);
    CHECK(MemsPartial::zeroLamp(evidence.extended80(),18)==Lamp::Unknown);
    CHECK(MemsPartial::zeroLamp(evidence.extended80(),10)==Lamp::On);
    CHECK(MemsPartial::lamp({3,1},1,1)==Lamp::Unknown);
    CHECK(!mems_decode_raw_pair(&raw,&data));
    raw.frame80[0]=255; raw.frame7d[0]=255;
    CHECK(evidence.observeRawPair(raw.frame80,255,raw.frame7d,255));
    CHECK(evidence.extended80().size()==255 && evidence.extended7d().size()==255);
    CHECK(!evidence.partialPair());
    CHECK(mems_decode_raw_pair(&raw,&data));
    for(unsigned na=1;na<=255;++na)for(unsigned nb=1;nb<=255;++nb){
        raw.frame80[0]=static_cast<uint8_t>(na);
        raw.frame7d[0]=static_cast<uint8_t>(nb);
        CHECK(evidence.observeRawPair(raw.frame80,na,raw.frame7d,nb,12345));
        CHECK(evidence.rawPairReceivedAt()==12345);
        CHECK(evidence.partialPair()==(na<28||nb<32));
        if(evidence.partialPair()){
            CHECK(MemsPartial::faultGroup(evidence,0).received==(na>13));
            CHECK(MemsPartial::faultGroup(evidence,1).received==(na>14));
            CHECK(MemsPartial::faultGroup(evidence,2).received==(nb>5));
            CHECK(MemsPartial::faultGroup(evidence,3).received==(nb>14));
            CHECK(MemsPartial::faultGroup(evidence,4).received==(nb>17));
            CHECK(MemsPartial::faultGroup(evidence,5).received==(nb>22));
            // The fixture contains actual common DTC0/01 and DTC1/82 faults.
            CHECK(MemsPartial::systemLamp(evidence)==(na>13?Lamp::On:Lamp::Unknown));
        }
    }
    // A partial sample with no recognized fault never claims a full no-fault result.
    raw.frame80[0]=15;raw.frame7d[0]=14;raw.frame80[13]=0;raw.frame80[14]=0;raw.frame7d[5]=0;
    CHECK(evidence.observeRawPair(raw.frame80,15,raw.frame7d,14));
    CHECK(MemsPartial::systemLamp(evidence)==Lamp::Unknown);
    evidence.discardPair();CHECK(evidence.rawPairReceivedAt()==0);
    evidence.tx({0xD0});evidence.rx({0xD0,1,2,3,4});evidence.finish();
    evidence.tx({0xD1});evidence.rx({0xD1,'K','B','E','6','R','0','0','3',1,2,3,4});evidence.finish();
    raw.frame80[0]=15;raw.frame7d[0]=14;raw.frame7d[5]=3;
    CHECK(evidence.observeRawPair(raw.frame80,15,raw.frame7d,14,12346));
    CHECK(MemsPartial::faultGroup(evidence,2).confirmed==3);
    CHECK(MemsPartial::systemLamp(evidence)==Lamp::On);
    raw.frame7d[5]=0;
    CHECK(evidence.observeRawPair(raw.frame80,15,raw.frame7d,14,12347));
    CHECK(MemsPartial::systemLamp(evidence)==Lamp::Unknown);
    CHECK(MemsPartial::lambdaFault({10,0,0,0,0,0,0,0,0,1},true)==Lamp::Off);
    CHECK(MemsPartial::lambdaFault({10,0,0,0,0,0,0,0,0,0},true)==Lamp::On);
    CHECK(MemsPartial::lambdaFault({10,0,0,0,0,0,0,0,0,255},true)==Lamp::Unknown);
    CHECK(MemsPartial::lambdaFault({10,0,0,0,0,0,0,0,0,255},false)==Lamp::On);
    CHECK(MemsPartial::lambdaFault({2,1},false)==Lamp::Unknown);
    std::vector<std::uint8_t> idle(26,0);idle[0]=26;idle[20]=50;idle[25]=16;
    // At zero RPM a received idle error is not proof of an IAC fault.
    CHECK(!MemsPartial::recordedIacMinimum(idle,false));
    idle[1]=3;idle[2]=132; // 900 RPM, same IAC position and error
    CHECK(MemsPartial::recordedIacMinimum(idle,false));
    CHECK(!MemsPartial::recordedIacMinimum(idle,true));
    idle[20]=49;CHECK(!MemsPartial::recordedIacMinimum(idle,false));
    idle[20]=50;idle[10]=1;CHECK(!MemsPartial::recordedIacMinimum(idle,false));
    idle.resize(25);idle[0]=25;CHECK(!MemsPartial::recordedIacMinimum(idle,false));
    CHECK(MemsPartial::ignitionDegrees(48)==0.0);
    CHECK(MemsPartial::ignitionDegrees(0)==-24.0);
    CHECK(MemsPartial::ignitionDegrees(49)==0.5);
    // Synthetic replay of an already documented 1.9 field-level mapping.
    evidence.reset();
    evidence.tx({0xD0});evidence.rx({0xD0,0x90,0,9,0});evidence.finish();
    evidence.tx({0xD1});evidence.rx({0xD1,'K','B','H','B','G','0','0','9',0x90,0,9,0});evidence.finish();
    CHECK(evidence.coolantFaultMappingQualified());
    raw.frame80[0]=15;raw.frame7d[0]=14;raw.frame80[13]=0x81;
    CHECK(evidence.observeRawPair(raw.frame80,15,raw.frame7d,14,12348));
    CHECK(MemsPartial::faultGroup(evidence,0).raw==0x81);
    CHECK(MemsPartial::faultGroup(evidence,0).confirmed==1);
    CHECK(MemsPartial::systemLamp(evidence)==Lamp::On);
    raw.frame80[13]=0x80;
    CHECK(evidence.observeRawPair(raw.frame80,15,raw.frame7d,14,12349));
    CHECK(MemsPartial::faultGroup(evidence,0).confirmed==0);
    CHECK(MemsPartial::systemLamp(evidence)==Lamp::Unknown);
    for(int received=0;received<=1;++received)
        for(int complete=0;complete<=1;++complete)
            for(int faults=0;faults<=1;++faults){
                const Lamp expected=!received?Lamp::Unknown:faults?Lamp::On:complete?Lamp::Off:Lamp::Unknown;
                CHECK(MemsPartial::structuredFaultLamp(received!=0,complete!=0,faults!=0)==expected);
            }
    CHECK(MemsPartial::throttleDegrees(100,true)==50.0);
    CHECK(MemsPartial::throttleDegrees(100,false)==60.0);
    // Use the actual catalogue rather than hard-coding a vehicle identity.
    std::size_t profileCount=0;
    const auto *profiles=Mems16Na::catalog(profileCount);
    CHECK(profileCount>0);
    for(std::size_t n=0;n<profileCount;++n){
        const auto &profile=profiles[n];
        if(!(profile.dtc0Mask&1))continue;
        const auto id=profile.petaId;
        const std::vector<std::uint8_t> d0={0xD0,std::uint8_t(id>>16),std::uint8_t(id>>8),std::uint8_t(id),0};
        std::vector<std::uint8_t> d1={0xD1};
        d1.insert(d1.end(),profile.firmware,profile.firmware+8);
        d1.insert(d1.end(),d0.begin()+1,d0.end());
        evidence.reset();evidence.tx({0xD0});evidence.rx(d0);evidence.finish();
        evidence.tx({0xD1});evidence.rx(d1);evidence.finish();
        CHECK(evidence.identifiedProfile()==&profile);
        raw.frame80[0]=28;raw.frame7d[0]=14;raw.frame80[13]=0;
        CHECK(evidence.observeRawPair(raw.frame80,28,raw.frame7d,14,12400));
        evidence.observeOrdinaryCoolantFault(0,12400);
        raw.frame80[13]=1;
        CHECK(evidence.observeRawPair(raw.frame80,28,raw.frame7d,14,12401));
        evidence.observeOrdinaryCoolantFault(1,12401);
        CHECK(evidence.coolantFaultSeenAt()==12401);
        CHECK(!evidence.coolantFaultAtFirstSample());
    }
    std::cout<<"MEMS_RAW_POLL_DIRECT_EVIDENCE_OK: 65025 length combinations, DTC availability and receive timestamp\n";
}
