#include "mems2j_session.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
struct mems_manager_mems2j_session {
    bool ready,in_callback;
    mems_manager_mems2j_result last_result;
    uint8_t last_negative;
    uint32_t last_duration;
    bool rom_reply_uncertain;
    mems_manager_framed_reply last_reply;
    mems_manager_exchange_timing timing;
};
static unsigned checks,failures,calls;
static mems_manager_mems2j_result injected;
static size_t reply_size;
static bool corrupt_prefix;
static bool rom_mode;
static unsigned rom_fail_at,rom_fault_mode,rom_cancel_at;
static uint32_t rom_next,rom_end;
static bool is_cancelled(mems_manager_mems2j_session* s)
{(void)s;return rom_mode&&rom_cancel_at&&calls>=rom_cancel_at;}
static uint8_t want[5],want_prefix[MEMS_CODEC_MAX_PAYLOAD];
static size_t want_n,want_p;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
bool mems_manager_mems2j_is_open(const mems_manager_mems2j_session* s){return s&&s->ready;}
static void set_result(mems_manager_mems2j_session* s,mems_manager_mems2j_result result,uint8_t negative,uint32_t duration){if(s){s->last_result=result;s->last_negative=negative;s->last_duration=duration;}}
static bool exchange(mems_manager_mems2j_session* s,const uint8_t* cmd,size_t n,const uint8_t* p,size_t pn,uint32_t timeout,uint8_t* out,size_t cap,size_t* written){
    ++calls;CHECK(s&&cmd&&p&&out&&written&&timeout!=0u&&cap==MEMS_CODEC_MAX_PAYLOAD);
    ++s->timing.sequence;s->timing.flags=MEMS_EXCHANGE_TX_COMPLETE;
    memset(&s->last_reply,0,sizeof(s->last_reply));
    s->last_reply.sequence=s->timing.sequence;s->last_reply.requested_service=cmd[0];
    if(cmd[0]==0x23u)s->rom_reply_uncertain=true;
    if(rom_mode){
        uint32_t addr=((uint32_t)cmd[1]<<16)|((uint32_t)cmd[2]<<8)|cmd[3];
        unsigned count=cmd[4];
        CHECK(n==5&&pn==1&&p[0]==0x63&&cmd[0]==0x23&&addr==rom_next);
        CHECK(count==(rom_end-rom_next>32u?32u:rom_end-rom_next)&&count&&addr+count<=rom_end);
        if(rom_fail_at==calls&&rom_fault_mode==1){set_result(s,MEMS_MANAGER_2J_TIMEOUT,0,17);return false;}
        if(rom_fail_at==calls&&rom_fault_mode==2){set_result(s,MEMS_MANAGER_2J_NEGATIVE_RESPONSE,0x31,17);return false;}
        if(rom_fail_at==calls&&rom_fault_mode==5){set_result(s,MEMS_MANAGER_2J_CANCELLED,0,17);return false;}
        set_result(s,MEMS_MANAGER_2J_OK,0,17);out[0]=0x63;
        for(unsigned i=0;i<count;++i)out[i+1]=(uint8_t)((addr+i)^((addr+i)>>8)^((addr+i)>>16));
        *written=count+1u;
        if(rom_fail_at==calls&&rom_fault_mode==3)--*written;
        if(rom_fail_at==calls&&rom_fault_mode==4)out[0]=0x62;
        if(rom_fail_at==calls&&rom_fault_mode>=6u){
            s->last_reply.terminal=1;
            s->last_reply.length=(uint16_t)*written;
            memcpy(s->last_reply.bytes,out,*written);
            s->timing.flags|=MEMS_EXCHANGE_POSITIVE;
            if(rom_fault_mode==8u||rom_fault_mode==9u){
                s->last_reply.length=3;s->last_reply.bytes[0]=0x7F;
                s->last_reply.bytes[1]=0x23;s->last_reply.bytes[2]=rom_fault_mode==8u?0x31:0x78;
                s->last_reply.terminal=rom_fault_mode==8u;
                s->timing.flags&=~MEMS_EXCHANGE_POSITIVE;
            }
            if(rom_fault_mode==10u)--s->last_reply.sequence;
            if(rom_fault_mode==11u)--s->last_reply.length;
            if(rom_fault_mode==12u)s->last_reply.bytes[0]=0x62;
            set_result(s,rom_fault_mode==7u?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_TIMEOUT,
                rom_fault_mode==8u?0x31u:0u,17);
            return false;
        }
        rom_next+=count;return true;
    }
    CHECK(n==want_n&&pn==want_p&&!memcmp(cmd,want,n)&&!memcmp(p,want_prefix,pn));
    set_result(s,injected,injected==MEMS_MANAGER_2J_NEGATIVE_RESPONSE?0x31:0,17);
    if(injected!=MEMS_MANAGER_2J_OK)return false;
    CHECK(reply_size>=pn&&reply_size<=cap);memset(out,0xA5,reply_size);memcpy(out,p,pn);if(corrupt_prefix)out[0]^=1u;*written=reply_size;return true;
}
static bool fail_allocation;
static unsigned allocations,frees;
static void* fake_malloc(size_t size){++allocations;return fail_allocation?NULL:malloc(size);}
static void fake_free(void* p){if(p)++frees;free(p);}
#define malloc fake_malloc
#define free fake_free
#include "mems2j_transaction.inc"
#undef malloc
#undef free
static void prepare(const uint8_t* req,size_t n,const uint8_t* p,size_t pn){calls=0;corrupt_prefix=false;injected=MEMS_MANAGER_2J_OK;want_n=n;want_p=pn;memcpy(want,req,n);memcpy(want_prefix,p,pn);reply_size=pn+1;}
int main(void){
    mems_manager_mems2j_session s={true,false,MEMS_MANAGER_2J_OK,0,0,false};
    mems_2j_transaction_report r;uint8_t req[5]={0},p[96]={0},out[96];size_t n;
    for(unsigned service=0;service<256;++service)for(unsigned len=1;len<=5;++len){
        req[0]=(uint8_t)service;req[1]=0x19;req[2]=0;req[3]=0;req[4]=1;
        p[0]=(uint8_t)(service+0x40);p[1]=0x19;size_t pn=service==0x21?2:1;
        prepare(req,len,p,pn);n=999;memset(out,0xCD,sizeof(out));
        bool expected=(service==0x21&&len==2)||(service==0x3E&&len==1)||(service==0x23&&len==5);
        CHECK(mems_manager_mems2j_transaction(&s,req,len,p,pn,500,out,sizeof(out),&n,&r)==expected);
        CHECK(calls==(unsigned)expected&&r.result==(expected?MEMS_MANAGER_2J_OK:MEMS_MANAGER_2J_INVALID_ARGUMENT));
        CHECK(n==(expected?pn+1:999)&&out[0]==(expected?p[0]:0xCD));
    }
    for(unsigned id=0;id<256;++id)for(unsigned bad=0;bad<2;++bad){
        req[0]=0x21;req[1]=(uint8_t)id;p[0]=0x61;p[1]=(uint8_t)(id^bad);prepare(req,2,p,2);n=999;
        CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,500,out,sizeof(out),&n,&r)==!bad);CHECK(calls==!bad);
    }
    for(unsigned count=0;count<=255;++count)for(unsigned end=0;end<2;++end){
        req[0]=0x23;req[1]=req[2]=req[3]=end?255:0;req[4]=(uint8_t)count;p[0]=0x63;prepare(req,5,p,1);n=999;
        bool valid=count>=1&&count<=32&&(!end||count==1);
        if(valid)reply_size=count+1u;
        CHECK(mems_manager_mems2j_transaction(&s,req,5,p,1,500,out,sizeof(out),&n,&r)==valid);CHECK(calls==(unsigned)valid);
    }
    /* A raw matching prefix alone is not a settled address-less reply.
     * Preserve the raw legacy return, but block later 23 until reconnect. */
    req[0]=0x23;req[1]=0x10;req[2]=req[3]=0;req[4]=4;p[0]=0x63;
    for(size_t len=1;len<=6;++len){
        s.rom_reply_uncertain=false;prepare(req,5,p,1);reply_size=len;n=999;
        CHECK(mems_manager_mems2j_transaction(&s,req,5,p,1,500,out,sizeof(out),&n,&r)&&n==len);
        CHECK(s.rom_reply_uncertain==(len!=5));
        if(len!=5){
            unsigned prior=calls;n=999;
            CHECK(!mems_manager_mems2j_transaction(&s,req,5,p,1,500,out,sizeof(out),&n,&r));
            CHECK(calls==prior&&r.result==MEMS_MANAGER_2J_PROTOCOL_FAILURE&&n==999);
        }
    }
    s.rom_reply_uncertain=false;
    req[0]=0x21;req[1]=0x19;p[0]=0x61;p[1]=0x19;
    for(unsigned status=0;status<=9;++status)for(unsigned cap=1;cap<=8;++cap){
        prepare(req,2,p,2);injected=(mems_manager_mems2j_result)status;reply_size=5;n=999;memset(out,0xCD,sizeof(out));
        bool success=status==0&&cap>=5;
        CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,500,out,cap,&n,&r)==success);
        CHECK(calls==(cap>=2));CHECK(r.result==(cap<2||(status==0&&cap<5)?MEMS_MANAGER_2J_INVALID_ARGUMENT:status));
        CHECK(r.negative_response_code==(cap>=2&&status==MEMS_MANAGER_2J_NEGATIVE_RESPONSE?0x31:0));CHECK(r.duration_ms==(cap>=2?17u:0u));
        CHECK(n==(success?5:999)&&out[0]==(success?0x61:0xCD));
    }
    for(unsigned timeout=0;timeout<=3001;++timeout){prepare(req,2,p,2);n=999;bool valid=timeout!=0;CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,timeout,out,sizeof(out),&n,&r)==valid);CHECK(calls==(unsigned)valid);}
    {
        const uint32_t times[]={1u,49u,3001u,60001u,UINT32_MAX};
        for(size_t i=0;i<sizeof(times)/sizeof(times[0]);++i){
            prepare(req,2,p,2);n=999;
            CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,times[i],out,sizeof(out),&n,&r)&&calls==1);
        }
        uint8_t long_out[MEMS_CODEC_MAX_PAYLOAD];
        prepare(req,2,p,2);reply_size=sizeof(long_out);n=999;
        CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,500,long_out,sizeof(long_out),&n,&r));
        CHECK(n==sizeof(long_out)&&long_out[0]==0x61&&long_out[n-1]==0xA5);
    }
    /* Explicit bounded reply contract; lengths include the service and ID. */
    for(size_t lo=1;lo<=8;++lo)for(size_t hi=1;hi<=8;++hi)for(size_t len=2;len<=9;++len){
        prepare(req,2,p,2);reply_size=len;n=999;memset(out,0xCD,sizeof(out));
        bool valid=lo>=2&&hi>=lo;
        bool success=valid&&len>=lo&&len<=hi;
        CHECK(mems_manager_mems2j_transaction_checked(&s,req,2,p,2,500,lo,hi,out,sizeof(out),&n,&r)==success);
        CHECK(calls==(unsigned)valid);
        CHECK(r.result==(!valid?MEMS_MANAGER_2J_INVALID_ARGUMENT:success?MEMS_MANAGER_2J_OK:MEMS_MANAGER_2J_PROTOCOL_FAILURE));
        CHECK(n==(success?len:999)&&out[0]==(success?0x61:0xCD));
    }
    prepare(req,2,p,2);reply_size=4;n=999;
    CHECK(!mems_manager_mems2j_transaction_checked(&s,req,2,p,2,500,4,4,out,3,&n,&r)&&!calls&&n==999);
    prepare(req,2,p,2);reply_size=4;n=999;corrupt_prefix=true;memset(out,0xCD,sizeof(out));
    CHECK(!mems_manager_mems2j_transaction_checked(&s,req,2,p,2,500,4,4,out,sizeof(out),&n,&r)&&calls==1&&r.result==MEMS_MANAGER_2J_PROTOCOL_FAILURE&&n==999&&out[0]==0xCD);
    prepare(req,2,p,2);n=999;injected=MEMS_MANAGER_2J_TIMEOUT;
    CHECK(!mems_manager_mems2j_transaction_checked(&s,req,2,p,2,500,2,8,out,sizeof(out),&n,&r)&&r.result==MEMS_MANAGER_2J_TIMEOUT&&n==999);
    prepare(req,2,p,2);n=999;s.in_callback=true;r.result=99;CHECK(!mems_manager_mems2j_transaction(&s,req,2,p,2,500,out,sizeof(out),&n,&r)&&!calls&&n==999&&r.result==99);s.in_callback=false;s.ready=false;
    CHECK(!mems_manager_mems2j_transaction(&s,req,2,p,2,500,out,sizeof(out),&n,&r)&&!calls&&r.result==MEMS_MANAGER_2J_NOT_CONNECTED);
    CHECK(!mems_manager_mems2j_transaction(NULL,req,2,p,2,500,out,sizeof(out),&n,&r)&&!calls&&r.result==MEMS_MANAGER_2J_NOT_CONNECTED);
    {
        static uint8_t image[0x20000];
        const size_t lengths[]={1,31,32,33,65,sizeof(image)};
        mems_2j_rom_read_report rr;
        s.ready=true;rom_mode=true;
        for(unsigned i=0;i<sizeof(lengths)/sizeof(lengths[0]);++i){
            size_t len=lengths[i];uint32_t addr=MEMS_2J_ROM_FIRST;
            calls=0;rom_next=addr;rom_end=addr+(uint32_t)len;
            rom_fail_at=rom_fault_mode=rom_cancel_at=0;memset(image,0xCD,sizeof(image));
            CHECK(mems_manager_mems2j_read_rom_range(&s,addr,MEMS_2J_ROM_END,addr,len,500,image,sizeof(image),&rr));
            CHECK(rr.result==MEMS_MANAGER_2J_OK&&rr.completed==len&&rr.transactions==(len+31)/32&&calls==rr.transactions&&rr.failed_address==UINT32_MAX);
            for(size_t j=0;j<len;++j){uint32_t a=addr+(uint32_t)j;CHECK(image[j]==(uint8_t)(a^(a>>8)^(a>>16)));}
            if(len<sizeof(image))CHECK(image[len]==0xCD);
        }
        for(unsigned mode=1;mode<=5;++mode){
            s.rom_reply_uncertain=false; /* new diagnostic session */
            calls=0;rom_next=MEMS_2J_ROM_FIRST;rom_end=rom_next+65;rom_fail_at=2;rom_fault_mode=mode;rom_cancel_at=0;
            memset(image,0xCD,65);
            CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,65,500,image,65,&rr));
            CHECK(calls==2&&rr.completed==32&&rr.transactions==2&&rr.failed_address==MEMS_2J_ROM_FIRST+32);
            CHECK(rr.result==(mode==1?MEMS_MANAGER_2J_TIMEOUT:mode==2?MEMS_MANAGER_2J_NEGATIVE_RESPONSE:mode==5?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_PROTOCOL_FAILURE));
            CHECK(rr.negative_response_code==(mode==2?0x31:0));
            for(unsigned j=0;j<65;++j)CHECK(image[j]==0xCD);
            CHECK(s.rom_reply_uncertain==(mode!=2));
            if(mode!=2){
                unsigned prior=calls;
                CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,65,500,image,65,&rr));
                CHECK(calls==prior&&rr.completed==0&&rr.result==MEMS_MANAGER_2J_PROTOCOL_FAILURE&&image[0]==0xCD);
                /* A different service is still usable, but cannot clear the
                 * uncertainty of the address-less ROM reply. */
                rom_mode=false;req[0]=0x21;req[1]=0x19;p[0]=0x61;p[1]=0x19;
                prepare(req,2,p,2);n=999;
                CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,500,out,sizeof(out),&n,&r)&&s.rom_reply_uncertain);
                rom_mode=true;
            }
        }
        s.rom_reply_uncertain=false; /* new diagnostic session */
        calls=0;rom_next=MEMS_2J_ROM_FIRST;rom_end=rom_next+65;rom_fail_at=rom_fault_mode=0;rom_cancel_at=1;
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,65,500,image,65,&rr));
        CHECK(rr.result==MEMS_MANAGER_2J_CANCELLED&&rr.completed==32&&calls==1&&!s.rom_reply_uncertain);
        for(unsigned j=0;j<65;++j)CHECK(image[j]==0xCD);
        calls=0;rom_next=MEMS_2J_ROM_FIRST;rom_end=rom_next+1;rom_cancel_at=1;
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,1,500,image,1,&rr));
        CHECK(rr.result==MEMS_MANAGER_2J_CANCELLED&&rr.completed==1&&image[0]==0xCD&&!s.rom_reply_uncertain);
        calls=0;rom_cancel_at=0;rom_next=MEMS_2J_ROM_END-1;rom_end=MEMS_2J_ROM_END;
        CHECK(mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_END-1,1,500,image,1,&rr)&&calls==1);
        calls=0;
        CHECK(!mems_manager_mems2j_read_rom_range(&s,0,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,1,500,image,1,&rr)&&!calls);
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END+1,MEMS_2J_ROM_FIRST,1,500,image,1,&rr)&&!calls);
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_END-1,2,500,image,2,&rr)&&!calls);
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST+1,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,1,500,image,1,&rr)&&!calls);
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,SIZE_MAX,500,image,SIZE_MAX,&rr)&&!calls);
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,2,500,image,1,&rr)&&!calls);
        s.in_callback=true;rr.result=99;
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,1,500,image,1,&rr)&&!calls&&rr.result==99);
        s.in_callback=false;
        for(unsigned mode=1;mode<=5;++mode){
            s.rom_reply_uncertain=false;calls=0;rom_next=MEMS_2J_ROM_FIRST;
            rom_end=rom_next+65;rom_fail_at=2;rom_fault_mode=mode;rom_cancel_at=0;
            memset(image,0xCD,65);
            CHECK(!mems_manager_mems2j_read_rom_partial(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,65,500,image,65,&rr));
            CHECK(rr.completed==32&&rr.failed_address==MEMS_2J_ROM_FIRST+32&&calls==2);
            for(unsigned j=0;j<65;++j){
                uint32_t addr=MEMS_2J_ROM_FIRST+j;
                CHECK(image[j]==(j<32?(uint8_t)(addr^(addr>>8)^(addr>>16)):0xCD));
            }
            CHECK(s.rom_reply_uncertain==(mode!=2));
        }
        s.rom_reply_uncertain=false;calls=0;rom_next=MEMS_2J_ROM_FIRST;
        rom_end=rom_next+65;rom_fail_at=rom_fault_mode=0;rom_cancel_at=1;
        CHECK(!mems_manager_mems2j_read_rom_partial(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,65,500,image,65,&rr));
        CHECK(rr.completed==32&&rr.result==MEMS_MANAGER_2J_CANCELLED&&image[0]==0x10&&image[32]==0xCD);
        /* A checksum-valid terminal reply after the host stop is evidence,
         * not a successful call. Exercise atomic and partial publication,
         * negative, pending, stale sequence, short and wrong prefix. */
        for(unsigned partial=0;partial<2u;++partial)for(unsigned mode=6;mode<=12u;++mode){
            s.rom_reply_uncertain=false;calls=0;rom_next=MEMS_2J_ROM_FIRST;
            rom_end=rom_next+65;rom_fail_at=2;rom_fault_mode=mode;rom_cancel_at=0;
            memset(image,0xCD,65);
            bool ok=partial?mems_manager_mems2j_read_rom_partial(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,65,500,image,65,&rr):
                mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,65,500,image,65,&rr);
            const unsigned completed=mode<=7u?64u:32u;
            CHECK(!ok&&calls==2u&&rr.transactions==2u&&rr.completed==completed&&rr.failed_address==MEMS_2J_ROM_FIRST+32u);
            CHECK(rr.result==(mode==7u?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_TIMEOUT));
            CHECK(rr.negative_response_code==(mode==8u?0x31u:0u)&&rr.last_duration_ms==17);
            CHECK(s.rom_reply_uncertain==(mode>=9u));
            for(unsigned k=0;k<65u;++k){const uint32_t addr=MEMS_2J_ROM_FIRST+k;
                CHECK(image[k]==(partial&&k<completed?(uint8_t)(addr^(addr>>8)^(addr>>16)):0xCD));}
        }
        /* The caller buffer is sufficient for partial reads even when
         * full-image staging cannot be allocated. Preserve the existing
         * exact-block, cancellation, checksum-qualified evidence rules. */
        for(unsigned mode=0;mode<=12u;++mode){
            s.rom_reply_uncertain=false;calls=allocations=frees=0;
            rom_next=MEMS_2J_ROM_FIRST;rom_end=rom_next+65;
            rom_fail_at=mode?2u:0u;rom_fault_mode=mode;rom_cancel_at=0;
            fail_allocation=true;memset(image,0xCD,66);
            const bool ok=mems_manager_mems2j_read_rom_partial(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,
                MEMS_2J_ROM_FIRST,65,500,image,65,&rr);
            const unsigned completed=mode==0u?65u:mode==6u||mode==7u?64u:32u;
            const uint32_t expected=mode==0u?MEMS_MANAGER_2J_OK:
                mode==2u?MEMS_MANAGER_2J_NEGATIVE_RESPONSE:
                mode==3u||mode==4u?MEMS_MANAGER_2J_PROTOCOL_FAILURE:
                mode==5u||mode==7u?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_TIMEOUT;
            CHECK(ok==(mode==0u)&&rr.completed==completed&&rr.result==expected);
            CHECK(calls==(mode?2u:3u)&&rr.transactions==calls&&!allocations&&!frees);
            CHECK(rr.failed_address==(mode?MEMS_2J_ROM_FIRST+32u:UINT32_MAX));
            CHECK(s.rom_reply_uncertain==(mode==1u||mode==3u||mode==4u||mode==5u||mode>=9u));
            for(unsigned k=0;k<66u;++k){const uint32_t addr=MEMS_2J_ROM_FIRST+k;
                CHECK(image[k]==(k<completed?(uint8_t)(addr^(addr>>8)^(addr>>16)):0xCD));}
        }
        s.rom_reply_uncertain=false;calls=allocations=frees=0;
        rom_next=MEMS_2J_ROM_FIRST;rom_end=rom_next+65;
        rom_fail_at=rom_fault_mode=rom_cancel_at=0;memset(image,0xCD,66);
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,
            MEMS_2J_ROM_FIRST,65,500,image,65,&rr));
        CHECK(rr.result==MEMS_2J_ROM_RESOURCE_FAILURE&&!rr.completed&&!rr.transactions&&!calls&&allocations==1u&&!frees);
        for(unsigned k=0;k<66u;++k)CHECK(image[k]==0xCD);
        /* Also exercise a complete common ROM-sized destination. */
        calls=allocations=frees=0;rom_next=MEMS_2J_ROM_FIRST;rom_end=MEMS_2J_ROM_END;
        CHECK(mems_manager_mems2j_read_rom_partial(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,
            MEMS_2J_ROM_FIRST,sizeof(image),500,image,sizeof(image),&rr));
        CHECK(rr.completed==sizeof(image)&&calls==sizeof(image)/32u&&!allocations&&!frees);
        for(size_t k=0;k<sizeof(image);++k){const uint32_t addr=MEMS_2J_ROM_FIRST+(uint32_t)k;
            CHECK(image[k]==(uint8_t)(addr^(addr>>8)^(addr>>16)));}
        fail_allocation=false;
        calls=0;s.ready=false;
        CHECK(!mems_manager_mems2j_read_rom_range(&s,MEMS_2J_ROM_FIRST,MEMS_2J_ROM_END,MEMS_2J_ROM_FIRST,1,500,image,1,&rr)&&!calls&&rr.result==MEMS_MANAGER_2J_NOT_CONNECTED);
        rom_mode=false;
    }
    printf("MEMS2J_TRANSACTION %u/%u\n",checks-failures,checks);return failures?1:0;
}
