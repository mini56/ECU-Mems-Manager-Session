#include "lucas5as_internal.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static struct {
    mems_manager_lucas5as_session session;
    unsigned writes,cancel_calls,fail_mask,short_mask,cancel_at;
    bool cancel_initial;
    uint8_t bytes[2];
    ULONGLONG clock;
} g;
static BOOL fake_write(HANDLE h,const void* bytes,DWORD n,DWORD* sent,void* ov){
    (void)ov;CHECK(h==g.session.serial&&g.session.busy&&n==1u&&g.writes<2u);
    unsigned i=g.writes++;
    if(i<2u)g.bytes[i]=*(const uint8_t*)bytes;
    *sent=(g.short_mask&(1u<<i))?0u:1u;
    return !(g.fail_mask&(1u<<i));
}
static ULONGLONG fake_clock(void){return g.clock;}
static void fake_sleep(DWORD n){CHECK(g.session.busy&&n>=1u&&n<=25u);g.clock+=n;}
static bool fake_cancel(void* user){
    mems_manager_lucas5as_pulse_result nested={0};
    CHECK(user==&g&&g.session.busy);++g.cancel_calls;
    unsigned before=g.writes;
    CHECK(!mems_manager_lucas5as_pulse_output(&g.session,8,NULL,NULL,&nested));
    CHECK(g.writes==before);
    return g.cancel_initial||(g.cancel_at&&g.clock>=g.cancel_at);
}
#define WriteFile fake_write
#define GetTickCount64 fake_clock
#define Sleep fake_sleep
static unsigned direct_count;
static uint8_t direct_last;
static void capture_direct(int direction,const uint8_t* bytes,size_t length)
{
    CHECK(direction==1&&bytes&&length==1);
    ++direct_count;direct_last=bytes[0];
}
#define MEMS_NATIVE_TRACE_FALLBACK capture_direct
#include "lucas5as_output.c"
#undef WriteFile
#undef GetTickCount64
#undef Sleep
static void reset(void){memset(&g,0,sizeof(g));g.session.serial=(HANDLE)(uintptr_t)1;g.session.connected=true;}
int main(void){
    mems_manager_lucas5as_pulse_result r;
    for(int id=-1;id<=256;++id){
        reset();memset(&r,0xCD,sizeof(r));bool valid=id==8||id==9||id==13;
        CHECK(mems_manager_lucas5as_pulse_output(&g.session,id,fake_cancel,&g,&r)==valid);
        CHECK(!g.session.busy);
        if(valid){CHECK(g.writes==2u&&g.bytes[0]==(0x30u|(unsigned)id)&&g.bytes[1]==(0x20u|(unsigned)id));CHECK(g.clock==900u&&r.start_sent&&r.stop_sent&&!r.cancelled);}
        else CHECK(!g.writes&&!g.cancel_calls&&r.start_attempted==0xCDu);
    }
    for(unsigned i=0;i<3u;++i)for(unsigned fail=0;fail<4u;++fail)for(unsigned short_write=0;short_write<4u;++short_write){
        const int outputs[]={8,9,13};reset();g.fail_mask=fail;g.short_mask=short_write;
        direct_count=0;direct_last=0;
        bool start_ok=((fail|short_write)&1u)==0,stop_ok=((fail|short_write)&2u)==0;
        CHECK(mems_manager_lucas5as_pulse_output(&g.session,outputs[i],fake_cancel,&g,&r)==(start_ok&&stop_ok));
        CHECK(g.writes==2u&&g.bytes[1]==(0x20u|(unsigned)outputs[i]));
        CHECK(r.start_attempted&&r.stop_attempted&&r.start_sent==start_ok&&r.stop_sent==stop_ok&&!r.cancelled);
        CHECK(direct_count==(unsigned)(!(short_write&1u))+(unsigned)(!(short_write&2u)));
        CHECK(direct_last==(!(short_write&2u)?g.bytes[1]:!(short_write&1u)?g.bytes[0]:0));
        CHECK(g.clock==(start_ok?900u:0u)&&g.session.connected==(start_ok&&stop_ok)&&!g.session.busy);
    }
    for(unsigned t=1;t<=900u;++t){
        reset();g.cancel_at=t;
        CHECK(!mems_manager_lucas5as_pulse_output(&g.session,8,fake_cancel,&g,&r));
        CHECK(r.cancelled&&r.start_sent&&r.stop_sent&&g.writes==2u&&g.clock>=t&&g.clock<t+25u&&!g.session.busy);
    }
    reset();g.cancel_initial=true;
    CHECK(!mems_manager_lucas5as_pulse_output(&g.session,8,fake_cancel,&g,&r));
    CHECK(r.cancelled&&!r.start_attempted&&!r.stop_attempted&&!g.writes&&g.session.connected&&!g.session.busy);
    reset();g.session.connected=false;
    CHECK(!mems_manager_lucas5as_pulse_output(&g.session,8,NULL,NULL,&r));CHECK(!g.writes);
    reset();g.session.busy=true;
    CHECK(!mems_manager_lucas5as_pulse_output(&g.session,8,NULL,NULL,&r));CHECK(!g.writes&&g.session.busy);
    reset();g.session.serial=INVALID_HANDLE_VALUE;
    CHECK(!mems_manager_lucas5as_pulse_output(&g.session,8,NULL,NULL,&r));CHECK(!g.writes);
    CHECK(!mems_manager_lucas5as_pulse_output(NULL,8,NULL,NULL,&r));
    reset();CHECK(!mems_manager_lucas5as_pulse_output(&g.session,8,NULL,NULL,NULL));CHECK(!g.writes);
    printf("LUCAS5AS_OUTPUT %u/%u\n",checks-failures,checks);return failures?1:0;
}
