#include "instrument_test.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static struct {
    uint64_t clock;
    unsigned locks,unlocks,reads,writes,disconnects,cancel_at,unsafe_at,fail_at,short_at,slow_at;
    bool connected,kline,echo,lock_ok,start_ok,stop_ok,extra;
    uint8_t mode,expected_cmd,unsafe_field,bytes[2],ignition,len80,off;
} g;
static bool fake_cancel(void* user){(void)user;return g.cancel_at&&g.clock>=g.cancel_at;}
static uint64_t fake_clock(void){return g.clock;}
static void fake_sleep(DWORD n){CHECK(n&&n<=50u);g.clock+=n;}
bool mems_lock(mems_info* i){CHECK(i);if(!g.lock_ok)return false;++g.locks;return true;}
void mems_unlock(mems_info* i){CHECK(i&&g.locks==g.unlocks+1);++g.unlocks;}
bool mems_is_connected(mems_info* i){return i&&g.connected;}
void mems_disconnect(mems_info* i){CHECK(i&&g.locks==g.unlocks+1);++g.disconnects;g.connected=false;}
mems_diagnostic_result mems_manager_rosco_read_f0(mems_info* i,bool e,uint8_t* m,mems_diagnostic_cancel_fn c,void* u){CHECK(i&&e==g.echo&&g.locks==g.unlocks+1);if(c&&c(u))return MEMS_DIAG_CANCELLED;*m=g.mode;return MEMS_DIAG_OK;}
bool mems_read_frames(mems_info* i,bool k,bool e,mems_raw_frames* f){
    CHECK(i&&f&&k==g.kline&&e==g.echo&&g.locks==g.unlocks+1);++g.reads;g.clock+=g.reads==g.slow_at?401u:10u;
    if(g.reads==g.fail_at)return false;
    memset(f,0,sizeof(*f));f->frame80[0]=g.reads==g.short_at?25u:g.len80;f->frame7d[0]=32;f->frame7d[1]=g.ignition;
    if(f->frame80[0]>=28u)f->frame80[27]=g.off;
    if(g.reads==g.unsafe_at){if(g.unsafe_field==3)f->frame7d[1]=0;else f->frame80[g.unsafe_field==0?1:g.unsafe_field==1?2:g.unsafe_field==2?25:27]=1;}
    return true;
}
static bool act(mems_info* i,bool k,bool e,uint8_t c,uint8_t* reply){
    CHECK(i&&reply&&k==g.kline&&e==g.echo&&g.locks==g.unlocks+1&&g.writes<2);
    if(g.writes<2)g.bytes[g.writes]=c;
    ++g.writes;CHECK(c==(g.writes==1?g.expected_cmd:0xF4u));g.clock+=1;
    *reply=(g.writes==1?g.start_ok:g.stop_ok)?0:1;return true;
}
bool mems_command_kline19(mems_info* i,uint8_t c,bool e,uint8_t* r){return act(i,true,e,c,r);}
bool mems_test_actuator(mems_info* i,actuator_cmd c,uint8_t* r){return act(i,false,false,(uint8_t)c,r);}
#define GetTickCount64 fake_clock
#define Sleep fake_sleep
#include "instrument_test.c"
/* Historical documentary vectors remain test fixtures, not a runtime gate. */
typedef struct instrument_path {
    char firmware[9];uint32_t identity;uint8_t kline,check_ignition_off;
} instrument_path;
static const instrument_path paths[]={
#include "instrument_profiles.inc"
};
static void reset(bool k,bool e,uint8_t a){memset(&g,0,sizeof(g));g.connected=g.lock_ok=g.start_ok=g.stop_ok=true;g.kline=k;g.echo=e;g.mode=0x50;g.ignition=1;g.len80=28;g.expected_cmd=a==1?0:a==2?0x10:0x6B;}
int main(void){
    mems_info info={0};mems_instrument_report r,old;memset(&old,0xCD,sizeof(old));
    CHECK(sizeof(paths)/sizeof(paths[0])==56u);
    for(size_t p=0;p<sizeof(paths)/sizeof(paths[0]);++p)for(uint8_t a=1;a<=3;++a)for(unsigned e=0;e<2;++e){
        const instrument_path* x=&paths[p];const bool k=x->kline!=0;reset(k,e!=0,a);r=old;
        const bool valid=k==(a==3)&&(k||!e);
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,k,e!=0,x->firmware,8,x->identity,a,true,&r,fake_cancel,NULL)==(valid?MEMS_DIAG_OK:MEMS_DIAG_INVALID));
        if(valid){CHECK(g.writes==2&&r.start_ack&&r.stop_ack&&!r.disconnected&&r.safe_samples==g.reads&&g.locks==g.unlocks);CHECK(g.clock>=1510&&g.clock<=1570);}
        else CHECK(!g.writes&&!g.reads&&!memcmp(&r,&old,sizeof(r)));
        reset(k,false,a);r=old;
        const bool compatible=k==(a==3);
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,k,false,x->firmware,8,x->identity^1u,a,true,&r,NULL,NULL)==(compatible?MEMS_DIAG_OK:MEMS_DIAG_INVALID));
        if(compatible)CHECK(g.writes==2&&r.start_ack&&r.stop_ack);else CHECK(!g.writes&&!g.reads&&!memcmp(&r,&old,sizeof(r)));
    }
    /* Unknown/absent firmware cannot block compatible bench commands.
     * Alternate 1.9 ignition byte is only accepted with present off field. */
    for(unsigned k=0;k<2;++k)for(unsigned missing=0;missing<2;++missing){
        const uint8_t a=k?3:1;
        reset(k!=0,false,a);g.len80=26;
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,k!=0,false,missing?NULL:"UNKNOWN!",missing?0:8,0,a,true,&r,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(g.writes==2&&r.stop_ack);
    }
    reset(true,false,3);g.ignition=64;
    CHECK(mems_manager_rosco_test_rpm_gauge(&info,true,false,NULL,0,0,3,true,&r,NULL,NULL)==MEMS_DIAG_OK&&g.writes==2);
    reset(true,false,3);g.ignition=64;g.len80=26;
    CHECK(mems_manager_rosco_test_rpm_gauge(&info,true,false,NULL,0,0,3,true,&r,NULL,NULL)==MEMS_DIAG_BAD_REPLY&&!g.writes);
    reset(true,false,3);g.ignition=64;g.unsafe_at=1;g.unsafe_field=4;
    CHECK(mems_manager_rosco_test_rpm_gauge(&info,true,false,NULL,0,0,3,true,&r,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
    reset(false,false,1);g.ignition=64;
    CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,NULL,0,0,1,true,&r,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
    const instrument_path* x=&paths[2];CHECK(x->check_ignition_off==1);
    /* Identical observed safety fields must produce identical results,
     * even if the optional identity is absent, malformed, contradictory
     * or unknown. Direct ignition on is independent of an absent OFF
     * field; do not treat an inconsistent present field as safe. */
    const uint8_t lengths[]={25,26,27,28,29};
    const uint8_t ignition[]={0,1,64,255};
    const uint8_t off[]={0,1,2,255};
    for(uint8_t a=1;a<=3u;++a)
    for(unsigned n=0;n<sizeof(lengths);++n)
    for(unsigned on=0;on<sizeof(ignition);++on)
    for(unsigned o=0;o<sizeof(off);++o)
    for(unsigned name=0;name<5u;++name){
        const bool k=a==3u,alternate=k&&ignition[on]==64u;
        const char* fw=name==0||name==4?NULL:name==1?"UNKNOWN!":x->firmware;
        const size_t fwlen=name==0?0u:8u;
        const uint32_t id=name==2?x->identity:x->identity^1u;
        reset(k,false,a);g.len80=lengths[n];g.ignition=ignition[on];g.off=off[o];
        const mems_diagnostic_result expected=g.len80<26u||(alternate&&g.len80<28u)?MEMS_DIAG_BAD_REPLY:
            ((g.ignition!=1u&&!alternate)||(g.len80>=28u&&g.off!=0u))?MEMS_DIAG_INVALID:MEMS_DIAG_OK;
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,k,false,fw,fwlen,id,a,true,&r,NULL,NULL)==expected);
        CHECK(g.writes==(expected==MEMS_DIAG_OK?2u:0u)&&g.locks==g.unlocks);
        if(expected==MEMS_DIAG_OK)CHECK(r.start_ack&&r.stop_ack);
        else CHECK(!r.start_attempted&&!r.stop_attempted&&g.reads==1u);
    }
    /* A contradictory OFF field arising during an anonymous test still
     * causes the existing mandatory STOP/restore path. */
    for(uint8_t a=1;a<=3u;++a){
        reset(a==3u,false,a);g.unsafe_field=4;g.unsafe_at=2;
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,a==3u,false,NULL,0,0,a,true,&r,NULL,NULL)==MEMS_DIAG_INVALID);
        CHECK(g.writes==2u&&r.start_ack&&r.stop_ack&&g.connected&&g.locks==g.unlocks);
    }
    for(unsigned field=0;field<5;++field)for(unsigned at=1;at<=10;++at){
        reset(false,false,1);g.unsafe_field=(uint8_t)field;g.unsafe_at=at;
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,x->firmware,8,x->identity,1,true,&r,fake_cancel,NULL)==MEMS_DIAG_INVALID);
        CHECK(g.writes==(at==1?0u:2u)&&g.reads==at&&g.connected&&g.locks==g.unlocks);
    }
    for(unsigned fault=0;fault<3;++fault)for(unsigned at=1;at<=10;++at){
        reset(false,false,1);if(fault==0)g.fail_at=at;else if(fault==1)g.short_at=at;else g.slow_at=at;
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,x->firmware,8,x->identity,1,true,&r,fake_cancel,NULL)==(fault==0?MEMS_DIAG_IO_FAILED:fault==1?MEMS_DIAG_BAD_REPLY:MEMS_DIAG_TIMEOUT));
        CHECK(g.writes==(at==1?0u:2u)&&g.reads==at&&g.disconnects==(at==1?0u:1u)&&g.locks==g.unlocks);
    }
    for(unsigned t=1;t<=1510;++t){reset(false,false,1);g.cancel_at=t;
        CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,x->firmware,8,x->identity,1,true,&r,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(g.writes==(t<=10?0u:2u)&&g.connected&&g.locks==g.unlocks);
    }
    reset(false,false,1);g.start_ok=false;CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,x->firmware,8,x->identity,1,true,&r,NULL,NULL)==MEMS_DIAG_IO_FAILED);CHECK(g.writes==2&&r.stop_ack&&r.disconnected);
    reset(false,false,1);g.stop_ok=false;CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,x->firmware,8,x->identity,1,true,&r,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);CHECK(g.writes==2&&!r.stop_ack&&r.disconnected);
    reset(false,false,1);g.mode=0x1E;CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,x->firmware,8,x->identity,1,true,&r,NULL,NULL)==MEMS_DIAG_WRONG_MODE);CHECK(!g.writes&&!g.reads);
    reset(false,false,1);CHECK(mems_manager_rosco_test_rpm_gauge(&info,false,false,x->firmware,8,x->identity,1,false,&r,NULL,NULL)==MEMS_DIAG_INVALID);CHECK(!g.writes&&!g.reads);
    printf("INSTRUMENT_TEST %u/%u\n",checks-failures,checks);return failures?1:0;
}
