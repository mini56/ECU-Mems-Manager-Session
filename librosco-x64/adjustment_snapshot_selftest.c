#include "adjustment_snapshot.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures,calls;
static bool mock_ok,seen_kline,seen_echo;
static mems_raw_frames mock_frames;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<20)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static bool fake_read(mems_info* info,bool kline,bool echo,mems_raw_frames* out)
{
    CHECK(info&&out);++calls;seen_kline=kline;seen_echo=echo;
    if(mock_ok||mock_frames.frame80[0])*out=mock_frames;
    return mock_ok;
}
#define mems_read_frames fake_read
#include "adjustment_snapshot.c"

int main(void)
{
    const uint8_t want80[]={11,15,16,17,18,19,20,21,22,25,26,27};
    const uint8_t want7d[]={3,11,12,15,16,17,18,19,20,21,23,24,25,26,27,28,29,30,31};
    uint8_t a[255],b[255];mems_rosco_adjustment_snapshot out,old;
    for(size_t i=1;i<255;++i){a[i]=(uint8_t)(i*13u);b[i]=(uint8_t)(255u-i*7u);}
    memset(&old,0xA5,sizeof(old));
    for(size_t x=0;x<=255;++x)for(size_t y=0;y<=255;++y){
        a[0]=(uint8_t)x;b[0]=(uint8_t)y;out=old;
        const bool ok=mems_manager_rosco_decode_adjustments(x?a:NULL,x,y?b:NULL,y,&out);
        CHECK(ok==(x||y));
        if(!ok){CHECK(memcmp(&out,&old,sizeof(out))==0);continue;}
        CHECK(out.length80==x&&out.length7d==y);
        for(size_t k=0;k<MEMS_ROSCO_SLOT_COUNT;++k){
            const bool second=k>=sizeof(want80);const uint8_t off=second?want7d[k-sizeof(want80)]:want80[k];
            const mems_rosco_raw_slot* item=&out.slots[k];
            const bool present=off<(second?y:x);
            CHECK(item->command==(second?0x7Du:0x80u)&&item->offset==off&&item->present==(unsigned)present);
            CHECK(item->raw==(present?(second?b[off]:a[off]):0));
        }
    }
    a[0]=28;b[0]=32;out=old;
    CHECK(mems_manager_rosco_decode_adjustments(a,27,b,32,&out)&&!out.length80&&out.length7d==32);
    CHECK(mems_manager_rosco_decode_adjustments(a,28,b,33,&out)&&out.length80==28&&!out.length7d);
    CHECK(mems_manager_rosco_decode_adjustments(NULL,28,b,32,&out)&&!out.length80&&out.length7d==32);
    CHECK(mems_manager_rosco_decode_adjustments(a,256,b,32,&out)&&!out.length80&&out.length7d==32);
    CHECK(mems_manager_rosco_decode_adjustments(a,0,b,32,&out)&&!out.length80&&out.length7d==32);
    out=old;CHECK(!mems_manager_rosco_decode_adjustments(a,27,b,33,&out));
    CHECK(!mems_manager_rosco_decode_adjustments(a,28,b,32,NULL));
    CHECK(memcmp(&out,&old,sizeof(out))==0);
    a[11]=0;b[3]=255;
    CHECK(mems_manager_rosco_decode_adjustments(a,28,b,32,&out));
    CHECK(out.slots[0].present==1&&out.slots[0].raw==0);
    CHECK(out.slots[12].present==1&&out.slots[12].raw==255);
    union {mems_rosco_adjustment_snapshot snapshot;uint8_t bytes[sizeof(mems_rosco_adjustment_snapshot)];} overlap;
    memcpy(overlap.bytes,a,28);
    CHECK(mems_manager_rosco_decode_adjustments(overlap.bytes,28,b,32,&overlap.snapshot));
    CHECK(memcmp(&out,&overlap.snapshot,sizeof(out))==0);
    mems_info info;memset(&info,0,sizeof(info));memcpy(mock_frames.frame80,a,28);memcpy(mock_frames.frame7d,b,32);
    mock_ok=true;
    for(unsigned k=0;k<2;++k)for(unsigned e=0;e<2;++e){
        mems_rosco_adjustment_snapshot expected=out;unsigned previous=calls;out=old;
        CHECK(mems_manager_rosco_read_adjustments(&info,k!=0,e!=0,&out)==(k||!e));
        if(k||!e){CHECK(calls==previous+1&&seen_kline==(k!=0)&&seen_echo==(e!=0));CHECK(memcmp(&out,&expected,sizeof(out))==0);}
        else {CHECK(calls==previous&&memcmp(&out,&old,sizeof(out))==0);out=expected;}
    }
    out=old;mock_ok=false;mock_frames.frame7d[0]=0;
    CHECK(mems_manager_rosco_read_adjustments(&info,true,true,&out));
    CHECK(out.length80==28&&out.length7d==0&&out.slots[0].present&&!out.slots[12].present);
    bool complete=true;CHECK(mems_manager_rosco_read_adjustments_ex(&info,true,true,&out,&complete)&&!complete);
    mock_ok=true;mock_frames.frame7d[0]=32;CHECK(mems_manager_rosco_read_adjustments_ex(&info,true,true,&out,&complete)&&complete);
    mock_ok=false;mock_frames.frame7d[0]=0;
    out=old;mock_frames.frame80[0]=0;
    CHECK(!mems_manager_rosco_read_adjustments(&info,true,true,&out));CHECK(memcmp(&out,&old,sizeof(out))==0);
    unsigned before=calls;CHECK(!mems_manager_rosco_read_adjustments(NULL,false,false,&out));CHECK(!mems_manager_rosco_read_adjustments(&info,false,false,NULL));CHECK(calls==before);
    printf("ADJUSTMENT_SNAPSHOT %u/%u\n",checks-failures,checks);return failures?1:0;
}
