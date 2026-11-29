#include "injection_state_gauge_scale.h"
#include <cstdlib>
#include <iostream>

static void require(bool value)
{
    if(!value)std::exit(1);
}

int main()
{
    require(injectionStateGaugeMaximum(0)==40);
    require(injectionStateGaugeMaximum(40)==40);
    require(injectionStateGaugeMaximum(41)==80);
    require(injectionStateGaugeMaximum(80)==80);
    require(injectionStateGaugeMaximum(81)==200);
    require(injectionStateGaugeMaximum(255)==400);
    require(injectionStateGaugeMaximum(0x8000)==40000);
    require(injectionStateGaugeMaximum(0xffff)==80000);
    require(injectionStateGaugeMaximum(0,40000)==40000);
    require(!injectionTransientGaugeAvailable(true,false));
    require(injectionTransientGaugeAvailable(true,true));
    require(injectionTransientGaugeAvailable(false,false));
    require(injectionTransientGaugeAvailable(false,true));
    unsigned previous=40;
    for(unsigned raw=0;raw<=0xffffu;++raw){
        const unsigned maximum=injectionStateGaugeMaximum(static_cast<std::uint16_t>(raw),previous);
        require(maximum>=raw && maximum>=previous && maximum%40u==0u);
        previous=maximum;
    }
    std::cout << "INJECTION_STATE_GAUGE_SCALE_PASS: 65536 raw values\n";
}
