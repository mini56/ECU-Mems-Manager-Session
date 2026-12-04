#include "injection_burst.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static struct {
    ULONGLONG clock;
    bool echo,kline,pending,fail_restore,fail_timeouts,frames_ok,fail_get,cancel_after_frame,frame_received;
    uint8_t mode,block,wire[16],len80,len7d;
    unsigned n,pos,writes,reads,locks,unlocks,sets,base_reads,source_reads,state_reads,entries,exits;
    unsigned fail_at,cancel_at,gap_at,gap_pos,gap_left;
    unsigned allocations,reallocations,frees;bool fail_alloc;
    uint16_t rpm,base,source,state;
    mems_injection_profile profile;
} g;
static bool fake_cancel(void* user){(void)user;return (g.cancel_after_frame&&g.frame_received)||(g.cancel_at&&g.writes>=g.cancel_at);}
static bool fake_lock(mems_info* i){CHECK(i);++g.locks;return true;}
static void fake_unlock(mems_info* i){CHECK(i&&g.locks==g.unlocks+1);++g.unlocks;}
static bool fake_connected(mems_info* i){return i&&i->sd!=NULL;}
static BOOL fake_get(HANDLE h,COMMTIMEOUTS* t){(void)h;memset(t,0,sizeof(*t));t->ReadIntervalTimeout=99;return !g.fail_get;}
static BOOL fake_set(HANDLE h,COMMTIMEOUTS* t){(void)h;++g.sets;return t->ReadIntervalTimeout!=99||!g.fail_timeouts;}
static BOOL fake_purge(HANDLE h,DWORD flags){(void)h;(void)flags;g.n=g.pos=0;return 1;}
static ULONGLONG fake_clock(void){return g.clock;}
static void fake_sleep(DWORD n){g.clock+=n;}
static void fake_trace(HANDLE h,int dir,uint64_t tick,const uint8_t* p,size_t n){(void)h;(void)tick;CHECK((dir==1||dir==2)&&p&&n==1);}
static BOOL fake_write(HANDLE h,const void* bytes,DWORD n,DWORD* got,void* ov){
    (void)h;(void)ov;CHECK(n==1);uint8_t c=*(const uint8_t*)bytes;++g.writes;*got=1;g.n=g.pos=0;
    if(g.fail_at==g.writes){*got=0;return 0;}
    if(g.echo)g.wire[g.n++]=c;
    g.wire[g.n++]=c;
    if(g.pending){g.block=c;g.pending=false;}
    else if(c==0xF0u)g.wire[g.n++]=g.mode;
    else if(c==0xF5u&&(g.mode==0x50u||g.mode==0x1Eu))g.mode=0x14u;
    else if(c==0xC4u&&g.mode==0x14u){g.mode=0x1Eu;++g.entries;}
    else if(c==0xF4u&&g.mode==0x14u){if(!g.fail_restore){g.mode=0x50u;++g.exits;}}
    else if(c==0xDCu&&g.mode==0x1Eu)g.pending=true;
    else if(c<=0x7Fu&&g.mode==0x1Eu){
        uint16_t a=(uint16_t)(((uint16_t)g.block<<8)|(c*2u)),v=0;
        if(a==g.profile.base_address){v=g.base;++g.base_reads;}
        else if(a==g.profile.source_address){v=g.source;++g.source_reads;}
        else if(a==(g.profile.state_address&0xFFFEu)){v=g.state;if(g.profile.incremental)v=(uint16_t)(v+g.state_reads);if(g.profile.state_address&1u)v=(uint16_t)(v<<8);++g.state_reads;}
        else CHECK(false);
        g.wire[g.n++]=(uint8_t)v;g.wire[g.n++]=(uint8_t)(v>>8);
    }else CHECK(false);
    return 1;
}
static BOOL fake_read(HANDLE h,void* out,DWORD n,DWORD* got,void* ov){
    (void)h;(void)ov;CHECK(n==1);++g.reads;
    if(g.writes==g.gap_at&&g.pos==g.gap_pos&&g.gap_left){
        --g.gap_left;*got=0;g.clock+=12;return TRUE;
    }
    if(g.pos<g.n){*(uint8_t*)out=g.wire[g.pos++];*got=1;++g.clock;}
    else{*got=0;g.clock+=12;}
    return 1;
}
static mems_diagnostic_result fake_f0(mems_info* i,bool e,uint8_t* m,mems_diagnostic_cancel_fn c,void* u){CHECK(i&&e==g.echo&&g.locks==1);if(c&&c(u))return MEMS_DIAG_CANCELLED;*m=g.mode;return MEMS_DIAG_OK;}
static bool fake_frame(mems_info* i,bool k,bool e,uint8_t command,uint8_t* f,size_t cap,size_t* n){CHECK(i&&k==g.kline&&e==g.echo&&g.mode==0x50u&&g.locks==1&&command==0x80&&cap==255);if(!g.frames_ok)return false;memset(f,0,cap);f[0]=g.len80;f[1]=(uint8_t)(g.rpm>>8);f[2]=(uint8_t)g.rpm;*n=g.len80;g.frame_received=true;return true;}
#define mems_lock fake_lock
#define mems_unlock fake_unlock
#define mems_is_connected fake_connected
#define mems_manager_rosco_read_f0 fake_f0
#define mems_manager_rosco_read_frame fake_frame
#define GetCommTimeouts fake_get
#define SetCommTimeouts fake_set
#define PurgeComm fake_purge
#define WriteFile fake_write
#define ReadFile fake_read
#define GetTickCount64 fake_clock
#define Sleep fake_sleep
#define mems_internal_trace_bytes fake_trace
static void* fake_malloc(size_t n){++g.allocations;return g.fail_alloc?NULL:malloc(n);}
static void* fake_realloc(void* p,size_t n){++g.reallocations;return g.fail_alloc?NULL:realloc(p,n);}
static void fake_free(void* p){if(p)++g.frees;free(p);}
#define malloc fake_malloc
#define realloc fake_realloc
#define free fake_free
#include "injection_burst.c"
#undef malloc
#undef realloc
#undef free
static void reset(unsigned kind,bool k,bool e){
    memset(&g,0,sizeof(g));g.mode=0x50u;g.echo=e;g.kline=k;g.frames_ok=true;g.len80=28;g.len7d=32;g.rpm=1200;g.base=1234;g.source=0x8123;g.state=1;
    g.profile.base_address=0x200;g.profile.kind=(uint8_t)kind;g.profile.source_address=kind==1?0:0x300;
    g.profile.state_address=kind>=2&&kind<=4?0x401:0;if(kind==4){g.profile.state_address=0x400;g.state=0x8000;}
    g.profile.base_ns=kind==6?16000:kind==5?8000:kind==2?2000:kind==3?1333:1000;
    g.profile.source_ns=kind==1?0:kind==2?2000:1000;g.profile.incremental=kind==3;
}
int main(void){
    mems_info info={(HANDLE)1,(HANDLE)1};mems_injection_burst_sample out[64],old[64];memset(old,0xCD,sizeof(old));size_t n;
    for(unsigned kind=1;kind<=6;++kind)for(unsigned transport=0;transport<3;++transport)for(unsigned cap=1;cap<=64;++cap){
        reset(kind,transport!=0,transport==2);memcpy(out,old,sizeof(out));n=999;
        CHECK(mems_manager_injection_acquire_burst(&info,g.kline,g.echo,&g.profile,out,cap,&n,fake_cancel,NULL)==MEMS_DIAG_OK);
        CHECK(n>0&&n<=cap&&g.mode==0x50&&g.entries==1&&g.exits==1&&g.locks==g.unlocks&&g.sets==2&&g.base_reads==n);
        unsigned sources=0;
        for(size_t i=0;i<n;++i){const mems_injection_acquired* s=&out[i].sample;bool active=kind==2||kind==4||(kind==3&&i>0);bool source=kind!=1;bool used=active||kind>=5;mems_injection_sample expected;
            CHECK(s->rpm_before==1200&&s->base_raw==g.base&&s->source_received==source&&s->source_used==used&&s->source_raw==(source?g.source:0));
            CHECK(s->state_received==(kind>=2&&kind<=4));CHECK(mems_manager_injection_calculate_sample(&g.profile,s->base_raw,s->source_raw,s->state_raw,i>0,(uint8_t)i,&expected));
            CHECK(s->calculated.final_ns==expected.final_ns&&s->calculated.transient_active==expected.transient_active);
            CHECK(!i||out[i].tick_ms>out[i-1].tick_ms);sources+=source;
        }
        CHECK(g.source_reads==sources);CHECK(n==64||!memcmp(out+n,old+n,(64-n)*sizeof(*out)));
    }
    for(unsigned echo=0;echo<2;++echo){
        reset(3,true,echo!=0);CHECK(mems_manager_injection_acquire_burst(&info,true,g.echo,&g.profile,out,3,&n,NULL,NULL)==MEMS_DIAG_OK);unsigned total=g.writes;
        for(unsigned fault=0;fault<2;++fault)for(unsigned at=1;at<=total;++at){
            reset(3,true,echo!=0);memcpy(out,old,sizeof(out));n=999;if(fault)g.cancel_at=at;else g.fail_at=at;
            mems_diagnostic_result r=mems_manager_injection_acquire_burst(&info,true,g.echo,&g.profile,out,3,&n,fake_cancel,NULL);
            CHECK(g.locks==g.unlocks&&g.sets==2);
            if(r==MEMS_DIAG_OK){CHECK(n==3&&g.mode==0x50&&!g.pending);}
            else{CHECK(n==999&&!memcmp(out,old,sizeof(out)));CHECK(r==MEMS_DIAG_RESTORE_FAILED||g.mode==0x50);}
        }
    }
    for(unsigned k=0;k<3;++k){
        reset(1,k!=0,k==2);g.len80=3;g.len7d=0;g.rpm=0;n=999;
        CHECK(mems_manager_injection_acquire_burst(&info,g.kline,g.echo,&g.profile,out,1,&n,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(n==1&&out[0].sample.rpm_before==g.rpm&&g.mode==0x50u);
        reset(1,k!=0,k==2);g.len80=2;g.len7d=1;n=999;
        CHECK(mems_manager_injection_acquire_burst(&info,g.kline,g.echo,&g.profile,out,1,&n,NULL,NULL)==MEMS_DIAG_BAD_REPLY);
        CHECK(n==999&&!g.writes);
    }
    reset(1,false,false);g.rpm=0;n=999;memcpy(out,old,sizeof(out));CHECK(mems_manager_injection_acquire_burst(&info,false,false,&g.profile,out,1,&n,NULL,NULL)==MEMS_DIAG_OK);CHECK(n==1&&out[0].sample.rpm_before==0&&out[0].sample.base_raw==g.base&&g.mode==0x50u);
    for(unsigned echo=0;echo<2;++echo)for(unsigned at=6;at<=7;++at){
        reset(1,true,echo!=0);memcpy(out,old,sizeof(out));n=999;g.fail_at=at;
        CHECK(mems_manager_injection_acquire_burst(&info,true,g.echo,&g.profile,out,1,&n,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
        CHECK(g.writes==at&&n==999&&!memcmp(out,old,sizeof(out))&&g.sets==2);
        reset(1,true,echo!=0);memcpy(out,old,sizeof(out));n=999;g.cancel_at=at;
        CHECK(mems_manager_injection_acquire_burst(&info,true,g.echo,&g.profile,out,1,&n,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(g.mode==0x50u&&!g.pending&&n==999&&!memcmp(out,old,sizeof(out))&&g.sets==2);
    }
    reset(1,false,false);g.fail_restore=true;CHECK(mems_manager_injection_acquire_burst(&info,false,false,&g.profile,out,1,&n,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);CHECK(n==999&&!memcmp(out,old,sizeof(out)));
    reset(1,false,false);g.fail_timeouts=true;CHECK(mems_manager_injection_acquire_burst(&info,false,false,&g.profile,out,1,&n,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);CHECK(n==999&&!memcmp(out,old,sizeof(out)));
    for(unsigned k=0;k<3;++k){
        reset(1,k!=0,k==2);g.len80=1;bool present=true;n=999;
        CHECK(mems_manager_injection_acquire_burst_ex(&info,g.kline,g.echo,&g.profile,out,1,&n,&present,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(n==1&&!present&&out[0].sample.base_raw==g.base);
        reset(1,k!=0,k==2);g.fail_restore=true;memcpy(out,old,sizeof(out));n=999;
        CHECK(mems_manager_injection_acquire_burst_ex(&info,g.kline,g.echo,&g.profile,out,1,&n,&present,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
        CHECK(n==1&&present&&out[0].sample.base_raw==g.base&&!memcmp(out+1,old+1,63*sizeof(*out)));
    }
    {
        mems_injection_burst_sample large[128],original[128];bool present=false;
        memset(original,0xCD,sizeof(original));
        for(unsigned mode=0;mode<2;++mode){
            reset(1,false,false);memcpy(large,original,sizeof(large));n=999;
            mems_diagnostic_result r=mode?
                mems_manager_injection_acquire_burst_ex(&info,false,false,&g.profile,large,128,&n,&present,NULL,NULL):
                mems_manager_injection_acquire_burst(&info,false,false,&g.profile,large,128,&n,NULL,NULL);
            CHECK(r==MEMS_DIAG_OK&&n>0&&n<=128&&g.mode==0x50&&g.base_reads==n);
            CHECK(!memcmp(large+n,original+n,(128-n)*sizeof(*large)));
            if(mode)CHECK(present);
        }
    }
    for(unsigned echo=0;echo<2;++echo){
        /* Fail after the state and source reads, during the base selector.
         * Verify the retained prefix rather than inventing a base value. */
        reset(MEMS_INJ_ADDITIVE,true,echo!=0);
        mems_injection_evidence tail;bool present=false;
        g.fail_at=12;
        mems_diagnostic_result status=mems_manager_injection_acquire_burst_evidence(&info,true,g.echo,&g.profile,out,1,&n,&present,&tail,NULL,NULL);
        CHECK(status!=MEMS_DIAG_OK&&n==0&&present);
        CHECK(tail.present==(MEMS_INJ_EVIDENCE_RPM|MEMS_INJ_EVIDENCE_STATE|MEMS_INJ_EVIDENCE_SOURCE));
        CHECK(tail.sample.state_raw==g.state&&tail.sample.source_raw==g.source&&g.locks==g.unlocks);
        reset(MEMS_INJ_DIRECT,true,echo!=0);g.fail_restore=true;
        CHECK(mems_manager_injection_acquire_burst_evidence(&info,true,g.echo,&g.profile,out,1,&n,&present,&tail,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
        CHECK(n==1&&present&&!tail.present&&out[0].sample.base_raw==g.base);
    }
    for(unsigned echo=0;echo<2;++echo){
        mems_injection_evidence tail;bool present=false;
        reset(MEMS_INJ_ADDITIVE,true,echo!=0);g.cancel_at=8;
        CHECK(mems_manager_injection_acquire_burst_evidence(&info,true,g.echo,&g.profile,out,1,&n,&present,&tail,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(n==0&&present&&tail.present==(MEMS_INJ_EVIDENCE_RPM|MEMS_INJ_EVIDENCE_STATE)&&tail.sample.state_raw==g.state&&g.source_reads==0&&g.base_reads==0&&g.mode==0x50);
        reset(MEMS_INJ_ADDITIVE,true,echo!=0);g.cancel_at=11;
        CHECK(mems_manager_injection_acquire_burst_evidence(&info,true,g.echo,&g.profile,out,1,&n,&present,&tail,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(n==0&&tail.present==(MEMS_INJ_EVIDENCE_RPM|MEMS_INJ_EVIDENCE_STATE|MEMS_INJ_EVIDENCE_SOURCE)&&tail.sample.source_raw==g.source&&g.base_reads==0&&g.mode==0x50);
        reset(MEMS_INJ_DIRECT,true,echo!=0);g.cancel_at=8;
        CHECK(mems_manager_injection_acquire_burst_evidence(&info,true,g.echo,&g.profile,out,2,&n,&present,&tail,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(n==1&&present&&!tail.present&&out[0].sample.base_raw==g.base&&g.base_reads==1&&g.mode==0x50);
    }
    for(unsigned transport=0;transport<3u;++transport)
    for(unsigned len=1;len<=3u;++len)
    for(unsigned fault=0;fault<2u;++fault)
    for(unsigned evidence=0;evidence<2u;++evidence){
        reset(MEMS_INJ_DIRECT,transport!=0,transport==2);
        g.len80=(uint8_t)len;g.rpm=0;
        g.fail_get=fault==0;g.cancel_after_frame=fault==1;
        bool present=true;mems_injection_evidence tail;
        memcpy(out,old,sizeof(out));n=999;
        const mems_diagnostic_result status=evidence?
            mems_manager_injection_acquire_burst_evidence(&info,g.kline,g.echo,&g.profile,out,1,&n,&present,&tail,fake_cancel,NULL):
            mems_manager_injection_acquire_burst_ex(&info,g.kline,g.echo,&g.profile,out,1,&n,&present,fake_cancel,NULL);
        CHECK(status==(fault?MEMS_DIAG_CANCELLED:MEMS_DIAG_IO_FAILED));
        CHECK(n==0&&present==(len>=3)&&!g.writes&&!g.sets&&g.locks==g.unlocks&&!memcmp(out,old,sizeof(out)));
        if(evidence)CHECK(tail.present==(len>=3?MEMS_INJ_EVIDENCE_RPM:0)&&tail.sample.rpm_before==0);
    }
    for(unsigned transport=0;transport<3u;++transport)
    for(unsigned split=1;split<3u+(transport==2);++split)
    for(unsigned stop=0;stop<2u;++stop){
        reset(MEMS_INJ_DIRECT,transport!=0,transport==2);
        g.gap_at=8;g.gap_pos=split;g.gap_left=2;g.cancel_at=stop?8u:0u;
        mems_injection_evidence tail;bool present=false;n=999;
        const mems_diagnostic_result r=mems_manager_injection_acquire_burst_evidence(
            &info,g.kline,g.echo,&g.profile,out,1,&n,&present,&tail,fake_cancel,NULL);
        CHECK(r==(stop?MEMS_DIAG_CANCELLED:MEMS_DIAG_OK));
        CHECK(n==1&&present&&!tail.present&&out[0].sample.base_raw==g.base&&g.base_reads==1);
        CHECK(g.gap_left==0&&g.mode==0x50&&g.locks==g.unlocks&&g.sets==2);
    }
    {
        const unsigned f0[]={1,3,5,9,11,13};
        for(unsigned transport=0;transport<3u;++transport)
        for(unsigned k=0;k<8u;++k){
            const unsigned at=k<6u?f0[k]:k;
            const unsigned expected=(k<6u?2u:1u)+(transport==2u);
            for(unsigned split=1;split<expected;++split){
                reset(MEMS_INJ_DIRECT,transport!=0,transport==2);
                g.gap_at=at;g.gap_pos=split;g.gap_left=3;n=999;
                mems_injection_evidence tail;bool present=false;
                CHECK(mems_manager_injection_acquire_burst_evidence(&info,g.kline,g.echo,&g.profile,out,1,&n,&present,&tail,NULL,NULL)==MEMS_DIAG_OK);
                CHECK(n==1&&present&&!tail.present&&out[0].sample.base_raw==g.base&&g.gap_left==0);
                CHECK(g.mode==0x50u&&!g.pending&&g.writes==13&&g.locks==g.unlocks&&g.sets==2);
            }
        }
    }
    /* A failed private result allocation cannot suppress evidence that
     * has an adequate caller-owned destination. Exercise all transports
     * and layouts, successful reads, cancellation and failed restoration. */
    for(unsigned transport=0;transport<3u;++transport)
    for(unsigned kind=1;kind<=6u;++kind)
    for(unsigned evidence=0;evidence<2u;++evidence)
    for(unsigned fault=0;fault<3u;++fault){
        reset(kind,transport!=0,transport==2);
        g.fail_alloc=true;g.fail_restore=fault==1u;
        if(fault==2u)g.cancel_after_frame=true;
        memcpy(out,old,sizeof(out));n=999;
        bool present=false;mems_injection_evidence tail;
        const mems_diagnostic_result status=evidence?
            mems_manager_injection_acquire_burst_evidence(&info,g.kline,g.echo,&g.profile,out,2,&n,&present,&tail,fake_cancel,NULL):
            mems_manager_injection_acquire_burst_ex(&info,g.kline,g.echo,&g.profile,out,2,&n,&present,fake_cancel,NULL);
        CHECK(status==(fault==0u?MEMS_DIAG_OK:fault==1u?MEMS_DIAG_RESTORE_FAILED:MEMS_DIAG_CANCELLED));
        CHECK(!g.allocations&&!g.reallocations&&!g.frees&&present&&g.locks==g.unlocks);
        CHECK(n==(fault==2u?0u:2u));
        for(size_t i=0;i<n;++i)CHECK(out[i].sample.base_raw==g.base&&out[i].sample.rpm_before==g.rpm);
        CHECK(n<=64u);
        if(n<=64u)CHECK(!memcmp(out+n,old+n,(64u-n)*sizeof(*out)));
        if(evidence)CHECK(tail.present==(fault==2u?MEMS_INJ_EVIDENCE_RPM:0u));
        if(fault!=1u)CHECK(g.mode==0x50u);
        reset(kind,transport!=0,transport==2);g.fail_alloc=true;
        memcpy(out,old,sizeof(out));n=999;
        CHECK(mems_manager_injection_acquire_burst(&info,g.kline,g.echo,&g.profile,out,2,&n,NULL,NULL)==MEMS_DIAG_IO_FAILED);
        CHECK(g.allocations==1u&&!g.reallocations&&!g.frees&&!g.writes&&!g.locks&&n==999&&!memcmp(out,old,sizeof(out)));
    }
    printf("INJECTION_BURST %u/%u\n",checks-failures,checks);return failures?1:0;
}
