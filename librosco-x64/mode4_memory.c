#include "mode4_memory.h"
#include "legacy_trace.h"
#include <string.h>

typedef struct memory_transport {
    mems_info* info;
    bool echo;
    mems_diagnostic_cancel_fn cancel;
    void* user;
} memory_transport;

static bool cancelled(const memory_transport* t)
{
    return t->cancel && t->cancel(t->user);
}

/* Read-only Mode 4 wire exchange derived from mappedinjection_helpers.inc.
 * For transition commands, the subsequent F0 reply proves the mode, not the
 * transition reply. No other command may be sent on an unconfirmed mode. */
static mems_diagnostic_result exchange(memory_transport* t,uint8_t command,
    uint8_t* payload,size_t expected,bool transition,bool word)
{
    uint8_t bytes[8];size_t n=0,echoes=t->echo?2u:1u;
    DWORD transferred=0;
    ULONGLONG start,last;
    const DWORD limit=word?120u:900u,quiet=word?12u:30u;
    if(cancelled(t))return MEMS_DIAG_CANCELLED;
    if(!PurgeComm(t->info->sd,PURGE_RXCLEAR))return MEMS_DIAG_IO_FAILED;
    if(cancelled(t))return MEMS_DIAG_CANCELLED;
    const BOOL wrote=WriteFile(t->info->sd,&command,1,&transferred,NULL);
    if(transferred==1)mems_internal_trace_bytes(t->info->sd,1,GetTickCount64(),&command,1);
    if(cancelled(t))return MEMS_DIAG_CANCELLED;
    if(!wrote||transferred!=1)return MEMS_DIAG_IO_FAILED;
    start=last=GetTickCount64();
    for(;;){
        uint8_t byte=0;ULONGLONG now=GetTickCount64();
        if(cancelled(t))return MEMS_DIAG_CANCELLED;
        if(n && now-last>=quiet)break;
        if(now-start>=limit)return transition&&n==0?MEMS_DIAG_OK:MEMS_DIAG_TIMEOUT;
        transferred=0;
        const BOOL ok=ReadFile(t->info->sd,&byte,1,&transferred,NULL);
        now=GetTickCount64();
        if(transferred==1)mems_internal_trace_bytes(t->info->sd,2,now,&byte,1);
        if(cancelled(t))return MEMS_DIAG_CANCELLED;
        if(!ok||transferred>1)return MEMS_DIAG_IO_FAILED;
        if(now-start>=limit)return transition&&n==0&&!transferred?MEMS_DIAG_OK:MEMS_DIAG_TIMEOUT;
        if(transferred){
            if(n==sizeof(bytes))return MEMS_DIAG_BAD_REPLY;
            bytes[n++]=byte;last=now;
        }else Sleep(1);
    }
    if(transition)return MEMS_DIAG_OK;
    if(n!=echoes+expected||bytes[0]!=command||bytes[echoes-1]!=command)
        return MEMS_DIAG_BAD_REPLY;
    if(expected)memcpy(payload,bytes+echoes,expected);
    return MEMS_DIAG_OK;
}

static mems_diagnostic_result mode(memory_transport* t,uint8_t wanted)
{
    uint8_t actual=0;
    mems_diagnostic_result r=exchange(t,0xF0u,&actual,1,false,false);
    if(r!=MEMS_DIAG_OK)return r;
    return actual==wanted?MEMS_DIAG_OK:MEMS_DIAG_WRONG_MODE;
}

static mems_diagnostic_result restore(memory_transport* t)
{
    uint8_t actual=0;
    /* Cancellation must not interrupt restoration. If mode cannot be read,
     * do not guess; require the caller to discard this session. */
    t->cancel=NULL;
    if(exchange(t,0xF0u,&actual,1,false,false)!=MEMS_DIAG_OK)
        return MEMS_DIAG_RESTORE_FAILED;
    if(actual==0x50u)return MEMS_DIAG_OK;
    if(actual==0x1Eu){
        (void)exchange(t,0xF5u,NULL,0,true,false);
        if(mode(t,0x14u)!=MEMS_DIAG_OK)return MEMS_DIAG_RESTORE_FAILED;
    }else if(actual!=0x14u)return MEMS_DIAG_RESTORE_FAILED;
    (void)exchange(t,0xF4u,NULL,0,true,false);
    return mode(t,0x50u)==MEMS_DIAG_OK?MEMS_DIAG_OK:MEMS_DIAG_RESTORE_FAILED;
}

