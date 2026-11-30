#include "injection_series.h"

static bool series_cancelled(mems_diagnostic_cancel_fn cancel,void* user)
{
    return cancel&&cancel(user);
}

mems_diagnostic_result mems_manager_injection_acquire_series(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_fn on_sample,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered)
{
    mems_injection_profile p;
    uint32_t count=0;
    uint8_t previous=0;
    bool have_previous=false;
    mems_diagnostic_result status=MEMS_DIAG_OK;
    if(!info||!profile||!on_sample||!delivered||(!kline&&local_echo)||
       !samples||samples>MEMS_INJECTION_MAX_SERIES||pause_ms>1000u)
        return MEMS_DIAG_INVALID;
    p=*profile;
    while(count<samples){
        mems_injection_acquired sample;
        if(series_cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
        status=mems_manager_injection_acquire_sample(info,kline,local_echo,&p,
            have_previous,previous,&sample,cancel,user);
        if(status!=MEMS_DIAG_OK)break;
        if(series_cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
        have_previous=p.incremental&&sample.state_received&&sample.state_raw<=255u;
        previous=have_previous?(uint8_t)sample.state_raw:0;
        const bool keep=on_sample(user,count,GetTickCount64(),&sample);
        ++count;
        if(!keep||series_cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
        if(count==samples)break;
        const uint64_t began=GetTickCount64();
        while(GetTickCount64()-began<pause_ms){
            if(series_cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
            const uint64_t elapsed=GetTickCount64()-began;
            if(elapsed>=pause_ms)break;
            const uint32_t left=(uint32_t)(pause_ms-elapsed);
            Sleep(left>10u?10u:left);
        }
        if(status!=MEMS_DIAG_OK)break;
    }
    *delivered=count;
    return status;
}
