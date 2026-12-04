#include "injection_burst.h"
#include "mode4_transport_internal.h"
#include <stdlib.h>

static mems_diagnostic_result read_value(memory_transport* t,uint16_t address,bool byte,
    bool* selected,uint8_t* block,uint16_t* value,bool* received)
{
    *received=false;
    const uint8_t wanted=(uint8_t)(address>>8);
    uint8_t raw[2];
    mems_diagnostic_result r;
    if(!*selected||*block!=wanted){
        r=select_read_block(t,wanted);
        if(r!=MEMS_DIAG_OK)return r;
        *selected=true;*block=wanted;
    }
    r=exchange_word(t,(uint8_t)((address&255u)>>1),raw,received);
    if(*received){
        const uint16_t word=(uint16_t)(raw[0]|((uint16_t)raw[1]<<8));
        *value=byte?(uint16_t)((word>>((address&1u)*8u))&255u):word;
    }
    return r;
}

static mems_diagnostic_result acquire_burst_impl(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    mems_injection_burst_sample* samples,size_t capacity,size_t* written,
    bool* rpm_present,mems_injection_evidence* tail,mems_diagnostic_cancel_fn cancel,void* user)
{
    mems_injection_profile p;
    mems_injection_burst_sample* batch=NULL;
    size_t allocated=0;
    mems_injection_sample probe;
    uint8_t frame80[255];size_t length80=0;
    COMMTIMEOUTS saved,temporary={0};
    memory_transport t={info,local_echo,cancel,user};
    mems_diagnostic_result r=MEMS_DIAG_INVALID;
    size_t count=0;
    bool has_state,scheduled,attempted=false,have_previous=false;
    uint8_t previous=0;
    uint16_t rpm=0;bool rpm_known=false;
    uint8_t current=0;
    if(!info||!profile||!samples||!written||!capacity||capacity>SIZE_MAX/sizeof(*batch)||(!kline&&local_echo))return r;
    p=*profile;
    if(!mems_manager_injection_calculate_sample(&p,0,0,0,false,0,&probe))return r;
    has_state=p.kind==MEMS_INJ_ADDITIVE||p.kind==MEMS_INJ_ASYNC||p.kind==MEMS_INJ_CONDITIONAL;
    scheduled=p.kind==MEMS_INJ_SCHEDULED||p.kind==MEMS_INJ_DOUBLED;
    if(!p.base_address||(p.base_address&1u)||
       ((has_state||scheduled)?(!p.source_address||(p.source_address&1u)):p.source_address!=0)||
       (has_state?!p.state_address:p.state_address!=0)||
       (p.kind==MEMS_INJ_CONDITIONAL&&(p.state_address&1u)))return r;
    if(cancelled(&t))return MEMS_DIAG_CANCELLED;
    /* Extended evidence contracts retain completed samples on failure.
     * Their caller-owned nonoverlapping buffer needs no second allocation.
     * The historical atomic contract still requires private staging. */
    if(rpm_present){
        batch=samples;allocated=capacity;
    }else{
        allocated=capacity<64u?capacity:64u;
        batch=(mems_injection_burst_sample*)malloc(allocated*sizeof(*batch));
        if(!batch)return MEMS_DIAG_IO_FAILED;
    }
    if(!mems_lock(info)){if(!rpm_present)free(batch);return MEMS_DIAG_IO_FAILED;}
    r=mems_manager_rosco_read_f0(info,local_echo,&current,cancel,user);
    if(r!=MEMS_DIAG_OK)goto done;
    if(current!=0x50u){r=MEMS_DIAG_WRONG_MODE;goto done;}
    if(cancelled(&t)){r=MEMS_DIAG_CANCELLED;goto done;}
    /* RPM is metadata, including a real zero at standstill. Only 80 is
     * needed; never require an unrelated 7D or poll either during Mode 4. */
    if(!mems_manager_rosco_read_frame(info,kline,local_echo,0x80u,frame80,sizeof(frame80),&length80)){r=MEMS_DIAG_IO_FAILED;goto done;}
    if(!length80||length80>sizeof(frame80)||frame80[0]!=length80||
       (!rpm_present&&length80<3u)){r=MEMS_DIAG_BAD_REPLY;goto done;}
    rpm_known=length80>=3u;
    if(rpm_known)rpm=(uint16_t)(((uint16_t)frame80[1]<<8)|frame80[2]);
    if(tail&&rpm_known){tail->present=MEMS_INJ_EVIDENCE_RPM;tail->sample.rpm_before=rpm;}
    if(cancelled(&t)){r=MEMS_DIAG_CANCELLED;goto done;}
    r=MEMS_DIAG_IO_FAILED;
    if(!mems_is_connected(info)||!GetCommTimeouts(info->sd,&saved))goto done;
    temporary.ReadIntervalTimeout=1;temporary.ReadTotalTimeoutConstant=12;temporary.WriteTotalTimeoutConstant=60;
    if(SetCommTimeouts(info->sd,&temporary)){
        r=mode(&t,0x50u);
        if(r==MEMS_DIAG_OK){
            attempted=true;
            r=exchange(&t,0xF5u,NULL,0,true,false);
            if(r==MEMS_DIAG_OK)r=mode(&t,0x14u);
            if(r==MEMS_DIAG_OK)r=exchange(&t,0xC4u,NULL,0,true,false);
            if(r==MEMS_DIAG_OK)r=mode(&t,0x1Eu);
        }
        const ULONGLONG start=GetTickCount64();
        while(r==MEMS_DIAG_OK&&count<capacity&&GetTickCount64()-start<2000u){
            if(!rpm_present&&count==allocated){
                const size_t next=capacity-allocated<allocated?capacity:allocated*2u;
                mems_injection_burst_sample* expanded=(mems_injection_burst_sample*)realloc(batch,next*sizeof(*batch));
                if(!expanded){r=MEMS_DIAG_IO_FAILED;break;}
                batch=expanded;allocated=next;
                if(GetTickCount64()-start>=2000u)break;
            }
            mems_injection_burst_sample item={0};
            mems_injection_acquired* s=&item.sample;
            bool selected=false;
            uint8_t block=0;
            s->rpm_before=rpm;
            if(tail){memset(tail,0,sizeof(*tail));tail->sample.rpm_before=rpm;tail->present=rpm_known?MEMS_INJ_EVIDENCE_RPM:0;}
            bool received=false;
            if(has_state){
                r=read_value(&t,p.state_address,p.kind!=MEMS_INJ_CONDITIONAL,&selected,&block,&s->state_raw,&received);
                if(received){
                    s->state_received=1u;
                    if(tail){tail->sample=*s;tail->present|=MEMS_INJ_EVIDENCE_STATE;}
                }
                if(r!=MEMS_DIAG_OK)break;
            }
            /* A documented source is raw evidence even when inactive. */
            if(has_state||scheduled){
                r=read_value(&t,p.source_address,false,&selected,&block,&s->source_raw,&received);
                if(received){
                    s->source_received=1u;
                    if(tail){tail->sample=*s;tail->present|=MEMS_INJ_EVIDENCE_SOURCE;}
                }
                if(r!=MEMS_DIAG_OK)break;
            }
            r=read_value(&t,p.base_address,false,&selected,&block,&s->base_raw,&received);
            if(!received)break;
            if(tail){tail->sample=*s;tail->present|=MEMS_INJ_EVIDENCE_BASE;}
            if(!mems_manager_injection_calculate_sample(&p,s->base_raw,s->source_raw,s->state_raw,have_previous,previous,&s->calculated)){
                if(r==MEMS_DIAG_OK)r=MEMS_DIAG_BAD_REPLY;
                break;
            }
            s->source_used=s->source_received&&(scheduled||s->calculated.transient_active);
            if(p.incremental&&has_state){previous=(uint8_t)s->state_raw;have_previous=true;}
            if(!rpm_present){
                if(r!=MEMS_DIAG_OK)break;
                if(cancelled(&t)){r=MEMS_DIAG_CANCELLED;break;}
            }
            item.tick_ms=GetTickCount64();batch[count++]=item;
            if(tail)memset(tail,0,sizeof(*tail));
            if(r!=MEMS_DIAG_OK)break;
            if(rpm_present&&cancelled(&t)){r=MEMS_DIAG_CANCELLED;break;}
            if(count<capacity&&GetTickCount64()-start<2000u)Sleep(8u);
        }
        if(r==MEMS_DIAG_OK&&cancelled(&t))r=MEMS_DIAG_CANCELLED;
        if(attempted&&r!=MEMS_DIAG_RESTORE_FAILED&&restore(&t)!=MEMS_DIAG_OK)r=MEMS_DIAG_RESTORE_FAILED;
    }
    if(!SetCommTimeouts(info->sd,&saved))r=MEMS_DIAG_RESTORE_FAILED;
    if(r==MEMS_DIAG_OK&&cancel&&cancel(user))r=MEMS_DIAG_CANCELLED;
    if(r==MEMS_DIAG_OK&&!count)r=MEMS_DIAG_TIMEOUT;
    if(r==MEMS_DIAG_OK||rpm_present){
        if(!rpm_present&&count)memcpy(samples,batch,count*sizeof(*samples));
        *written=count;
        if(rpm_present)*rpm_present=rpm_known;
    }
done:
    /* A valid RPM preflight remains evidence even when cancellation or
     * timeout configuration prevents entering Mode 4. Both extended
     * interfaces expose the independent presence, not a fabricated zero. */
    if(rpm_present)*rpm_present=rpm_known;
    mems_unlock(info);
    if(!rpm_present)free(batch);
    return r;
}

