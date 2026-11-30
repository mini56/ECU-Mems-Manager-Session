#include "injection_profiles.h"
#include <stdio.h>
#include <string.h>
static unsigned long long checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;if(failures<10)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
int main(void){
    mems_injection_profile p={0};mems_injection_sample s,old;
    CHECK(!mems_manager_injection_read_firmware_profile(NULL,8,&p));
    CHECK(!mems_manager_injection_read_firmware_profile("?",1,&p));
    for(unsigned kind=1;kind<=6;++kind){
        p.kind=(uint8_t)kind;p.incremental=kind==MEMS_INJ_ASYNC;
        p.base_ns=kind==MEMS_INJ_DOUBLED?16000:kind==MEMS_INJ_SCHEDULED?8000:kind==MEMS_INJ_ADDITIVE?2000:kind==MEMS_INJ_ASYNC?1333:1000;
        p.source_ns=kind==MEMS_INJ_DIRECT?0:kind==MEMS_INJ_ADDITIVE?2000:1000;
        for(unsigned raw=0;raw<65536;++raw)for(unsigned j=0;j<5;++j){
            const uint16_t base=(uint16_t)raw,src=(uint16_t)(65535u-raw);
            const uint16_t st=j==0?0:j==1?1:j==2?255:j==3?(kind==MEMS_INJ_CONDITIONAL?0x8000:42):42;
            const bool prev=j!=4;const uint8_t previous=j==1?1:0;
            uint64_t fin=(uint64_t)base*p.base_ns;int64_t tr=0;int known=0,active=0;
            if(kind==MEMS_INJ_ADDITIVE||kind==MEMS_INJ_ASYNC){known=!p.incremental||prev;active=known&&st!=0&&(!p.incremental||st!=previous);if(active){tr=(int64_t)(kind==MEMS_INJ_ADDITIVE?((uint64_t)src*49153u)/65536u:src)*p.source_ns;if(kind==MEMS_INJ_ADDITIVE)fin+=tr;}}
            if(kind==MEMS_INJ_CONDITIONAL){known=1;active=st==32768;if(active){unsigned a=((unsigned)base+src+32768u)%65536u;fin=(a<32768?a:0)*1000ull;tr=(int64_t)fin-(int64_t)base*1000;}}
            if(kind==MEMS_INJ_SCHEDULED||kind==MEMS_INJ_DOUBLED){int64_t w=(int64_t)base*8+src-32768;if(kind==MEMS_INJ_DOUBLED){if(w>32763){w=(int64_t)base*4+src-32768;if(w>32763)w=32763;}if(w<0)w=0;w*=2;}if(w<0)w=0;if(w>65535)w=65535;fin=(uint64_t)w*1000;}
            CHECK(mems_manager_injection_calculate_sample(&p,base,src,st,prev,previous,&s));
            CHECK(s.final_ns==fin&&s.base_ns==(uint64_t)base*p.base_ns&&s.transient_ns==tr&&s.state_known==known&&s.transient_active==active);
        }
    }
    old=s;p.kind=0;CHECK(!mems_manager_injection_calculate_sample(&p,0,0,0,false,0,&s));CHECK(!memcmp(&old,&s,sizeof(s)));
    printf("INJECTION_PROFILES %llu/%llu\n",checks-failures,checks);return failures?1:0;
}
