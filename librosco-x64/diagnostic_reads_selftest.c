#include "diagnostic_reads.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static struct {
    bool echo,connected,lock_ok,fail_get,fail_set,fail_restore,fail_purge,fail_write,fail_read,bad_echo,no_reply;
    unsigned locks,unlocks,sets,writes,reads,purges,rx_trace,tx_trace;
    unsigned gap_at,gap_left,truncate_at,extra_at;
    size_t gap_pos;
    size_t pos,n,payload,max_allocation,allocation_limit;
    uint8_t mode,tx[2],wire[512];
    ULONGLONG clock,cancel_at;
} g;
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static bool fake_lock(mems_info* p){(void)p;if(!g.lock_ok)return false;++g.locks;return true;}
static void fake_unlock(mems_info* p){(void)p;++g.unlocks;}
static bool fake_connected(mems_info* p){(void)p;return g.connected;}
static BOOL fake_get(HANDLE h,COMMTIMEOUTS* t){(void)h;memset(t,0,sizeof(*t));t->ReadIntervalTimeout=99;return !g.fail_get;}
static BOOL fake_set(HANDLE h,COMMTIMEOUTS* t){(void)h;++g.sets;return t->ReadIntervalTimeout==99?!g.fail_restore:!g.fail_set;}
static BOOL fake_purge(HANDLE h,DWORD flags){(void)h;(void)flags;++g.purges;return !g.fail_purge;}
static BOOL fake_write(HANDLE h,const void* data,DWORD n,DWORD* got,void* ov){
    (void)h;(void)ov;CHECK(n==1);const uint8_t c=*(const uint8_t*)data;
    CHECK(g.writes<2);if(g.writes<2)g.tx[g.writes]=c;++g.writes;*got=g.fail_write?0:1;
    g.pos=g.n=0;if(g.no_reply)return !g.fail_write;
    if(g.echo)g.wire[g.n++]=c;
    g.wire[g.n++]=g.bad_echo?0:c;
    if(c==0xF0)g.wire[g.n++]=g.mode;
    else for(size_t i=0;i<g.payload;++i)g.wire[g.n++]=(uint8_t)i;
    if(g.truncate_at==g.writes&&g.n)--g.n;
    if(g.extra_at==g.writes)g.wire[g.n++]=0xAAu;
    return !g.fail_write;
}
static BOOL fake_read(HANDLE h,void* data,DWORD n,DWORD* got,void* ov){
    (void)h;(void)ov;CHECK(n==1);++g.reads;
    if(g.writes==g.gap_at&&g.pos==g.gap_pos&&g.gap_left){
        --g.gap_left;*got=0;g.clock+=117;return TRUE;
    }
    if(g.pos<g.n){*(uint8_t*)data=g.wire[g.pos++];*got=1;++g.clock;}
    else {*got=0;g.clock+=125;}
    return !g.fail_read;
}
static ULONGLONG fake_clock(void){return g.clock;}
static void fake_sleep(DWORD n){g.clock+=n;}
static bool fake_cancel(void* p){(void)p;return g.cancel_at && g.clock>=g.cancel_at;}
static void fake_trace(HANDLE h,int dir,uint64_t tick,const uint8_t* p,size_t n){(void)h;(void)tick;CHECK(p&&n==1);if(dir==1)++g.tx_trace;else if(dir==2)++g.rx_trace;else CHECK(false);}
static void* fake_realloc(void* ptr,size_t n){
    if(n>g.max_allocation)g.max_allocation=n;
    if(g.allocation_limit&&n>g.allocation_limit)return NULL;
    return realloc(ptr,n);
}
#define realloc fake_realloc
#define mems_lock fake_lock
#define mems_unlock fake_unlock
#define mems_is_connected fake_connected
#define GetCommTimeouts fake_get
#define SetCommTimeouts fake_set
#define PurgeComm fake_purge
#define WriteFile fake_write
#define ReadFile fake_read
#define GetTickCount64 fake_clock
#define Sleep fake_sleep
#define mems_internal_trace_bytes fake_trace
#include "diagnostic_reads.c"
#undef realloc
static void reset(void){memset(&g,0,sizeof(g));g.connected=g.lock_ok=true;g.mode=0x50;g.payload=12;}
typedef struct captured_wire {uint8_t command[520],bytes[520];size_t n;} captured_wire;
static void capture(void* user,uint8_t command,uint8_t byte){
    captured_wire* w=(captured_wire*)user;
    CHECK(w->n<sizeof(w->bytes));
    if(w->n<sizeof(w->bytes)){w->command[w->n]=command;w->bytes[w->n++]=byte;}
}
int main(void){
    mems_info info={(HANDLE)1,(HANDLE)1};uint8_t out[256],mode;size_t n;
    for(unsigned echo=0;echo<2;++echo)for(unsigned cmd=0;cmd<2;++cmd)
    for(unsigned m=0;m<256;++m)for(unsigned cap=2;cap<16;++cap){
        reset();g.echo=echo!=0;g.mode=(uint8_t)m;memset(out,0xCD,sizeof(out));n=999;
        mems_diagnostic_result r=cmd?mems_manager_rosco_read_d2(&info,g.echo,out,cap,&n,NULL,NULL):mems_manager_rosco_read_d1(&info,g.echo,out,cap,&n,NULL,NULL);
        mems_diagnostic_result expected=m==0x50?(cap>=13?MEMS_DIAG_OK:MEMS_DIAG_BUFFER_TOO_SMALL):(m==0x14||m==0x1E?MEMS_DIAG_WRONG_MODE:MEMS_DIAG_BAD_REPLY);
        CHECK(r==expected);CHECK(g.writes==(m==0x50?2u:1u));CHECK(g.tx[0]==0xF0);if(g.writes==2)CHECK(g.tx[1]==(cmd?0xD2:0xD1));
        CHECK(g.locks==1&&g.unlocks==1&&g.sets==2);
        if(r==MEMS_DIAG_OK){CHECK(n==13&&out[0]==(cmd?0xD2:0xD1)&&out[12]==11&&out[13]==0xCD);}
        else CHECK(n==999&&out[0]==0xCD);
    }
    for(unsigned echo=0;echo<2;++echo)for(unsigned m=0;m<256;++m){reset();g.echo=echo!=0;g.mode=(uint8_t)m;mode=0xCC;
        CHECK(mems_manager_rosco_read_f0(&info,g.echo,&mode,NULL,NULL)==MEMS_DIAG_OK);CHECK(mode==m);CHECK(g.writes==1&&g.sets==2);}
    for(unsigned fault=0;fault<11;++fault){reset();mode=0xCC;mems_diagnostic_result expected=MEMS_DIAG_IO_FAILED;
        switch(fault){case 0:g.lock_ok=false;break;case 1:g.connected=false;break;case 2:g.fail_get=true;break;case 3:g.fail_set=true;break;case 4:g.fail_purge=true;break;case 5:g.fail_write=true;break;case 6:g.fail_read=true;break;case 7:g.fail_restore=true;expected=MEMS_DIAG_RESTORE_FAILED;break;case 8:g.bad_echo=true;expected=MEMS_DIAG_BAD_REPLY;break;case 9:g.no_reply=true;expected=MEMS_DIAG_TIMEOUT;break;case 10:g.cancel_at=1;expected=MEMS_DIAG_CANCELLED;break;}
        CHECK(mems_manager_rosco_read_f0(&info,false,&mode,fake_cancel,NULL)==expected);CHECK(mode==0xCC);CHECK(g.locks==g.unlocks);if(fault==6)CHECK(g.rx_trace==1);if(fault==3)CHECK(g.sets==2);
    }
    reset();g.payload=256;n=999;memset(out,0xCD,sizeof(out));CHECK(mems_manager_rosco_read_d1(&info,false,out,sizeof(out),&n,NULL,NULL)==MEMS_DIAG_BUFFER_TOO_SMALL);CHECK(n==999&&out[0]==0xCD);
    /* D1 and D2 can return more than 256 bytes without losing any byte.
     * Small buffers leave output intact, but the reply is fully drained. */
    for(unsigned echo=0;echo<2;++echo)for(unsigned cmd=0;cmd<2;++cmd){
        uint8_t large[384];size_t count=999;
        reset();g.echo=echo!=0;g.payload=300;memset(large,0xCD,sizeof(large));
        mems_diagnostic_result result=cmd?mems_manager_rosco_read_d2(&info,g.echo,large,sizeof(large),&count,NULL,NULL):
            mems_manager_rosco_read_d1(&info,g.echo,large,sizeof(large),&count,NULL,NULL);
        CHECK(result==MEMS_DIAG_OK&&count==301&&large[0]==(cmd?0xD2:0xD1)&&g.pos==g.n);
        for(unsigned j=0;j<300;++j)CHECK(large[j+1]==(uint8_t)j);
        CHECK(large[301]==0xCD);
        reset();g.echo=echo!=0;g.payload=300;count=999;memset(large,0xCD,sizeof(large));
        result=cmd?mems_manager_rosco_read_d2(&info,g.echo,large,256,&count,NULL,NULL):
            mems_manager_rosco_read_d1(&info,g.echo,large,256,&count,NULL,NULL);
        CHECK(result==MEMS_DIAG_BUFFER_TOO_SMALL&&count==999&&g.pos==g.n);
        for(unsigned j=0;j<sizeof(large);++j)CHECK(large[j]==0xCD);
    }
    for(unsigned echo=0;echo<2;++echo)for(unsigned cmd=0;cmd<2;++cmd){
        captured_wire w={0};reset();g.echo=echo!=0;g.payload=300;
        uint8_t command=cmd?0xD2u:0xD1u;
        CHECK(mems_manager_rosco_read_diagnostic_wire(&info,g.echo,command,capture,NULL,&w)==MEMS_DIAG_OK);
        const size_t f0=2u+echo,header=1u+echo;
        CHECK(w.n==f0+header+300u&&g.writes==2&&g.locks==g.unlocks);
        for(size_t j=0;j<f0;++j)CHECK(w.command[j]==0xF0u);
        for(size_t j=0;j<header;++j)CHECK(w.command[f0+j]==command&&w.bytes[f0+j]==command);
        for(size_t j=0;j<300u;++j)CHECK(w.command[f0+header+j]==command&&w.bytes[f0+header+j]==(uint8_t)j);
        reset();memset(&w,0,sizeof(w));g.fail_read=true;
        CHECK(mems_manager_rosco_read_diagnostic_wire(&info,false,command,capture,NULL,&w)==MEMS_DIAG_IO_FAILED&&w.n==1&&w.bytes[0]==0xF0);
        reset();memset(&w,0,sizeof(w));g.fail_restore=true;
        CHECK(mems_manager_rosco_read_diagnostic_wire(&info,false,command,capture,NULL,&w)==MEMS_DIAG_RESTORE_FAILED&&w.n==15);
        reset();memset(&w,0,sizeof(w));g.mode=0x14;
        CHECK(mems_manager_rosco_read_diagnostic_wire(&info,false,command,capture,NULL,&w)==MEMS_DIAG_WRONG_MODE&&w.n==2&&g.writes==1);
        reset();memset(&w,0,sizeof(w));CHECK(mems_manager_rosco_read_diagnostic_wire(&info,false,0xFF,capture,NULL,&w)==MEMS_DIAG_INVALID&&!g.writes);
    }
    /* A caller buffer with substantial unused capacity requires staging
     * only the actual response. Allocation failure drains the reply and
     * does not modify caller output. Both commands, both echo variants. */
    for(unsigned echo=0;echo<2u;++echo)for(unsigned cmd=0;cmd<2u;++cmd){
        uint8_t large[8192];
        reset();g.echo=echo!=0;g.allocation_limit=32;memset(large,0xCD,sizeof(large));n=999;
        mems_diagnostic_result result=cmd?mems_manager_rosco_read_d2(&info,g.echo,large,sizeof(large),&n,NULL,NULL):
            mems_manager_rosco_read_d1(&info,g.echo,large,sizeof(large),&n,NULL,NULL);
        CHECK(result==MEMS_DIAG_OK&&n==13&&large[0]==(cmd?0xD2:0xD1)&&large[13]==0xCD&&g.max_allocation==32);
        reset();g.echo=echo!=0;g.allocation_limit=32;g.payload=80;memset(large,0xCD,sizeof(large));n=999;
        result=cmd?mems_manager_rosco_read_d2(&info,g.echo,large,sizeof(large),&n,NULL,NULL):
            mems_manager_rosco_read_d1(&info,g.echo,large,sizeof(large),&n,NULL,NULL);
        CHECK(result==MEMS_DIAG_IO_FAILED&&n==999&&g.pos==g.n&&g.max_allocation==64&&g.sets==2&&g.locks==g.unlocks);
        for(size_t i=0;i<sizeof(large);++i)CHECK(large[i]==0xCD);
        captured_wire w={0};reset();g.echo=echo!=0;g.payload=80;g.allocation_limit=1;
        CHECK(mems_manager_rosco_read_diagnostic_wire(&info,g.echo,cmd?0xD2:0xD1,capture,NULL,&w)==MEMS_DIAG_OK&&
              g.max_allocation==0&&w.n==83u+2u*echo);
    }
    /* A 354 ms fragmented prefix fits the original 750 ms window.
     * F0 is tested directly and as preflight; D1/D2 are tested with
     * buffer publication and the raw callback. */
    for(unsigned echo=0;echo<2u;++echo)
    for(unsigned split=1;split<2u+echo;++split){
        reset();g.echo=echo!=0;g.gap_at=1;g.gap_pos=split;g.gap_left=3;mode=0xCC;
        CHECK(mems_manager_rosco_read_f0(&info,g.echo,&mode,NULL,NULL)==MEMS_DIAG_OK&&mode==0x50&&g.gap_left==0);
        for(unsigned cmd=0;cmd<2u;++cmd)
        for(unsigned at=1;at<=2u;++at)
        for(unsigned wire=0;wire<2u;++wire){
            reset();g.echo=echo!=0;g.gap_at=at;g.gap_pos=split;g.gap_left=3;
            captured_wire w={0};n=999;memset(out,0xCD,sizeof(out));
            const uint8_t command=cmd?0xD2u:0xD1u;
            const mems_diagnostic_result status=wire?
                mems_manager_rosco_read_diagnostic_wire(&info,g.echo,command,capture,NULL,&w):
                (cmd?mems_manager_rosco_read_d2(&info,g.echo,out,sizeof(out),&n,NULL,NULL):
                     mems_manager_rosco_read_d1(&info,g.echo,out,sizeof(out),&n,NULL,NULL));
            CHECK(status==MEMS_DIAG_OK&&g.writes==2&&g.gap_left==0&&g.locks==g.unlocks&&g.sets==2);
            if(wire)CHECK(w.n==15u+2u*echo&&w.bytes[w.n-1]==11u);
            else CHECK(n==13&&out[0]==command&&out[12]==11&&out[13]==0xCD);
        }
        reset();g.echo=echo!=0;g.truncate_at=1;n=999;memset(out,0xCD,sizeof(out));
        CHECK(mems_manager_rosco_read_d1(&info,g.echo,out,sizeof(out),&n,NULL,NULL)==MEMS_DIAG_TIMEOUT&&g.writes==1&&n==999&&out[0]==0xCD);
        reset();g.echo=echo!=0;g.extra_at=1;mode=0xCC;
        CHECK(mems_manager_rosco_read_f0(&info,g.echo,&mode,NULL,NULL)==MEMS_DIAG_BAD_REPLY&&mode==0xCC);
    }
    reset();CHECK(mems_manager_rosco_read_d2(NULL,false,out,sizeof(out),&n,NULL,NULL)==MEMS_DIAG_INVALID&&g.writes==0);
    printf("DIAGNOSTIC_READS %u/%u\n",checks-failures,checks);return failures?1:0;
}
