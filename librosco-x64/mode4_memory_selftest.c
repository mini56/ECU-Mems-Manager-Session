#include "mode4_memory.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static struct {
    bool echo, pending, fail_restore, fail_timeout_restore;
    uint8_t mode, block, wire[16], tx[64];
    unsigned writes, reads, locks, unlocks, sets, pos, n, bad;
    unsigned fail_write_at, bad_reply_at, fail_read_at, cancel_at;
    unsigned gap_at,gap_pos,gap_left,truncate_at,extra_at;
    unsigned allocations,fail_alloc_at,frees;
    ULONGLONG clock;
} g;
static unsigned checks, failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static bool fake_lock(mems_info* p){(void)p;++g.locks;return true;}
static void fake_unlock(mems_info* p){(void)p;++g.unlocks;}
static bool fake_connected(mems_info* p){return p&&p->sd!=NULL;}
static BOOL fake_get(HANDLE h,COMMTIMEOUTS* t){(void)h;memset(t,0,sizeof(*t));t->ReadIntervalTimeout=99;return 1;}
static BOOL fake_set(HANDLE h,COMMTIMEOUTS* t){(void)h;++g.sets;return t->ReadIntervalTimeout!=99||!g.fail_timeout_restore;}
static BOOL fake_purge(HANDLE h,DWORD flags){(void)h;(void)flags;g.n=g.pos=0;return 1;}
static uint16_t sample(uint8_t block,uint8_t cmd){return (uint16_t)(((uint16_t)block<<8)|(uint16_t)(cmd^0xA5u));}
static BOOL fake_write(HANDLE h,const void* data,DWORD n,DWORD* got,void* ov){
    (void)h;(void)ov;CHECK(n==1);uint8_t c=*(const uint8_t*)data;
    if(g.writes<sizeof(g.tx))g.tx[g.writes]=c; /* prefix only, ranges may be long */
    ++g.writes;*got=1;g.pos=g.n=0;
    if(g.fail_write_at==g.writes){*got=0;return 0;}
    if(g.echo)g.wire[g.n++]=c;
    g.wire[g.n++]=c;
    if(g.pending){g.block=c;g.pending=false;}
    else if(c==0xF0u)g.wire[g.n++]=g.mode;
    else if(c==0xF5u&&(g.mode==0x50u||g.mode==0x1Eu))g.mode=0x14u;
    else if(c==0xC4u&&g.mode==0x14u)g.mode=0x1Eu;
    else if(c==0xF4u&&g.mode==0x14u){if(!g.fail_restore)g.mode=0x50u;}
    else if(c==0xDCu&&g.mode==0x1Eu)g.pending=true;
    else if(c<=0x7Fu&&g.mode==0x1Eu){uint16_t v=sample(g.block,c);g.wire[g.n++]=(uint8_t)v;g.wire[g.n++]=(uint8_t)(v>>8);}
    else ++g.bad;
    if(g.bad_reply_at==g.writes)g.wire[0]^=1;
    if(g.truncate_at==g.writes&&g.n)--g.n;
    if(g.extra_at==g.writes)g.wire[g.n++]=0xAAu;
    return 1;
}
static BOOL fake_read(HANDLE h,void* data,DWORD n,DWORD* got,void* ov){
    (void)h;(void)ov;CHECK(n==1);++g.reads;
    if(g.writes==g.gap_at&&g.pos==g.gap_pos&&g.gap_left){
        --g.gap_left;*got=0;g.clock+=12;return TRUE;
    }
    if(g.pos<g.n){*(uint8_t*)data=g.wire[g.pos++];*got=1;++g.clock;}
    else {*got=0;g.clock+=12;}
    return g.fail_read_at!=g.writes;
}
static ULONGLONG fake_clock(void){return g.clock;}
static void fake_sleep(DWORD n){g.clock+=n;}
static bool fake_cancel(void* p){(void)p;return g.cancel_at&&g.writes>=g.cancel_at;}
static void fake_trace(HANDLE h,int dir,uint64_t tick,const uint8_t* p,size_t n){(void)h;(void)tick;CHECK((dir==1||dir==2)&&p&&n==1);}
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
static void* fake_malloc(size_t size){
    ++g.allocations;
    return g.allocations==g.fail_alloc_at?NULL:malloc(size);
}
static void fake_free(void* p){if(p)++g.frees;free(p);}
#define malloc fake_malloc
#define free fake_free
#include "mode4_memory.c"
#undef malloc
#undef free
static void reset(bool echo){memset(&g,0,sizeof(g));g.mode=0x50;g.echo=echo;}
int main(void){
    mems_info info={(HANDLE)1,(HANDLE)1};uint16_t out[8];
    for(unsigned echo=0;echo<2;++echo){
        for(unsigned addr=0;addr<=65535u;++addr){
            mems_mode4_read_request req={(uint16_t)addr,1};reset(echo!=0);out[0]=0xFFFFu;
            CHECK(mems_manager_mode4_read_ram(&info,g.echo,&req,1,out,1,NULL,NULL)==MEMS_DIAG_OK);
            const uint16_t v=sample((uint8_t)(addr>>8),(uint8_t)((addr&255u)>>1));
            CHECK(out[0]==((v>>((addr&1u)*8u))&255u));CHECK(g.mode==0x50u&&!g.pending&&g.bad==0&&g.locks==g.unlocks&&g.sets==2);
        }
        for(unsigned addr=0;addr<=65535u;addr+=2){
            mems_mode4_read_request req={(uint16_t)addr,2};reset(echo!=0);
            CHECK(mems_manager_mode4_read_ram(&info,g.echo,&req,1,out,1,NULL,NULL)==MEMS_DIAG_OK);
            CHECK(out[0]==sample((uint8_t)(addr>>8),(uint8_t)((addr&255u)>>1)));CHECK(g.mode==0x50u&&g.bad==0);
        }
        mems_mode4_read_request reqs[]={{0x101,1},{0x100,2},{0x102,2},{0xFEFE,2}};
        reset(echo!=0);CHECK(mems_manager_mode4_read_ram(&info,g.echo,reqs,4,out,8,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(out[0]==1&&out[1]==sample(1,0)&&out[2]==sample(1,1)&&out[3]==sample(0xFE,0x7F));
        unsigned total=g.writes;CHECK(total==18); /* 5 entry, 8 data, 5 recovery */
        for(unsigned k=1;k<=total;++k)for(unsigned failure=0;failure<4;++failure){
            reset(echo!=0);for(unsigned i=0;i<8;++i)out[i]=0xDEADu;
            if(failure==0)g.fail_write_at=k;else if(failure==1)g.bad_reply_at=k;else if(failure==2)g.fail_read_at=k;else g.cancel_at=k;
            mems_diagnostic_result r=mems_manager_mode4_read_ram(&info,g.echo,reqs,4,out,8,fake_cancel,NULL);
            CHECK(g.locks==g.unlocks&&g.sets==2&&g.bad==0);
            if(r==MEMS_DIAG_OK){CHECK(g.mode==0x50&&!g.pending&&out[0]==1&&out[3]==sample(0xFE,0x7F));}
            else {for(unsigned i=0;i<8;++i)CHECK(out[i]==0xDEADu);CHECK(r==MEMS_DIAG_RESTORE_FAILED||g.mode==0x50);}
        }
        /* DC at write 6, selector at write 7. A failed acknowledgement
         * must not be followed by a probe that could be consumed as data. */
        for(unsigned at=6;at<=7;++at)for(unsigned fault=0;fault<3;++fault){
            reset(echo!=0);out[0]=0xDEADu;
            if(fault==0)g.fail_write_at=at;
            else if(fault==1)g.bad_reply_at=at;
            else g.fail_read_at=at;
            CHECK(mems_manager_mode4_read_ram(&info,g.echo,reqs,1,out,1,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
            CHECK(g.writes==at&&out[0]==0xDEADu&&g.sets==2&&g.locks==g.unlocks);
        }
        for(unsigned at=6;at<=7;++at){
            reset(echo!=0);g.cancel_at=at;out[0]=0xDEADu;
            CHECK(mems_manager_mode4_read_ram(&info,g.echo,reqs,1,out,1,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
            CHECK(g.tx[5]==0xDCu&&g.tx[6]==1u&&g.tx[7]==0xF0u);
            CHECK(g.mode==0x50u&&!g.pending&&!g.bad&&out[0]==0xDEADu&&g.sets==2&&g.locks==g.unlocks);
        }
        reset(echo!=0);g.fail_restore=true;out[0]=0xDEADu;CHECK(mems_manager_mode4_read_ram(&info,g.echo,reqs,1,out,1,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED&&out[0]==0xDEADu);
        reset(echo!=0);g.fail_timeout_restore=true;CHECK(mems_manager_mode4_read_ram(&info,g.echo,reqs,1,out,1,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED&&out[0]==0xDEADu);
        reset(echo!=0);g.mode=0x1E;CHECK(mems_manager_mode4_read_ram(&info,g.echo,reqs,1,out,1,NULL,NULL)==MEMS_DIAG_WRONG_MODE&&g.writes==1);
        reset(echo!=0);reqs[0].width=2;CHECK(mems_manager_mode4_read_ram(&info,g.echo,reqs,1,out,1,NULL,NULL)==MEMS_DIAG_INVALID&&g.writes==0);
    }
    {
        static uint8_t image[0xA000u];
        const uint32_t starts[]={0x2000u,0x2001u,0x20FFu,0xBFFFu,0x2000u};
        const size_t lengths[]={1,1,3,1,sizeof(image)};
        for(unsigned echo=0;echo<2;++echo){
            for(unsigned k=0;k<5;++k){
                reset(echo!=0);memset(image,0xCD,sizeof(image));
                CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,starts[k],lengths[k],image,sizeof(image),NULL,NULL)==MEMS_DIAG_OK);
                CHECK(g.mode==0x50u&&!g.pending&&!g.bad&&g.locks==1&&g.unlocks==1&&g.sets==2);
                for(size_t j=0;j<lengths[k];++j){
                    uint32_t a=starts[k]+(uint32_t)j;
                    uint16_t word=sample((uint8_t)(a>>8),(uint8_t)((a&255u)>>1));
                    CHECK(image[j]==(uint8_t)(word>>((a&1u)*8u)));
                }
                if(lengths[k]<sizeof(image))CHECK(image[lengths[k]]==0xCD);
                if(k==4)CHECK(g.writes>sizeof(image)/2u);
            }
            reset(echo!=0);
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2001u,0xC000u,0x2001u,1,image,1,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xBFFFu,0xBFFEu,1,image,1,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
            /* Odd unused boundaries do not exclude an interior aligned
             * word. Neither byte may cross the qualified interval. */
            for(unsigned partial=0;partial<2u;++partial){
                reset(echo!=0);memset(image,0xCD,4);size_t completed=999;
                const mems_diagnostic_result r=partial?
                    mems_manager_mode4_read_rom_partial(&info,g.echo,0x2001u,0xBFFFu,0x2002u,3,image,4,&completed,NULL,NULL):
                    mems_manager_mode4_read_rom_range(&info,g.echo,0x2001u,0xBFFFu,0x2002u,3,image,4,NULL,NULL);
                CHECK(r==MEMS_DIAG_OK&&g.mode==0x50u&&g.locks==g.unlocks&&!g.bad);
                CHECK(image[0]==(uint8_t)sample(0x20,1)&&image[1]==0x20&&image[2]==(uint8_t)sample(0x20,2)&&image[3]==0xCD);
                if(partial)CHECK(completed==3);
            }
            reset(echo!=0);memset(image,0xCD,4);
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0x10002u,0x2000u,1,image,1,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0xBFFFu,2,image,2,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,2,image,1,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x1FFFu,1,image,1,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,SIZE_MAX,image,SIZE_MAX,NULL,NULL)==MEMS_DIAG_INVALID&&!g.writes);
            reset(echo!=0);memset(image,0xCD,512);g.cancel_at=100;
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,512,image,512,fake_cancel,NULL)!=MEMS_DIAG_OK);
            for(unsigned j=0;j<512;++j)CHECK(image[j]==0xCD);
            CHECK(g.locks==g.unlocks&&g.sets==2);
            for(unsigned at=6;at<=7;++at){
                reset(echo!=0);g.bad_reply_at=at;
                CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,1,image,1,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED&&g.writes==at&&image[0]==0xCD);
                reset(echo!=0);g.cancel_at=at;
                CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,1,image,1,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
                CHECK(g.tx[5]==0xDCu&&g.tx[6]==0x20u&&g.tx[7]==0xF0u&&g.mode==0x50u&&!g.pending&&image[0]==0xCD);
            }
            reset(echo!=0);g.fail_restore=true;
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,1,image,1,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED&&image[0]==0xCD);
            reset(echo!=0);g.fail_timeout_restore=true;
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,1,image,1,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED&&image[0]==0xCD);
            reset(echo!=0);g.mode=0x1Eu;
            CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000u,0xC000u,0x2000u,1,image,1,NULL,NULL)==MEMS_DIAG_WRONG_MODE&&g.writes==1&&image[0]==0xCD);
        }
    }
    for(unsigned echo=0;echo<2;++echo){
        mems_mode4_read_request req[300];uint16_t values[300];size_t completed;
        for(unsigned i=0;i<300;++i)req[i]=(mems_mode4_read_request){(uint16_t)(i*2),2};
        reset(echo!=0);
        CHECK(mems_manager_mode4_read_ram(&info,g.echo,req,300,values,300,NULL,NULL)==MEMS_DIAG_OK);
        for(unsigned i=0;i<300;++i)CHECK(values[i]==sample((uint8_t)(req[i].address>>8),(uint8_t)((req[i].address&255u)>>1)));
        for(unsigned i=0;i<300;++i)values[i]=0xDEAD;
        reset(echo!=0);g.fail_write_at=9;completed=999;
        CHECK(mems_manager_mode4_read_ram_partial(&info,g.echo,req,300,values,300,&completed,NULL,NULL)!=MEMS_DIAG_OK);
        CHECK(completed==1&&values[0]==sample(0,0)&&values[1]==0xDEAD);
        uint8_t raw[8];memset(raw,0xCD,sizeof(raw));reset(echo!=0);g.fail_write_at=9;completed=999;
        CHECK(mems_manager_mode4_read_rom_partial(&info,g.echo,0x2000,0x3000,0x2000,8,raw,8,&completed,NULL,NULL)!=MEMS_DIAG_OK);
        CHECK(completed==2&&raw[0]==(uint8_t)sample(0x20,0)&&raw[1]==0x20&&raw[2]==0xCD);
        reset(echo!=0);g.fail_restore=true;completed=999;
        CHECK(mems_manager_mode4_read_ram_partial(&info,g.echo,req,1,values,300,&completed,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
        CHECK(completed==1&&values[0]==sample(0,0));
    }
    for(unsigned echo=0;echo<2;++echo){
        mems_mode4_read_request req[2]={{0x100u,2},{0x102u,2}};
        size_t completed=999;
        reset(echo!=0);g.cancel_at=8;out[0]=out[1]=0xDEAD;
        CHECK(mems_manager_mode4_read_ram_partial(&info,g.echo,req,2,out,2,&completed,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(completed==1&&out[0]==sample(1,0)&&out[1]==0xDEAD&&g.mode==0x50&&g.tx[8]==0xF0);
        reset(echo!=0);g.cancel_at=8;g.bad_reply_at=8;completed=999;out[0]=0xDEAD;
        CHECK(mems_manager_mode4_read_ram_partial(&info,g.echo,req,2,out,2,&completed,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(completed==0&&out[0]==0xDEAD&&g.mode==0x50);
        uint8_t image[4]={0xCD,0xCD,0xCD,0xCD};
        reset(echo!=0);g.cancel_at=8;completed=999;
        CHECK(mems_manager_mode4_read_rom_partial(&info,g.echo,0x2000,0x3000,0x2000,4,image,4,&completed,fake_cancel,NULL)==MEMS_DIAG_CANCELLED);
        CHECK(completed==2&&image[0]==(uint8_t)sample(0x20,0)&&image[1]==0x20&&image[2]==0xCD&&g.tx[8]==0xF0&&g.mode==0x50);
    }
    /* A gap longer than the 12 ms quiet delimiter before the expected
     * word is complete is allowed within the existing 120 ms deadline.
     * Check both echo shapes, every interior split, RAM/ROM, cancellation,
     * and retain the rejection of a missing or surplus byte. */
    for(unsigned echo=0;echo<2u;++echo)
    for(unsigned split=1;split<3u+echo;++split)
    for(unsigned rom=0;rom<2u;++rom)
    for(unsigned fault=0;fault<4u;++fault){
        reset(echo!=0);g.gap_at=8;g.gap_pos=split;g.gap_left=2;
        if(fault==1u)g.cancel_at=8;
        if(fault==2u)g.truncate_at=8;
        if(fault==3u)g.extra_at=8;
        const mems_mode4_read_request req={0x2000u,2};
        uint8_t image[4]={0xCD,0xCD,0xCD,0xCD};
        out[0]=out[1]=0xDEAD;size_t completed=999;
        const mems_diagnostic_result r=rom?
            mems_manager_mode4_read_rom_partial(&info,g.echo,0x2000,0x3000,0x2000,2,image,4,&completed,fake_cancel,NULL):
            mems_manager_mode4_read_ram_partial(&info,g.echo,&req,1,out,2,&completed,fake_cancel,NULL);
        CHECK(r==(fault==0u?MEMS_DIAG_OK:fault==1u?MEMS_DIAG_CANCELLED:fault==2u?MEMS_DIAG_TIMEOUT:MEMS_DIAG_BAD_REPLY));
        CHECK(completed==(fault<2u?(rom?2u:1u):0u));
        CHECK(g.mode==0x50u&&g.locks==g.unlocks&&g.sets==2&&g.tx[8]==0xF0u);
        if(rom)CHECK(image[0]==(fault<2u?(uint8_t)sample(0x20,0):0xCD)&&image[1]==(fault<2u?0x20:0xCD)&&image[2]==0xCD);
        else CHECK(out[0]==(fault<2u?sample(0x20,0):0xDEAD)&&out[1]==0xDEAD);
    }
    /* F0 and both selector acknowledgements also have exact lengths.
     * Simulate a 39 ms pause (three reads plus sleeps) at every interior
     * boundary, including the F0 requests used for mandatory restoration. */
    {
        const unsigned f0[]={1,3,5,9,11,13};
        const mems_mode4_read_request req={0x2000u,2};
        for(unsigned echo=0;echo<2u;++echo)
        for(unsigned rom=0;rom<2u;++rom)
        for(unsigned k=0;k<8u;++k){
            const unsigned at=k<6u?f0[k]:k;
            const unsigned expected=k<6u?2u+echo:1u+echo;
            for(unsigned split=1;split<expected;++split){
                reset(echo!=0);g.gap_at=at;g.gap_pos=split;g.gap_left=3;
                uint8_t bytes[2]={0xCD,0xCD};out[0]=0xDEAD;
                const mems_diagnostic_result status=rom?
                    mems_manager_mode4_read_rom_range(&info,g.echo,0x2000,0x3000,0x2000,2,bytes,2,NULL,NULL):
                    mems_manager_mode4_read_ram(&info,g.echo,&req,1,out,1,NULL,NULL);
                CHECK(status==MEMS_DIAG_OK&&g.gap_left==0&&g.writes==13&&g.mode==0x50u&&!g.pending&&!g.bad);
                CHECK(g.locks==g.unlocks&&g.sets==2);
                if(rom)CHECK(bytes[0]==(uint8_t)sample(0x20,0)&&bytes[1]==0x20u);
                else CHECK(out[0]==sample(0x20,0));
            }
        }
        /* Still reject an incomplete mode response, surplus mode bytes,
         * and an incomplete selector acknowledgement without further I/O. */
        for(unsigned echo=0;echo<2u;++echo)
        for(unsigned extra=0;extra<2u;++extra){
            reset(echo!=0);out[0]=0xDEAD;
            if(extra)g.extra_at=1;else g.truncate_at=1;
            CHECK(mems_manager_mode4_read_ram(&info,g.echo,&req,1,out,1,NULL,NULL)==
                (extra?MEMS_DIAG_BAD_REPLY:MEMS_DIAG_TIMEOUT));
            CHECK(g.writes==1&&out[0]==0xDEAD&&g.mode==0x50u);
        }
        reset(true);g.truncate_at=6;out[0]=0xDEAD;
        CHECK(mems_manager_mode4_read_ram(&info,true,&req,1,out,1,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
        CHECK(g.writes==6&&out[0]==0xDEAD);
    }
    /* A caller-owned partial destination does not require full-result
     * staging. Historical atomic reads retain their allocation semantics. */
    for(unsigned echo=0;echo<2u;++echo){
        const mems_mode4_read_request req[2]={{0x2000,2},{0x2002,2}};
        uint8_t bytes[4];size_t completed;
        reset(echo!=0);g.fail_alloc_at=2;out[0]=out[1]=0xDEAD;completed=999;
        CHECK(mems_manager_mode4_read_ram_partial(&info,g.echo,req,2,out,2,&completed,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(g.allocations==1&&g.frees==1&&completed==2&&out[0]==sample(0x20,0)&&out[1]==sample(0x20,1));
        CHECK(g.mode==0x50&&g.locks==g.unlocks&&g.sets==2);
        reset(echo!=0);g.fail_alloc_at=2;out[0]=out[1]=0xDEAD;
        CHECK(mems_manager_mode4_read_ram(&info,g.echo,req,2,out,2,NULL,NULL)==MEMS_DIAG_IO_FAILED);
        CHECK(g.allocations==2&&g.frees==1&&!g.writes&&out[0]==0xDEAD&&out[1]==0xDEAD);
        reset(echo!=0);g.fail_alloc_at=1;out[0]=out[1]=0xDEAD;completed=999;
        CHECK(mems_manager_mode4_read_ram_partial(&info,g.echo,req,2,out,2,&completed,NULL,NULL)==MEMS_DIAG_IO_FAILED);
        CHECK(g.allocations==1&&!g.frees&&!g.writes&&completed==0&&out[0]==0xDEAD&&out[1]==0xDEAD);
        reset(echo!=0);g.fail_alloc_at=1;memset(bytes,0xCD,sizeof(bytes));completed=999;
        CHECK(mems_manager_mode4_read_rom_partial(&info,g.echo,0x2000,0x3000,0x2000,3,bytes,sizeof(bytes),&completed,NULL,NULL)==MEMS_DIAG_OK);
        CHECK(!g.allocations&&!g.frees&&completed==3&&bytes[0]==(uint8_t)sample(0x20,0)&&bytes[1]==0x20&&bytes[2]==(uint8_t)sample(0x20,1)&&bytes[3]==0xCD);
        CHECK(g.mode==0x50&&g.locks==g.unlocks&&g.sets==2);
        reset(echo!=0);g.fail_alloc_at=1;memset(bytes,0xCD,sizeof(bytes));
        CHECK(mems_manager_mode4_read_rom_range(&info,g.echo,0x2000,0x3000,0x2000,3,bytes,sizeof(bytes),NULL,NULL)==MEMS_DIAG_IO_FAILED);
        CHECK(g.allocations==1&&!g.frees&&!g.writes&&bytes[0]==0xCD&&bytes[1]==0xCD&&bytes[2]==0xCD&&bytes[3]==0xCD);
        reset(echo!=0);g.fail_alloc_at=1;g.fail_restore=true;memset(bytes,0xCD,sizeof(bytes));completed=999;
        CHECK(mems_manager_mode4_read_rom_partial(&info,g.echo,0x2000,0x3000,0x2000,2,bytes,sizeof(bytes),&completed,NULL,NULL)==MEMS_DIAG_RESTORE_FAILED);
        CHECK(!g.allocations&&!g.frees&&completed==2&&bytes[0]==(uint8_t)sample(0x20,0)&&bytes[1]==0x20&&bytes[2]==0xCD);
    }
    printf("MODE4_MEMORY %u/%u\n",checks-failures,checks);return failures?1:0;
}
