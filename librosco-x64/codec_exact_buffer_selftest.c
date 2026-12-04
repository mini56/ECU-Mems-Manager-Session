/* Offline tests: physical allocation exactly equals the declared length.
 * With ASan, even a single byte beyond the supplied buffer is detected. */
#include "protocol_catalogue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} }while(0)
int main(void)
{
    mems_codec_measurements m, prior;
    for(size_t len=0;len<=MEMS_CODEC_MAX_PAYLOAD+1u;++len){
        uint8_t *p=len?malloc(len):NULL;
        CHECK(!len||p);
        for(unsigned id=0;id<256;++id){
            if(len)memset(p,0xa5,len);
            if(len>=1)p[0]=0x61;
            if(len>=2)p[1]=(uint8_t)id;
            memset(&prior,0x5a,sizeof(prior));memcpy(&m,&prior,sizeof(m));
            if(mems2j_decode_measurement((uint8_t)id,p,len,&m))CHECK(m.id==id&&m.count>0&&m.count<=6);
            else CHECK(!memcmp(&prior,&m,sizeof(m)));
            memcpy(&m,&prior,sizeof(m));
            if(mems3_decode_measurement((uint8_t)id,p,len,&m))CHECK(m.id==id&&m.count>0&&m.count<=6);
            else CHECK(!memcmp(&prior,&m,sizeof(m)));
            const bool valid=len>=2&&len<=MEMS_CODEC_MAX_PAYLOAD;
            mems_2j_full_measurements full,old;
            memset(&full,0x5A,sizeof(full));memcpy(&old,&full,sizeof(full));
            CHECK(mems2j_decode_measurement_full((uint8_t)id,p,len,&full)==valid);
            if(!valid)CHECK(!memcmp(&old,&full,sizeof(full)));
            else{
                CHECK(full.id==id&&full.length==len&&full.count<=MEMS_2J_FULL_METRICS&&!memcmp(full.raw,p,len));
                for(unsigned j=0;j<full.count;++j){
                    const mems_2j_full_metric* v=&full.metrics[j];
                    CHECK(v->offset>=2u&&v->width&&v->offset+v->width<=len);
                    CHECK(v->key[0]&&memchr(v->key,0,sizeof(v->key))&&memchr(v->unit,0,sizeof(v->unit)));
                    uint32_t raw=0;for(unsigned k=0;k<v->width;++k)raw=(raw<<8)|p[v->offset+k];
                    CHECK(raw==v->raw);
                    for(unsigned k=0;k<j;++k)CHECK(strcmp(full.metrics[k].key,v->key)!=0);
                }
            }
            for(uint32_t layout=0;layout<=3u;++layout){
                mems_2j_full_measurements qualified;
                memcpy(&qualified,&old,sizeof(qualified));
                CHECK(mems2j_decode_measurement_full_layout((uint8_t)id,p,len,layout,&qualified)==valid);
                if(!valid)CHECK(!memcmp(&qualified,&old,sizeof(old)));
                else{
                    CHECK(qualified.id==id&&qualified.length==len&&qualified.count>=full.count&&
                          qualified.count<=MEMS_2J_FULL_METRICS&&!memcmp(qualified.raw,p,len));
                    for(unsigned j=0;j<qualified.count;++j){
                        const mems_2j_full_metric* metric=&qualified.metrics[j];
                        CHECK(metric->offset>=2u&&metric->width&&metric->offset+metric->width<=len);
                        uint32_t raw=0;for(unsigned k=0;k<metric->width;++k)raw=(raw<<8)|p[metric->offset+k];
                        CHECK(raw==metric->raw);
                        if(j<full.count)CHECK(!memcmp(metric,&full.metrics[j],sizeof(*metric)));
                        for(unsigned k=0;k<j;++k)CHECK(strcmp(qualified.metrics[k].key,metric->key)!=0);
                    }
                    if(layout==0u||layout==3u|| (id!=0x0Au&&id!=0x13u))CHECK(qualified.count==full.count);
                }
            }
            CHECK((mems2j_response_status(p,len,0x21,0x61,(uint8_t)id)==MEMS_RESPONSE_POSITIVE)==valid);
            CHECK((mems3_response_status(p,len,0x21,0x61,(uint8_t)id)==MEMS_RESPONSE_POSITIVE)==valid);
        }
        if(len)p[0]=0x58;
        size_t count=mems3_fault_count(p,len);
        CHECK(count==(len>=2&&len<=MEMS_CODEC_MAX_PAYLOAD?(len-2)/3:0));
        for(size_t i=0;i<=count;++i){uint16_t code=0xabcd;uint8_t state=0xef;
            CHECK(mems3_fault_at(p,len,i,&code,&state)==(i<count));
            if(i==count)CHECK(code==0xabcd&&state==0xef);
        }
        free(p);
    }
    for(size_t len=1;len<=MEMS_CODEC_MAX_PAYLOAD;++len){
        uint8_t *p=malloc(len),*out=malloc(len),*f2=malloc(len+2),*f3=malloc(len+5);
        size_t n=0,mn=0;CHECK(p&&out&&f2&&f3);
        memset(p,0x5a,len);
        CHECK(mems2j_frame_encode(p,len,f2,len+2,&n)&&n==len+2);
        CHECK(mems3_frame_encode(p,len,f3,len+5,&n)&&n==len+5);
        for(size_t cut=0;cut<len+5;++cut){
            uint8_t *bad=cut?malloc(cut):NULL;CHECK(!cut||bad);
            if(cut<len+2){if(cut)memcpy(bad,f2,cut);CHECK(!mems2j_frame_decode(bad,cut,out,len,&mn));}
            if(cut)memcpy(bad,f3,cut);
            CHECK(!mems3_frame_decode(bad,cut,out,len,&mn));free(bad);
        }
        for(size_t cap=0;cap<=len;++cap){
            uint8_t *b=cap?malloc(cap):NULL;CHECK(!cap||b);
            CHECK(mems2j_frame_decode(f2,len+2,b,cap,&mn)==(cap==len));
            CHECK(mems3_frame_decode(f3,len+5,b,cap,&mn)==(cap==len));free(b);
        }
        free(f3);free(f2);free(out);free(p);
    }
    printf("CODEC_EXACT_BUFFER_PASS: %lu checks\n",checks);return 0;
}
