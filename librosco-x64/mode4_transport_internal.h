#ifndef MEMS_MANAGER_MODE4_TRANSPORT_INTERNAL_H
#define MEMS_MANAGER_MODE4_TRANSPORT_INTERNAL_H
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
static mems_diagnostic_result exchange_impl(memory_transport* t,uint8_t command,
    uint8_t* payload,size_t expected,bool transition,bool word,bool* qualified)
{
    uint8_t bytes[8];size_t n=0,echoes=t->echo?2u:1u;
    DWORD transferred=0;
    ULONGLONG start,last;
    const DWORD limit=word?120u:900u,quiet=word?12u:30u;
    /* Only the word evidence path may settle an already transmitted
     * request after cancellation. No additional command is sent here.
     * The same absolute deadline, echo and quiet checks still apply. */
    bool stopped=false;
    if(qualified)*qualified=false;
    if(cancelled(t))return MEMS_DIAG_CANCELLED;
    if(!PurgeComm(t->info->sd,PURGE_RXCLEAR))return MEMS_DIAG_IO_FAILED;
    if(cancelled(t))return MEMS_DIAG_CANCELLED;
    const BOOL wrote=WriteFile(t->info->sd,&command,1,&transferred,NULL);
    if(transferred==1)mems_internal_trace_bytes(t->info->sd,1,GetTickCount64(),&command,1);
    stopped=cancelled(t);
    if(stopped&&!qualified)return MEMS_DIAG_CANCELLED;
    if(!wrote||transferred!=1)return stopped?MEMS_DIAG_CANCELLED:MEMS_DIAG_IO_FAILED;
    start=last=GetTickCount64();
    for(;;){
        uint8_t byte=0;ULONGLONG now=GetTickCount64();
        stopped=stopped||cancelled(t);
        if(stopped&&!qualified)return MEMS_DIAG_CANCELLED;
        /* Every non-transition exchange has an exact expected length:
         * mode reply, DC acknowledgement, selector acknowledgement and
         * word. A gap before that length cannot delimit a complete reply.
         * Keep the original deadline and require the quiet delimiter
         * after completion to reject excess bytes. Transition replies
         * retain their existing quiet-delimited, mode-verified contract. */
        if(n && (transition||n>=echoes+expected) && now-last>=quiet)break;
        if(now-start>=limit)return stopped?MEMS_DIAG_CANCELLED:
            transition&&n==0?MEMS_DIAG_OK:MEMS_DIAG_TIMEOUT;
        transferred=0;
        const BOOL ok=ReadFile(t->info->sd,&byte,1,&transferred,NULL);
        now=GetTickCount64();
        if(transferred==1)mems_internal_trace_bytes(t->info->sd,2,now,&byte,1);
        stopped=stopped||cancelled(t);
        if(stopped&&!qualified)return MEMS_DIAG_CANCELLED;
        if(!ok||transferred>1)return stopped?MEMS_DIAG_CANCELLED:MEMS_DIAG_IO_FAILED;
        if(now-start>=limit)return stopped?MEMS_DIAG_CANCELLED:
            transition&&n==0&&!transferred?MEMS_DIAG_OK:MEMS_DIAG_TIMEOUT;
        if(transferred){
            if(n==sizeof(bytes))return stopped?MEMS_DIAG_CANCELLED:MEMS_DIAG_BAD_REPLY;
            bytes[n++]=byte;last=now;
        }else Sleep(1);
    }
    if(transition)return MEMS_DIAG_OK;
    if(n!=echoes+expected||bytes[0]!=command||bytes[echoes-1]!=command)
        return stopped?MEMS_DIAG_CANCELLED:MEMS_DIAG_BAD_REPLY;
    if(expected)memcpy(payload,bytes+echoes,expected);
    if(qualified)*qualified=true;
    return stopped?MEMS_DIAG_CANCELLED:MEMS_DIAG_OK;
}
static mems_diagnostic_result exchange(memory_transport* t,uint8_t command,
    uint8_t* payload,size_t expected,bool transition,bool word)
{
    return exchange_impl(t,command,payload,expected,transition,word,NULL);
}
static mems_diagnostic_result exchange_word(memory_transport* t,uint8_t command,
    uint8_t raw[2],bool* qualified)
{
    return exchange_impl(t,command,raw,2,false,true,qualified);
}

/* DC is a two-byte stateful operation. Once DC is accepted, the next
 * byte is an argument, not an ordinary command. Do not let cancellation
 * split a confirmed pair. If either exchange fails, the parser state is
 * uncertain: never send F0 or a guessed second byte as a recovery probe. */
static mems_diagnostic_result select_read_block(memory_transport* t,uint8_t block)
{
    if(cancelled(t))return MEMS_DIAG_CANCELLED;
    memory_transport pair=*t;
    pair.cancel=NULL;
    if(exchange(&pair,0xDCu,NULL,0,false,false)!=MEMS_DIAG_OK)
        return MEMS_DIAG_RESTORE_FAILED;
    if(exchange(&pair,block,NULL,0,false,false)!=MEMS_DIAG_OK)
        return MEMS_DIAG_RESTORE_FAILED;
    return cancelled(t)?MEMS_DIAG_CANCELLED:MEMS_DIAG_OK;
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

#endif
