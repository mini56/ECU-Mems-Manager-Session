#include "adjustment_snapshot.h"
#include <string.h>

static bool valid_frame(const uint8_t* bytes,size_t length)
{
    if(!length)return bytes==NULL;
    return bytes && length<=255u && bytes[0]==length;
}

bool mems_manager_rosco_decode_adjustments(
    const uint8_t* frame80,size_t length80,const uint8_t* frame7d,size_t length7d,
    mems_rosco_adjustment_snapshot* output)
{
    /* Session 298's raw structure: adjustment-related offsets plus every
     * historical uk slot (including uk8/uk9, now used differently). The
     * positions are retained without assuming identical meaning by ECU. */
    static const uint8_t offsets80[]={11,15,16,17,18,19,20,21,22,25,26,27};
    static const uint8_t offsets7d[]={3,11,12,15,16,17,18,19,20,21,23,24,25,26,27,28,29,30,31};
    mems_rosco_adjustment_snapshot decoded;
    size_t slot=0;
    if(!output)return false;
    if(!valid_frame(frame80,length80)){frame80=NULL;length80=0;}
    if(!valid_frame(frame7d,length7d)){frame7d=NULL;length7d=0;}
    if(!length80&&!length7d)return false;
    memset(&decoded,0,sizeof(decoded));
    decoded.length80=(uint8_t)length80;
    decoded.length7d=(uint8_t)length7d;
    for(size_t group=0;group<2;++group){
        const uint8_t* offsets=group?offsets7d:offsets80;
        const size_t count=group?sizeof(offsets7d):sizeof(offsets80);
        const uint8_t* frame=group?frame7d:frame80;
        const size_t length=group?length7d:length80;
        for(size_t i=0;i<count;++i){
            mems_rosco_raw_slot* item=&decoded.slots[slot++];
            item->command=group?0x7Du:0x80u;
            item->offset=offsets[i];
            if(item->offset<length){item->raw=frame[item->offset];item->present=1u;}
        }
    }
    *output=decoded;
    return true;
}

bool mems_manager_rosco_read_adjustments_ex(mems_info* info,bool kline,
    bool local_echo,mems_rosco_adjustment_snapshot* output,bool* complete_pair)
{
    mems_raw_frames frames={0};
    if(!info||!output||!complete_pair||(!kline&&local_echo))return false;
    *complete_pair=false;
    const bool complete=mems_read_frames(info,kline,local_echo,&frames);
    if(!complete)frames.frame7d[0]=0;
    *complete_pair=complete&&frames.frame80[0]&&frames.frame7d[0];
    if(!frames.frame80[0]&&!frames.frame7d[0])return false;
    return mems_manager_rosco_decode_adjustments(frames.frame80[0]?frames.frame80:NULL,frames.frame80[0],
        frames.frame7d[0]?frames.frame7d:NULL,frames.frame7d[0],output);
}

bool mems_manager_rosco_read_adjustments(mems_info* info,bool kline,bool local_echo,mems_rosco_adjustment_snapshot* output)
{
    bool complete;
    return mems_manager_rosco_read_adjustments_ex(info,kline,local_echo,output,&complete);
}