mems_diagnostic_result mems_manager_mode4_read_ram(mems_info* info,bool local_echo,
    const mems_mode4_read_request* requests,size_t count,uint16_t* values,size_t capacity,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    mems_mode4_read_request input[MEMS_MODE4_MAX_READS];
    uint16_t output[MEMS_MODE4_MAX_READS];
    COMMTIMEOUTS saved,temporary={0};
    memory_transport t={info,local_echo,cancel,user};
    mems_diagnostic_result r=MEMS_DIAG_IO_FAILED;
    bool attempted=false,selected=false;
    uint8_t block=0;
    if(!info||!requests||!values||!count||count>MEMS_MODE4_MAX_READS||capacity<count)
        return MEMS_DIAG_INVALID;
    memcpy(input,requests,count*sizeof(*requests));
    for(size_t i=0;i<count;++i)
        if((input[i].width!=1u&&input[i].width!=2u)||
           (input[i].width==2u&&(input[i].address&1u)))return MEMS_DIAG_INVALID;
    if(cancelled(&t))return MEMS_DIAG_CANCELLED;
    if(!mems_lock(info))return MEMS_DIAG_IO_FAILED;
    if(!mems_is_connected(info)||!GetCommTimeouts(info->sd,&saved))goto done;
    temporary.ReadIntervalTimeout=1;
    temporary.ReadTotalTimeoutConstant=12;
    temporary.WriteTotalTimeoutConstant=60;
    if(SetCommTimeouts(info->sd,&temporary)){
        r=mode(&t,0x50u);
        if(r==MEMS_DIAG_OK){
            attempted=true;
            r=exchange(&t,0xF5u,NULL,0,true,false);
            if(r==MEMS_DIAG_OK)r=mode(&t,0x14u);
            if(r==MEMS_DIAG_OK)r=exchange(&t,0xC4u,NULL,0,true,false);
            if(r==MEMS_DIAG_OK)r=mode(&t,0x1Eu);
        }
        const ULONGLONG sampling_start=GetTickCount64();
        for(size_t i=0;r==MEMS_DIAG_OK&&i<count;++i){
            const uint8_t wanted=(uint8_t)(input[i].address>>8);
            uint8_t raw[2];
            if(GetTickCount64()-sampling_start>=2000u){r=MEMS_DIAG_TIMEOUT;break;}
            if(!selected||wanted!=block){
                r=exchange(&t,0xDCu,NULL,0,false,false);
                if(r==MEMS_DIAG_OK)r=exchange(&t,wanted,NULL,0,false,false);
                if(r!=MEMS_DIAG_OK)break;
                block=wanted;selected=true;
            }
            r=exchange(&t,(uint8_t)((input[i].address&0xFFu)>>1),raw,2,false,true);
            if(r==MEMS_DIAG_OK){
                const uint16_t word=(uint16_t)(raw[0]|((uint16_t)raw[1]<<8));
                output[i]=input[i].width==2u?word:(uint16_t)((word>>((input[i].address&1u)*8u))&0xFFu);
            }
        }
        if(r==MEMS_DIAG_OK&&cancelled(&t))r=MEMS_DIAG_CANCELLED;
        if(attempted&&restore(&t)!=MEMS_DIAG_OK)r=MEMS_DIAG_RESTORE_FAILED;
    }
    if(!SetCommTimeouts(info->sd,&saved))r=MEMS_DIAG_RESTORE_FAILED;
    if(r==MEMS_DIAG_OK&&cancel&&cancel(user))r=MEMS_DIAG_CANCELLED;
    if(r==MEMS_DIAG_OK)memmove(values,output,count*sizeof(*values));
done:
    mems_unlock(info);
    return r;
}
