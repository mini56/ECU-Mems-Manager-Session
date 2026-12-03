#include "lucas5as_internal.h"
#include "native_trace_sink.h"

static bool usable(const mems_manager_lucas5as_session* s)
{
    return s&&!s->busy&&s->serial&&s->serial!=INVALID_HANDLE_VALUE;
}
static bool send_learning(mems_manager_lucas5as_session* s,uint8_t command)
{
    DWORD sent=0;
    const BOOL ok=WriteFile(s->serial,&command,1,&sent,NULL);
    if(sent==1u)MEMS_NATIVE_TRACE_FALLBACK(1,&command,1u);
    return ok&&sent==1u;
}

bool mems_manager_lucas5as_start_fob_learning(mems_manager_lucas5as_session* s)
{
    if(!usable(s)||!s->connected||s->learning_phase!=MEMS_5AS_LEARNING_IDLE)return false;
    s->learning_phase=MEMS_5AS_LEARNING_UNCERTAIN;
    if(!send_learning(s,0x5Fu))return false;
    s->learning_phase=MEMS_5AS_LEARNING_START_SENT;
    return true;
}
bool mems_manager_lucas5as_stop_fob_learning(mems_manager_lucas5as_session* s)
{
    if(!usable(s)||s->learning_phase==MEMS_5AS_LEARNING_IDLE)return false;
    s->learning_phase=MEMS_5AS_LEARNING_UNCERTAIN;
    if(!send_learning(s,0x6Fu))return false;
    s->learning_phase=MEMS_5AS_LEARNING_IDLE;
    return true;
}
bool mems_manager_lucas5as_get_learning_state(const mems_manager_lucas5as_session* s,uint8_t* phase)
{
    if(!s||!phase)return false;
    *phase=s->learning_phase;
    return true;
}
