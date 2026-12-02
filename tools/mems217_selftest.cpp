#include "mems217_passive.h"
#include "ecureconnectpolicy.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace Mems217;
    assert(injectionUs(127)==-8&&injectionUs(128)==0&&injectionUs(129)==8&&injectionUs(0)==-1024&&injectionUs(254)==1008);
    assert(idleRpm(127)==-25&&idleRpm(129)==25);
    Mems16Na::SessionEvidence s;
    s.tx({0xD0});s.rx({0xD0,0x98,0,2,2});s.finish();
    s.tx({0xD1});s.rx({0xD1,'A','A','N','M','P','0','0','2',0x98,0,2,2});s.finish();
    assert(injectionProfile(s));
    // An alternate NA profile is a separate documented interpretation;
    // it must not override a negotiated ordinary 1.9 transport.
    Mems16Na::SessionEvidence alternate;
    alternate.tx({0xd0});alternate.rx({0xd0,0x90,0,0,1});alternate.finish();
    alternate.tx({0xd1});alternate.rx({0xd1,'E','K','D','M','F','0','0','0',0x90,0,0,1});alternate.finish();
    assert(alternate.identifiedProfile()&&alternate.identifiedProfile()->alternateTransmission);
    assert(!lambdaConversionProfile(alternate));
    alternate.setOrdinary19Transport(true);
    assert(lambdaConversionProfile(alternate)&&injectionConversionProfile(alternate));
    Observation o;
    auto sample=[&](unsigned t,unsigned mv,unsigned fault,unsigned loop,unsigned dtc){
        std::vector<std::uint8_t> a(29,0),b(33,0);
        a[0]=0x80;a[1]=28;a[2]=3;a[3]=132;a[4]=t;a[14]=dtc;
        b[0]=0x7d;b[1]=32;b[7]=mv/5;b[10]=fault;b[11]=loop;
        s.tx({0x80});s.rx(a);s.finish();s.tx({0x7d});s.rx(b);s.finish();o.sample(s);
    };
    sample(80,100,1,1,0);assert(o.valid&&!o.lambdaObserved);
    sample(81,800,1,1,0);sample(83,100,1,1,0);assert(o.lambdaObserved&&o.coolantObserved);
    sample(83,800,1,0,0);assert(!o.lambdaObserved&&o.crossings==0);
    sample(83,800,0,1,1);assert(o.lambdaFault&&o.coolantFault&&!o.coolantObserved);
    s.discardPair();o.sample(s);assert(!o.valid&&!o.lambdaObserved);
    // Distinct MEMS 1.9 firmware; raw data must be a current complete pair.
    Mems16Na::SessionEvidence n;
    n.tx({0xd0});n.rx({0xd0,0x99,0,9,1});n.finish();
    n.tx({0xd1});n.rx({0xd1,'K','B','H','B','G','0','0','9',0x99,0,9,1});n.finish();
    // Contradictory identity must not select a verified decoder.
    assert(!n.identifiedProfile()&&!injectionProfile(n)&&!passiveProfile(n));
    n.tx({0xd0});n.rx({0xd0,0x90,0,9,1});n.finish();
    n.tx({0xd1});n.rx({0xd1,'K','B','H','B','G','0','0','9',0x90,0,9,1});n.finish();
    assert(!n.identifiedProfile()&&injectionProfile(n)&&passiveProfile(n));
    std::vector<std::uint8_t> a19(28,0),b19(32,0);
    a19[0]=28;a19[1]=3;a19[2]=132;a19[3]=100;
    b19[0]=32;b19[6]=160;b19[9]=1;b19[10]=1;b19[11]=129;
    n.setExtended80(a19);n.setExtended7d(b19);o.sample(n);
    assert(o.valid&&o.mv==800&&present(frame7d(n),11)&&injectionUs(frame7d(n).bytes[11])==8);
    n.discardPair();o.sample(n);assert(!o.valid&&!present(frame7d(n),11));
    // Another historically supported injection profile: use its own XF3 identity.
    n.tx({0xd0});n.rx({0xd0,0xc2,0,1,1});n.finish();
    n.tx({0xd1});n.rx({0xd1,'K','B','H','B','V','0','0','1',0xc2,0,1,1});n.finish();
    assert(injectionProfile(n)&&!passiveProfile(n));
    n.setExtended80(a19);n.setExtended7d(b19);
    assert(present(frame7d(n),11)&&injectionUs(frame7d(n).bytes[11])==8);
    n.tx({0xd0});n.rx({0xd0,0x90,0,1,1});n.finish();
    n.tx({0xd1});n.rx({0xd1,'K','B','H','B','V','0','0','1',0x90,0,1,1});n.finish();
    assert(!injectionProfile(n)&&!passiveProfile(n));
    // Field-specific proof for 010; no other decoder selected by this extension.
    n.tx({0xd0});n.rx({0xd0,0x90,0,0x10,1});n.finish();
    n.tx({0xd1});n.rx({0xd1,'K','B','H','B','G','0','1','0',0x90,0,0x10,1});n.finish();
    assert(n.fieldCompatible010()&&n.coolantFaultMappingQualified()&&injectionConversionProfile(n));
    assert(!injectionProfile(n)&&!passiveProfile(n));
    n.tx({0xd0});n.rx({0xd0,0x90,0,0x0a,1});n.finish();
    n.tx({0xd1});n.rx({0xd1,'K','B','H','B','G','0','1','0',0x90,0,0x0a,1});n.finish();
    assert(!n.fieldCompatible010()&&!n.coolantFaultMappingQualified()&&!injectionConversionProfile(n));
    Mems16Na::SessionEvidence anonymous;
    anonymous.setExtended80(a19);anonymous.setExtended7d(b19);o.sample(anonymous);
    assert(o.coolantValid&&o.lambdaValid&&o.mv==800&&o.lambdaStateQualified&&o.coolantFaultQualified);
    b19[6]=20;anonymous.setExtended7d(b19);o.sample(anonymous);
    b19[6]=160;anonymous.setExtended7d(b19);o.sample(anonymous);
    assert(o.crossings>=2&&o.lambdaObserved&&o.lambdaStateQualified);
    b19[10]=2;anonymous.setExtended7d(b19);o.sample(anonymous);
    assert(o.lambdaStateQualified&&o.lambdaValid&&o.closedLoop);
    anonymous.discardPair();o.sample(anonymous);assert(!o.valid);
    // A confirmed fault at 7D/09 does not depend on receiving 7D/0A.
    // Test every possible response length, including absent status and loop.
    for(unsigned size=1;size<=255;++size){
        std::vector<std::uint8_t> a=a19,b(size,0);
        b[0]=static_cast<std::uint8_t>(size);
        if(size>6)b[6]=160;
        if(size>10)b[10]=1;
        assert(anonymous.observeRawPair(a.data(),a.size(),b.data(),b.size()));
        Observation q;q.sample(anonymous);
        assert(q.lambdaValid==(size>6));
        assert(q.lambdaFault==(size>9));
        assert(q.lambdaStateQualified==(size>10));
        assert(!q.lambdaObserved);
        if(size>9){
            b[9]=1;
            assert(anonymous.observeRawPair(a.data(),a.size(),b.data(),b.size()));
            q.sample(anonymous);assert(!q.lambdaFault);
            assert(q.lambdaStateQualified==(size>10));
            b[9]=2;
            assert(anonymous.observeRawPair(a.data(),a.size(),b.data(),b.size()));
            q.sample(anonymous);assert(!q.lambdaFault&&!q.lambdaStateQualified);
        }
    }
    anonymous.discardPair();o.sample(anonymous);assert(!o.valid);
    mems_data complete{};complete.engine_rpm=900;complete.coolant_temp=80;complete.lambda_voltage=20;
    complete.lambda_sensor_status=1;complete.closed_loop=1;
    o.sample(anonymous,&complete);assert(o.valid&&o.mv==100&&o.lambdaStateQualified);
    complete.lambda_voltage=160;complete.coolant_temp=84;o.sample(anonymous,&complete);
    complete.lambda_voltage=20;o.sample(anonymous,&complete);
    assert(o.lambdaObserved&&o.coolantObserved&&o.crossings==2);
    complete.engine_rpm=0;o.sample(anonymous,&complete);assert(!o.valid);
    complete.dtc0=1;complete.lambda_sensor_status=0;
    o.sample(anonymous,&complete);
    assert(!o.valid&&!o.lambdaObserved&&!o.coolantObserved&&o.lambdaFault&&o.coolantFault);
    complete.engine_rpm=900;complete.coolant_temp=255;
    o.sample(anonymous,&complete);
    assert(!o.coolantValid&&o.coolantFault);
    // Independent fault status with missing RPM in the other packet.
    const std::uint8_t shortA[]={1};
    const std::uint8_t statusB[]={10,0,0,0,0,0,0,0,0,0};
    assert(anonymous.observeRawPair(shortA,1,statusB,10));
    o.sample(anonymous);
    assert(!o.valid&&!o.lambdaObserved&&o.lambdaFault&&!o.coolantFault);
    // Missing current status must not retain an old positive fault.
    const std::uint8_t shortB[]={1};
    assert(anonymous.observeRawPair(shortA,1,shortB,1));
    o.sample(anonymous);
    assert(!o.lambdaFault&&!o.coolantFault&&!o.valid);
    EcuReconnectPolicy p;using O=EcuReconnectPolicy::Outcome;
    assert(p.startManual()&&p.established());assert(p.cancel());assert(p.closed()==O::None&&p.startManual());
    assert(p.established()&&p.lost()&&p.closed()==O::Retry);
    for(int i=1;i<=3;++i){assert(p.startRetry());assert(p.failed()==(i==3?O::Alert:O::Retry));}
    assert(p.idle()&&p.startManual());
    std::cout<<"SESSION_217_PASSIVE_CONVERSIONS_RECONNECT_OK\n";
}
