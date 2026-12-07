from pathlib import Path
import subprocess
import tempfile
import os
root=Path(__file__).resolve().parents[1]
s=(root/"memsinterface_dispatch.cpp").read_text(encoding="utf8")
begin=s.index("    for (const DetectedSerialAdapter &adapter : adapters)")
end=s.index("    m_deviceName = configuredDevice;",begin)
loop=s[begin:end]
# Compile the actual dispatcher loop with fake transports; no ECU I/O.
harness=r'''
#include <cassert>
#include <vector>
#include <cstddef>
#include <string>
struct DetectedSerialAdapter { bool kline; bool explicitKLine; std::string portName; };
struct FakePortList {
  std::vector<std::string> values;
  void append(const std::string &name){values.push_back(name);}
};
namespace SerialAdapterDetector {
  bool prefersKLineFirst(const DetectedSerialAdapter &a){return a.kline;}
  bool explicitlyKLine(const DetectedSerialAdapter &a){return a.explicitKLine;}
  std::string stripWindowsDevicePrefix(const std::string &name){
    return name.compare(0,4,"\\\\.\\")==0?name.substr(4):name;
  }
}
#define emit
static bool check(bool kline,bool explicitKLine,int success,int cancelAfter,std::vector<int>& calls,bool direct2J=false,int portCount=1){
  // Mirror the production atomic flag's read, not the protocol logic.
  struct DirectFlag { bool enabled; int loadAcquire() const { return enabled?1:0; } };
  const DirectFlag m_directMems2J{direct2J};
  std::vector<DetectedSerialAdapter> adapters;
  if(portCount>0)adapters.push_back({kline,explicitKLine,"COM6"});
  if(portCount>1)adapters.push_back({kline,explicitKLine,"COM8"});
  const std::string configuredDevice="\\\\.\\COM6";
  FakePortList attemptedPorts;
  std::vector<std::string> actualPorts;
  unsigned notifications=0;
  auto cancelled=[&](){return cancelAfter>=0 && calls.size()>=static_cast<std::size_t>(cancelAfter);};
  auto attempt=[&](int protocol,const DetectedSerialAdapter &adapter){
    if(actualPorts.empty()||actualPorts.back()!=adapter.portName)actualPorts.push_back(adapter.portName);
    calls.push_back(protocol);return success==protocol;
  };
  auto connectMems19=[&](const DetectedSerialAdapter &a){return attempt(19,a);};
  auto connectMems2J=[&](const DetectedSerialAdapter &a){return attempt(2,a);};
  auto connectMems3=[&](const DetectedSerialAdapter &a){return attempt(3,a);};
  auto connectRosco=[&](const DetectedSerialAdapter &a){return attempt(16,a);};
  auto connectionDetectionFailed=[&](const std::string &configured,const FakePortList &ports){
    assert(configured=="COM6");
    assert(ports.values==actualPorts);
    ++notifications;
  };
  // Verify also early success and cancellation returns from the
  // extracted production loop, without changing its control flow.
  struct VerifyReport {
    const unsigned &count;
    const std::vector<int> &calls;
    int success,cancelAfter;
    ~VerifyReport(){
      const bool connected=success>=0&&!calls.empty()&&calls.back()==success;
      const bool cancelled=cancelAfter>=0&&calls.size()>=static_cast<std::size_t>(cancelAfter);
      assert(count==((connected||cancelled)?0u:1u));
    }
  } verify{notifications,calls,success,cancelAfter};
'''+loop+r'''
  return false;
}
int main(){
  for(int kind=0;kind<3;++kind){
    const bool kline=kind!=0, explicitKLine=kind==2;
    const std::vector<int> order=explicitKLine?std::vector<int>{2,19,3}:kline?std::vector<int>{2,19,3,16}:std::vector<int>{16,19,2,3};
    std::vector<int> calls;
    assert(!check(kline,explicitKLine,-1,-1,calls) && calls==order);
    for(std::size_t i=0;i<order.size();++i){
      calls.clear();
      assert(check(kline,explicitKLine,order[i],-1,calls));
      assert(calls==std::vector<int>(order.begin(),order.begin()+i+1));
    }
    for(std::size_t i=0;i<=order.size();++i){
      calls.clear();
      assert(!check(kline,explicitKLine,-1,static_cast<int>(i),calls));
      assert(calls==std::vector<int>(order.begin(),order.begin()+i));
    }
    // Dedicated 2J request: no fallback to another protocol, including cancellation.
    calls.clear();
    assert(check(kline,explicitKLine,2,-1,calls,true));
    assert((calls==std::vector<int>{2}));
    for(int other:{-1,19,3,16}){
      calls.clear();
      assert(!check(kline,explicitKLine,other,-1,calls,true));
      assert((calls==std::vector<int>{2}));
    }
    calls.clear();
    assert(!check(kline,explicitKLine,2,0,calls,true)&&calls.empty());
    // Empty adapter list, two attempted ports, and cancellation
    // between ports: verify the failure report and original order.
    calls.clear();
    assert(!check(kline,explicitKLine,-1,-1,calls,false,0)&&calls.empty());
    calls.clear();
    std::vector<int> twice=order;twice.insert(twice.end(),order.begin(),order.end());
    assert(!check(kline,explicitKLine,-1,-1,calls,false,2)&&calls==twice);
    calls.clear();
    assert(!check(kline,explicitKLine,-1,static_cast<int>(order.size()),calls,false,2)&&calls==order);
    calls.clear();
    assert(!check(kline,explicitKLine,-1,-1,calls,true,2)&&(calls==std::vector<int>{2,2}));
  }
}
#undef emit
'''
with tempfile.TemporaryDirectory() as tmp:
    source=Path(tmp)/"mems-order.cpp"
    binary=Path(tmp)/"mems-order"
    source.write_text(harness,encoding="utf8")
    subprocess.run([os.environ.get("CXX","g++"),"-std=c++11","-Wall","-Wextra","-Werror","-pedantic",str(source),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
print("CONNECTION_PRIORITY_STOP_CANCEL_AND_FALLBACK_PASS")
