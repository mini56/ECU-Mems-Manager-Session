#include "injection_acquisition.h"
#include <string.h>

static bool cancelled(mems_diagnostic_cancel_fn cancel,void* user)
{
    return cancel&&cancel(user);
}

static mems_diagnostic_result acquire_sample_impl(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    bool have_previous,uint8_t previous,mems_injection_acquired* output,
    bool* rpm_present,mems_diagnostic_cancel_fn cancel,void* user)
{
    mems_injection_profile p;
    mems_injection_acquired result={0};
    mems_mode4_read_request requests[3];
    uint16_t raw[3]={0};
    uint8_t frame80[255];size_t length80=0;
    mems_diagnostic_result status=MEMS_DIAG_IO_FAILED;
    size_t count=0,source_index=0,state_index=0;
    bool has_source,has_state;
    uint8_t mode=0;bool rpm_known=false;
    if(!info||!profile||!output||(!kline&&local_echo))return MEMS_DIAG_INVALID;
    p=*profile;
    if(!mems_manager_injection_calculate_sample(&p,0,0,0,false,0,&result.calculated))
        return MEMS_DIAG_INVALID;
    has_source=p.kind!=MEMS_INJ_DIRECT;
    has_state=p.kind==MEMS_INJ_ADDITIVE||p.kind==MEMS_INJ_ASYNC||p.kind==MEMS_INJ_CONDITIONAL;
    if(!p.base_address||(p.base_address&1u)||
       (has_source?(!p.source_address||(p.source_address&1u)):p.source_address!=0)||
       (has_state?!p.state_address:p.state_address!=0)||
       (p.kind==MEMS_INJ_CONDITIONAL&&(p.state_address&1u)))return MEMS_DIAG_INVALID;
    if(has_state){state_index=count;requests[count++]=(mems_mode4_read_request){p.state_address,p.kind==MEMS_INJ_CONDITIONAL?2u:1u};}
    if(has_source){source_index=count;requests[count++]=(mems_mode4_read_request){p.source_address,2u};}
    const size_t base_index=count;
    requests[count++]=(mems_mode4_read_request){p.base_address,2u};
    if(cancelled(cancel,user))return MEMS_DIAG_CANCELLED;
    if(!mems_lock(info))return MEMS_DIAG_IO_FAILED;
    status=mems_manager_rosco_read_f0(info,local_echo,&mode,cancel,user);
    if(status!=MEMS_DIAG_OK)goto done;
    if(mode!=0x50u){status=MEMS_DIAG_WRONG_MODE;goto done;}
    if(cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;goto done;}
    /* RPM is metadata, including a real zero at standstill. Only 80 is
     * needed; never require an unrelated 7D or poll either during Mode 4. */
    if(!mems_manager_rosco_read_frame(info,kline,local_echo,0x80u,frame80,sizeof(frame80),&length80)){status=MEMS_DIAG_IO_FAILED;goto done;}
    if(cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;goto done;}
    if(!length80||length80>sizeof(frame80)||frame80[0]!=length80||
       (!rpm_present&&length80<3u)){status=MEMS_DIAG_BAD_REPLY;goto done;}
    rpm_known=length80>=3u;
    if(rpm_known)result.rpm_before=(uint16_t)(((uint16_t)frame80[1]<<8)|frame80[2]);
    status=mems_manager_mode4_read_ram(info,local_echo,requests,count,raw,count,cancel,user);
    if(status!=MEMS_DIAG_OK)goto done;
    if(cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;goto done;}
    result.base_raw=raw[base_index];
    if(has_source){result.source_raw=raw[source_index];result.source_received=1;}
    if(has_state){result.state_raw=raw[state_index];result.state_received=1;}
    if(!mems_manager_injection_calculate_sample(&p,result.base_raw,result.source_raw,
        result.state_raw,have_previous,previous,&result.calculated)){status=MEMS_DIAG_BAD_REPLY;goto done;}
    result.source_used=has_source&&(p.kind==MEMS_INJ_SCHEDULED||p.kind==MEMS_INJ_DOUBLED||result.calculated.transient_active);
    *output=result;if(rpm_present)*rpm_present=rpm_known;
done:
    mems_unlock(info);
    return status;
}

mems_diagnostic_result mems_manager_injection_acquire_sample(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    bool have_previous,uint8_t previous,mems_injection_acquired* output,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    return acquire_sample_impl(info,kline,local_echo,profile,have_previous,previous,output,NULL,cancel,user);
}
mems_diagnostic_result mems_manager_injection_acquire_sample_ex(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    bool have_previous,uint8_t previous,mems_injection_acquired* output,bool* rpm_present,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    if(!rpm_present)return MEMS_DIAG_INVALID;
    return acquire_sample_impl(info,kline,local_echo,profile,have_previous,previous,output,rpm_present,cancel,user);
}
