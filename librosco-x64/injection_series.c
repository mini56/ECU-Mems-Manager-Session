#include "injection_series.h"

static bool series_cancelled(mems_diagnostic_cancel_fn cancel,void* user)
{
    return cancel&&cancel(user);
}

static mems_diagnostic_result acquire_series_impl(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_fn on_sample,
    mems_injection_series_ex_fn on_sample_ex,mems_injection_series_evidence_fn on_evidence,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered)
{
    mems_injection_profile p;
    uint32_t count=0;
    uint8_t previous=0;
    bool have_previous=false;
    mems_diagnostic_result status=MEMS_DIAG_OK;
    if(!info||!profile||(!on_sample&&!on_sample_ex&&!on_evidence)||!delivered||(!kline&&local_echo)||
       !samples)
        return MEMS_DIAG_INVALID;
    p=*profile;
    while(count<samples){
        mems_injection_acquired sample;
        if(series_cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
        bool rpm_present=true;
        mems_injection_evidence evidence;
        if(on_evidence){
            status=mems_manager_injection_acquire_evidence(info,kline,local_echo,&p,
                have_previous,previous,&evidence,cancel,user);
            if(status!=MEMS_DIAG_OK){
                if(evidence.present){(void)on_evidence(user,count,GetTickCount64(),&evidence,status);++count;}
                break;
            }
            sample=evidence.sample;
        }else{
            status=on_sample_ex?mems_manager_injection_acquire_sample_ex(info,kline,local_echo,&p,
                have_previous,previous,&sample,&rpm_present,cancel,user):
                mems_manager_injection_acquire_sample(info,kline,local_echo,&p,
                have_previous,previous,&sample,cancel,user);
            if(status!=MEMS_DIAG_OK)break;
        }
        /* Acquisition already succeeded and restored normal mode. Even a
         * transient cancellation must not erase the completed sample or
         * permit a further acquisition. Preserve the observed stop across
         * the callback, for all three interfaces. */
        const bool stop_after_sample=series_cancelled(cancel,user);
        have_previous=p.incremental&&sample.state_received&&sample.state_raw<=255u;
        previous=have_previous?(uint8_t)sample.state_raw:0;
        const uint64_t tick=GetTickCount64();
        const bool keep=on_evidence?on_evidence(user,count,tick,&evidence,status):on_sample_ex?on_sample_ex(user,count,tick,&sample,rpm_present):on_sample(user,count,tick,&sample);
        ++count;
        if(stop_after_sample||!keep||series_cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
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

mems_diagnostic_result mems_manager_injection_acquire_series(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_fn on_sample,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered)
{
    return acquire_series_impl(info,kline,local_echo,profile,samples,pause_ms,on_sample,NULL,NULL,cancel,user,delivered);
}
mems_diagnostic_result mems_manager_injection_acquire_series_ex(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_ex_fn on_sample,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered)
{
    return acquire_series_impl(info,kline,local_echo,profile,samples,pause_ms,NULL,on_sample,NULL,cancel,user,delivered);
}

mems_diagnostic_result mems_manager_injection_acquire_series_evidence(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    uint32_t samples,uint32_t pause_ms,mems_injection_series_evidence_fn on_evidence,
    mems_diagnostic_cancel_fn cancel,void* user,uint32_t* delivered)
{
    return acquire_series_impl(info,kline,local_echo,profile,samples,pause_ms,NULL,NULL,on_evidence,cancel,user,delivered);
}