mems_diagnostic_result mems_manager_injection_acquire_burst(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    mems_injection_burst_sample* samples,size_t capacity,size_t* written,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    return acquire_burst_impl(info,kline,local_echo,profile,samples,capacity,written,NULL,NULL,cancel,user);
}
mems_diagnostic_result mems_manager_injection_acquire_burst_ex(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    mems_injection_burst_sample* samples,size_t capacity,size_t* written,bool* rpm_present,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    if(!written||!rpm_present)return MEMS_DIAG_INVALID;
    *written=0;*rpm_present=false;
    return acquire_burst_impl(info,kline,local_echo,profile,samples,capacity,written,rpm_present,NULL,cancel,user);
}

mems_diagnostic_result mems_manager_injection_acquire_burst_evidence(
    mems_info* info,bool kline,bool local_echo,const mems_injection_profile* profile,
    mems_injection_burst_sample* samples,size_t capacity,size_t* written,bool* rpm_present,
    mems_injection_evidence* tail,mems_diagnostic_cancel_fn cancel,void* user)
{
    if(!written||!rpm_present||!tail)return MEMS_DIAG_INVALID;
    *written=0;*rpm_present=false;memset(tail,0,sizeof(*tail));
    return acquire_burst_impl(info,kline,local_echo,profile,samples,capacity,written,rpm_present,tail,cancel,user);
}
