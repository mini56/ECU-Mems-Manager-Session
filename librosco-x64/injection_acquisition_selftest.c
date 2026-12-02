#include "injection_acquisition.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<10)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static struct {
    unsigned locks,unlocks,stage,cancel_stage;
    size_t partial_count;
    bool lock_ok,frames_ok,kline,echo;
    uint8_t mode,len80,len7d;
    uint16_t rpm,base,source,state;
    mems_diagnostic_result f0_status,ram_status;
    mems_injection_profile profile;
} g;
static bool fake_cancel(void* user){(void)user;return g.cancel_stage==g.stage;}
bool mems_lock(mems_info* info){CHECK(info!=NULL);if(!g.lock_ok)return false;++g.locks;return true;}
void mems_unlock(mems_info* info){CHECK(info&&g.locks==g.unlocks+1);++g.unlocks;}
mems_diagnostic_result mems_manager_rosco_read_f0(mems_info* info,bool echo,uint8_t* mode,mems_diagnostic_cancel_fn cancel,void* user){
    (void)cancel;(void)user;CHECK(info&&echo==g.echo&&g.stage==0&&g.locks==1&&g.unlocks==0);g.stage=1;*mode=g.mode;return g.f0_status;
}
bool mems_manager_rosco_read_frame(mems_info* info,bool kline,bool echo,uint8_t command,uint8_t* frame,size_t cap,size_t* len){
    CHECK(info&&kline==g.kline&&echo==g.echo&&g.stage==1&&g.locks==1&&g.unlocks==0&&command==0x80&&cap==255);g.stage=2;
    if(!g.frames_ok)return false;
    memset(frame,0,cap);frame[0]=g.len80;frame[1]=(uint8_t)(g.rpm>>8);frame[2]=(uint8_t)g.rpm;*len=g.len80;return true;
}
mems_diagnostic_result mems_manager_mode4_read_ram(mems_info* info,bool echo,const mems_mode4_read_request* r,size_t n,uint16_t* v,size_t cap,mems_diagnostic_cancel_fn cancel,void* user){
    (void)cancel;(void)user;CHECK(info&&echo==g.echo&&g.stage==2&&g.locks==1&&g.unlocks==0&&n==cap);g.stage=3;
    size_t i=0;
    if(g.profile.state_address){CHECK(i<n&&r[i].address==g.profile.state_address&&r[i].width==(g.profile.kind==MEMS_INJ_CONDITIONAL?2:1));v[i++]=g.state;}
    if(g.profile.source_address){CHECK(i<n&&r[i].address==g.profile.source_address&&r[i].width==2);v[i++]=g.source;}
    CHECK(i<n&&r[i].address==g.profile.base_address&&r[i].width==2);v[i++]=g.base;CHECK(i==n);
    return g.ram_status;
}
mems_diagnostic_result mems_manager_mode4_read_ram_partial(mems_info* info,bool echo,const mems_mode4_read_request* r,size_t n,uint16_t* v,size_t cap,size_t* completed,mems_diagnostic_cancel_fn cancel,void* user){
    uint16_t all[3];
    mems_diagnostic_result status=mems_manager_mode4_read_ram(info,echo,r,n,all,cap,cancel,user);
    *completed=g.partial_count<n?g.partial_count:n;
    memcpy(v,all,*completed*sizeof(*v));
    return status;
}
static void reset(unsigned kind){
    memset(&g,0,sizeof(g));g.cancel_stage=99;g.lock_ok=g.frames_ok=true;g.mode=0x50;g.len80=28;g.len7d=32;g.rpm=1234;g.base=123;g.source=0x8123;g.state=1;
    g.profile.base_address=0x200;g.profile.kind=(uint8_t)kind;
    g.profile.source_address=kind==MEMS_INJ_DIRECT?0:0x300;
    g.profile.state_address=kind>=MEMS_INJ_ADDITIVE&&kind<=MEMS_INJ_CONDITIONAL?0x400:0;
    g.profile.base_ns=kind==MEMS_INJ_DOUBLED?16000:kind==MEMS_INJ_SCHEDULED?8000:kind==MEMS_INJ_ADDITIVE?2000:kind==MEMS_INJ_ASYNC?1333:1000;
    g.profile.source_ns=kind==MEMS_INJ_DIRECT?0:kind==MEMS_INJ_ADDITIVE?2000:1000;
    g.profile.incremental=kind==MEMS_INJ_ASYNC;
}
int main(void){
    mems_info info;memset(&info,0,sizeof(info));mems_injection_acquired out,old;memset(&old,0xAB,sizeof(old));
    for(unsigned kind=1;kind<=6;++kind)for(unsigned transport=0;transport<3;++transport)
    for(unsigned state=0;state<256;++state)for(unsigned prev=0;prev<2;++prev){
        reset(kind);g.kline=transport!=0;g.echo=transport==2;g.state=(uint16_t)(kind==MEMS_INJ_CONDITIONAL&&state?0x8000:state);g.base=(uint16_t)(state*257u);g.source=(uint16_t)(65535u-g.base);
        out=old;CHECK(mems_manager_injection_acquire_sample(&info,g.kline,g.echo,&g.profile,prev!=0,1,&out,fake_cancel,NULL)==MEMS_DIAG_OK);
        CHECK(g.stage==3&&g.locks==g.unlocks&&out.rpm_before==g.rpm&&out.base_raw==g.base);
        CHECK(out.state_received==(g.profile.state_address!=0)&&out.state_raw==(g.profile.state_address?g.state:0));
        CHECK(out.source_received==(g.profile.source_address!=0)&&out.source_raw==(g.profile.source_address?g.source:0));
        mems_injection_sample expected;CHECK(mems_manager_injection_calculate_sample(&g.profile,out.base_raw,out.source_raw,out.state_raw,prev!=0,1,&expected));
        CHECK(out.calculated.final_ns==expected.final_ns&&out.calculated.base_ns==expected.base_ns&&out.calculated.transient_ns==expected.transient_ns&&out.calculated.state_known==expected.state_known&&out.calculated.transient_active==expected.transient_active);
        CHECK(out.source_used==(out.source_received&&(kind==MEMS_INJ_SCHEDULED||kind==MEMS_INJ_DOUBLED||expected.transient_active)));
    }
    for(unsigned k=0;k<3;++k){
        reset(MEMS_INJ_DIRECT);g.kline=k!=0;g.echo=k==2;g.len80=3;g.len7d=0;g.rpm=0;
        CHECK(mems_manager_injection_acquire_sample(&info,g.kline,g.echo,&g.profile,false,0,&out,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(out.rpm_before==g.rpm&&g.stage==3&&g.locks==g.unlocks);
    }
    for(unsigned k=0;k<3;++k)for(unsigned n=1;n<=3;++n){
        reset(MEMS_INJ_DIRECT);g.kline=k!=0;g.echo=k==2;g.len80=(uint8_t)n;g.rpm=0;
        bool present=true;out=old;
        CHECK(mems_manager_injection_acquire_sample_ex(&info,g.kline,g.echo,&g.profile,false,0,&out,&present,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(present==(n>=3)&&out.base_raw==g.base&&g.stage==3&&g.locks==g.unlocks);
    }
    for(unsigned fault=0;fault<15;++fault){
        reset(MEMS_INJ_ADDITIVE);out=old;mems_diagnostic_result expected=MEMS_DIAG_INVALID;unsigned stage=0;
        switch(fault){case 0:g.profile.base_address=1;break;case 1:g.profile.source_address=0;break;case 2:g.profile.state_address=0;break;case 3:g.lock_ok=false;expected=MEMS_DIAG_IO_FAILED;break;case 4:g.f0_status=MEMS_DIAG_RESTORE_FAILED;expected=MEMS_DIAG_RESTORE_FAILED;stage=1;break;case 5:g.mode=0x1E;expected=MEMS_DIAG_WRONG_MODE;stage=1;break;case 6:g.frames_ok=false;expected=MEMS_DIAG_IO_FAILED;stage=2;break;case 7:g.len80=2;expected=MEMS_DIAG_BAD_REPLY;stage=2;break;case 8:g.len80=1;expected=MEMS_DIAG_BAD_REPLY;stage=2;break;case 9:g.ram_status=MEMS_DIAG_RESTORE_FAILED;expected=MEMS_DIAG_RESTORE_FAILED;stage=3;break;case 10:g.cancel_stage=0;expected=MEMS_DIAG_CANCELLED;break;case 11:g.cancel_stage=1;expected=MEMS_DIAG_CANCELLED;stage=1;break;case 12:g.cancel_stage=2;expected=MEMS_DIAG_CANCELLED;stage=2;break;case 13:g.cancel_stage=3;expected=MEMS_DIAG_CANCELLED;stage=3;break;case 14:g.state=256;expected=MEMS_DIAG_BAD_REPLY;stage=3;break;}
        CHECK(mems_manager_injection_acquire_sample(&info,false,false,&g.profile,true,0,&out,fake_cancel,NULL)==expected);
        CHECK(g.stage==stage&&g.locks==g.unlocks&&!memcmp(&out,&old,sizeof(out)));
    }
    for(unsigned transport=0;transport<3;++transport)for(size_t n=0;n<=3;++n){
        reset(MEMS_INJ_ADDITIVE);g.kline=transport!=0;g.echo=transport==2;
        g.len80=1;g.partial_count=n;g.ram_status=MEMS_DIAG_RESTORE_FAILED;
        mems_injection_evidence ev;
        CHECK(mems_manager_injection_acquire_evidence(&info,g.kline,g.echo,&g.profile,false,0,&ev,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
        uint32_t expected=(n>=1?MEMS_INJ_EVIDENCE_STATE:0)|(n>=2?MEMS_INJ_EVIDENCE_SOURCE:0)|(n==3?(MEMS_INJ_EVIDENCE_BASE|MEMS_INJ_EVIDENCE_CALCULATED):0);
        CHECK(ev.present==expected&&g.locks==g.unlocks);
        if(n>=1)CHECK(ev.sample.state_raw==g.state);
        if(n>=2)CHECK(ev.sample.source_raw==g.source);
        if(n==3)CHECK(ev.sample.base_raw==g.base);
    }
    {mems_injection_evidence ev;
     reset(MEMS_INJ_ADDITIVE);g.partial_count=3;g.state=256;
     CHECK(mems_manager_injection_acquire_evidence(&info,false,false,&g.profile,false,0,&ev,NULL,NULL)==MEMS_DIAG_BAD_REPLY);
     CHECK(ev.present==(MEMS_INJ_EVIDENCE_RPM|MEMS_INJ_EVIDENCE_STATE|MEMS_INJ_EVIDENCE_SOURCE|MEMS_INJ_EVIDENCE_BASE)&&ev.sample.state_raw==256);}
    printf("INJECTION_ACQUISITION %u/%u\n",checks-failures,checks);return failures?1:0;
}
