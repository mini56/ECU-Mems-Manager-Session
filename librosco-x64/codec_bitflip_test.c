/* Offline single-bit corruption campaign. No hardware access. */
#include "protocol_catalogue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long checks, corrupt[3];
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} }while(0)
int main(void)
{
    const uint8_t patterns[]={0,0xff,0x55,0xaa,0x01,0x80,0x7f,0xfe};
    uint8_t payload[MEMS_CODEC_MAX_PAYLOAD],frame[MEMS_CODEC_MAX_PAYLOAD+5u],out[MEMS_CODEC_MAX_PAYLOAD],prior[MEMS_CODEC_MAX_PAYLOAD];
    size_t n,w;
    memset(prior,0xa5,sizeof(prior));
    for(unsigned proto=0;proto<2;++proto){
        for(size_t len=1;len<=MEMS_CODEC_MAX_PAYLOAD;++len){
            for(size_t pat=0;pat<sizeof(patterns);++pat){
                for(size_t i=0;i<len;++i)payload[i]=(uint8_t)(patterns[pat]+i*29u);
                CHECK(proto?mems3_frame_encode(payload,len,frame,sizeof(frame),&n):mems2j_frame_encode(payload,len,frame,sizeof(frame),&n));
                CHECK(n==len+(proto?5u:2u));
                CHECK(proto?mems3_frame_decode(frame,n,out,len,&w):mems2j_frame_decode(frame,n,out,len,&w));
                CHECK(w==len&&!memcmp(out,payload,len));
                for(size_t i=0;i<n;++i){
                    for(unsigned bit=0;bit<8;++bit){
                        frame[i]^=(uint8_t)(1u<<bit);
                        memcpy(out,prior,sizeof(out));w=999;
                        CHECK(!(proto?mems3_frame_decode(frame,n,out,len,&w):mems2j_frame_decode(frame,n,out,len,&w)));
                        CHECK(w==0&&!memcmp(out,prior,sizeof(out)));
                        ++corrupt[proto];
                        frame[i]^=(uint8_t)(1u<<bit);
                    }
                }
            }
        }
    }
    for(size_t len=3;len<=64;++len){
        for(unsigned type=0;type<2;++type){
            for(size_t pat=0;pat<sizeof(patterns);++pat){
                unsigned sum;
                frame[0]=(uint8_t)((type?0xc0u:0x80u)|(len-1));sum=frame[0];
                for(size_t i=1;i<len-1;++i){frame[i]=(uint8_t)(patterns[pat]+i*29u);sum+=frame[i];}
                frame[len-1]=(uint8_t)(0xffu-sum);
                CHECK(mems_rc5_validate_frame(frame,len));
                for(size_t i=0;i<len;++i){
                    for(unsigned bit=0;bit<8;++bit){
                        frame[i]^=(uint8_t)(1u<<bit);
                        CHECK(!mems_rc5_validate_frame(frame,len));
                        ++corrupt[2];
                        frame[i]^=(uint8_t)(1u<<bit);
                    }
                }
            }
        }
    }
    printf("CODEC_BITFLIP_PASS: 2J=%lu MEMS3=%lu RC5=%lu total=%lu checks=%lu\n",corrupt[0],corrupt[1],corrupt[2],corrupt[0]+corrupt[1]+corrupt[2],checks);
    return 0;
}
