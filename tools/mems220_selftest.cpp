#include "mems220_measurements.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Mems16Na;
static SessionEvidence fixture(unsigned id0=0x90){
    SessionEvidence s;
    s.tx({0xd0});s.rx({0xd0,static_cast<std::uint8_t>(id0),0,9,1});s.finish();
    s.tx({0xd1});s.rx({0xd1,'K','B','H','B','G','0','0','9',static_cast<std::uint8_t>(id0),0,9,1});s.finish();
    std::vector<std::uint8_t> a(28),b(33);
    a[0]=28;a[16]=32;a[17]=143;b[0]=33;b[19]=126;b[20]=0x7f;b[21]=0xff;b[31]=7;
    for(unsigned i=0;i<4;++i){b[23+2*i]=42;b[24+2*i]=128;}
    s.setExtended80(a);s.setExtended7d(b);return s;
}
int main(){
    auto s=fixture();auto m=Mems220::decode(s);
    assert(m.profile&&m.pair&&m.hotPosition.calculated==32);
    assert(std::abs(m.learnVoltage.calculated-14.3)<1e-9);
    assert(m.idleCorrection.calculated==-50&&m.idleError.calculated==-1);
    assert(m.throttleReference.calculated==42.5&&m.learnCount.calculated==7);
    auto a=s.extended80();auto states=s.extended7d();
    a[11]=128;a[12]=0;a[27]=0;states[1]=64;states[32]=8;
    s.setExtended80(a);s.setExtended7d(states);m=Mems220::decode(s);
    assert(m.dn.calculated==1&&m.ac.calculated==1&&m.ignition80.calculated==0&&m.ignition7d.calculated==1&&m.fanRequest.calculated==1);
    a[27]=1;states[32]=7;s.setExtended80(a);s.setExtended7d(states);m=Mems220::decode(s);
    assert(m.ignition80.availability==Availability::Unverified&&m.ignition80.raw==1);
    assert(m.ignition7d.availability==Availability::Unverified&&m.ignition7d.raw==64);
    assert(m.fanRequest.availability==Availability::Unverified&&m.fanRequest.raw==7);
    a[11]=0;a[12]=1;states[1]=0;states[32]=0;s.setExtended80(a);s.setExtended7d(states);m=Mems220::decode(s);
    assert(m.dn.calculated==0&&m.ac.calculated==0&&m.ignition7d.calculated==0&&m.fanRequest.calculated==0);
    auto wrong=fixture(0x99);assert(!Mems220::decode(wrong).profile);
    const auto unqualified=Mems220::decode(wrong);
    assert(unqualified.hotPosition.availability==Availability::Unverified&&unqualified.hotPosition.raw==32);
    assert(unqualified.learnCount.availability==Availability::Unverified&&unqualified.learnCount.raw==7);
    assert(unqualified.idleCorrection.availability==Availability::Available&&unqualified.idleCorrection.calculated==-50);
    assert(!Mems217::injectionProfile(wrong)&&!Mems217::passiveProfile(wrong));
    assert(!Mems219::injectionAvailable(wrong)&&!Mems219::lambdaQualified(wrong));
    auto b=s.extended7d();
    auto longA=s.extended80(),longB=b;longA.push_back(0);longA[0]=29;longB.push_back(0);longB[0]=34;
    s.setExtended80(longA);s.setExtended7d(longB);
    m=Mems220::decode(s);assert(m.pair&&m.idleError.calculated==-1&&m.learnCount.calculated==7);
    longA.pop_back();longA[0]=28;s.setExtended80(longA);
    b[29]++;s.setExtended7d(b);
    m=Mems220::decode(s);assert(m.pair&&m.references[0].calculated==42.5&&m.references[3].calculated==43.5);
    // Independently received words: a missing or different later reference
    // does not suppress any complete earlier word.
    const auto full=fixture().extended7d();
    for(unsigned n=1;n<=33;++n){
        auto prefix=full;prefix.resize(n);prefix[0]=static_cast<std::uint8_t>(n);
        auto partial=fixture();
        auto pa=partial.extended80();
        assert(partial.observeRawPair(pa.data(),pa.size(),prefix.data(),prefix.size()));
        const auto m=Mems220::decode(partial);
        assert(m.throttleReference.availability==(n>=25?Availability::Available:Availability::Missing));
        if(n>=25)assert(m.throttleReference.calculated==42.5);
        if(n>=27){
            prefix[25]++;
            assert(partial.observeRawPair(pa.data(),pa.size(),prefix.data(),prefix.size()));
            const auto different=Mems220::decode(partial);
            assert(different.references[0].calculated==42.5&&different.references[1].calculated==43.5);
        }
    }
    {
        Value hot=missing(),learn=missing(),idle=missing(),count=missing();
        Value refs[4]={missing(),unverified(10880),missing(),unverified(10880)};
        Mems220::qualifyCommonFields(hot,learn,idle,count,refs);
        assert(refs[0].availability==Availability::Missing&&refs[2].availability==Availability::Missing);
        assert(refs[1].availability==Availability::Available&&refs[1].calculated==42.5);
        assert(refs[3].availability==Availability::Available&&refs[3].calculated==42.5);
    }
    b.resize(14);b[0]=14;s.setExtended7d(b);
    const auto shortSample=Mems220::decode(s);
    assert(!shortSample.pair&&shortSample.learnVoltage.availability==Availability::Available);
    assert(shortSample.idleError.availability==Availability::Missing);
    assert(Mems220::hasReceivedFields(wrong));
    s.discardPair();m=Mems220::decode(s);assert(m.profile&&!m.pair&&m.idleError.availability==Availability::Missing);
    mems_data complete{};complete.idle_hot=32;complete.uk2=143;complete.idle_speed_offset=126;
    complete.idle_error2=0x7f;complete.uk10=0xff;complete.uk1C=7;
    complete.uk11=complete.uk13=complete.uk15=complete.uk1A=42;
    complete.uk12=complete.uk14=complete.uk16=complete.uk1B=128;
    assert(Mems220::hasReceivedFields(s,&complete));
    SessionEvidence anonymous;
    assert(Mems220::hasReceivedFields(anonymous,&complete));
    const auto anonymousComplete=Mems220::decode(anonymous,&complete);
    assert(!anonymousComplete.profile&&anonymousComplete.hotPosition.raw==32);
    assert(anonymousComplete.hotPosition.availability==Availability::Unverified);
    assert(anonymousComplete.learnCount.raw==7&&anonymousComplete.idleError.raw==32767);
    assert(anonymousComplete.fanRequest.availability==Availability::Missing);
    assert(!Mems220::hasReceivedFields(anonymous));
    complete.uk1C=0;
    assert(Mems220::decode(anonymous,&complete).learnCount.raw==0);
    complete.uk1C=7;
    m=Mems220::decode(s,&complete);
    assert(m.profile&&!m.pair&&m.idleError.calculated==-1&&m.idleCorrection.calculated==-50);
    assert(m.throttleReference.calculated==42.5&&m.learnCount.calculated==7);
    assert(m.fanRequest.availability==Availability::Missing);
    complete.uk1B=0;
    assert(Mems220::decode(s,&complete).references[0].calculated==42.5);
    assert(Mems220::decode(s,&complete).references[3].calculated==42.0);
    s.reset();assert(!Mems220::decode(s).profile);
    // Exact independent identity of the equivalent firmware.
    auto v=fixture();
    v.tx({0xd0});v.rx({0xd0,0xc2,0,2,1});v.finish();
    v.tx({0xd1});v.rx({0xd1,'K','B','H','B','V','0','0','2',0xc2,0,2,1});v.finish();
    auto orig=fixture();
    v.setExtended80(orig.extended80());v.setExtended7d(orig.extended7d());
    m=Mems220::decode(v);
    assert(m.profile&&m.pair&&m.hotPosition.calculated==32&&m.learnCount.calculated==7);
    assert(m.idleCorrection.calculated==-50&&m.idleError.calculated==-1&&m.throttleReference.calculated==42.5);
    assert(Mems217::passiveProfile(v)&&Mems217::injectionProfile(v));
    auto va=v.extended80();auto vb=v.extended7d();
    va[1]=3;va[2]=132;va[3]=100;va[5]=75;vb[6]=160;vb[9]=1;vb[10]=1;vb[11]=129;vb[12]=100;
    v.setExtended80(va);v.setExtended7d(vb);
    Mems217::Observation o;o.sample(v);
    assert(o.valid&&o.mv==800&&Mems219::injectionAvailable(v)&&Mems219::lambdaQualified(v));
    assert(Mems218::coolantSample(true,v).availability==Mems218::CoolantAvailability::Ready);
    v.discardPair();assert(!Mems220::decode(v).pair&&!Mems219::injectionAvailable(v));
    v.tx({0xd0});v.rx({0xd0,0x90,0,2,1});v.finish();
    v.tx({0xd1});v.rx({0xd1,'K','B','H','B','V','0','0','2',0x90,0,2,1});v.finish();
    assert(!Mems220::profile19(v)&&!Mems217::passiveProfile(v)&&!Mems217::injectionProfile(v));
    // Regression: negotiated ordinary MEMS 1.9, with no D0 or D1.
    SessionEvidence live;live.setOrdinary19Transport(true);
    std::vector<std::uint8_t> x(28),y(33);x[0]=28;y[0]=33;
    x[16]=40;x[17]=135;x[11]=128;x[12]=1;x[27]=0;
    y[1]=64;y[2]=10;y[11]=128;y[12]=100;y[19]=128;
    y[20]=0x7b;y[21]=0x1e;y[31]=0;
    for(unsigned i=0;i<4;++i){y[23+2*i]=34;y[24+2*i]=192;}
    assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
    const auto fresh=Mems220::decode(live);
    assert(!live.hasIdentity()&&live.firmwareName().empty()&&fresh.profile);
    assert(fresh.hotPosition.calculated==40&&fresh.learnVoltage.calculated==13.5);
    assert(fresh.idleError.calculated==-1250&&fresh.learnCount.calculated==0);
    for(const auto &r:fresh.references)assert(r.availability==Availability::Available&&r.calculated==34.75);
    assert(Mems219::correctionReading(live,false).kind==Mems219::CorrectionKind::Qualified);
    assert(Mems219::correctionReading(live,false).value==0);
    assert(Mems219::correctionReading(live,true).kind==Mems219::CorrectionKind::Qualified);
    assert(Mems219::correctionReading(live,true).value==0);
    assert(Mems219::ordinaryThrottleDeg(live,10)==5);
    assert(Mems217::ordinaryIdleSwitchKnown(live,16));
    // 80/13-14 is the magnitude; 7D/14-15 carries the signed error.
    x[19]=0x04;x[20]=0xe2;
    assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
    assert(word(live.frame80(),19)==1250&&Mems220::decode(live).idleError.calculated==-1250);
    // Verify every possible source half-degree magnitude against the exact
    // quantizer, including zero and the extreme RAM=0 case.
    for(unsigned half=0;half<=128;++half){
        x[0x15]=static_cast<std::uint8_t>(half*204u/256u);
        assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
        const auto v=Mems219::ignitionOffsetMagnitude(live);
        assert(v.availability==Availability::Available&&v.raw==x[0x15]);
        assert(v.minHalfDegrees<=half&&half<=v.maxHalfDegrees);
        for(unsigned n=v.minHalfDegrees;n<=v.maxHalfDegrees;++n)assert(n*204u/256u==v.raw);
    }
    x[0x15]=103;assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
    assert(Mems219::ignitionOffsetMagnitude(live).availability==Availability::Unverified);
    mems_data dll{};dll.ignition_advance_offset=10;
    SessionEvidence noTrace;noTrace.setOrdinary19Transport(true);
    assert(Mems219::ignitionOffsetMagnitude(noTrace,&dll).availability==Availability::Available);
    assert(Mems219::ignitionOffsetMagnitude(noTrace).availability==Availability::Missing);
    assert(Mems219::ignitionOffsetMagnitude(SessionEvidence{},&dll).availability==Availability::Unverified);
    auto constant=fixture();assert(Mems219::ordinary80x1A(constant).availability==Availability::NotUsed);
    auto contradictory=constant.extended80();contradictory[0x1a]=1;constant.setExtended80(contradictory);
    assert(Mems219::ordinary80x1A(constant).availability==Availability::Unverified&&Mems219::ordinary80x1A(constant).raw==1);
    assert(Mems219::ordinary80x1A(live).availability==Availability::Unverified);
    // Zero/nonzero is a documented wire convention, not a firmware whitelist.
    for(unsigned n=0;n<=255;++n){
        y[10]=static_cast<std::uint8_t>(n);
        assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
        assert(Mems217::ordinaryLoopKnown(live,n));
        const auto loop=live.measurements().closedLoop;
        assert(loop.availability==Availability::Available&&loop.raw==n&&loop.calculated==double(n!=0));
    }
    // 80/0F and 7D/13 have one RAM source; the former can wrap.
    assert(Mems219::ordinaryIdleAmplitude(16,Mems16Na::ordinaryIdleSigned(132)).calculated==100);
    assert(Mems219::ordinaryIdleAmplitude(0,Mems16Na::ordinaryIdleSigned(64)).calculated==1600);
    assert(Mems219::ordinaryIdleAmplitude(16,Mems16Na::missing()).availability==Availability::Unverified);
    for(unsigned ram=0;ram<=255;++ram){
        const int n=128-int(ram);
        const unsigned magnitude=unsigned(n<0?-n:n);
        x[21]=static_cast<std::uint8_t>(magnitude*204u/256u);
        y[18]=static_cast<std::uint8_t>(Mems219::ignitionAdjustmentWire19(ram));
        assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
        const auto a=Mems219::ordinaryIgnitionAdjustment(live);
        assert(a.availability==Availability::Available&&a.minHalfDegrees<=n&&a.maxHalfDegrees>=n);
    }
    y[18]=48;x[21]=0;assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
    const auto neutral=Mems219::ordinaryIgnitionAdjustment(live);
    assert(neutral.availability==Availability::Available&&neutral.minHalfDegrees==0&&neutral.maxHalfDegrees==0);
    // 7D/20 exists only when received. A legitimate zero is not missing.
    y[32]=8;assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
    assert(Mems220::decode(live).fanRequest.availability==Availability::Unverified&&Mems220::decode(live).fanRequest.raw==8);
    auto shorter=y;shorter.pop_back();shorter[0]=static_cast<std::uint8_t>(shorter.size());
    assert(live.observeRawPair(x.data(),x.size(),shorter.data(),shorter.size()));
    assert(Mems220::decode(live).fanRequest.availability==Availability::Missing);
    assert(Mems220::decode(live).pair); // 32 bytes are a valid complete ordinary sample
    assert(!Mems19FieldFacts::fanRequestDocumented("TBP7F015"));
    assert(Mems19FieldFacts::fanRequestDocumented("KLH4V010"));
    y[32]=0;assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
    assert(Mems220::decode(live).fanRequest.availability==Availability::Unverified&&Mems220::decode(live).fanRequest.raw==0);
    assert(!Mems217::ordinaryLoopKnown(live,256));
    assert(Mems16Na::ordinaryClosedLoop(256).availability==Availability::Missing);
    y[11]=129;y[12]=103;
    assert(live.observeRawPair(x.data(),x.size(),y.data(),y.size()));
    assert(Mems219::correctionReading(live,false).value==8&&Mems219::correctionReading(live,true).value==3);
    live.reset();assert(!live.ordinary19Transport());
    std::cout<<"MEMS_ORDINARY_DECODE_WITHOUT_FIRMWARE_WHITELIST_PASS\n";
}
