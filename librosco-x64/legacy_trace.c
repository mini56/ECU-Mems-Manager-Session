#include "legacy_trace.h"
#ifdef ROSCO_BUILD_DLL
#include "manager_trace_io.h"
#endif
#if defined(_MSC_VER)
static __declspec(thread) mems_internal_trace_scope *current_scope;
#else
static __thread mems_internal_trace_scope *current_scope;
#endif
void mems_internal_trace_begin(mems_internal_trace_scope *scope,mems_info *info,mems_internal_trace_fn cb,void *user)
{
    if(!scope)return;
    for(mems_internal_trace_scope *active=current_scope;active;active=active->previous)
        if(active==scope)return; /* A duplicate begin must not create a cycle. */
    scope->info=info;scope->callback=cb;scope->user=user;
    scope->previous=current_scope;current_scope=scope;
}
void mems_internal_trace_end(mems_internal_trace_scope *scope)
{
    if(!scope)return;
    /* Unlink even an outer scope: its caller-owned storage may expire. */
    mems_internal_trace_scope **link=&current_scope;
    while(*link && *link!=scope)link=&(*link)->previous;
    if(*link){*link=scope->previous;scope->previous=NULL;}
}
void mems_internal_trace_bytes(HANDLE handle,int direction,uint64_t tick,const uint8_t *bytes,size_t n)
{
    mems_internal_trace_scope *scope=current_scope;
    if(!bytes||!n)return;
    /* Nested scopes may belong to different serial handles. The nearest
     * matching scope owns the event, even when it is not the top scope. */
    for(;scope;scope=scope->previous) {
        if(scope->info&&scope->info->sd==handle) {
            if(scope->callback)scope->callback(scope->user,direction,tick,bytes,n);
            return; /* auto-session owns its trace; no duplicate file records */
        }
    }
#ifdef ROSCO_BUILD_DLL
    /* The direct legacy ABI must keep Manager's opt-in raw file trace.
     * Synthetic test executables are built without ROSCO_BUILD_DLL. */
    if(direction==1||direction==2)
        ecu_trace_bytes(direction==1?"TX":"RX",bytes,n);
#endif
}
