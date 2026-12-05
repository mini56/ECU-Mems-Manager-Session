/* Portable, offline tests of the production protocol catalogue. */
#include "protocol_catalogue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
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
        CHECK(mems2j_decode_measurement_full(0x0F,t,3,&full)&&full.count==7&&full.metrics[0].value==0);
        t[2]=0;CHECK(mems2j_decode_measurement_full(0x0F,t,3,&full)&&full.metrics[0].value==1);
        /* Independent byte fields: every bit combination, missing byte,
         * and longer reply; retain original wire values. */
        {
            static const uint8_t ids[]={0x0D,0x0F,0x13,0x14};
            static const uint8_t counts[]={2,7,2,7};
            static const uint8_t masks[][7]={{0,0},{1,2,8,4,16,32,64},
                {1,2},{0,1,8,16,32,64,128}};
            static const char* const names[][7]={{"speed_raw","vehicle_speed_kmh"},
                {"throttle_closed","ignition_on","ac_requested","fan_request_input",
                 "drive_neutral_input","security_input_high","kick_down_request"},
                {"closed_loop","lambda_feedback_bit1"},
                {"engine_status_raw","idle_control_closed_loop","engine_cranking",
                 "engine_started","engine_stopped","fuel_overrun_cutoff","fuel_high_speed_cutoff"}};
            for(unsigned k=0;k<4u;++k){
                t[1]=ids[k];CHECK(mems2j_decode_measurement_full(t[1],t,2,&full)&&full.count==0);
                for(unsigned octet=0;octet<256u;++octet){
                    t[2]=(uint8_t)octet;t[3]=0xA5;
                    for(size_t len=3;len<=4;++len){
                        CHECK(mems2j_decode_measurement_full(t[1],t,len,&full)&&full.count==counts[k]);
                        CHECK(full.length==len&&!memcmp(full.raw,t,len));
                        if(k==0u){
                            CHECK(mems2j_decode_measurement(0x0D,t,len,&v)&&v.count==2u);
                            CHECK(v.metrics[0].field==MEMS_FIELD_SPEED_RAW&&v.metrics[0].value==octet);
                            CHECK(v.metrics[1].field==MEMS_FIELD_VEHICLE_SPEED_KMH&&v.metrics[1].value==octet);
                        }
                        if(k==2u){
                            CHECK(mems2j_decode_measurement(0x13,t,len,&v)&&v.count==2u);
                            CHECK(v.metrics[0].field==MEMS_FIELD_CLOSED_LOOP&&v.metrics[0].value==(double)((t[2]&1u)!=0u));
                            CHECK(v.metrics[1].field==MEMS_FIELD_LAMBDA_FEEDBACK_BIT1&&v.metrics[1].value==(double)((t[2]&2u)!=0u));
                        }
                        for(unsigned j=0;j<counts[k];++j){
                            const mems_2j_full_metric* m=&full.metrics[j];
                            const unsigned mask=masks[k][j];
                            const double want=mask?(double)((octet&mask)!=0u):(double)octet;
                            CHECK(!strcmp(m->key,names[k][j])&&m->offset==2&&m->width==1&&m->mask==mask&&m->raw==octet);
                            CHECK(m->value==((k==1u&&j==0u)?1.0-want:want));
                            CHECK(!strcmp(m->unit,(k==0u&&j==1u)?"km/h":mask?"bool":"raw"));
                        }
                    }
                }
            }
        }
        /* VVC signed conversion on the established layout only. */
        {
            uint8_t vvc[255]={0x61,0x25,0x00,0x64,0xFF,0x9C,0x00,0x00,0x01,0x2C};
            static const char* const keys[]={"vvc_requested_period_deg","vvc_measured_period_deg",
                "vvc_start_angle_deg","vvc_end_angle_deg"};
            static const uint16_t raws[]={100,65436,0,300};
            static const double values[]={10.0,-10.0,0.0,30.0};
            for(size_t len=2;len<=sizeof(vvc);++len){
                CHECK(mems2j_decode_measurement_full(0x25,vvc,len,&full));
                CHECK(full.count==(len==10u?5u:len>=4u?1u:0u));
                CHECK(mems2j_decode_measurement(0x25,vvc,len,&v)==(len>=4u));
                if(len>=4u){
                    CHECK(v.count==full.count&&v.metrics[0].field==MEMS_FIELD_CAM_RAW);
                    for(unsigned j=1;j<v.count;++j){
                        CHECK(v.metrics[j].field==MEMS_FIELD_VVC_REQUESTED_PERIOD_DEG+j-1u);
                        CHECK(v.metrics[j].value==full.metrics[j].value);
                    }
                }
                CHECK(full.length==len&&!memcmp(full.raw,vvc,len));
                if(len>=4u)CHECK(!strcmp(full.metrics[0].key,"cam_raw")&&full.metrics[0].raw==100u);
                if(len==10u)for(unsigned j=0;j<4u;++j){
                    const mems_2j_full_metric* m=&full.metrics[j+1u];
                    CHECK(!strcmp(m->key,keys[j])&&!strcmp(m->unit,"deg"));
                    CHECK(m->offset==2u+2u*j&&m->width==2u&&!m->mask&&m->raw==raws[j]);
                    CHECK(m->value>values[j]-0.000001&&m->value<values[j]+0.000001);
                }
            }
        }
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
    /* Independently qualified layouts: all lengths and complete fields. */
    {
        static const uint8_t ids[]={0x0B,0x0B,0x0C,0x0C,0x25,0x3A};
        static const uint8_t shapes[]={15,21,22,30,10,10};
        static const unsigned complete_counts[]={7,11,10,14,5,4};
        uint8_t packet[255];mems_2j_full_measurements baseline,decoded,ordinary,unknown,old;
        memset(packet,0xA5,sizeof(packet));packet[0]=0x61;
        for(unsigned k=0;k<6u;++k){
            packet[1]=ids[k];memset(packet+2,0,sizeof(packet)-2);
            if(ids[k]==0x0Bu){packet[2]=0xFF;packet[3]=0xFF;packet[5]=250;packet[7]=31;}
            else if(ids[k]==0x0Cu){packet[2]=0xFF;packet[3]=0xF6;packet[4]=0xFF;packet[5]=0xFF;packet[6]=0xFC;packet[7]=0x18;packet[shapes[k]-2u]=0x03;packet[shapes[k]-1u]=0xE8;}
            else {packet[2]=0xFF;packet[3]=0xF6;packet[8]=0xFF;packet[9]=0x9C;}
            memset(packet+shapes[k],0xA5,sizeof(packet)-shapes[k]);
            CHECK(mems2j_decode_measurement_full_layout(ids[k],packet,shapes[k],0,&baseline));
            CHECK(baseline.count==complete_counts[k]);
            for(size_t n=2;n<=sizeof(packet);++n){
                CHECK(mems2j_decode_measurement_full_context(ids[k],packet,n,0,shapes[k],&decoded));
                CHECK(decoded.id==ids[k]&&decoded.length==n&&!memcmp(decoded.raw,packet,n));
                unsigned projected_count=0;
                for(unsigned j=0;j<baseline.count;++j){
                    const mems_2j_full_metric* m=&baseline.metrics[j];
                    if((size_t)m->offset+m->width>n)continue;
                    const mems_2j_full_metric* a=&decoded.metrics[projected_count++];
                    CHECK(!strcmp(a->key,m->key)&&!strcmp(a->unit,m->unit)&&
                        a->offset==m->offset&&a->width==m->width&&a->mask==m->mask&&a->raw==m->raw&&a->value==m->value);
                }
                CHECK(decoded.count==projected_count);
                CHECK(mems2j_decode_measurement_full_layout(ids[k],packet,n,0,&ordinary));
                for(unsigned variant=0;variant<2u;++variant){
                    CHECK(mems2j_decode_measurement_full_context(ids[k],packet,n,0,variant?UINT32_MAX:0,&unknown));
                    CHECK(unknown.id==ordinary.id&&unknown.length==ordinary.length&&unknown.count==ordinary.count&&!memcmp(unknown.raw,ordinary.raw,n));
                    for(unsigned j=0;j<ordinary.count;++j){
                        const mems_2j_full_metric* a=&unknown.metrics[j],*b=&ordinary.metrics[j];
                        CHECK(!strcmp(a->key,b->key)&&!strcmp(a->unit,b->unit)&&a->offset==b->offset&&
                            a->width==b->width&&a->mask==b->mask&&a->raw==b->raw&&a->value==b->value);
                    }
                }
            }
        }
        packet[1]=0x0A;
        CHECK(mems2j_decode_measurement_full_layout(0x0A,packet,16,1,&baseline));
        CHECK(mems2j_decode_measurement_full_context(0x0A,packet,16,1,30,&decoded));
        CHECK(decoded.count==baseline.count&&!memcmp(decoded.raw,baseline.raw,16));
        for(unsigned j=0;j<baseline.count;++j)CHECK(!strcmp(decoded.metrics[j].key,baseline.metrics[j].key)&&decoded.metrics[j].value==baseline.metrics[j].value);
        memset(&old,0xA5,sizeof(old));memcpy(&decoded,&old,sizeof(old));
        CHECK(!mems2j_decode_measurement_full_context(0x0B,packet,21,0,21,&decoded)&&!memcmp(&decoded,&old,sizeof(old)));
        CHECK(!mems2j_decode_measurement_full_context(0x0A,packet,1,0,10,&decoded)&&!memcmp(&decoded,&old,sizeof(old)));
        CHECK(!mems2j_decode_measurement_full_context(0x0A,packet,16,0,10,NULL));
    }
    /* All lambda descriptors retain the entire common projection.
     * Unknown descriptor values are neutral, not a rejection gate. */
    {
        static const uint32_t layouts[]={0,1,2,3,UINT32_MAX};
        mems_2j_full_measurements common,qualified;
        uint8_t packet[255]={0x61,0x0A,0,0,0,0,0,0,0xFF,0x38,0xFC,0x18,0,0,0,0};
        for(size_t len=2;len<=sizeof(packet);++len){
            CHECK(mems2j_decode_measurement_full(0x0A,packet,len,&common));
            for(unsigned k=0;k<sizeof(layouts)/sizeof(layouts[0]);++k){
                CHECK(mems2j_decode_measurement_full_layout(0x0A,packet,len,layouts[k],&qualified));
                CHECK(qualified.id==common.id&&qualified.length==len&&!memcmp(qualified.raw,packet,len));
                for(unsigned j=0;j<common.count;++j)
                    CHECK(!memcmp(&qualified.metrics[j],&common.metrics[j],sizeof(common.metrics[j])));
                unsigned extra=0;
                if((k==1u||k==2u)&&len>=10u){
                    const mems_2j_full_metric* m=&qualified.metrics[common.count+extra++];
                    CHECK(!strcmp(m->key,k==1u?"lambda_bank2_feedback_percent":"lambda_bank1_average_percent"));
                    CHECK(!strcmp(m->unit,"%")&&m->offset==8u&&m->width==2u&&m->raw==0xFF38u&&m->value==-2.0);
                }
                if(k==1u&&len>=12u){
                    const mems_2j_full_metric* m=&qualified.metrics[common.count+extra++];
                    CHECK(!strcmp(m->key,"lambda_bank2_voltage_v")&&!strcmp(m->unit,"V"));
                    CHECK(m->offset==10u&&m->width==2u&&m->raw==0xFC18u&&m->value==-1.0);
                }
                CHECK(qualified.count==common.count+extra);
            }
        }
        packet[1]=0x13;
        for(unsigned byte=0;byte<256u;++byte){
            packet[2]=(uint8_t)byte;
            for(size_t len=2;len<=4u;++len){
                CHECK(mems2j_decode_measurement_full(0x13,packet,len,&common));
                for(unsigned k=0;k<sizeof(layouts)/sizeof(layouts[0]);++k){
                    CHECK(mems2j_decode_measurement_full_layout(0x13,packet,len,layouts[k],&qualified));
                    CHECK(qualified.count==common.count+(k==1u&&len>=3u));
                    CHECK(!memcmp(qualified.raw,packet,len));
                    for(unsigned j=0;j<common.count;++j)
                        CHECK(!memcmp(&qualified.metrics[j],&common.metrics[j],sizeof(common.metrics[j])));
                    if(k==1u&&len>=3u){
                        const mems_2j_full_metric* m=&qualified.metrics[2];
                        CHECK(!strcmp(m->key,"lambda_bank2_closed_loop")&&!strcmp(m->unit,"bool"));
                        CHECK(m->offset==2u&&m->width==1u&&m->mask==2u&&m->raw==byte&&m->value==(double)((byte&2u)!=0u));
                    }
                }
            }
        }
        /* Exhaustive signed values of the formerly unavailable word. */
        packet[1]=0x0A;
        for(unsigned raw=0;raw<65536u;++raw){
            packet[10]=(uint8_t)(raw>>8);packet[11]=(uint8_t)raw;
            CHECK(mems2j_decode_measurement_full_layout(0x0A,packet,12,1,&qualified));
            const mems_2j_full_metric* m=&qualified.metrics[qualified.count-1u];
            CHECK(!strcmp(m->key,"lambda_bank2_voltage_v")&&m->raw==raw&&
                m->value==(raw<32768u?(int)raw:(int)raw-65536)*0.001);
        }
    }
    /* Independent identification packets, including unknown references
     * and conflicts. The decoder must never turn them into access gates. */
    {
        uint8_t a[255],b[255],c[255];
        mems_2j_identity_evidence identity,old;
        memset(a,0xA5,sizeof(a));memset(b,0xB5,sizeof(b));memset(c,0xC5,sizeof(c));
        a[0]=b[0]=c[0]=0x61;a[1]=0x0E;b[1]=0x32;c[1]=0x33;
        const char* reference="newrom42";
        for(unsigned k=0;k<8u;++k)a[2u+2u*k]=a[3u+2u*k]=(uint8_t)reference[k];
        memcpy(b+2,"NEWROM42",8);memcpy(b+10,"newcal99",8);memcpy(c+10,"NEWROM42",8);
        /* Every truncation and extension, independent of other sides. */
        for(size_t n=0;n<=255u;++n)for(unsigned source=0;source<3u;++source){
            memset(&old,0x5A,sizeof(old));memcpy(&identity,&old,sizeof(old));
            CHECK(mems2j_decode_identity_evidence(a,source==0u?n:0u,b,source==1u?n:0u,
                c,source==2u?n:0u,&identity)==(n>=2u));
            if(n<2u){CHECK(!memcmp(&identity,&old,sizeof(identity)));continue;}
            const bool named=n>=(source==1u?10u:18u);
            const uint8_t* packet=source==0u?a:source==1u?b:c;
            CHECK(identity.packet_mask==(1u<<source)&&identity.length[source]==n);
            CHECK(!memcmp(identity.raw[source],packet,n));
            CHECK(identity.candidate_count==named&&identity.candidate_mask==(named?(1u<<source):0u));
            CHECK(!identity.conflict&&!strcmp(identity.display_name,named?"NEWROM42":""));
            CHECK(!strcmp(identity.consistent_name,named?"NEWROM42":""));
            CHECK(identity.calibration_present==(source==1u&&n>=18u));
            CHECK(!strcmp(identity.calibration_name,source==1u&&n>=18u?"NEWCAL99":""));
        }
        /* Exhaust all available/contradictory candidate combinations. */
        const char* const refs[]={"NEWROM42","OTHER123","THIRD999","        "};
        for(unsigned x=0;x<4u;++x)for(unsigned y=0;y<4u;++y)for(unsigned z=0;z<4u;++z){
            unsigned indexes[]={x,y,z};unsigned counts[3]={0},total=0,distinct=0;
            for(unsigned k=0;k<8u;++k)a[2u+2u*k]=a[3u+2u*k]=(uint8_t)refs[x][k];
            memcpy(b+2,refs[y],8);memcpy(c+10,refs[z],8);
            for(unsigned k=0;k<3u;++k)if(indexes[k]<3u){++counts[indexes[k]];++total;}
            const char* display="";const char* consistent="";
            for(unsigned k=0;k<3u;++k)if(counts[k]){
                ++distinct;
                if(counts[k]>=2u||total==1u)display=refs[k];
                if(counts[k]==total)consistent=refs[k];
            }
            CHECK(mems2j_decode_identity_evidence(a,18,b,18,c,18,&identity));
            CHECK(identity.packet_mask==7u&&identity.candidate_count==total&&identity.conflict==(distinct>1u));
            CHECK(!strcmp(identity.display_name,display)&&!strcmp(identity.consistent_name,consistent));
            CHECK(!memcmp(identity.raw[0],a,18)&&!memcmp(identity.raw[1],b,18)&&!memcmp(identity.raw[2],c,18));
        }
        memcpy(b+2," ab123  ",8);memcpy(b+10," cAl42  ",8);
        CHECK(mems2j_decode_identity_evidence(NULL,0,b,18,NULL,0,&identity));
        CHECK(!strcmp(identity.consistent_name,"AB123")&&!strcmp(identity.calibration_name,"CAL42"));
        /* Non-ASCII or unpaired bytes are still present raw evidence. */
        for(unsigned ch=0;ch<256u;++ch){
            memset(b+2,'X',8);b[2]=(uint8_t)ch;
            CHECK(mems2j_decode_identity_evidence(NULL,0,b,10,NULL,0,&identity));
            CHECK(identity.candidate_count==(ch>=0x20u&&ch<=0x7Eu)&&identity.raw[1][2]==ch);
        }
        for(unsigned k=0;k<8u;++k){
            for(unsigned j=0;j<8u;++j)a[2u+2u*j]=a[3u+2u*j]='R';
            a[3u+2u*k]='S';
            CHECK(mems2j_decode_identity_evidence(a,18,NULL,0,NULL,0,&identity));
            CHECK(identity.packet_mask==1u&&!identity.candidate_count&&!memcmp(identity.raw[0],a,18));
        }
        a[0]=0x7F;b[1]=0x33;c[1]=0x32;
        memset(&old,0x5A,sizeof(old));memcpy(&identity,&old,sizeof(old));
        CHECK(!mems2j_decode_identity_evidence(a,18,b,18,c,18,&identity)&&!memcmp(&identity,&old,sizeof(old)));
        c[1]=0x33;memcpy(c+10,"UNKNOWN1",8);
        CHECK(mems2j_decode_identity_evidence(a,18,b,256,c,18,&identity));
        CHECK(identity.packet_mask==4u&&!strcmp(identity.consistent_name,"UNKNOWN1"));
        CHECK(!mems2j_decode_identity_evidence(a,18,b,18,c,18,NULL));
    }
    /* Independently qualified RAM context and documentary fault bits.
     * Check every received length, signed/unsigned widths, bad field
     * metadata, arbitrary new addresses and all nine known maps. */
    {
        uint8_t packet[255];memset(packet,0xFF,sizeof(packet));packet[0]=0x63;
        mems_2j_ram_field fields[20]={0};
        mems_2j_ram_value values[20],prior[20];
        mems_2j_ram_evidence e,old;
        fields[0]=(mems_2j_ram_field){1.0,0x1234,1,1,0,0,"new_flag"};
        fields[1]=(mems_2j_ram_field){0.5,0x1235,2,0,0,0,"signed_word"};
        fields[2]=(mems_2j_ram_field){1.0,0x1237,4,0,1,0,"unsigned_long"};
        fields[3]=(mems_2j_ram_field){0.001,0x1237,4,0,0,0,"signed_long"};
        fields[4]=(mems_2j_ram_field){1.0,0x1234,3,0,0,0,"bad_width"};
        fields[5]=(mems_2j_ram_field){1.0,0x1234,2,1,0,0,"bad_mask"};
        fields[6]=(mems_2j_ram_field){INFINITY,0x1234,1,0,0,0,"bad_factor"};
        fields[7]=(mems_2j_ram_field){1.0,0x1233,1,0,0,0,"before"};
        fields[8]=(mems_2j_ram_field){1.0,0x1332,1,0,0,0,"after"};
        for(unsigned i=9;i<20u;++i)fields[i]=fields[0];
        memset(prior,0xA5,sizeof(prior));
        for(size_t n=1;n<=255u;++n)for(unsigned attributed=0;attributed<2u;++attributed){
            memcpy(values,prior,sizeof(values));
            CHECK(mems2j_decode_ram_fields(packet,n,attributed!=0,0x1234,254,fields,20,values,19,&e));
            CHECK(e.length==n&&!memcmp(e.raw,packet,n)&&e.length_matches==(attributed&&n==255u));
            CHECK(!memcmp(&values[19],&prior[19],sizeof(values[19])));
            if(e.length_matches){
                CHECK(values[0].flags==3u&&values[0].raw==255u&&values[0].value==1.0);
                CHECK(values[1].flags==3u&&values[1].raw==65535u&&values[1].value==-0.5);
                CHECK(values[2].flags==3u&&values[2].raw==UINT32_MAX&&values[2].value==4294967295.0);
                CHECK(values[3].flags==3u&&values[3].raw==UINT32_MAX&&values[3].value==-0.001);
                CHECK(values[5].flags==5u&&values[5].raw==65535u);
                CHECK(values[6].flags==5u&&values[6].raw==255u);
                CHECK(values[18].flags==3u&&values[18].value==1.0);
            }else CHECK(!values[0].flags&&!values[1].flags&&!values[2].flags&&!values[3].flags);
            CHECK(values[4].flags==4u&&!values[7].flags&&!values[8].flags);
        }
        CHECK(mems2j_decode_ram_fields(packet,2,true,0xFFFFFFu,1,NULL,0,NULL,0,&e)&&e.length_matches);
        CHECK(mems2j_decode_ram_fields(packet,3,true,0xFFFFFFu,2,NULL,0,NULL,0,&e)&&!e.length_matches);
        CHECK(mems2j_decode_ram_fields(packet,1,true,0,0,NULL,0,NULL,0,&e)&&!e.length_matches);
        memcpy(values,prior,sizeof(values));
        CHECK(mems2j_decode_ram_fields(packet,2,true,0x1234,1,fields,0,values,20,&e)&&e.length_matches);
        CHECK(!memcmp(values,prior,sizeof(values)));
        memset(&old,0xA5,sizeof(old));memcpy(&e,&old,sizeof(e));memcpy(values,prior,sizeof(values));
        packet[0]=0x7F;
        CHECK(!mems2j_decode_ram_fields(packet,3,true,0,2,fields,20,values,20,&e));
        CHECK(!memcmp(&e,&old,sizeof(e))&&!memcmp(values,prior,sizeof(values)));
        packet[0]=0x63;
        static const char* const refs[]={"ADJMP002","ADJMP003","KMJ7P003","KMJ7V001","KSJBI009","KSJBP005","KSJBP007","KSJ3P008","KSJ3P010"};
        static const unsigned previous[]={22,22,26,26,21,21,21,20,20};
        static const unsigned expected[]={34,34,38,38,33,33,33,32,32};
        static const uint16_t lambda[]={0x4E4u,0x4EEu,0x5ADu,0x5B3u,0x548u,0x4F4u,0x4F4u,0x507u,0x505u};
        static const uint16_t map_range[]={0x56Eu,0x578u,0x642u,0x64Au,0x5D2u,0x57Eu,0x57Eu,0x592u,0x590u};
        static const uint8_t range_mask[]={0x1u,0x1u,0x80u,0x80u,0x1u,0x1u,0x1u,0x1u,0x1u};
        static const char* const added_keys[]={
            "fuel_cranking_inhibited",
            "ignition_coil_stop_request",
            "idle_test_conditions_met",
            "idle_test_pass_signal",
            "idle_test_speed_difference_in_range",
            "diagnostic_fuel_disable",
            "diagnostic_ignition_disable",
            "ecu_immobilised",
            "iac_moving",
            "iac_force_requested",
            "iac_lock_requested",
            "purge_output_requested",
        };
        static const uint16_t added_addresses[9][12]={
            {0x579u,0x576u,0x570u,0x57Bu,0x57Fu,0x570u,0x572u,0x571u,0x21Eu,0x222u,0x226u,0xC0u},
            {0x583u,0x580u,0x57Au,0x585u,0x589u,0x57Au,0x57Cu,0x57Bu,0x21Eu,0x222u,0x226u,0xC0u},
            {0x64Eu,0x64Bu,0x644u,0x650u,0x654u,0x645u,0x647u,0x646u,0x29Bu,0x2A0u,0x2A5u,0xDCu},
            {0x656u,0x653u,0x64Cu,0x659u,0x65Du,0x64Du,0x64Fu,0x64Eu,0x29Eu,0x2A3u,0x2A8u,0xDCu},
            {0x5DDu,0x5DAu,0x5D4u,0x5E0u,0x5E4u,0x5D4u,0x5D6u,0x5D6u,0x27Bu,0x27Fu,0x283u,0x112u},
            {0x589u,0x586u,0x580u,0x58Cu,0x590u,0x580u,0x582u,0x582u,0x229u,0x22Du,0x231u,0xC0u},
            {0x589u,0x586u,0x580u,0x58Cu,0x590u,0x580u,0x582u,0x582u,0x229u,0x22Du,0x231u,0xC0u},
            {0x59Du,0x59Au,0x594u,0x5A0u,0x5A4u,0x594u,0x596u,0x596u,0x232u,0x236u,0x23Au,0xC0u},
            {0x59Bu,0x598u,0x592u,0x59Eu,0x5A2u,0x592u,0x594u,0x594u,0x232u,0x236u,0x23Au,0xC0u},
        };
        static const uint8_t added_masks[9][12]={
            {0x1u,0x20u,0x1u,0x80u,0x80u,0x20u,0x1u,0x80u,0x8u,0x4u,0x4u,0x2u},
            {0x1u,0x20u,0x1u,0x80u,0x80u,0x20u,0x1u,0x80u,0x8u,0x4u,0x4u,0x2u},
            {0x1u,0x20u,0x80u,0x80u,0x80u,0x10u,0x1u,0x40u,0x20u,0x8u,0x4u,0x2u},
            {0x2u,0x20u,0x80u,0x1u,0x1u,0x10u,0x1u,0x40u,0x20u,0x8u,0x4u,0x2u},
            {0x4u,0x80u,0x2u,0x2u,0x2u,0x40u,0x2u,0x1u,0x8u,0x20u,0x40u,0x2u},
            {0x4u,0x80u,0x2u,0x2u,0x2u,0x40u,0x2u,0x1u,0x8u,0x20u,0x40u,0x2u},
            {0x4u,0x80u,0x2u,0x2u,0x2u,0x40u,0x2u,0x1u,0x8u,0x20u,0x40u,0x2u},
            {0x4u,0x80u,0x2u,0x2u,0x2u,0x40u,0x2u,0x1u,0x8u,0x20u,0x40u,0x2u},
            {0x4u,0x80u,0x2u,0x2u,0x2u,0x40u,0x2u,0x1u,0x8u,0x20u,0x40u,0x2u},
        };
        for(unsigned i=0;i<9u;++i){
            mems_2j_ram_field map[40];memset(map,0xA5,sizeof(map));
            CHECK(mems2j_documented_ram_diagnostics(refs[i],8,NULL,0)==expected[i]);
            CHECK(mems2j_documented_ram_diagnostics(refs[i],8,map,40)==expected[i]);
            CHECK(!strcmp(map[0].key,"lambda_fault1_present")&&map[0].address==lambda[i]&&map[0].mask==1u);
            for(unsigned j=0;j<12u;++j){
                const mems_2j_ram_field* f=&map[previous[i]+j];
                CHECK(!strcmp(f->key,added_keys[j])&&f->address==added_addresses[i][j]&&f->mask==added_masks[i][j]);
            }
            unsigned ranges=0;
            for(unsigned j=0;j<expected[i];++j){
                for(unsigned k=0;k<j;++k)CHECK(strcmp(map[j].key,map[k].key)!=0);
                CHECK(map[j].width==1u&&map[j].mask&&map[j].factor==1.0&&map[j].key[0]);
                if(!strcmp(map[j].key,"map_range_backup_logged")){
                    ++ranges;CHECK(map[j].address==map_range[i]&&map[j].mask==range_mask[i]);
                }
                /* Every byte value for every diagnostic descriptor. */
                for(unsigned byte=0;byte<256u;++byte){
                    packet[1]=(uint8_t)byte;
                    CHECK(mems2j_decode_ram_fields(packet,2,true,map[j].address,1,map+j,1,values,1,&e));
                    CHECK(values[0].flags==3u&&values[0].raw==byte&&values[0].value==(double)((byte&map[j].mask)!=0u));
                }
            }
            CHECK(ranges==1u);
            mems_2j_ram_field single[2];memset(single,0xA5,sizeof(single));
            CHECK(mems2j_documented_ram_diagnostics(refs[i],8,single,1)==expected[i]);
            CHECK(!memcmp(&single[0],&map[0],sizeof(single[0])));
            const uint8_t* untouched=(const uint8_t*)&single[1];
            for(size_t j=0;j<sizeof(single[1]);++j)CHECK(untouched[j]==0xA5);
        }
        CHECK(mems2j_documented_ram_diagnostics("adjmp002",8,NULL,0)==expected[0]);
        CHECK(!mems2j_documented_ram_diagnostics("UNKNOWN1",8,NULL,0));
        CHECK(!mems2j_documented_ram_diagnostics(NULL,8,NULL,0));
        /* Generic descriptor works regardless of documentary lookup. */
        packet[1]=0;CHECK(mems2j_decode_ram_fields(packet,2,true,0x1234,1,fields,1,values,1,&e)&&
            values[0].flags==3u&&values[0].value==0.0);
    }
    /* Numeric catalogue: every documented field, no change to bit catalogue. */
    {
        static const char* const refs[]={"ADJMP002","ADJMP003","KMJ7P003","KMJ7V001","KSJBI009","KSJBP005","KSJBP007","KSJ3P008","KSJ3P010"};
        static const unsigned counts[]={45,45,48,48,45,45,45,45,45};
        static const uint16_t actuator_addresses[9][5]={
            {0x148u,0x1F0u,0x50Cu,0x230u,0x234u},
            {0x148u,0x1F0u,0x516u,0x230u,0x234u},
            {0x17Au,0x267u,0x5D6u,0x2B0u,0x2B4u},
            {0x17Au,0x269u,0x5E2u,0x2ACu,0x2B0u},
            {0x19Cu,0x24Bu,0x570u,0x290u,0x294u},
            {0x14Au,0x1F9u,0x51Cu,0x23Cu,0x240u},
            {0x14Au,0x1F9u,0x51Cu,0x23Cu,0x240u},
            {0x14Au,0x1FFu,0x530u,0x240u,0x244u},
            {0x14Au,0x1FFu,0x52Eu,0x248u,0x24Cu},
        };
        static const char* const actuator_keys[]={"actuator_timer_remaining_raw_signed","actuator_timer_command_raw","actuator_timer_state_raw","actuator_force_mask_raw","actuator_force_value_raw"};
        static const uint8_t actuator_widths[]={2,1,1,4,4};
        static const uint16_t c1_addresses[]={0x37Cu,0x386u,0x424u,0x41Cu,0x3DAu,0x386u,0x386u,0x398u,0x394u};
        static const uint8_t c1_raw_only[]={0,0,0,1,0,0,0,1,1};
        static const uint16_t addresses[9][42]={
            {0x280u,0x28Cu,0x284u,0x244u,0x248u,0x24Cu,0x250u,0x254u,0x258u,0x25Cu,0x342u,0x346u,0x34Au,0x535u,0x536u,0x414u,0x416u,0x418u,0x41Au,0x41Cu,0x41Eu,0x42Au,0x42Cu,0x42Eu,0x430u,0x4EDu,0x51Cu,0x523u,0x40u,0x44u,0x2C0u,0x2C2u,0x2C4u,0xC6u,0xCCu,0xD0u,0xBCu,0x3C6u,0x3C8u},
            {0x280u,0x28Cu,0x284u,0x244u,0x248u,0x24Cu,0x250u,0x254u,0x258u,0x25Cu,0x342u,0x346u,0x34Au,0x53Fu,0x540u,0x41Eu,0x420u,0x422u,0x424u,0x426u,0x428u,0x434u,0x436u,0x438u,0x43Au,0x4F7u,0x526u,0x52Du,0x40u,0x44u,0x2C0u,0x2C2u,0x2C4u,0xC6u,0xCCu,0xD0u,0xBCu,0x3D0u,0x3D2u},
            {0x310u,0x328u,0x318u,0x314u,0x32Cu,0x31Cu,0x2C4u,0x2C8u,0x2CCu,0x2D0u,0x2D4u,0x2D8u,0x2DCu,0x3EAu,0x3EEu,0x3F2u,0x5FEu,0x5FFu,0x4BCu,0x4BEu,0x4C0u,0x4C2u,0x4C4u,0x4C6u,0x4D2u,0x4D4u,0x4D6u,0x4D8u,0x5B6u,0x5E6u,0x5EFu,0x48u,0x4Cu,0x368u,0x36Au,0x36Cu,0xE2u,0xE8u,0xECu,0xDAu,0x46Eu,0x470u},
            {0x314u,0x32Cu,0x31Cu,0x318u,0x330u,0x320u,0x2C8u,0x2CCu,0x2D0u,0x2D4u,0x2D8u,0x2DCu,0x2E0u,0x3EEu,0x3F2u,0x3F6u,0x606u,0x607u,0x4C2u,0x4C4u,0x4C6u,0x4C8u,0x4CAu,0x4CCu,0x4D8u,0x4DAu,0x4DCu,0x4DEu,0x5BCu,0x5EEu,0x5F7u,0x48u,0x4Cu,0x36Cu,0x36Eu,0x370u,0xE2u,0xE8u,0xECu,0xDAu,0x476u,0x478u},
            {0x2E0u,0x2ECu,0x2E4u,0x2A4u,0x2A8u,0x2ACu,0x2B0u,0x2B4u,0x2B8u,0x2BCu,0x3A0u,0x3A4u,0x3A8u,0x596u,0x597u,0x46Eu,0x470u,0x472u,0x474u,0x476u,0x478u,0x484u,0x486u,0x488u,0x48Au,0x551u,0x580u,0x587u,0x94u,0x98u,0x31Eu,0x320u,0x322u,0x118u,0x11Eu,0x122u,0x110u,0x422u,0x424u},
            {0x28Cu,0x298u,0x290u,0x250u,0x254u,0x258u,0x25Cu,0x260u,0x264u,0x268u,0x34Cu,0x350u,0x354u,0x542u,0x543u,0x41Au,0x41Cu,0x41Eu,0x420u,0x422u,0x424u,0x430u,0x432u,0x434u,0x436u,0x4FDu,0x52Cu,0x533u,0x40u,0x44u,0x2CAu,0x2CCu,0x2CEu,0xC6u,0xCCu,0xD0u,0xBCu,0x3CEu,0x3D0u},
            {0x28Cu,0x298u,0x290u,0x250u,0x254u,0x258u,0x25Cu,0x260u,0x264u,0x268u,0x34Cu,0x350u,0x354u,0x542u,0x543u,0x41Au,0x41Cu,0x41Eu,0x420u,0x422u,0x424u,0x430u,0x432u,0x434u,0x436u,0x4FDu,0x52Cu,0x533u,0x40u,0x44u,0x2CAu,0x2CCu,0x2CEu,0xC6u,0xCCu,0xD0u,0xBCu,0x3CEu,0x3D0u},
            {0x298u,0x2A4u,0x29Cu,0x25Cu,0x260u,0x264u,0x268u,0x26Cu,0x270u,0x274u,0x35Au,0x35Eu,0x362u,0x556u,0x557u,0x42Au,0x42Cu,0x42Eu,0x430u,0x432u,0x434u,0x440u,0x442u,0x444u,0x446u,0x510u,0x540u,0x547u,0x40u,0x44u,0x2D8u,0x2DAu,0x2DCu,0xC6u,0xCCu,0xD0u,0xBCu,0x3E0u,0x3E2u},
            {0x298u,0x2A4u,0x29Cu,0x25Cu,0x260u,0x264u,0x268u,0x26Cu,0x270u,0x274u,0x35Au,0x35Eu,0x362u,0x554u,0x555u,0x428u,0x42Au,0x42Cu,0x42Eu,0x430u,0x432u,0x43Eu,0x440u,0x442u,0x444u,0x50Eu,0x53Eu,0x545u,0x40u,0x44u,0x2D8u,0x2DAu,0x2DCu,0xC6u,0xCCu,0xD0u,0xBCu,0x3DCu,0x3DEu},
        };
        static const char* const keys[2][42]={
            {"injection_corrected1_ms","injection_base1_ms","injection_minimum1_ms","injection_cranking_remaining_ms","injection_electrical1_ms","injection_cranking_base_ms","injection_cranking_battery_ms","injection_cranking_decayed_ms","injection_async_ms","injection_transient_percent","ignition_advance_deg","ignition_base_or_idle_deg","ignition_base_advance_deg","injection_async_state","injection_transient_state","injection_transient_throttle_percent","injection_transient_map_fast_percent","injection_transient_map_medium_percent","injection_transient_map_slow_percent","injection_async_filter_deg","injection_async_count","injection_transient_map_fast_gain","injection_transient_map_medium_gain","injection_transient_map_slow_gain","injection_async_fine_gain","idle_test_phase","throttle_strategy_state","map_strategy_state","cpu32_stack_word0_raw","cpu32_stack_word1_raw","idle_test_speed_difference_rpm","idle_test_max_difference_rpm","idle_test_error_reference_rpm","iac_forced_position_steps","iac_selected_position_steps","iac_commanded_position_steps","purge_applied_percent","purge_on_time_ms","purge_off_time_ms"},
            {"injection_corrected1_ms","injection_base1_ms","injection_minimum1_ms","injection_corrected2_ms","injection_base2_ms","injection_minimum2_ms","injection_cranking_remaining_ms","injection_electrical1_ms","injection_cranking_base_ms","injection_cranking_battery_ms","injection_cranking_decayed_ms","injection_async_ms","injection_transient_percent","ignition_advance_deg","ignition_base_or_idle_deg","ignition_base_advance_deg","injection_async_state","injection_transient_state","injection_transient_throttle_percent","injection_transient_map_fast_percent","injection_transient_map_medium_percent","injection_transient_map_slow_percent","injection_async_filter_deg","injection_async_count","injection_transient_map_fast_gain","injection_transient_map_medium_gain","injection_transient_map_slow_gain","injection_async_fine_gain","idle_test_phase","throttle_strategy_state","map_strategy_state","cpu32_stack_word0_raw","cpu32_stack_word1_raw","idle_test_speed_difference_rpm","idle_test_max_difference_rpm","idle_test_error_reference_rpm","iac_forced_position_steps","iac_selected_position_steps","iac_commanded_position_steps","purge_applied_percent","purge_on_time_ms","purge_off_time_ms"},
        };
        static const uint8_t widths[2][42]={
            {4,4,4,4,4,4,4,4,4,4,2,2,2,1,1,2,2,2,2,2,2,2,2,2,2,1,1,1,4,4,2,2,2,2,2,2,2,2,2},
            {4,4,4,4,4,4,4,4,4,4,4,4,4,2,2,2,1,1,2,2,2,2,2,2,2,2,2,2,1,1,1,4,4,2,2,2,2,2,2,2,2,2},
        };
        static const double factors[2][42]={
            {0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.01,0.1,0.1,0.1,1,1,0.01,0.01,0.01,0.01,0.01,1,0.01,0.001,0.001,0.001,1,1,1,1,1,1,1,1,0.5,0.5,0.5,0.01,1,1},
            {0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.001,0.01,0.1,0.1,0.1,1,1,0.01,0.01,0.01,0.01,0.01,1,0.01,0.001,0.001,0.001,1,1,1,1,1,1,1,1,0.5,0.5,0.5,0.01,1,1},
        };
        static const uint8_t unsigned_values[2][42]={
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
        };
        for(unsigned i=0;i<9u;++i){
            mems_2j_ram_field fields[49];memset(fields,0xA5,sizeof(fields));
            const unsigned layout=counts[i]==48u;
            const unsigned c1_index=counts[i]-6u;
            CHECK(mems2j_documented_ram_scalars(refs[i],8,NULL,0)==counts[i]);
            CHECK(mems2j_documented_ram_scalars(refs[i],8,fields,49)==counts[i]);
            for(unsigned j=0;j<counts[i];++j){
                const mems_2j_ram_field* f=&fields[j];
                if(j>c1_index){
                    const unsigned k=j-c1_index-1u;
                    CHECK(!strcmp(f->key,actuator_keys[k])&&f->address==actuator_addresses[i][k]);
                    CHECK(f->width==actuator_widths[k]&&f->factor==1.0&&f->unsigned_value==(k!=0u)&&!f->mask&&!f->reserved);
                }else if(j==c1_index){
                    CHECK(!strcmp(f->key,c1_raw_only[i]?"coil_charge_test_stored_raw":"coil_charge_test_stored_signed_us"));
                    CHECK(f->address==c1_addresses[i]&&f->width==2u&&f->factor==1.0&&
                          f->unsigned_value==c1_raw_only[i]&&!f->mask&&!f->reserved);
                    /* All 16-bit stored values, no assertion of a fresh
                     * test or a physically valid duration. */
                    for(unsigned raw=0;raw<65536u;++raw){
                        uint8_t packet[]={0x63,(uint8_t)(raw>>8),(uint8_t)raw};
                        mems_2j_ram_value value;mems_2j_ram_evidence evidence;
                        CHECK(mems2j_decode_ram_fields(packet,sizeof(packet),true,f->address,2,f,1,&value,1,&evidence));
                        CHECK(value.flags==3u&&value.raw==raw&&value.value==
                            (c1_raw_only[i]||raw<32768u?(double)raw:(double)raw-65536.0));
                    }
                }else{
                    CHECK(!strcmp(f->key,keys[layout][j])&&f->address==addresses[i][j]);
                    CHECK(f->width==widths[layout][j]&&f->factor==factors[layout][j]&&
                          f->unsigned_value==unsigned_values[layout][j]&&!f->mask&&!f->reserved);
                }
                for(unsigned k=0;k<j;++k)CHECK(strcmp(fields[k].key,f->key)!=0);
                uint8_t packet[5]={0x63,0,0,0,0};
                mems_2j_ram_value v;mems_2j_ram_evidence e;
                const uint64_t modulus=UINT64_C(1)<<(8u*f->width);
                const uint64_t samples[]={0,1,modulus/2u-1u,modulus/2u,modulus-1u};
                for(unsigned k=0;k<5u;++k){
                    for(unsigned b=0;b<f->width;++b)packet[1u+b]=(uint8_t)(samples[k]>>(8u*(f->width-b-1u)));
                    const double number=f->unsigned_value?(double)samples[k]:
                        (samples[k]>=modulus/2u?(double)samples[k]-(double)modulus:(double)samples[k]);
                    CHECK(mems2j_decode_ram_fields(packet,1u+f->width,true,f->address,f->width,f,1,&v,1,&e));
                    CHECK(v.flags==3u&&v.raw==samples[k]&&v.value==number*f->factor);
                    CHECK(mems2j_decode_ram_fields(packet,f->width,true,f->address,f->width,f,1,&v,1,&e));
                    CHECK(!v.flags&&!e.length_matches&&e.length==f->width);
                    CHECK(mems2j_decode_ram_fields(packet,1u+f->width,false,f->address,f->width,f,1,&v,1,&e));
                    CHECK(!v.flags&&!e.length_matches&&e.length==1u+f->width);
                }
            }
            /* The force words belong to one correlated 63 response.
             * Every bit of both words and independent word patterns.
             * Raw values only: no inferred electrical state or IAC stop. */
            {
                const mems_2j_ram_field* pair=&fields[counts[i]-2u];
                for(unsigned bit=0;bit<32u;++bit)for(unsigned pattern=0;pattern<4u;++pattern){
                    const uint32_t mask=(pattern&1u)?(UINT32_C(1)<<bit):0u;
                    const uint32_t value=(pattern&2u)?(UINT32_C(1)<<bit):0u;
                    uint8_t packet[9]={0x63};
                    for(unsigned k=0;k<4u;++k){packet[1u+k]=(uint8_t)(mask>>(24u-8u*k));packet[5u+k]=(uint8_t)(value>>(24u-8u*k));}
                    mems_2j_ram_value v[2];mems_2j_ram_evidence ev;
                    CHECK(mems2j_decode_ram_fields(packet,9,true,pair[0].address,8,pair,2,v,2,&ev));
                    CHECK(ev.length_matches&&v[0].flags==3u&&v[1].flags==3u&&v[0].raw==mask&&v[1].raw==value&&v[0].value==(double)mask&&v[1].value==(double)value);
                    for(size_t n=1;n<9u;++n){
                        CHECK(mems2j_decode_ram_fields(packet,n,true,pair[0].address,8,pair,2,v,2,&ev));
                        CHECK(!ev.length_matches&&!v[0].flags&&!v[1].flags&&!memcmp(ev.raw,packet,n));
                    }
                    CHECK(mems2j_decode_ram_fields(packet,9,false,pair[0].address,8,pair,2,v,2,&ev));
                    CHECK(!ev.length_matches&&!v[0].flags&&!v[1].flags&&!memcmp(ev.raw,packet,9));
                }
            }
            const uint8_t* untouched=(const uint8_t*)&fields[counts[i]];
            for(size_t j=0;j<sizeof(*fields);++j)CHECK(untouched[j]==0xA5);
            mems_2j_ram_field prefix[2];memset(prefix,0xA5,sizeof(prefix));
            CHECK(mems2j_documented_ram_scalars(refs[i],8,prefix,1)==counts[i]);
            CHECK(!memcmp(prefix,fields,sizeof(*fields)));
            untouched=(const uint8_t*)&prefix[1];
            for(size_t j=0;j<sizeof(*prefix);++j)CHECK(untouched[j]==0xA5);
        }
        CHECK(mems2j_documented_ram_scalars("adjmp002",8,NULL,0)==45u);
        CHECK(!mems2j_documented_ram_scalars("UNKNOWN1",8,NULL,0));
        CHECK(!mems2j_documented_ram_scalars(NULL,8,NULL,0));
        CHECK(!mems2j_documented_ram_scalars("ADJMP002",7,NULL,0));
    }
    /* MEMS3 evidence is lossless even when the compact projection fails.
     * Check every ID and length, unsigned values and independent raw words. */
    {
        mems_3_full_measurements full, prior;
        static const uint8_t ids[]={0x00,0x06,0x0A,0x0B,0x21};
        static const unsigned offsets[5][3]={{2,6,10},{2,8,10},{2,4,0},{2,4,0},{2,0,0}};
        static const unsigned counts[]={3,3,2,2,1};
        static const char* const keys[5][3]={{"coolant_c","oil_c","intake_c"},{"map_kpa","throttle_mv","rpm"},
            {"lambda_feedback_percent","lambda_mv",NULL},{"coil1_us","coil2_us",NULL},{"rpm_deviation_raw",NULL,NULL}};
        static const char* const units[5][3]={{"C","C","C"},{"kPa","mV","rpm"},{"%","mV",NULL},
            {"us","us",NULL},{"raw",NULL,NULL}};
        for(unsigned id=0;id<256u;++id){
            memset(p,0xA5,sizeof(p));p[0]=0x61;p[1]=(uint8_t)id;
            for(size_t len=2;len<=sizeof(p);++len){
                CHECK(mems3_decode_measurement_full((uint8_t)id,p,len,&full));
                CHECK(full.id==id&&full.length==len&&!memcmp(full.raw,p,len));
                unsigned expected=0;
                for(unsigned k=0;k<5u;++k)if(id==ids[k]){
                    for(unsigned j=0;j<counts[k];++j){
                        unsigned pos=offsets[k][j];
                        if(len<pos+2u)continue;
                        const mems_2j_full_metric* metric=&full.metrics[expected++];
                        CHECK(!strcmp(metric->key,keys[k][j])&&!strcmp(metric->unit,units[k][j]));
                        CHECK(metric->raw==0xA5A5u&&metric->offset==pos&&metric->width==2u&&!metric->mask);
                        double want=0xA5A5u;
                        if(k==0u)want=(want-2730.0)/10.0;
                        if((k==1u||k==2u)&&j==0u)want/=100.0;
                        CHECK(metric->value==want);
                    }
                }
                CHECK(full.count==expected);
                if(mems3_decode_measurement((uint8_t)id,p,len,&v)){
                    CHECK(v.count==full.count);
                    for(unsigned j=0;j<v.count;++j)CHECK(v.metrics[j].value==full.metrics[j].value);
                }else CHECK(full.count==0u);
            }
        }
        p[0]=0x61;p[1]=0x21;
        for(unsigned raw=0;raw<65536u;++raw){
            p[2]=(uint8_t)(raw>>8);p[3]=(uint8_t)raw;
            CHECK(mems3_decode_measurement_full(0x21,p,4,&full));
            CHECK(full.count==1u&&full.metrics[0].raw==raw&&full.metrics[0].value==raw);
        }
        memset(&prior,0x5A,sizeof(prior));memcpy(&full,&prior,sizeof(full));
        CHECK(!mems3_decode_measurement_full(0x21,p,1,&full));
        CHECK(!mems3_decode_measurement_full(0x21,p,256,&full));
        CHECK(!mems3_decode_measurement_full(0x20,p,4,&full));
        CHECK(!mems3_decode_measurement_full(0x21,NULL,4,&full));
        CHECK(!mems3_decode_measurement_full(0x21,p,4,NULL));
        p[0]=0x7F;CHECK(!mems3_decode_measurement_full(0x21,p,4,&full));
        CHECK(!memcmp(&full,&prior,sizeof(full)));
    }
    printf("CODEC_BOUNDS_PASS: %lu checks\n",checks);return 0;
}
