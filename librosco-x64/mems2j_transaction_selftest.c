#include "mems2j_session.h"
#include <stdio.h>
#include <string.h>
struct mems_manager_mems2j_session {
    bool ready,in_callback;
    mems_manager_mems2j_result last_result;
    uint8_t last_negative;
    uint32_t last_duration;
};
static unsigned checks,failures,calls;
static mems_manager_mems2j_result injected;
static size_t reply_size;
static bool corrupt_prefix;
static uint8_t want[5],want_prefix[MEMS_CODEC_MAX_PAYLOAD];
static size_t want_n,want_p;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
bool mems_manager_mems2j_is_open(const mems_manager_mems2j_session* s){return s&&s->ready;}
static void set_result(mems_manager_mems2j_session* s,mems_manager_mems2j_result result,uint8_t negative,uint32_t duration){if(s){s->last_result=result;s->last_negative=negative;s->last_duration=duration;}}
static bool exchange(mems_manager_mems2j_session* s,const uint8_t* cmd,size_t n,const uint8_t* p,size_t pn,uint32_t timeout,uint8_t* out,size_t cap,size_t* written){
    ++calls;CHECK(s&&cmd&&p&&out&&written&&timeout>=50u&&timeout<=3000u&&cap==MEMS_CODEC_MAX_PAYLOAD);
    CHECK(n==want_n&&pn==want_p&&!memcmp(cmd,want,n)&&!memcmp(p,want_prefix,pn));
    set_result(s,injected,injected==MEMS_MANAGER_2J_NEGATIVE_RESPONSE?0x31:0,17);
    if(injected!=MEMS_MANAGER_2J_OK)return false;
    CHECK(reply_size>=pn&&reply_size<=cap);memset(out,0xA5,reply_size);memcpy(out,p,pn);if(corrupt_prefix)out[0]^=1u;*written=reply_size;return true;
}
#include "mems2j_transaction.inc"
static void prepare(const uint8_t* req,size_t n,const uint8_t* p,size_t pn){calls=0;corrupt_prefix=false;injected=MEMS_MANAGER_2J_OK;want_n=n;want_p=pn;memcpy(want,req,n);memcpy(want_prefix,p,pn);reply_size=pn+1;}
int main(void){
    mems_manager_mems2j_session s={true,false,MEMS_MANAGER_2J_OK,0,0};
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
        CHECK(mems_manager_mems2j_transaction(&s,req,5,p,1,500,out,sizeof(out),&n,&r)==valid);CHECK(calls==(unsigned)valid);
    }
    req[0]=0x21;req[1]=0x19;p[0]=0x61;p[1]=0x19;
    for(unsigned status=0;status<=9;++status)for(unsigned cap=1;cap<=8;++cap){
        prepare(req,2,p,2);injected=(mems_manager_mems2j_result)status;reply_size=5;n=999;memset(out,0xCD,sizeof(out));
        bool success=status==0&&cap>=5;
        CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,500,out,cap,&n,&r)==success);
        CHECK(calls==(cap>=2));CHECK(r.result==(cap<2||(status==0&&cap<5)?MEMS_MANAGER_2J_INVALID_ARGUMENT:status));
        CHECK(r.negative_response_code==(cap>=2&&status==MEMS_MANAGER_2J_NEGATIVE_RESPONSE?0x31:0));CHECK(r.duration_ms==(cap>=2?17u:0u));
        CHECK(n==(success?5:999)&&out[0]==(success?0x61:0xCD));
    }
    for(unsigned timeout=0;timeout<=3001;++timeout){prepare(req,2,p,2);n=999;bool valid=timeout>=50&&timeout<=3000;CHECK(mems_manager_mems2j_transaction(&s,req,2,p,2,timeout,out,sizeof(out),&n,&r)==valid);CHECK(calls==(unsigned)valid);}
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
    printf("MEMS2J_TRANSACTION %u/%u\n",checks-failures,checks);return failures?1:0;
}
