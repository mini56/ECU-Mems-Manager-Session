#include "mems222_sensor_observation.h"
#include <cassert>
#include <iostream>
using namespace Mems222;
int main(){
    Mems16Na::SessionEvidence s;
    s.tx({0xd0});s.rx({0xd0,0x90,0,9,1});s.finish();
    s.tx({0xd1});s.rx({0xd1,'K','B','H','B','G','0','0','9',0x90,0,9,1});s.finish();
    std::vector<std::uint8_t> a(28),b(33);a[0]=28;b[0]=33;
    a[5]=75;a[7]=100;a[9]=20;a[10]=0;
    s.setExtended80(a);s.setExtended7d(b);
    Observation o;auto x=sample(s);assert(x.valid&&x.stationary&&x.air==20);
    o.observe(x);assert(!o.switchResponse()&&!o.tps.changed());
    a[9]=120;a[10]=1;a[7]=90;a[5]=76;s.setExtended80(a);o.observe(sample(s));
    a[9]=20;a[10]=0;s.setExtended80(a);o.observe(sample(s));
    assert(o.switchResponse()&&o.air.changed()&&o.map.changed());
    a[14]=0x80;s.setExtended80(a);o.observe(sample(s));assert(!o.switchResponse()&&o.tps.stored);
    a[1]=3;s.setExtended80(a);o.observe(sample(s));assert(!o.switchKnown&&o.tps.count==0);
    a[5]=255;s.setExtended80(a);o.observe(sample(s));assert(o.air.count==0);
    s.discardPair();o.observe(sample(s));assert(!o.valid&&o.map.count==0);
    Mems16Na::SessionEvidence v;
    v.tx({0xd0});v.rx({0xd0,0xc2,0,2,1});v.finish();
    v.tx({0xd1});v.rx({0xd1,'K','B','H','B','V','0','0','2',0xc2,0,2,1});v.finish();
    a[1]=0;a[5]=75;a[9]=20;a[10]=0;a[14]=0;
    v.setExtended80(a);v.setExtended7d(b);
    Observation ov;ov.observe(sample(v));assert(ov.valid&&ov.air.count==1);
    a[9]=120;a[10]=1;v.setExtended80(a);ov.observe(sample(v));
    a[9]=20;a[10]=0;v.setExtended80(a);ov.observe(sample(v));
    assert(ov.switchResponse());
    v.discardPair();assert(!sample(v).valid);
    Mems16Na::SessionEvidence na;
    na.tx({0xd0});na.rx({0xd0,0x98,0,2,2});na.finish();
    na.tx({0xd1});na.rx({0xd1,'A','A','N','M','P','0','0','2',0x98,0,2,2});na.finish();
    std::vector<std::uint8_t> x80(29),x7d(33);
    x80[0]=0x80;x80[1]=28;x80[6]=85;x80[8]=99;x80[10]=32;
    x7d[0]=0x7d;x7d[1]=32;
    na.tx({0x80});na.rx(x80);na.finish();na.tx({0x7d});na.rx(x7d);na.finish();
    assert(sample(na).valid&&sample(na).air==30&&sample(na).tps==32);
    // Keep the existing observer semantics for every received byte.
    for(unsigned raw=0;raw<=255;++raw){
        x80[11]=static_cast<std::uint8_t>(raw);
        na.tx({0x80});na.rx(x80);na.finish();na.tx({0x7d});na.rx(x7d);na.finish();
        const auto observed=sample(na);
        assert(observed.switchValid==(raw<=1||(raw&(raw-1u))==0));
        assert(observed.idle==(raw==0));
    }
    Mems16Na::SessionEvidence anonymous;
    anonymous.setExtended80(a);
    auto received=sample(anonymous);
    assert(received.valid&&received.airValid&&received.tps==20&&received.switchValid);
    a[13]=2;a[14]=0xA0;anonymous.setExtended80(a);
    const auto faults=sample(anonymous);assert(faults.airStored&&faults.tpsStored&&faults.mapStored);
    a[10]=3;anonymous.setExtended80(a);assert(!sample(anonymous).switchValid);
    anonymous.discardPair();assert(!sample(anonymous).valid);
    mems_data complete{};complete.intake_air_temp=75;complete.throttle_pot=20;complete.map_kpa=100;
    Observation completeObs;completeObs.observe(sample(anonymous,&complete));
    complete.intake_air_temp=80;complete.throttle_pot=120;complete.map_kpa=90;
    completeObs.observe(sample(anonymous,&complete));
    assert(completeObs.air.changed()&&completeObs.tps.changed()&&completeObs.map.changed());
    assert(completeObs.switchKnown);
    complete.idle_switch=1;completeObs.observe(sample(anonymous,&complete));
    complete.idle_switch=0;completeObs.observe(sample(anonymous,&complete));
    assert(completeObs.switchResponse());
    // Anonymous valid packets: each sensor becomes observable at its own
    // offset, including a zero MAP or TPS. No missing field becomes zero.
    Mems16Na::SessionEvidence shortSession;
    Observation partialObs;
    for(unsigned n=1;n<=255;++n){
        std::vector<std::uint8_t> p(n,0),q(1,1);
        p[0]=static_cast<std::uint8_t>(n);
        if(n>5)p[5]=75;
        if(n>7)p[7]=0;
        if(n>9)p[9]=0;
        if(n>10)p[10]=0;
        assert(shortSession.observeRawPair(p.data(),p.size(),q.data(),q.size()));
        auto received=sample(shortSession,&complete); // no padded fallback
        assert(received.valid==(n>5));
        assert(received.airValid==(n>5));
        assert(received.mapValid==(n>7));
        assert(received.tpsValid==(n>9));
        assert(received.switchValid==(n>10));
        assert(received.stationary==(n>2));
        Observation fresh;fresh.observe(received);
        assert(fresh.air.count==unsigned(n>5));
        assert(fresh.map.count==unsigned(n>7));
        assert(fresh.tps.count==unsigned(n>9));
        if(n>7)assert(fresh.map.last==0);
        if(n>9)assert(fresh.tps.last==0);
    }
    // Changing packet sizes cannot reuse an absent sensor or switch state.
    std::vector<std::uint8_t> p(11,0),q(1,1);
    p[0]=11;p[5]=75;p[7]=100;p[9]=20;
    assert(shortSession.observeRawPair(p.data(),p.size(),q.data(),q.size()));
    partialObs.observe(sample(shortSession));
    p[5]=76;p[7]=90;p[9]=120;p[10]=1;
    assert(shortSession.observeRawPair(p.data(),p.size(),q.data(),q.size()));
    partialObs.observe(sample(shortSession));
    assert(partialObs.air.changed()&&partialObs.map.changed()&&partialObs.tps.changed());
    p.resize(8);p[0]=8;p[5]=77;
    assert(shortSession.observeRawPair(p.data(),p.size(),q.data(),q.size()));
    partialObs.observe(sample(shortSession));
    assert(partialObs.air.changed()&&partialObs.map.changed());
    assert(!partialObs.tps.count&&!partialObs.switchKnown&&!partialObs.switchResponse());
    p.resize(6);p[0]=6;
    assert(shortSession.observeRawPair(p.data(),p.size(),q.data(),q.size()));
    partialObs.observe(sample(shortSession));
    assert(partialObs.air.changed()&&!partialObs.map.count);
    // A real running engine must not qualify the stationary throttle test.
    p.resize(11,0);p[0]=11;p[1]=3;p[2]=132;p[5]=78;p[7]=99;p[9]=25;
    assert(shortSession.observeRawPair(p.data(),p.size(),q.data(),q.size()));
    partialObs.observe(sample(shortSession));
    assert(partialObs.air.count&&partialObs.map.count&&!partialObs.tps.count&&!partialObs.switchKnown);
    // Received fault evidence survives invalid physical values, running RPM,
    // a shorter subsequent frame and absence of an independent sensor.
    Observation stored;
    complete.engine_rpm=900;complete.intake_air_temp=255;
    complete.dtc0=2;complete.dtc1=0xA0;
    stored.observe(sample(anonymous,&complete));
    assert(stored.air.stored&&stored.tps.stored&&stored.map.stored);
    assert(stored.air.count==0&&stored.tps.count==0&&!stored.switchResponse());
    stored.observe(sample(anonymous));
    assert(!stored.valid&&stored.air.stored&&stored.tps.stored&&stored.map.stored);
    stored.reset();assert(!stored.air.stored&&!stored.tps.stored&&!stored.map.stored);
    // A single valid frame must not borrow a missing companion from an old
    // complete structure. Its independently received sensors remain usable.
    const std::uint8_t isolated80[]={6,0,0,0,0,75};
    assert(!shortSession.observeRawPair(isolated80,sizeof isolated80,nullptr,0,10));
    auto isolated=sample(shortSession,&complete);
    assert(isolated.valid&&isolated.stationary&&isolated.airValid&&isolated.air==20);
    assert(!isolated.mapValid&&!isolated.tpsValid&&!isolated.switchValid);
    assert(!isolated.airStored&&!isolated.tpsStored&&!isolated.mapStored);
    const std::uint8_t isolated7d[]={2,1};
    assert(!shortSession.observeRawPair(nullptr,0,isolated7d,sizeof isolated7d,11));
    assert(!sample(shortSession,&complete).valid);
    // Guided sweep: only new stationary samples; no invented OEM threshold.
    ThrottleSweep sweep;
    sweep.add(true,true,20,1000);sweep.add(true,true,120,1250);
    sweep.add(true,true,20,1600);
    assert(sweep.ready(1600)&&sweep.range.count==3&&sweep.range.low==20&&sweep.range.high==120);
    assert(sweep.result(SweepChoice::Regular,1600)==SweepResult::RegularObserved);
    assert(sweep.result(SweepChoice::Irregular,1600)==SweepResult::IrregularReported);
    assert(sweep.result(SweepChoice::NoSignal,1600)==SweepResult::Contradictory);
    sweep.add(true,true,220,1600);assert(sweep.range.high==120&&sweep.range.count==3);
    assert(sweep.result(SweepChoice::Regular,4601)==SweepResult::Incomplete);
    ThrottleSweep noChange;noChange.add(true,true,0,1000);noChange.add(true,true,0,1300);noChange.add(true,true,0,1700);
    assert(noChange.result(SweepChoice::NoSignal,1700)==SweepResult::NoVariation);
    assert(noChange.result(SweepChoice::Regular,1700)==SweepResult::Contradictory);
    ThrottleSweep running;running.add(true,true,0,1000);running.add(false,true,1,1400);
    assert(running.interrupted&&!running.ready(1400));
    ThrottleSweep missing;missing.add(true,false,0,1000);assert(missing.interrupted);
    ThrottleSweep gap;gap.add(true,true,0,1000);gap.add(true,true,20,4001);assert(gap.interrupted);
    ThrottleSweep rising;rising.add(true,true,0,1000);rising.add(true,true,50,1300);rising.add(true,true,100,1700);
    assert(rising.result(SweepChoice::Regular,1700)==SweepResult::Contradictory);
    // DDBC3907: only received voltage, exact average boundaries and freshness.
    Mems16Na::SessionEvidence volts;std::vector<std::uint8_t> voltageFrame(28);voltageFrame[0]=28;voltageFrame[8]=125;
    volts.setExtended80(voltageFrame);unsigned voltage=0;
    assert(batteryRaw(volts,nullptr,voltage)&&voltage==125);
    volts.discardPair();assert(!batteryRaw(volts,nullptr,voltage));
    BatteryObservation battery;battery.add(true,true,109,1000);battery.add(true,true,110,1250);battery.add(true,true,111,1600);
    assert(battery.meanV()==11.0&&battery.result(1600)==BatteryResult::WithinReference);
    battery.add(true,true,0,1600);assert(battery.range.count==3);
    assert(battery.result(4601)==BatteryResult::Incomplete);
    BatteryObservation low;low.add(true,true,109,1000);low.add(true,true,109,1300);low.add(true,true,109,1700);
    assert(low.result(1700)==BatteryResult::BelowReference);
    BatteryObservation high;high.add(true,true,160,1000);high.add(true,true,161,1300);high.add(true,true,162,1700);
    assert(high.result(1700)==BatteryResult::AboveReference);
    BatteryObservation upper;upper.add(true,true,160,1000);upper.add(true,true,160,1300);upper.add(true,true,160,1700);
    assert(upper.result(1700)==BatteryResult::WithinReference);
    BatteryObservation bad;bad.add(true,false,0,1000);assert(bad.interrupted&&bad.result(1000)==BatteryResult::Incomplete);
    BatteryObservation motor;motor.add(false,true,125,1000);assert(motor.interrupted);
    BatteryObservation late;late.add(true,true,125,1000);late.add(true,true,125,4001);assert(late.interrupted);
    // Three independently confirmed selector positions, no polarity assumption.
    Mems16Na::SessionEvidence pn;std::vector<std::uint8_t> pnFrame(28);pnFrame[0]=28;pnFrame[11]=4;
    pn.setExtended80(pnFrame);unsigned pnState=0;
    assert(pnRaw(pn,nullptr,pnState)&&pnState==4);
    pnFrame[11]=3;pn.setExtended80(pnFrame);assert(!pnRaw(pn,nullptr,pnState));
    pn.discardPair();assert(!pnRaw(pn,nullptr,pnState));
    auto stage=[](PnObservation &p,unsigned raw,std::int64_t start){
        p.begin(start);p.add(true,true,raw,start+100);p.add(true,true,raw,start+350);p.add(true,true,raw,start+650);
        assert(p.finish(start+650));
    };
    PnObservation pnGood;stage(pnGood,0,1000);stage(pnGood,4,3000);stage(pnGood,0,5000);
    assert(pnGood.result()==PnResult::ResponseObserved);
    PnObservation pnReverse;stage(pnReverse,4,1000);stage(pnReverse,0,3000);stage(pnReverse,4,5000);
    assert(pnReverse.result()==PnResult::ResponseObserved);
    PnObservation pnConstant;stage(pnConstant,0,1000);stage(pnConstant,0,3000);stage(pnConstant,0,5000);
    assert(pnConstant.result()==PnResult::NoChange);
    PnObservation pnReturn;stage(pnReturn,0,1000);stage(pnReturn,4,3000);stage(pnReturn,4,5000);
    assert(pnReturn.result()==PnResult::Inconsistent);
    PnObservation pnNoise;pnNoise.begin(1000);pnNoise.add(true,true,0,1100);pnNoise.add(true,true,4,1350);pnNoise.add(true,true,0,1650);
    assert(pnNoise.finish(1650));stage(pnNoise,4,3000);stage(pnNoise,0,5000);
    assert(pnNoise.result()==PnResult::Inconsistent);
    PnObservation pnShort;pnShort.begin(1000);pnShort.add(true,true,0,1400);pnShort.add(true,true,0,1450);pnShort.add(true,true,0,1500);
    assert(!pnShort.finish(1500));pnShort.add(true,true,0,1900);assert(pnShort.finish(1900));
    PnObservation pnMask;stage(pnMask,4,1000);pnMask.begin(3000);pnMask.add(true,true,8,3100);
    assert(pnMask.interrupted&&pnMask.result()==PnResult::Incomplete);
    PnObservation pnMotor;pnMotor.begin(1000);pnMotor.add(false,true,0,1100);assert(pnMotor.interrupted);
    PnObservation pnMissing;pnMissing.begin(1000);pnMissing.add(true,false,0,1100);assert(pnMissing.interrupted);
    PnObservation pnDuplicate;pnDuplicate.begin(1000);pnDuplicate.add(true,true,0,1100);pnDuplicate.add(true,true,4,1100);
    assert(pnDuplicate.range.count==1&&!pnDuplicate.unstable&&!pnDuplicate.ready(1100));
    pnDuplicate.add(true,true,0,4101);assert(pnDuplicate.interrupted);
    Mems16Na::SessionEvidence te;std::vector<std::uint8_t> tf(28);tf[0]=28;tf[3]=75;tf[5]=85;tf[13]=1;
    te.setExtended80(tf);auto tc=temperatureReading(te,nullptr,true),ta=temperatureReading(te,nullptr,false);
    assert(tc.received&&tc.plausible&&tc.celsius==20&&tc.faultKnown&&tc.storedFault);
    assert(ta.received&&ta.plausible&&ta.celsius==30&&ta.faultKnown&&!ta.storedFault);
    tf[5]=255;te.setExtended80(tf);auto badAir=temperatureReading(te,nullptr,false);assert(badAir.received&&!badAir.plausible);
    te.discardPair();auto missingTemp=temperatureReading(te,nullptr,true);assert(!missingTemp.received&&!missingTemp.faultKnown);
    TemperatureObservation temps;temps.add(tc,ta,1000);temps.add(tc,badAir,1250);temps.add(missingTemp,ta,1600);
    assert(temps.ready(1600)&&temps.coolant.count==2&&temps.coolant.stored&&temps.coolantMissing==1);
    assert(temps.air.count==2&&temps.airInvalid==1&&temps.airDtc==3&&!temps.air.stored);
    temps.add(tc,ta,1600);assert(temps.receipts==3&&!temps.ready(4601));
    TemperatureObservation noTemp;noTemp.add(missingTemp,missingTemp,1000);noTemp.add(missingTemp,missingTemp,1300);noTemp.add(missingTemp,missingTemp,1600);
    assert(noTemp.ready(1600)&&noTemp.coolant.count==0&&noTemp.airDtc==0&&noTemp.airMissing==3);
    temps.add(tc,ta,4601);assert(temps.interrupted);
    MapTransient transient;assert(!transient.start(1000));
    transient.add(true,35,800,true,true,false,1000);transient.add(true,36,810,true,true,false,1300);transient.add(true,35,800,true,true,false,1600);
    assert(transient.start(1600));transient.add(true,95,3600,false,true,false,2000);transient.add(true,22,2600,true,true,false,2300);transient.add(true,35,800,true,true,false,2600);
    assert(transient.ready(2600)&&transient.idle.count==3&&transient.pressure.low==22&&transient.pressure.high==95&&transient.rpm.high==3600);
    assert(!transient.ready(5601));
    MapTransient open;open.add(true,35,800,true,true,false,1000);open.add(true,35,800,true,true,false,1300);open.add(true,70,1000,false,true,false,1600);assert(!open.start(1600));
    MapTransient lost;lost.add(true,35,800,true,true,false,1000);lost.add(false,0,800,true,false,false,1300);assert(lost.interrupted);
    MapTransient stop;stop.add(true,35,800,true,true,false,1000);stop.add(true,100,0,true,true,false,1300);assert(stop.interrupted);
    StructuredRange mems3Temp;mems3Temp.begin(10);
    mems3Temp.add(2630,10,1000);assert(mems3Temp.raw.count==0);
    mems3Temp.add(2630,11,1000);mems3Temp.add(2730,12,1300);mems3Temp.add(2830,13,1600);
    assert(mems3Temp.ready(1600)&&mems3Temperature(unsigned(mems3Temp.raw.low))==-10.0&&mems3Temperature(unsigned(mems3Temp.raw.high))==10.0);
    mems3Temp.add(65535,13,1700);assert(mems3Temp.raw.count==3&&mems3Temp.raw.high==2830);
    assert(!mems3Temp.ready(4601)&&mems3Pressure(9500)==95.0);
    mems3Temp.add(65536,14,1800);assert(mems3Temp.interrupted);
    StructuredRange mems3Gap;mems3Gap.begin(0);mems3Gap.add(2630,1,1000);mems3Gap.add(2730,2,4001);assert(mems3Gap.interrupted);
    MapTransient queuedMap;queuedMap.add(true,35,800,true,true,false,1000);queuedMap.add(true,35,800,true,true,false,1300);queuedMap.add(true,35,800,true,true,false,1600);
    assert(queuedMap.start(1800));queuedMap.add(true,99,4000,false,true,false,1700);assert(queuedMap.pressure.count==0);
    queuedMap.add(true,90,3600,false,true,false,1900);queuedMap.add(true,20,2500,true,true,false,2200);queuedMap.add(true,35,800,true,true,false,2500);
    assert(queuedMap.ready(2500)&&queuedMap.pressure.high==90);
    std::cout<<"SESSION_222_PASSIVE_SENSOR_OBSERVATIONS_OK\n";
}
