#include "injection_mode4_rpm_profile.h"
#include <cassert>
#include <iostream>
#include <initializer_list>

int main()
{
    using namespace InjectionMode4Rpm;
    using F=MemsEcuFamily;
    const Entry expected[] = {
        {F::Rosco13_16,"ACNMP001",0x005E},
        {F::Rosco13_16,"ACNMP003",0x005C},
        {F::Rosco13_16,"KBP8F066",0x005C},
        {F::Mems19,"KBHBG009",0x0046},
        {F::Mems19,"KBHBG010",0x0046},
        {F::Mems19,"KBHBV002",0x0046},
        {F::Mems19,"KJH6V004",0x0046},
        {F::Mems19,"KLH3G020",0x0046},
        {F::Mems19,"KLH4G018",0x0046},
        {F::Mems19,"KLH4V010",0x0046},
        {F::Mems19,"KLQ4V006",0x0046}
    };
    for(const Entry &e:expected){
        assert(address(e.family,e.firmware,e.firmware)==e.address);
        assert((e.address&1u)==0);
        assert(address(F::Unknown,e.firmware,e.firmware)==0);
        assert(address(F::Mems2J,e.firmware,e.firmware)==0);
        assert(address(F::Mems3,e.firmware,e.firmware)==0);
        assert(address(e.family,e.firmware,"")==0);
        assert(address(e.family,"OTHER",e.firmware)==0);
        assert(refreshAction(e.address,1999)==Refresh::None);
        assert(refreshAction(e.address,2000)==Refresh::CheckMode4);
        assert(refreshAction(e.address,60000)==Refresh::CheckMode4);
    }
    assert(address(F::Rosco13_16,"KLH4V010","KLH4V010")==0);
    assert(address(F::Mems19,"ACNMP003","ACNMP003")==0);
    assert(address(F::Mems19,"KLH4V011","KLH4V011")==0);
    assert(address(F::Rosco13_16,"ACNMP002","ACNMP002")==0);
    assert(address(F::Mems19,nullptr,"KLH4V010")==0);
    assert(address(F::Mems19,"KLH4V010",nullptr)==0);
    assert(refreshAction(0,1999)==Refresh::None);
    assert(refreshAction(0,2000)==Refresh::ReturnToDiagnostic);
    // Raw acquisition on any compatible session must remain independent
    // of whether the optional physical RPM mapping is known.
    for(const auto family:{F::Rosco13_16,F::Mems19}){
        for(const char *firmware:{"","UNLISTED","new firmware","12345678"}){
            const auto rpm=address(family,firmware,firmware);
            assert(rpm==0);
            assert(refreshAction(rpm,1999,false)==Refresh::None);
            assert(refreshAction(rpm,2000,false)==Refresh::CheckMode4);
            assert(refreshAction(rpm,60000,false)==Refresh::CheckMode4);
            assert(refreshAction(rpm,2000,true)==Refresh::ReturnToDiagnostic);
        }
    }
    std::cout<<"INJECTION_MODE4_RPM_PROFILE_PASS (11 exact firmware mappings)\n";
}
