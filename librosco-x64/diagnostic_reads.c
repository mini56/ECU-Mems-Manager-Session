#include "diagnostic_reads.h"
#include "legacy_trace.h"
#include <string.h>
#include <stdlib.h>

static bool stopped(mems_diagnostic_cancel_fn cancel,void* user)
{
    return cancel && cancel(user);
}

/* One bounded response, following Session 298's 350 ms idle / 750 ms
 * overall receive windows. A blocking single-byte read may finish after
 * the deadline; such a response is not published. Lock held by caller. */
static mems_diagnostic_result exchange_read(mems_info* info,uint8_t command,bool echo,
    uint8_t* response,uint8_t** dynamic_response,size_t capacity,size_t* length,mems_diagnostic_rx_fn receive,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    /* D1/D2 are not length-prefixed 80/7D packets. The caller's actual
     * buffer capacity and the established receive window are the bounds.
     * Drain an oversized response within that window rather than leaving
     * its remaining bytes to contaminate the next transaction. */
    size_t n=0,offset=echo?1u:0u,allocated=0;
    bool bad_echo=false,overflow=false,storage_failed=false;
    DWORD transferred=0;
    ULONGLONG start,last;
    if(stopped(cancel,user))return MEMS_DIAG_CANCELLED;
    if(!PurgeComm(info->sd,PURGE_RXCLEAR))return MEMS_DIAG_IO_FAILED;
    if(stopped(cancel,user))return MEMS_DIAG_CANCELLED;
    const BOOL wrote=WriteFile(info->sd,&command,1,&transferred,NULL);
    if(transferred==1)mems_internal_trace_bytes(info->sd,1,GetTickCount64(),&command,1);
    if(stopped(cancel,user))return MEMS_DIAG_CANCELLED;
    if(!wrote || transferred!=1)return MEMS_DIAG_IO_FAILED;
    start=last=GetTickCount64();
    for(;;){
        uint8_t byte=0;
        ULONGLONG now=GetTickCount64();
        if(stopped(cancel,user))return MEMS_DIAG_CANCELLED;
        if(now-start>=750u)return MEMS_DIAG_TIMEOUT;
        /* A command echo alone is not a complete response. Once reception
         * has started, allow the minimum reply to arrive within the
         * original absolute deadline, even across a long idle gap. */
        if((!n||n>=offset+2u)&&now-last>=350u)break;
        transferred=0;
        const BOOL read_ok=ReadFile(info->sd,&byte,1,&transferred,NULL);
        now=GetTickCount64();
        if(transferred==1){
            mems_internal_trace_bytes(info->sd,2,now,&byte,1);
            if(receive)receive(user,command,byte);
        }
        if(stopped(cancel,user))return MEMS_DIAG_CANCELLED;
        if(!read_ok || transferred>1)return MEMS_DIAG_IO_FAILED;
        if(now-start>=750u)return MEMS_DIAG_TIMEOUT;
        if(transferred){
            if(n<=offset&&byte!=command)bad_echo=true;
            if((response||dynamic_response)&&n>=offset){
                const size_t index=n-offset;
                if(index>=capacity)overflow=true;
                else if(!storage_failed){
                    /* A large caller capacity is not a request to allocate
                     * that entire amount. Grow only for received bytes;
                     * preserve atomic publication and drain on failure. */
                    if(dynamic_response&&index>=allocated){
                        size_t next=allocated?allocated:32u;
                        if(allocated)next=allocated>capacity-allocated?capacity:allocated*2u;
                        if(next>capacity)next=capacity;
                        uint8_t* expanded=(uint8_t*)realloc(*dynamic_response,next);
                        if(!expanded)storage_failed=true;
                        else {*dynamic_response=expanded;response=expanded;allocated=next;}
                    }
                    if(!storage_failed)response[index]=byte;
                }
            }
            if(n==SIZE_MAX)return MEMS_DIAG_BUFFER_TOO_SMALL;
            ++n;last=now;
        }else if((!n||n>=offset+2u)&&now-last>=350u)break;
        else Sleep(1);
    }
    if(n==0)return MEMS_DIAG_TIMEOUT;
    if(n<offset+2u || bad_echo)return MEMS_DIAG_BAD_REPLY;
    if(storage_failed)return MEMS_DIAG_IO_FAILED;
    if(overflow)return command==0xF0u?MEMS_DIAG_BAD_REPLY:MEMS_DIAG_BUFFER_TOO_SMALL;
    *length=n-offset;
    return MEMS_DIAG_OK;
}

