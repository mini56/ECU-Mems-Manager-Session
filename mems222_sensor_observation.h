#pragma once
// Observation of already-received ordinary frames only. No new ECU request.
// No access to current fault/substitution RAM flags, no physical switch claim.
#include "mems220_measurements.h"
namespace Mems222 {
struct Sample {
    bool valid=false, stationary=false, airValid=false, switchValid=false;
    bool tpsStored=false, airStored=false, mapStored=false, idle=false;
    unsigned tps=0, map=0;
    int air=0;
};
inline Sample sample(const Mems16Na::SessionEvidence &s,const mems_data *complete=nullptr){
    using namespace Mems16Na;
    Sample r;
    const bool na=s.identifiedProfile()!=nullptr;
    const bool nineteen=Mems220::profile19(s);
    const auto a=Mems217::frame80(s);
    if(s.partialPair())complete=nullptr;
    const bool captured=Mems217::present(a,10);
    if(!captured&&!complete)return r;
    r.valid=true;r.stationary=(captured?word(a,1):complete->engine_rpm)==0;
    const unsigned air=captured?a.bytes[5]:complete->intake_air_temp;
    r.airValid=Mems219::temperatureAvailable(air);
    r.air=Mems219::temperatureC(air);
    r.tps=captured?a.bytes[9]:complete->throttle_pot;
    r.map=captured?a.bytes[7]:complete->map_kpa;
    // NA table returns a masked bit, not necessarily the normalized value 1.
    const unsigned sw=captured?a.bytes[10]:complete->idle_switch;
    // Ordinary 0/1 contact states are already interpreted by the legacy
    // poll; only a non-binary masked value needs the NA-specific mapping.
    r.switchValid=sw<=1||(na&&(sw&(sw-1u))==0);
    r.idle=sw==0;
    const unsigned dtc0=Mems217::present(a,13)?a.bytes[13]:complete?complete->dtc0:0;
    const unsigned dtc1=Mems217::present(a,14)?a.bytes[14]:complete?complete->dtc1:0;
    r.airStored=(na||nineteen)&&(dtc0&2)!=0;
    r.tpsStored=(na||nineteen)&&(dtc1&0x80)!=0;
    r.mapStored=(na||nineteen)&&(dtc1&0x20)!=0;
    return r;
}
struct Range {
    unsigned count=0;
    int first=0,last=0,low=0,high=0;
    bool stored=false;
    void clear(){*this=Range();}
    void add(int v,bool fault){
        if(!count){first=low=high=v;}
        last=v;if(v<low)low=v;if(v>high)high=v;
        stored=stored||fault;if(count<1000000u)++count;
    }
    bool changed()const{return count>=2&&high>low;}
};
struct Observation {
    Range air,tps,map;
    bool valid=false,switchKnown=false,lastIdle=false;
    unsigned transitions=0;
    void reset(){*this=Observation();}
    void observe(const Sample &s){
        if(!s.valid){reset();return;}
        valid=true;
        if(s.airValid)air.add(s.air,s.airStored);else air.clear();
        // Only observe throttle progression and idle-state transitions with
        // the engine stopped. Restarting the engine discards this observation.
        if(!s.stationary){tps.clear();switchKnown=false;transitions=0;}
        else {
            tps.add(int(s.tps),s.tpsStored);
            if(s.switchValid){
                if(switchKnown&&lastIdle!=s.idle&&transitions<1000000u)++transitions;
                lastIdle=s.idle;switchKnown=true;
            }else {switchKnown=false;transitions=0;}
        }
        map.add(int(s.map),s.mapStored);
    }
    bool switchResponse()const{return switchKnown&&transitions>=2&&tps.changed()&&!tps.stored;}
};
}
