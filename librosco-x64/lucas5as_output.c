#include "lucas5as_internal.h"
#include "native_trace_sink.h"

static bool send_output_byte(mems_manager_lucas5as_session* s,uint8_t command)
{
    DWORD sent=0;
    const BOOL ok=WriteFile(s->serial,&command,1,&sent,NULL);
    if(sent==1u)MEMS_NATIVE_TRACE_FALLBACK(1,&command,1u);
    return ok&&sent==1u;
}

bool mems_manager_lucas5as_pulse_output(mems_manager_lucas5as_session* s,int output,
    mems_manager_lucas5as_cancel_fn cancel,void* user,mems_manager_lucas5as_pulse_result* report)
{
    mems_manager_lucas5as_pulse_result r={0};
    uint8_t start=0,stop=0;
    if(!s||!report||!s->connected||s->busy||s->learning_phase!=MEMS_5AS_LEARNING_IDLE||!s->serial||s->serial==INVALID_HANDLE_VALUE||
       !mems_manager_lucas5as_output_test_commands(output,&start,&stop))return false;
    s->busy=true;
    if(cancel&&cancel(user)){r.cancelled=1u;goto done;}
    r.start_attempted=1u;
    r.start_sent=send_output_byte(s,start);
    if(r.start_sent){
        const ULONGLONG began=GetTickCount64();
        for(;;){
            if(cancel&&cancel(user)){r.cancelled=1u;break;}
            const ULONGLONG elapsed=GetTickCount64()-began;
            if(elapsed>=900u)break;
            const DWORD left=(DWORD)(900u-elapsed);
            Sleep(left>25u?25u:left);
        }
    }
    /* STOP is mandatory after any START attempt, even if its write failed.
     * No status poll, no retry and no cancellation may postpone this STOP. */
    r.stop_attempted=1u;
    r.stop_sent=send_output_byte(s,stop);
    if(!r.start_sent||!r.stop_sent)s->connected=false;
    if(cancel&&cancel(user))r.cancelled=1u;
done:
    s->busy=false;
    *report=r;
    return r.start_sent&&r.stop_sent&&!r.cancelled;
}
