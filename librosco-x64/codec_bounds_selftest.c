/* Portable, offline tests of the production protocol catalogue. */
#include "protocol_catalogue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} }while(0)
static uint16_t reference_key(uint16_t seed)
{
    unsigned loops=1+((seed>>15)&1u)*8+((seed>>7)&1u)*4+((seed>>4)&1u)*2+(seed&1u);
    while(loops--){
        unsigned feedback=((seed>>9)^(seed>>8)^(seed>>2)^(seed>>1))&1u;
        unsigned low=!((seed>>13)&(seed>>3)&1u);
        seed=(uint16_t)((seed>>1)|((uint16_t)feedback<<15));
        seed=(uint16_t)((seed&0xfffeu)|low);
    }
    return seed;
}
int main(void)
{
    uint8_t p[MEMS_CODEC_MAX_PAYLOAD],f[MEMS_CODEC_MAX_PAYLOAD+5u],back[MEMS_CODEC_MAX_PAYLOAD],scratch[MEMS_CODEC_MAX_PAYLOAD+5u];size_t n,m;
    mems_codec_measurements v,before;
    for(unsigned seed=0;seed<65536u;++seed){
        CHECK(mems2j_seed_key((uint16_t)seed)==reference_key((uint16_t)seed));
        uint8_t raw[]={0x61,0x21,(uint8_t)(seed>>8),(uint8_t)seed};
        CHECK(mems2j_decode_measurement(0x21,raw,4,&v));
        CHECK(v.count==1&&v.metrics[0].value==(seed<32768u?(int)seed:(int)seed-65536));
    }
    for(unsigned len=1;len<=MEMS_CODEC_MAX_PAYLOAD;++len){
        for(unsigned pattern=0;pattern<256;++pattern){
            unsigned sum=len;uint8_t xor_sum=(uint8_t)(0xb8^0x13^0xf7^len);
            for(unsigned i=0;i<len;++i){p[i]=(uint8_t)(pattern+i*29u);sum+=p[i];xor_sum^=p[i];}
            CHECK(mems2j_frame_encode(p,len,f,sizeof(f),&n));
            CHECK(n==len+2&&f[0]==len&&f[n-1]==(uint8_t)sum&&!memcmp(f+1,p,len));
            CHECK(mems2j_frame_decode(f,n,back,len,&m)&&m==len&&!memcmp(p,back,len));
            CHECK(!mems2j_frame_decode(f,n-1,back,len,&m));
            f[n-1]^=1;CHECK(!mems2j_frame_decode(f,n,back,len,&m));
            memcpy(scratch,p,len);CHECK(mems2j_frame_encode(scratch,len,scratch,sizeof(scratch),&n));
            CHECK(mems2j_frame_decode(scratch,n,scratch,len,&m)&&m==len&&!memcmp(p,scratch,len));
            CHECK(mems3_frame_encode(p,len,f,sizeof(f),&n));
            CHECK(n==len+5&&f[0]==0xb8&&f[1]==0x13&&f[2]==0xf7&&f[3]==len&&f[n-1]==xor_sum&&!memcmp(f+4,p,len));
            CHECK(mems3_frame_decode(f,n,back,len,&m)&&m==len&&!memcmp(p,back,len));
            CHECK(!mems3_frame_decode(f,n-1,back,len,&m));
            f[n-1]^=1;CHECK(!mems3_frame_decode(f,n,back,len,&m));
            memcpy(scratch,p,len);CHECK(mems3_frame_encode(scratch,len,scratch,sizeof(scratch),&n));
            CHECK(mems3_frame_decode(scratch,n,scratch,len,&m)&&m==len&&!memcmp(p,scratch,len));
        }
    }
    for(unsigned id=0;id<256;++id){
        CHECK(mems2j_make_read_request((uint8_t)id,f,sizeof(f),&n)&&n==4&&f[1]==0x21&&f[2]==id);
        CHECK(mems3_make_read_request((uint8_t)id,f,sizeof(f),&n)&&n==7&&f[4]==0x21&&f[5]==id);
        CHECK(mems_rc5_make_request((uint8_t)id,f,sizeof(f))&&mems_rc5_validate_frame(f,3)&&f[1]==id);
        for(unsigned len=0;len<=MEMS_CODEC_MAX_PAYLOAD;++len){
            memset(p,0xa5,sizeof(p));p[0]=0x61;p[1]=(uint8_t)id;
            memset(&before,0x5a,sizeof(before));memcpy(&v,&before,sizeof(v));
            if(!mems2j_decode_measurement((uint8_t)id,p,len,&v))CHECK(!memcmp(&v,&before,sizeof(v)));
            else CHECK(v.id==id&&v.count>0&&v.count<=6);
            memcpy(&v,&before,sizeof(v));
            if(!mems3_decode_measurement((uint8_t)id,p,len,&v))CHECK(!memcmp(&v,&before,sizeof(v)));
            else CHECK(v.id==id&&v.count>0&&v.count<=6);
        }
    }
    {const uint8_t neg[]={0x7f,0x21,0x31,0x55};const uint8_t pending[]={0x7f,0x21,0x78,0x55};
     CHECK(mems2j_response_status(neg,4,0x21,0x61,0)==MEMS_RESPONSE_NEGATIVE);
     CHECK(mems3_response_status(pending,4,0x21,0x61,0)==MEMS_RESPONSE_PENDING);
     CHECK(mems2j_response_status(neg,2,0x21,0x61,0)==MEMS_RESPONSE_INVALID);
     CHECK(mems3_response_status(neg,4,0x22,0x61,0)==MEMS_RESPONSE_INVALID);}
    {uint16_t code;uint8_t state;bool flag;const uint8_t dtc[]={0x58,0,0x12,0x34,0x56,0x78,0x90};
     CHECK(mems3_fault_count(dtc,sizeof(dtc))==1);
     CHECK(mems3_fault_at(dtc,sizeof(dtc),0,&code,&state)&&code==0x1234&&state==0x56);
     CHECK(!mems3_fault_at(dtc,sizeof(dtc),1,&code,&state));
     const uint8_t bits[]={0x61,0x19,0x40};CHECK(mems2j_fault_bit(bits,3,2,0x40,&flag)&&flag);
     const uint8_t rc5[]={0xc4,0x33,0x25,0x0a,0xd9};CHECK(mems_rc5_fault_count(rc5,5)==1);
     CHECK(mems_rc5_fault_at(rc5,5,0,&code,&flag)&&code==0x250a&&flag);}
    CHECK(mems2j_make_clear_fault_request(f,sizeof(f),&n)&&n==19&&f[1]==0x31&&f[2]==0xcb);
    CHECK(mems2j_make_key_request(0x8247,f,sizeof(f),&n)&&n==6&&f[3]==0x82&&f[4]==0x47);
    {
        mems_2j_full_measurements full;
        uint8_t t[30]={0x61,0x00,0x0A,0xAC,0xFF,0xFF};
        CHECK(mems2j_decode_measurement_full(0,t,22,&full)&&full.count==10);
        CHECK(full.metrics[0].value>-0.000001&&full.metrics[0].value<0.000001);
        CHECK(full.metrics[1].raw==65535u&&full.metrics[1].value<-273.2);
        t[1]=0x0F;t[2]=1;
        CHECK(mems2j_decode_measurement_full(0x0F,t,3,&full)&&full.count==3&&full.metrics[0].value==0);
        t[2]=0;CHECK(mems2j_decode_measurement_full(0x0F,t,3,&full)&&full.metrics[0].value==1);
        t[1]=0x10;t[2]=0x2E;t[3]=0xE0;t[4]=0x32;t[5]=0xC8;
        CHECK(mems2j_decode_measurement_full(0x10,t,4,&full)&&full.count==1&&full.metrics[0].value==12.0);
        CHECK(mems2j_decode_measurement_full(0x10,t,6,&full)&&full.count==2&&full.metrics[1].value==13.0);
        memset(t+2,0,sizeof(t)-2);t[1]=0x0B;t[2]=0xFF;t[3]=0xFF;t[5]=250;
        CHECK(mems2j_decode_measurement_full(0x0B,t,15,&full)&&full.count==7&&full.metrics[0].raw==65535u);
        CHECK(!strcmp(full.metrics[1].key,"coil2_raw")&&full.metrics[2].value==0.5);
        CHECK(mems2j_decode_measurement_full(0x0B,t,21,&full)&&full.count==11);
        CHECK(mems2j_decode_measurement_full(0x0B,t,16,&full)&&full.count==3);
        memset(t+2,0,sizeof(t)-2);t[1]=0x0C;t[4]=0xFF;t[5]=0xFF;t[6]=0xFC;t[7]=0x18;
        CHECK(mems2j_decode_measurement_full(0x0C,t,30,&full)&&full.count==14&&full.metrics[1].value==-1.0);
        CHECK(full.metrics[2].raw==UINT32_C(0xFFFFFC18)&&full.metrics[13].offset==28);
        CHECK(mems2j_decode_measurement_full(0x0C,t,22,&full)&&full.count==10&&full.metrics[9].offset==20);
        CHECK(mems2j_decode_measurement_full(0x0C,t,21,&full)&&full.count==9);
        t[1]=0x15;t[2]=7;t[3]=255;
        CHECK(mems2j_decode_measurement_full(0x15,t,3,&full)&&full.count==3);
        CHECK(mems2j_decode_measurement_full(0x15,t,4,&full)&&full.count==12&&full.metrics[0].raw==2047);
        for(unsigned i=1;i<12u;++i)CHECK(full.metrics[i].value==1);
        t[1]=0x11;t[2]=4;
        CHECK(mems2j_decode_measurement_full(0x11,t,3,&full)&&full.count==3&&full.metrics[2].value==1);
        t[1]=0x3A;
        CHECK(mems2j_decode_measurement_full(0x3A,t,10,&full)&&full.count==4);
        CHECK(mems2j_decode_measurement_full(0x3A,t,11,&full)&&full.count==3);
    }
    printf("CODEC_BOUNDS_PASS: %lu checks\n",checks);return 0;
}
