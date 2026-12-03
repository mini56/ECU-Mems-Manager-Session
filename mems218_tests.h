#pragma once
// Read-only qualification and observation, independent of serial transport.
#include "mems217_passive.h"
#include "protocolcontext.h"
#include "rosco.h"
namespace Mems218 {
enum class GaugeState { Disconnected, Unidentified, Unsupported, AwaitData, EngineRunning, AwaitBench };
inline bool gaugePathDocumented(const std::string &f) {
    // Verified ROM paths: command 00/10, force consumer, physical output and F4.
    return f=="AANMP000"||f=="AANMP001"||f=="AANMP002"||
           f=="ABNMF030"||f=="ABNMF032"||f=="ABNMP002"||
           f=="ABNMP005"||f=="ABNMP006"||f=="ACNMF024"||
           f=="ACNMF026"||f=="ACNMP001"||f=="ACNMP003"||
           f=="ACNMP004"||f=="ACNMP005"||f=="EKDMF009";
}
inline GaugeState gaugeState(bool connected,const Mems16Na::SessionEvidence *s) {
    if(!connected)return GaugeState::Disconnected;
    if(!s)return GaugeState::Unidentified;
    const auto a=Mems217::frame80(*s);
    if(Mems217::present(a,2)&&Mems16Na::word(a,1)>0)return GaugeState::EngineRunning;
    // Documentary path qualification is separate from received safety fields.
    if(!Mems217::present(a,25))return GaugeState::AwaitData;
    if(a.bytes[25]!=0)return GaugeState::EngineRunning;
    // The active test also checks the worker interlock and fresh measurements.
    return GaugeState::AwaitBench;
}
// Compatible physical output paths, normal diagnostic mode, exact D0/D1 identity.
// Gauge: documented physical output paths; tachometer: calibrated speed
// simulation only (not the different logical-output-only 6B/63 variant).
enum class InstrumentAction : int { None=0, GaugeMin=1, GaugeMax=2, Tachometer=3 };
struct InstrumentProfile { const char *name; std::uint32_t identity; };
inline bool instrumentDocumented(InstrumentAction action,const Mems16Na::SessionEvidence &s) {
    if(action==InstrumentAction::GaugeMin||action==InstrumentAction::GaugeMax)
        return s.identifiedProfile()!=nullptr && gaugePathDocumented(s.firmwareName());
    if(action!=InstrumentAction::Tachometer||s.identifiedProfile()!=nullptr)return false;
    static const InstrumentProfile tachometerProfiles[]={
        {"TAHHG019",0x900019u},{"TBH7G019",0x900019u},{"TFH7G028",0x900028u},
        {"TFH7G029",0x900029u},{"TAH7G018",0x900018u},{"REGI1371",0x901371u},
        {"TAHHV006",0xAD0006u},{"TFH7G025",0x900025u},{"TFHSG011",0x900011u},
        {"TFHSV000",0x510000u},{"TFHSV006",0x510006u},
        // Additional ROM handlers 6B/63 and XF1/XF3 0/3000 rpm calibrations checked.
        {"REGI1369",0x901369u},
        {"TFH7G026",0x900026u},
        {"TFH7G027",0x900027u},
        {"TFHSG012",0x900012u},
        {"TFHSG013",0x900013u},
        {"TFHSG014",0x900014u},
        {"TAHHG013",0x900013u},
        {"TAHHV003",0xAD0003u},
        {"TAHHV004",0xAD0004u},
        {"TAHHV005",0xAD0005u},
        {"TBH7G016",0x900016u},
        {"TBH7G017",0x900017u},
        {"TFHSV001",0x510001u},
        {"TFHSV002",0x510002u},
        {"TFHSV003",0x510003u},
        {"TFHSV004",0x510004u},
        {"TFHSV005",0x510005u},
        {"TAH7V002",0xA90002u},
        {"TAH7V003",0xA90003u},
        {"TAH7V004",0xA90004u},
        {"TAH8V001",0xA80001u},
        {"TBH7V003",0xA70003u},
        {"TBH7V004",0xA70004u},
        {"TBH7V005",0xA70005u},
        {"TBH7V006",0xA70006u},
        {"TBH7V007",0xA70007u},
        {"TFH7V004",0x440004u},
        {"TFH7V005",0x440005u},
        {"TFH7V006",0x440006u},
        {"TFH7V007",0x440007u}
    };
    const auto &id=s.identity();
    const auto identity=(std::uint32_t(id[0])<<16)|(std::uint32_t(id[1])<<8)|id[2];
    for(const auto &p:tachometerProfiles)
        if(s.firmwareName()==p.name&&identity==p.identity)return true;
    return false;
}
// Eligibility depends on the negotiated transport, not a firmware whitelist.
// Documentary evidence is retained separately; an eligible bench test is not a proof of physical output.
inline bool instrumentSupported(InstrumentAction action,MemsEcuFamily family) {
    return action==InstrumentAction::Tachometer ? family==MemsEcuFamily::Mems19 :
        (action==InstrumentAction::GaugeMin||action==InstrumentAction::GaugeMax)&&family==MemsEcuFamily::Rosco13_16;
}
// Only the safety fields are required; a shorter, coherent ordinary pair
// can contain all of them. Never use a padded sample for absent fields.
inline bool instrumentSafetyFieldsAvailable(InstrumentAction action,const Mems16Na::SessionEvidence &s,MemsEcuFamily family,const mems_data *complete=nullptr) {
    if(!instrumentSupported(action,family))return false;
    if(s.incompleteReceipt())complete=nullptr;
    const auto a=Mems217::frame80(s),b=Mems217::frame7d(s);
    // A successful complete normal read contains the same safety fields.
    // The worker still requires a new sample and checks all interlocks.
    if(complete&&!s.rawPairValid())return true;
    if(!s.rawPairValid()||!Mems217::present(a,2)||!Mems217::present(a,25)||!Mems217::present(b,1))return false;
    return (!(family==MemsEcuFamily::Mems19&&b.bytes[1]==64)&&!s.identifiedProfile())||
        Mems217::present(a,27);
}
inline bool instrumentSafeSample(InstrumentAction action,const Mems16Na::SessionEvidence &s,MemsEcuFamily family,const mems_data *complete=nullptr) {
    if(s.incompleteReceipt())complete=nullptr;
    if(!instrumentSafetyFieldsAvailable(action,s,family,complete))return false;
    const auto a=Mems217::frame80(s),b=Mems217::frame7d(s);
    const bool captured=s.rawPairValid()||!complete;
    const unsigned rpm=captured?Mems16Na::word(a,1):complete->engine_rpm;
    const unsigned crank=captured?a.bytes[25]:complete->uk3;
    const unsigned ignition=captured?b.bytes[1]:complete->ignition_switch;
    const bool haveOff=captured?Mems217::present(a,27):true;
    const unsigned ignitionOff=captured?(haveOff?a.bytes[27]:0):complete->uk5;
    // Keep consistency checks whenever both independent representations exist.
    if(complete&&captured&&(rpm!=complete->engine_rpm||crank!=complete->uk3||
       ignition!=complete->ignition_switch||(haveOff&&ignitionOff!=complete->uk5)))return false;
    if(rpm!=0||crank!=0)return false;
    const bool ignitionOn=ignition==1||
        (family==MemsEcuFamily::Mems19&&ignition==64&&haveOff&&ignitionOff==0);
    if(!ignitionOn)return false;
    if(s.identifiedProfile()&&(!haveOff||ignitionOff!=0))return false;
    return true;
}
inline unsigned instrumentCommand(InstrumentAction action) {
    switch(action){
        case InstrumentAction::GaugeMin:return 0x00u;
        case InstrumentAction::GaugeMax:return 0x10u;
        case InstrumentAction::Tachometer:return 0x6Bu;
        default:return 0x100u;
    }
}
constexpr unsigned instrumentDurationMs=1500;
constexpr unsigned instrumentMaximumSampleMs=400;
constexpr unsigned instrumentRestoreCommand=0xF4u;

enum class CoolantAvailability { Disconnected, Unsupported, AwaitData, EngineStopped, Ready };
struct CoolantSample {
    CoolantAvailability availability=CoolantAvailability::AwaitData;
    int celsius=0;
    bool storedFault=false;
};
inline CoolantSample coolantSample(bool connected,const Mems16Na::SessionEvidence &s) {
    CoolantSample out;
    if(!connected){out.availability=CoolantAvailability::Disconnected;return out;}
    const auto a=Mems217::frame80(s);
    // Unlike the SESSION 217 joint observer, coolant does not depend on
    // valid lambda flags, loop state or the measured lambda voltage.
    if(!Mems217::present(a,3))return out;
    if(Mems16Na::word(a,1)==0){out.availability=CoolantAvailability::EngineStopped;return out;}
    if(a.bytes[3]==0||a.bytes[3]>=250)return out;
    out.availability=CoolantAvailability::Ready;
    out.celsius=int(a.bytes[3])-55;
    out.storedFault=Mems217::present(a,13)&&(a.bytes[13]&1)!=0;
    return out;
}
enum class TestState { Idle, Running, Finished, Interrupted };
struct CoolantTest {
    TestState state=TestState::Idle;
    int initial=0,current=0,minimum=0,maximum=0;
    bool storedFaultSeen=false;
    unsigned samples=0;
    void reset(){*this=CoolantTest();}
    bool start(const CoolantSample &s){
        if(state==TestState::Running||s.availability!=CoolantAvailability::Ready)return false;
        reset();state=TestState::Running;
        initial=current=minimum=maximum=s.celsius;storedFaultSeen=s.storedFault;samples=1;
        return true;
    }
    void interrupt(){if(state==TestState::Running)state=TestState::Interrupted;}
    void stop(){if(state==TestState::Running)state=TestState::Finished;}
    void sample(const CoolantSample &s){
        if(state!=TestState::Running)return;
        if(s.availability!=CoolantAvailability::Ready){interrupt();return;}
        current=s.celsius;if(current<minimum)minimum=current;if(current>maximum)maximum=current;
        storedFaultSeen=storedFaultSeen||s.storedFault;
        if(samples<100000000u)++samples;
    }
    // Indicative 3-degree warming, not a manufacturer test threshold.
    bool warmingObserved()const{return samples>=2&&!storedFaultSeen&&maximum-initial>=3;}
};
}