static mems_diagnostic_result diagnostic_read(mems_info* info,bool echo,uint8_t command,
    uint8_t* reply,size_t capacity,size_t* length,uint8_t* mode,
    mems_diagnostic_rx_fn receive,mems_diagnostic_cancel_fn cancel,void* user)
{
    COMMTIMEOUTS saved,temporary={0};
    uint8_t mode_raw[2],*raw=NULL;size_t n=0;
    mems_diagnostic_result result=MEMS_DIAG_IO_FAILED;
    if(!info || (command!=0xF0u&&command!=0xD1u&&command!=0xD2u) ||
       (!receive&&(command==0xF0u ? !mode : (!reply || !length || capacity<2u))))
        return MEMS_DIAG_INVALID;
    if(stopped(cancel,user))return MEMS_DIAG_CANCELLED;
    /* Stage D1/D2 as bytes arrive; capacity is a publication bound, not
     * an allocation quota. No speculative allocation before transmission. */
    if(!mems_lock(info))return MEMS_DIAG_IO_FAILED;
    if(!mems_is_connected(info) || !GetCommTimeouts(info->sd,&saved))goto done;
    temporary.ReadIntervalTimeout=20;
    temporary.ReadTotalTimeoutConstant=120;
    temporary.ReadTotalTimeoutMultiplier=5;
    temporary.WriteTotalTimeoutConstant=120;
    temporary.WriteTotalTimeoutMultiplier=5;
    if(!stopped(cancel,user)){
        if(SetCommTimeouts(info->sd,&temporary)){
            result=exchange_read(info,0xF0u,echo,mode_raw,NULL,sizeof(mode_raw),&n,receive,cancel,user);
            if(result==MEMS_DIAG_OK){
                if(n!=2u)
                    result=MEMS_DIAG_BAD_REPLY;
                else if(command!=0xF0u){
                    /* Preserve direct F0 evidence even for unknown modes.
                     * D1/D2 still require the established normal mode. */
                    if(mode_raw[1]!=0x50u && mode_raw[1]!=0x14u && mode_raw[1]!=0x1Eu)
                        result=MEMS_DIAG_BAD_REPLY;
                    else if(mode_raw[1]!=0x50u)result=MEMS_DIAG_WRONG_MODE;
                    else result=exchange_read(info,command,echo,NULL,receive?NULL:&raw,capacity,&n,receive,cancel,user);
                }
            }
        }
        if(!SetCommTimeouts(info->sd,&saved))result=MEMS_DIAG_RESTORE_FAILED;
    }else result=MEMS_DIAG_CANCELLED;
    if(result!=MEMS_DIAG_RESTORE_FAILED && stopped(cancel,user))result=MEMS_DIAG_CANCELLED;
    if(result==MEMS_DIAG_OK&&!receive){
        if(command==0xF0u)*mode=mode_raw[1];
        else if(n>capacity)result=MEMS_DIAG_BUFFER_TOO_SMALL;
        else {memcpy(reply,raw,n);*length=n;}
    }
done:
    mems_unlock(info);
    free(raw);
    return result;
}

mems_diagnostic_result mems_manager_rosco_read_f0(mems_info* info,bool local_echo,
    uint8_t* mode,mems_diagnostic_cancel_fn cancel,void* user)
{
    return diagnostic_read(info,local_echo,0xF0u,NULL,0,NULL,mode,NULL,cancel,user);
}
mems_diagnostic_result mems_manager_rosco_read_d1(mems_info* info,bool local_echo,
    uint8_t* reply,size_t capacity,size_t* length,mems_diagnostic_cancel_fn cancel,void* user)
{
    return diagnostic_read(info,local_echo,0xD1u,reply,capacity,length,NULL,NULL,cancel,user);
}
mems_diagnostic_result mems_manager_rosco_read_d2(mems_info* info,bool local_echo,
    uint8_t* reply,size_t capacity,size_t* length,mems_diagnostic_cancel_fn cancel,void* user)
{
    return diagnostic_read(info,local_echo,0xD2u,reply,capacity,length,NULL,NULL,cancel,user);
}

mems_diagnostic_result mems_manager_rosco_read_diagnostic_wire(
    mems_info* info,bool local_echo,uint8_t command,mems_diagnostic_rx_fn receive,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    if(!receive)return MEMS_DIAG_INVALID;
    return diagnostic_read(info,local_echo,command,NULL,0,NULL,NULL,receive,cancel,user);
}
