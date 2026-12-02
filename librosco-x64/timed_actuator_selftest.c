#include "timed_actuator.h"
#include <stdio.h>
#include <string.h>
static struct {
    bool lock_ok, start_ok, stop_ok, echo, kline;
    uint8_t mode, commands[2];
    unsigned locks, unlocks, queries, calls;
    ULONGLONG clock, cancel_at;
    bool cancel_after_start,pulse_cancel,pulse_seen;
    mems_diagnostic_result query_status;
} g;
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static bool fake_lock(mems_info* p){(void)p;if(!g.lock_ok)return false;++g.locks;return true;}
static void fake_unlock(mems_info* p){(void)p;++g.unlocks;}
static bool fake_cancel(void* p){
    (void)p;
    const bool stop=(g.cancel_after_start&&g.calls>0)||(g.cancel_at&&g.clock>=g.cancel_at);
    if(!g.pulse_cancel)return stop;
    if(stop&&!g.pulse_seen){g.pulse_seen=true;return true;}
    return false;
}
static mems_diagnostic_result fake_f0(mems_info* p,bool echo,uint8_t* m,mems_diagnostic_cancel_fn c,void* user)
{
    CHECK(p&&g.locks==g.unlocks+1&&echo==g.echo);++g.queries;
    if(c&&c(user))return MEMS_DIAG_CANCELLED;
    if(g.query_status==MEMS_DIAG_OK)*m=g.mode;
    return g.query_status;
}
static bool fake_act(mems_info* p,bool kline,bool echo,uint8_t cmd,uint8_t* r)
{
    CHECK(p&&r&&kline==g.kline&&echo==g.echo&&g.locks==g.unlocks+1&&g.calls<2);
    if(g.calls<2)g.commands[g.calls]=cmd;
    ++g.calls;*r=g.calls==1?0x12:0x34;
    return g.calls==1?g.start_ok:g.stop_ok;
}
static bool fake_rosco(mems_info* p,actuator_cmd c,uint8_t* r){return fake_act(p,false,false,(uint8_t)c,r);}
static bool fake_kline(mems_info* p,uint8_t c,bool e,uint8_t* r){return fake_act(p,true,e,c,r);}
static ULONGLONG fake_clock(void){return g.clock;}
static void fake_sleep(DWORD d){CHECK(d>=1&&d<=10);g.clock+=d;}
#define mems_lock fake_lock
#define mems_unlock fake_unlock
#define mems_manager_rosco_read_f0 fake_f0
#define mems_test_actuator fake_rosco
#define mems_command_kline19 fake_kline
#define GetTickCount64 fake_clock
#define Sleep fake_sleep
#include "timed_actuator.c"
static void reset(void){memset(&g,0,sizeof(g));g.mode=0x50;g.lock_ok=g.start_ok=g.stop_ok=true;}
int main(void)
{
    static const uint8_t on[]={0x11,0x12,0x13,0x18,0x19,0x1B,0x1D,0x1E,0x6F};
    static const uint8_t off[]={1,2,3,8,9,0xB,0xD,0xE,0x67};
    mems_info info={(HANDLE)1,(HANDLE)1};mems_timed_actuator_result out;
    for(unsigned c=0;c<256;++c){
        reset();unsigned i=0;while(i<sizeof(on)&&on[i]!=c)++i;
        memset(&out,0xCD,sizeof(out));
        mems_diagnostic_result r=mems_manager_rosco_timed_actuator(&info,false,false,(uint8_t)c,1,&out,NULL,NULL);
        CHECK(r==(i<sizeof(on)?MEMS_DIAG_OK:MEMS_DIAG_INVALID));
        if(i<sizeof(on)){CHECK(g.calls==2&&g.commands[0]==c&&g.commands[1]==off[i]);CHECK(g.clock==1);}
        else CHECK(g.calls==0&&g.queries==0&&out.start_attempted==0xCD);
    }
    for(unsigned transport=0;transport<3;++transport)for(unsigned i=0;i<sizeof(on);++i)
    for(unsigned outcome=0;outcome<4;++outcome)for(unsigned duration=1;duration<=1000;duration+=37){
        reset();g.kline=transport!=0;g.echo=transport==2;g.start_ok=(outcome&1u)==0;g.stop_ok=(outcome&2u)==0;
        mems_diagnostic_result r=mems_manager_rosco_timed_actuator(&info,g.kline,g.echo,on[i],duration,&out,fake_cancel,NULL);
        CHECK(r==(!g.stop_ok?MEMS_DIAG_RESTORE_FAILED:!g.start_ok?MEMS_DIAG_IO_FAILED:MEMS_DIAG_OK));
        CHECK(g.calls==2&&g.commands[0]==on[i]&&g.commands[1]==off[i]&&g.queries==1&&g.locks==g.unlocks);
        CHECK(out.start_attempted==1&&out.stop_attempted==1&&out.start_received==g.start_ok&&out.stop_received==g.stop_ok);
        CHECK(out.start_reply==(g.start_ok?0x12:0)&&out.stop_reply==(g.stop_ok?0x34:0));
        CHECK(g.clock==(g.start_ok?duration:0));
    }
    for(unsigned m=0;m<256;++m){reset();g.mode=(uint8_t)m;CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],1,&out,NULL,NULL)==(m==0x50?MEMS_DIAG_OK:MEMS_DIAG_WRONG_MODE));CHECK(g.calls==(m==0x50?2u:0u));}
    for(unsigned at=1;at<=1000;++at){reset();g.cancel_at=at;CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],1000,&out,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);CHECK(g.calls==2&&g.clock>=at&&g.clock<at+10);}
    reset();g.cancel_after_start=true;CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],1000,&out,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);CHECK(g.calls==2&&g.clock==0);
    reset();g.cancel_after_start=true;g.stop_ok=false;CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],1000,&out,fake_cancel,NULL)==MEMS_DIAG_RESTORE_FAILED);CHECK(g.calls==2);
    for(unsigned transport=0;transport<3u;++transport)
    for(unsigned i=0;i<sizeof(on);++i)
    for(unsigned failure=0;failure<2u;++failure)
    for(unsigned delay=0;delay<3u;++delay){
        reset();g.kline=transport!=0;g.echo=transport==2;g.pulse_cancel=true;
        g.cancel_after_start=delay==0;g.cancel_at=delay==1?50u:delay==2?100u:0;
        g.stop_ok=!failure;
        CHECK(mems_manager_rosco_timed_actuator(&info,g.kline,g.echo,on[i],100,&out,fake_cancel,NULL)==
            (failure?MEMS_DIAG_RESTORE_FAILED:MEMS_DIAG_CANCELLED));
        CHECK(g.pulse_seen&&g.calls==2&&g.commands[0]==on[i]&&g.commands[1]==off[i]&&g.clock==delay*50u);
        CHECK(out.start_received&&out.stop_attempted&&out.stop_received==!failure&&g.locks==g.unlocks);
    }
    reset();g.query_status=MEMS_DIAG_RESTORE_FAILED;CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],1,&out,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);CHECK(!g.calls);
    reset();g.lock_ok=false;CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],1,&out,NULL,NULL)==MEMS_DIAG_IO_FAILED);CHECK(!g.calls&&!g.queries);
    reset();CHECK(mems_manager_rosco_timed_actuator(&info,false,true,on[0],1,&out,NULL,NULL)==MEMS_DIAG_INVALID);CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],1001,&out,NULL,NULL)==MEMS_DIAG_INVALID);CHECK(mems_manager_rosco_timed_actuator(&info,false,false,on[0],0,&out,NULL,NULL)==MEMS_DIAG_INVALID);CHECK(!g.calls&&!g.queries);
    printf("TIMED_ACTUATOR %u/%u\n",checks-failures,checks);return failures?1:0;
}
