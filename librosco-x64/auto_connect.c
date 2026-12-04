/* Engine auto-dispatch, source of truth Session 205
 * b5cd9b61bbaed6251f17559885481b1bd03f4380, memsinterface_dispatch.cpp.
 * Native existing transports reused; no historical function changed. */
#include "auto_connect.h"
#include "mems19_wakeup.h"
#include "mems2j_session.h"
#include "mems3_session.h"
#include "legacy_trace.h"
#include "native_trace_sink.h"
#include "session_timeouts_internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef struct trace_node {
    struct trace_node *next;
    mems_manager_trace_event event;
} trace_node;
struct mems_manager_auto_session {
    mems_manager_auto_identity identity;
    mems_info legacy;
    bool legacy_initialized;
    mems_manager_mems2j_session *j2;
    mems_manager_mems3_session *m3;
    mems_manager_auto_cancel_fn cancelled;
    mems_manager_auto_trace_fn trace;
    void *user;
    volatile LONG operation_state;
    mems_manager_transport_error last;
    bool has_last;
    uint32_t observed,last_attempted,last_success;
    bool capture_wire,has_wire,has_wire_tick;
    uint64_t last_wire_tick;
    mems_manager_wire_timing wire;
    uint64_t native_before;
    bool has_exchange_timing;
    mems_manager_exchange_timing exchange_timing;
    mems_manager_read_observation legacy_read[2],framed_read[256],mems3_fault_read;
    uint32_t probe_family;
    char probe_port[16];
    trace_node *trace_head,*trace_tail;
    bool has_raw_reply;
    mems_manager_raw_reply raw_reply;
    bool has_legacy_pair;
    mems_raw_frames legacy_pair;
    uint32_t legacy_pair_status;
    uint64_t trace_sequence,trace_dropped,trace_queued;
};
static bool cancelled_now(mems_manager_auto_session *s)
{
    if(InterlockedCompareExchange(&s->operation_state,0,0)==2)return true;
    if(s->cancelled&&s->cancelled(s->user)){
        /* Remember a cancellation even if a one-shot predicate resets.
         * The session remains cancelled until this operation finishes. */
        InterlockedCompareExchange(&s->operation_state,2,1);
        return true;
    }
    return InterlockedCompareExchange(&s->operation_state,0,0)==2;
}
static bool native_cancel(void *user)
{return cancelled_now((mems_manager_auto_session*)user);}
static uint64_t saturating_add(uint64_t a,uint64_t b)
{return b>UINT64_MAX-a?UINT64_MAX:a+b;}
static void capture_wire_event(mems_manager_auto_session *s,int direction,uint64_t tick,size_t length)
{
    mems_manager_wire_timing *w=&s->wire;
    if(!s->capture_wire||!length||(direction!=1&&direction!=2))return;
    if(s->has_wire_tick&&tick<s->last_wire_tick)w->flags|=MEMS_WIRE_NON_MONOTONIC;
    s->last_wire_tick=tick;s->has_wire_tick=true;
    s->observed|=MEMS_MANAGER_AUTO_CAP_WIRE_TRACE;
    if(direction==1){
        if(!(w->flags&MEMS_WIRE_HAS_TX))w->first_tx_ms=tick;
        w->last_tx_ms=tick;w->flags|=MEMS_WIRE_HAS_TX;
        w->tx_bytes=saturating_add(w->tx_bytes,(uint64_t)length);
        w->tx_events=saturating_add(w->tx_events,1);
    }else{
        if(!(w->flags&MEMS_WIRE_HAS_RX))w->first_rx_ms=tick;
        w->last_rx_ms=tick;w->flags|=MEMS_WIRE_HAS_RX;
        if((w->flags&MEMS_WIRE_HAS_TX)&&!(w->flags&MEMS_WIRE_HAS_RX_AFTER_TX)){
            w->first_rx_after_tx_ms=tick;w->flags|=MEMS_WIRE_HAS_RX_AFTER_TX;
        }
        w->rx_bytes=saturating_add(w->rx_bytes,(uint64_t)length);
        w->rx_events=saturating_add(w->rx_events,1);
    }
}
static void native_trace(void *user,int direction,uint64_t tick,
    const uint8_t *bytes,size_t length)
{
    mems_manager_auto_session *s=(mems_manager_auto_session*)user;
    size_t offset=0;
    if(!bytes||!length)return;
    capture_wire_event(s,direction,tick,length);
    while(offset<length){
        size_t n=length-offset;
        mems_manager_trace_event *event;
        if(n>MEMS_MANAGER_TRACE_BYTES)n=MEMS_MANAGER_TRACE_BYTES;
        const uint64_t sequence=++s->trace_sequence;
        trace_node *node=(trace_node*)calloc(1,sizeof(*node));
        if(!node){
            /* Resource exhaustion is reported, not an arbitrary FIFO cap.
             * Previously retained evidence remains intact. */
            s->trace_dropped=saturating_add(s->trace_dropped,1);
            offset+=n;continue;
        }
        event=&node->event;
        event->sequence=sequence;event->tick_ms=tick;
        event->dropped_total=s->trace_dropped;event->family=s->probe_family;
        memcpy(event->port,s->probe_port,sizeof(event->port));
        event->direction=(uint8_t)direction;event->length=(uint16_t)n;
        memcpy(event->bytes,bytes+offset,n);
        if(s->trace_tail)s->trace_tail->next=node;else s->trace_head=node;
        s->trace_tail=node;s->trace_queued=saturating_add(s->trace_queued,1);offset+=n;
    }
    if(s->trace)s->trace(s->user,direction,tick,bytes,length);
}
static void release_transport(mems_manager_auto_session *s)
{
    if(s->j2){mems_manager_mems2j_close(s->j2);s->j2=NULL;}
    if(s->m3){mems_manager_mems3_close(s->m3);s->m3=NULL;}
    if(s->legacy_initialized){mems_cleanup(&s->legacy);s->legacy_initialized=false;}
    memset(&s->identity,0,sizeof(s->identity));
}
static bool try_protocol(mems_manager_auto_session *s,
    const mems_manager_serial_adapter *a,mems_manager_auto_family family)
{
    bool ok=false,echo=false;uint8_t id[4]={0};
    mems_internal_trace_scope scope;
    if(cancelled_now(s))return false;
    s->probe_family=(uint32_t)family;
    memcpy(s->probe_port,a->port,sizeof(s->probe_port));
    if(family==MEMS_MANAGER_AUTO_ROSCO_1X||family==MEMS_MANAGER_AUTO_19){
        memset(&s->legacy,0,sizeof(s->legacy));
        mems_init(&s->legacy);s->legacy_initialized=true;
        mems_internal_trace_begin(&scope,&s->legacy,native_trace,s);
        if(s->legacy.mutex){
            if(family==MEMS_MANAGER_AUTO_ROSCO_1X){
                /* Opening COM alone is never a successful ECU connection. */
                ok=mems_connect(&s->legacy,a->device_path)&&!cancelled_now(s)&&
                    mems_init_link(&s->legacy,id);
            }else{
                ok=mems_manager_mems19_connect_identify(&s->legacy,a->device_path,
                    id,&echo,NULL,native_cancel,s);
            }
        }
        mems_internal_trace_end(&scope);
    }else if(family==MEMS_MANAGER_AUTO_2J){
        ok=mems_manager_mems2j_connect(a->device_path,&s->j2,
            native_cancel,native_trace,s,NULL);
    }else if(family==MEMS_MANAGER_AUTO_3){
        ok=mems_manager_mems3_connect(a->device_path,&s->m3,
            native_cancel,native_trace,s,NULL);
    }
    if(!ok||cancelled_now(s)){release_transport(s);return false;}
    s->identity.adapter=*a;s->identity.family=(uint32_t)family;
    if(family==MEMS_MANAGER_AUTO_ROSCO_1X||family==MEMS_MANAGER_AUTO_19){
        memcpy(s->identity.d0_id,id,sizeof(id));s->identity.has_d0_id=1;
        s->identity.local_echo=(uint8_t)echo;
    }
    return true;
}
static bool connect_impl(const char *preferred_device,uint8_t cable,
    mems_manager_auto_session **out_session,mems_manager_auto_cancel_fn cancelled,
    mems_manager_auto_trace_fn trace,void *user,mems_manager_auto_result *result)
{
    /* Build 322 order. A chipset hint is not proof of the physical cable;
     * explicit on-port selection below never attempts an incompatible cable. */
    static const mems_manager_auto_family rosco_first[]={MEMS_MANAGER_AUTO_ROSCO_1X,
        MEMS_MANAGER_AUTO_19,MEMS_MANAGER_AUTO_2J,MEMS_MANAGER_AUTO_3};
    static const mems_manager_auto_family kline_first[]={MEMS_MANAGER_AUTO_19,
        MEMS_MANAGER_AUTO_2J,MEMS_MANAGER_AUTO_3,MEMS_MANAGER_AUTO_ROSCO_1X};
    static const mems_manager_auto_family only_kline[]={MEMS_MANAGER_AUTO_19,
        MEMS_MANAGER_AUTO_2J,MEMS_MANAGER_AUTO_3};
    static const mems_manager_auto_family only_rosco[]={MEMS_MANAGER_AUTO_ROSCO_1X};
    mems_manager_serial_adapter manual={0};
    mems_manager_serial_adapter *adapters=NULL;size_t count=0,capacity=0;
    mems_manager_auto_session *s=NULL;
    mems_manager_auto_result status=MEMS_MANAGER_AUTO_INVALID;
    mems_manager_auto_result discovery_status=MEMS_MANAGER_AUTO_OK;
    size_t i,j;
    if(result)*result=status;
    if(!out_session)return false;
    *out_session=NULL;
    if(cancelled&&cancelled(user)){status=MEMS_MANAGER_AUTO_CANCELLED;goto done;}
    if(cable){
        /* An explicit, validated physical port/cable does not depend on
         * unrelated Windows device enumeration. The preferred-port
         * snapshot supplies optional metadata only. */
        const bool enumerated=mems_manager_list_serial_adapters(preferred_device,&manual,1,&count);
        if(cancelled&&cancelled(user)){status=MEMS_MANAGER_AUTO_CANCELLED;goto done;}
        if(!enumerated||!count||strcmp(manual.port,preferred_device)!=0){
            memset(&manual,0,sizeof(manual));
            manual.family=MEMS_MANAGER_ADAPTER_CONFIGURED;
        }
        snprintf(manual.port,sizeof(manual.port),"%s",preferred_device);
        snprintf(manual.device_path,sizeof(manual.device_path),"\\\\.\\%s",preferred_device);
        adapters=&manual;count=1;
    }else{
        bool enumerated=mems_manager_list_serial_adapters(preferred_device,NULL,0,&count);
        if(cancelled&&cancelled(user)){status=MEMS_MANAGER_AUTO_CANCELLED;goto done;}
        if(!enumerated){
            status=MEMS_MANAGER_AUTO_ENUMERATION_FAILED;goto done;
        }
        /* A growing snapshot is not an enumeration failure. Keep the
         * last successfully returned prefix if a later growth or refresh
         * fails. The list API leaves rows untouched on failure; realloc
         * failure leaves its original allocation valid. No guessed ports
         * are added. If no ECU answers, report the incomplete discovery
         * rather than claiming that all ports were tried. */
        size_t retained=0;
        while(count>capacity){
            mems_manager_serial_adapter *next;
            if(count>SIZE_MAX/sizeof(*next)){
                discovery_status=MEMS_MANAGER_AUTO_RESOURCE_FAILED;break;
            }
            next=(mems_manager_serial_adapter*)realloc(adapters,count*sizeof(*next));
            if(!next){discovery_status=MEMS_MANAGER_AUTO_RESOURCE_FAILED;break;}
            adapters=next;capacity=count;
            enumerated=mems_manager_list_serial_adapters(preferred_device,adapters,capacity,&count);
            if(cancelled&&cancelled(user)){status=MEMS_MANAGER_AUTO_CANCELLED;goto done;}
            if(!enumerated){
                discovery_status=MEMS_MANAGER_AUTO_ENUMERATION_FAILED;break;
            }
            retained=count<capacity?count:capacity;
        }
        if(discovery_status!=MEMS_MANAGER_AUTO_OK){
            if(!retained){status=discovery_status;goto done;}
            count=retained;
        }
    }
    if(cancelled&&cancelled(user)){status=MEMS_MANAGER_AUTO_CANCELLED;goto done;}
    if(!count){status=MEMS_MANAGER_AUTO_NO_PORT;goto done;}
    s=(mems_manager_auto_session*)calloc(1,sizeof(*s));
    if(!s){status=MEMS_MANAGER_AUTO_RESOURCE_FAILED;goto done;}
    s->cancelled=cancelled;s->trace=trace;s->user=user;
    /* Connection is one operation covering every attempted transport. */
    s->operation_state=1;
    status=discovery_status==MEMS_MANAGER_AUTO_OK?MEMS_MANAGER_AUTO_NO_ECU:discovery_status;
    for(i=0;i<count;++i){
        const mems_manager_auto_family *order=adapters[i].prefers_kline_first?kline_first:rosco_first;
        size_t protocols=4;
        if(cable){
            /* Canonical port is validated by the public entry point.
             * Ignore all other entries, even if preferred order changes. */
            if(strcmp(adapters[i].port,preferred_device)!=0)continue;
            order=cable==MEMS_MANAGER_CABLE_KLINE?only_kline:only_rosco;
            protocols=cable==MEMS_MANAGER_CABLE_KLINE?3u:1u;
        }
        for(j=0;j<protocols;++j){
            if(cancelled_now(s)){status=MEMS_MANAGER_AUTO_CANCELLED;goto done;}
            if(try_protocol(s,&adapters[i],order[j])){
                if(InterlockedExchange(&s->operation_state,0)==2){
                    status=MEMS_MANAGER_AUTO_CANCELLED;goto done;
                }
                *out_session=s;s=NULL;status=MEMS_MANAGER_AUTO_OK;goto done;
            }
        }
    }
    if(cancelled_now(s))status=MEMS_MANAGER_AUTO_CANCELLED;
done:
    if(s){
        release_transport(s);
        /* Failed connection returns no session from which to drain the
         * FIFO. Preserve its retained wire bytes in the existing opt-in
         * file when no external callback already received the events.
         * Successful connections keep the caller-owned FIFO contract. */
        if(!s->trace){
            for(const trace_node* node=s->trace_head;node;node=node->next)
                MEMS_NATIVE_TRACE_FALLBACK(node->event.direction,node->event.bytes,node->event.length);
        }
        mems_manager_clear_trace(s);free(s);
    }
    if(adapters!=&manual)free(adapters);
    if(result)*result=status;
    return status==MEMS_MANAGER_AUTO_OK;
}
bool mems_manager_auto_connect(const char *preferred_device,
    mems_manager_auto_session **out_session,mems_manager_auto_cancel_fn cancelled,
    mems_manager_auto_trace_fn trace,void *user,mems_manager_auto_result *result)
{
    return connect_impl(preferred_device,0,out_session,cancelled,trace,user,result);
}
/* Normalize the same lossless COM aliases accepted by serial_adapters.
 * Never redirect to another port or infer the physical cable. */
static bool canonical_port(const char *port,char out[16])
{
    unsigned n=0;
    if(!port)return false;
    while(*port==' '||*port=='\t')++port;
    if(strncmp(port,"\\\\.\\",4)==0)port+=4;
    if(strlen(port)<4||
       (port[0]!='C'&&port[0]!='c')||(port[1]!='O'&&port[1]!='o')||
       (port[2]!='M'&&port[2]!='m'))return false;
    port+=3;
    if(*port<'0'||*port>'9')return false;
    while(*port>='0'&&*port<='9'){
        if(n>6553u)return false;
        n=n*10u+(unsigned)(*port++-'0');
        if(n>65535u)return false;
    }
    while(*port==' '||*port=='\t')++port;
    if(*port||!n)return false;
    snprintf(out,16,"COM%u",n);
    return true;
}
bool mems_manager_auto_connect_on_port(const char *port,uint8_t cable,
    mems_manager_auto_session **out_session,mems_manager_auto_cancel_fn cancelled,
    mems_manager_auto_trace_fn trace,void *user,mems_manager_auto_result *result)
{
    char normalized[16];
    if(!out_session||!canonical_port(port,normalized)||
       (cable!=MEMS_MANAGER_CABLE_ROSCO&&cable!=MEMS_MANAGER_CABLE_KLINE)){
        if(out_session)*out_session=NULL;
        if(result)*result=MEMS_MANAGER_AUTO_INVALID;
        return false;
    }
    return connect_impl(normalized,cable,out_session,cancelled,trace,user,result);
}
mems_manager_auto_family mems_manager_get_session_family(const mems_manager_auto_session *s)
{return s?(mems_manager_auto_family)s->identity.family:MEMS_MANAGER_AUTO_UNKNOWN;}
bool mems_manager_get_session_identity(const mems_manager_auto_session *s,mems_manager_auto_identity *id)
{
    if(!s||!id||s->identity.family==MEMS_MANAGER_AUTO_UNKNOWN)return false;
    *id=s->identity;return true;
}
uint32_t mems_manager_get_session_capabilities(const mems_manager_auto_session *s)
{
    switch(mems_manager_get_session_family(s)){
    case MEMS_MANAGER_AUTO_ROSCO_1X:case MEMS_MANAGER_AUTO_19:
        return MEMS_MANAGER_AUTO_CAP_LEGACY_READ|MEMS_MANAGER_AUTO_CAP_DTC|
            MEMS_MANAGER_AUTO_CAP_KEEPALIVE|MEMS_MANAGER_AUTO_CAP_WIRE_TRACE;
    case MEMS_MANAGER_AUTO_2J:case MEMS_MANAGER_AUTO_3:
        return MEMS_MANAGER_AUTO_CAP_FRAMED_READ|MEMS_MANAGER_AUTO_CAP_DTC|
            MEMS_MANAGER_AUTO_CAP_KEEPALIVE|MEMS_MANAGER_AUTO_CAP_WIRE_TRACE;
    default:return 0;
    }
}
void mems_manager_disconnect_auto(mems_manager_auto_session *s)
{
    /* In particular, a callback must not free the live operation's session.
     * Owner-thread close only; rejected active close must be retried later. */
    if(s && InterlockedCompareExchange(&s->operation_state,3,0)==0){
        release_transport(s);mems_manager_clear_trace(s);free(s);
    }
}

static void record_status(mems_manager_auto_session *s,mems_manager_transport_status status)
{
    memset(&s->last,0,sizeof(s->last));
    s->last.family=s->identity.family;s->last.status=(uint32_t)status;s->has_last=true;
}
static bool native_exchange_timing(const mems_manager_auto_session *s,mems_manager_exchange_timing *out)
{
    return s->j2?mems_manager_mems2j_get_exchange_timing(s->j2,out):
        s->m3?mems_manager_mems3_get_exchange_timing(s->m3,out):false;
}
static bool begin_operation(mems_manager_auto_session *s,bool supported,bool valid,uint32_t capability)
{
    if(!s)return false;
    if(InterlockedCompareExchange(&s->operation_state,1,0)!=0)return false;
    s->has_wire=false;s->capture_wire=false;s->has_wire_tick=false;
    s->has_exchange_timing=false;s->native_before=0;
    memset(&s->wire,0,sizeof(s->wire));s->last_attempted=capability;s->last_success=0;
    if(!valid||!supported||cancelled_now(s)){
        record_status(s,!valid?MEMS_MANAGER_TRANSPORT_INVALID:
            !supported?MEMS_MANAGER_TRANSPORT_UNSUPPORTED:MEMS_MANAGER_TRANSPORT_CANCELLED);
        InterlockedExchange(&s->operation_state,0);return false;
    }
    mems_manager_exchange_timing prior;
    if(native_exchange_timing(s,&prior))s->native_before=prior.sequence;
    s->capture_wire=true;return true;
}
static bool finish_operation(mems_manager_auto_session *s,bool ok,bool native,ULONGLONG start)
{
    uint64_t elapsed=GetTickCount64()-start;bool was_cancelled=cancelled_now(s);
    /* Atomically close the cancellation window, including a late request. */
    if(InterlockedExchange(&s->operation_state,0)==2)was_cancelled=true;
    record_status(s,was_cancelled?MEMS_MANAGER_TRANSPORT_CANCELLED:
        ok?MEMS_MANAGER_TRANSPORT_OK:native?MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE:
        MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE);
    s->last.has_timing=1;s->last.duration_ms=elapsed>UINT32_MAX?UINT32_MAX:(uint32_t)elapsed;
    mems_manager_exchange_timing current;
    if(native&&native_exchange_timing(s,&current)&&current.sequence!=s->native_before){
        s->exchange_timing=current;s->has_exchange_timing=true;
    }
    /* The native last-transaction getter also exposes historical state.
     * Do not attribute it to a generic call which did not start a new
     * exchange. The generic failure/duration remain independently valid. */
    if(native&&s->has_exchange_timing){
        uint8_t neg=0;bool got=false;
        if(s->j2){
            mems_manager_mems2j_result r;
            got=mems_manager_mems2j_last_transaction(s->j2,&r,&neg,NULL);
            if(got)s->last.native_status=(uint32_t)r;
        }else if(s->m3){
            mems_manager_mems3_result r;
            got=mems_manager_mems3_last_transaction(s->m3,&r,&neg,NULL);
            if(got)s->last.native_status=(uint32_t)r;
        }
        s->last.has_native_status=(uint8_t)got;
        s->last.negative_response_code=got?neg:0;
    }
    s->capture_wire=false;s->has_wire=true;
    s->wire.host_duration_ms=s->last.duration_ms;
    if(ok&&!was_cancelled){s->last_success=s->last_attempted;s->observed|=s->last_success;}
    return ok&&!was_cancelled;
}
bool mems_manager_cancel_current(mems_manager_auto_session *s)
{
    LONG old;
    if(!s)return false;
    old=InterlockedCompareExchange(&s->operation_state,2,1);
    return old==1||old==2;
}
bool mems_manager_get_transport_error(const mems_manager_auto_session *s,mems_manager_transport_error *out)
{
    if(!s||!out||!s->has_last)return false;
    *out=s->last;return true;
}
bool mems_manager_get_response_timing(const mems_manager_auto_session *s,uint32_t *ms)
{
    if(!s||!ms||!s->has_last||!s->last.has_timing)return false;
    *ms=s->last.duration_ms;return true;
}
bool mems_manager_get_session_observations(const mems_manager_auto_session *s,mems_manager_session_observations *out)
{
    if(!s||!out||s->operation_state!=0||s->identity.family==MEMS_MANAGER_AUTO_UNKNOWN)return false;
    mems_manager_session_observations result={mems_manager_get_session_capabilities(s),s->observed,s->last_attempted,s->last_success};
    *out=result;return true;
}
bool mems_manager_get_wire_timing(const mems_manager_auto_session *s,mems_manager_wire_timing *out)
{
    if(!s||!out||s->operation_state!=0||!s->has_wire)return false;
    mems_manager_wire_timing result=s->wire;
    result.operation_status=s->last.status;*out=result;return true;
}
bool mems_manager_auto_get_exchange_timing(const mems_manager_auto_session *s,mems_manager_exchange_timing *out)
{
    if(!s||!out||s->operation_state!=0||!s->has_exchange_timing)return false;
    *out=s->exchange_timing;return true;
}
bool mems_manager_get_next_trace_event(mems_manager_auto_session *s,mems_manager_trace_event *out)
{
    if(!s||!out||!s->trace_head)return false;
    trace_node *node=s->trace_head;
    *out=node->event;
    out->dropped_total=s->trace_dropped;
    s->trace_head=node->next;
    if(!s->trace_head)s->trace_tail=NULL;
    free(node);if(s->trace_queued)--s->trace_queued;return true;
}
void mems_manager_clear_trace(mems_manager_auto_session *s)
{
    if(!s)return;
    while(s->trace_head){
        trace_node *node=s->trace_head;s->trace_head=node->next;free(node);
    }
    s->trace_tail=NULL;s->trace_dropped=0;s->trace_queued=0;
}
bool mems_manager_auto_get_trace_counts(const mems_manager_auto_session* s,
    uint64_t* sequence,uint64_t* queued,uint64_t* dropped)
{
    if(!s||s->operation_state!=0||!sequence||!queued||!dropped)return false;
    *sequence=s->trace_sequence;*queued=s->trace_queued;*dropped=s->trace_dropped;
    return true;
}
bool mems_manager_auto_get_framed_reply(const mems_manager_auto_session* s,
    mems_manager_framed_reply* out)
{
    mems_manager_framed_reply reply={0};
    if(!s||!out||s->operation_state!=0||!s->has_exchange_timing)return false;
    const bool got=s->j2?mems_manager_mems2j_get_last_reply(s->j2,&reply):
        s->m3?mems_manager_mems3_get_last_reply(s->m3,&reply):false;
    if(!got||reply.sequence!=s->exchange_timing.sequence||!reply.length||
       reply.length>sizeof(reply.bytes))return false;
    *out=reply;return true;
}
static void retain_raw_reply(mems_manager_auto_session *s,uint8_t service,uint8_t id,
    bool valid,const uint8_t *raw,size_t length)
{
    if(!valid){
        /* An error before any reported transmission cannot erase a
         * previously received reply. A real new wire attempt invalidates
         * it even on a partial write; never relabel it as this call's data. */
        if((s->wire.flags&MEMS_WIRE_HAS_TX)||
           (s->has_exchange_timing&&(s->exchange_timing.flags&MEMS_EXCHANGE_TX_COMPLETE)))
            s->has_raw_reply=false;
        return;
    }
    s->has_raw_reply=true;
    memset(&s->raw_reply,0,sizeof(s->raw_reply));
    s->raw_reply.family=s->identity.family;
    s->raw_reply.operation_status=s->last.status;
    s->raw_reply.service=service;s->raw_reply.id=id;
    s->raw_reply.length=(uint16_t)length;
    memcpy(s->raw_reply.bytes,raw,length);
}
bool mems_manager_auto_get_last_raw_reply(const mems_manager_auto_session *s,
    mems_manager_raw_reply *out)
{
    if(!s||!out||s->operation_state!=0||!s->has_raw_reply)return false;
    *out=s->raw_reply;return true;
}
/* The native receiver may have qualified a complete matching reply even
 * when its public call failed (deadline/cancellation). Recover only that
 * exact exchange's terminal positive payload; never promote the status
 * or reuse a previous operation's bytes. */
static bool recover_positive_read(const mems_manager_auto_session* s,uint8_t service,uint8_t id,
    uint8_t raw[MEMS_CODEC_MAX_PAYLOAD],size_t* length)
{
    mems_manager_framed_reply reply;
    if(!mems_manager_auto_get_framed_reply(s,&reply)||!reply.terminal||
       reply.requested_service!=service)return false;
    if(service==0x21u){
        if(reply.length<2u||reply.bytes[0]!=0x61u||reply.bytes[1]!=id)return false;
    }else if(service==0x18u){
        if(reply.length<1u||reply.bytes[0]!=0x58u)return false;
    }else return false;
    memcpy(raw,reply.bytes,reply.length);*length=reply.length;
    return true;
}
static void record_read(mems_manager_auto_session *s,mems_manager_read_observation *o,
    bool valid_reply,size_t length)
{
    o->attempts=saturating_add(o->attempts,1);
    o->last_status=s->last.status;o->last_native_status=s->last.native_status;
    o->has_native_status=s->last.has_native_status;o->negative_code=s->last.negative_response_code;
    o->last_payload_length=valid_reply?(uint16_t)length:0;
    if(valid_reply){
        o->positive=saturating_add(o->positive,1);
        /* A verified response remains an observation even when the public
         * call cannot publish it (capacity, cancellation or partial pair).
         * last_success still describes only successful public calls. */
        s->observed|=s->last_attempted;
        /* On 2J, a dedicated DTC read and measurement 21/19 are the same
         * request and response. Neither route may hide that evidence. */
        if(s->j2&&o==&s->framed_read[0x19u])
            s->observed|=MEMS_MANAGER_AUTO_CAP_FRAMED_READ|MEMS_MANAGER_AUTO_CAP_DTC;
        /* A legacy DTC octet is independent raw evidence, too: DTC0 at
         * 80/0D, DTC2 at 7D/05. No profile or complete pair is necessary.
         * Do not turn this observation into a successful DTC operation. */
        if((o==&s->legacy_read[0]&&length>offsetof(mems_data_frame_80,dtc0))||
           (o==&s->legacy_read[1]&&length>offsetof(mems_data_frame_7d,fault_code0)))
            s->observed|=MEMS_MANAGER_AUTO_CAP_DTC;
    }else {
        /* Native TIMEOUT/CANCELLED can coexist with a terminal negative
         * that was already received. Keep the actual operation status and
         * count the negative evidence independently; pending is not final. */
        mems_manager_framed_reply reply;
        const bool terminal_negative=mems_manager_auto_get_framed_reply(s,&reply)&&
            reply.terminal&&reply.length>=3u&&reply.bytes[0]==0x7Fu&&
            reply.bytes[1]==reply.requested_service&&reply.bytes[2]!=0x78u;
        if(terminal_negative){
            o->negative_code=reply.bytes[2];
            o->negative=saturating_add(o->negative,1);
        }else if(s->has_exchange_timing&&s->last.has_native_status&&
            ((s->identity.family==MEMS_MANAGER_AUTO_2J&&s->last.native_status==MEMS_MANAGER_2J_NEGATIVE_RESPONSE)||
             (s->identity.family==MEMS_MANAGER_AUTO_3&&s->last.native_status==MEMS_MANAGER_3_NEGATIVE_RESPONSE)))
            o->negative=saturating_add(o->negative,1);
        else o->other=saturating_add(o->other,1);
    }
}
bool mems_manager_auto_get_read_observation(const mems_manager_auto_session *s,
    uint8_t service,uint8_t id,mems_manager_read_observation *out)
{
    if(!s||!out||s->operation_state!=0)return false;
    const mems_manager_read_observation *o=NULL;
    if(s->legacy_initialized&&!id&&(service==0x80u||service==0x7Du))
        o=&s->legacy_read[service==0x7Du];
    else if((s->j2||s->m3)&&service==0x21u)o=&s->framed_read[id];
    else if(s->m3&&service==0x18u&&!id)o=&s->mems3_fault_read;
    if(!o)return false;
    *out=*o;return true;
}
/* Both paired public reads use the same receiver and observation path.
 * The historical output has no presence mask: preserve its full-layout
 * requirement, but never confuse a valid short packet with no response. */
static bool read_legacy_pair(mems_manager_auto_session *s,mems_raw_frames* frames,
    mems_legacy_measurements* decoded,bool require_full)
{
    mems_internal_trace_scope scope;
    const ULONGLONG start=GetTickCount64();
    mems_internal_trace_begin(&scope,&s->legacy,native_trace,s);
    const bool complete=mems_manager_rosco_read_partial(&s->legacy,
        s->identity.family==MEMS_MANAGER_AUTO_19,s->identity.local_echo!=0,frames,decoded);
    mems_internal_trace_end(&scope);
    const bool full=frames->frame80[0]>=sizeof(mems_data_frame_80)&&
        frames->frame7d[0]>=sizeof(mems_data_frame_7d);
    const bool ok=finish_operation(s,complete&&(!require_full||full),false,start);
    const bool have80=frames->frame80[0]!=0;
    /* Preserve the original paired evidence even when the old mems_data
     * ABI cannot represent missing fields or cancellation prevents
     * publication. Never overwrite the independent individual cache. */
    if(have80||frames->frame7d[0]){
        s->legacy_pair=*frames;
        s->legacy_pair_status=s->last.status;
        s->has_legacy_pair=true;
    }else if(s->wire.flags&MEMS_WIRE_HAS_TX){
        s->has_legacy_pair=false;
    }
    record_read(s,&s->legacy_read[0],have80,frames->frame80[0]);
    /* The receiver skips 7D if the first exchange is not coherent. */
    if(have80)
        record_read(s,&s->legacy_read[1],frames->frame7d[0]!=0,frames->frame7d[0]);
    return ok;
}
bool mems_manager_auto_get_last_legacy_pair(const mems_manager_auto_session* s,
    mems_raw_frames* frames,uint32_t* operation_status)
{
    if(!s||!frames||!operation_status||s->operation_state!=0||!s->has_legacy_pair)return false;
    *frames=s->legacy_pair;*operation_status=s->legacy_pair_status;return true;
}
bool mems_manager_auto_read_legacy(mems_manager_auto_session *s,mems_data *data)
{
    mems_raw_frames frames={0};
    mems_legacy_measurements decoded={0};
    if(!begin_operation(s,s&&s->legacy_initialized,data!=NULL,MEMS_MANAGER_AUTO_CAP_LEGACY_READ))return false;
    if(!read_legacy_pair(s,&frames,&decoded,true))return false;
    memcpy(data,&decoded.data,sizeof(*data));return true;
}
bool mems_manager_auto_read_legacy_partial(mems_manager_auto_session *s,
    mems_raw_frames* raw,mems_legacy_measurements* out)
{
    mems_raw_frames frames={0};
    mems_legacy_measurements decoded={0};
    if(!begin_operation(s,s&&s->legacy_initialized,raw&&out,MEMS_MANAGER_AUTO_CAP_LEGACY_READ))return false;
    const bool ok=read_legacy_pair(s,&frames,&decoded,false);
    /* Preserve the returned evidence even if the pair is incomplete or
     * the generic operation was cancelled after the exchange. */
    memcpy(raw,&frames,sizeof(*raw));memcpy(out,&decoded,sizeof(*out));
    return ok;
}
bool mems_manager_auto_read_legacy_frame(mems_manager_auto_session *s,uint8_t command,
    uint8_t* raw,size_t capacity,size_t* length)
{
    uint8_t tmp[255];size_t n=0;bool ok;ULONGLONG start;mems_internal_trace_scope scope;
    if(!begin_operation(s,s&&s->legacy_initialized,raw&&length&&capacity&&
        (command==MEMS_ReqData80||command==MEMS_ReqData7D),MEMS_MANAGER_AUTO_CAP_LEGACY_READ))return false;
    start=GetTickCount64();
    mems_internal_trace_begin(&scope,&s->legacy,native_trace,s);
    ok=mems_manager_rosco_read_frame(&s->legacy,s->identity.family==MEMS_MANAGER_AUTO_19,
        s->identity.local_echo!=0,command,tmp,sizeof(tmp),&n);
    mems_internal_trace_end(&scope);
    const bool malformed=ok&&(!n||n>sizeof(tmp)||tmp[0]!=n);
    const bool short_output=ok&&!malformed&&n>capacity;
    bool published=finish_operation(s,ok&&!malformed&&!short_output,false,start);
    if(short_output&&s->last.status!=MEMS_MANAGER_TRANSPORT_CANCELLED)
        s->last.status=MEMS_MANAGER_TRANSPORT_INVALID;
    record_read(s,&s->legacy_read[command==0x7Du],ok&&!malformed,n);
    retain_raw_reply(s,command,0,ok&&!malformed,tmp,n);
    if(!published)return false;
    memcpy(raw,tmp,n);*length=n;return true;
}
static bool auto_read_measurement_impl(mems_manager_auto_session *s,uint8_t id,
    uint8_t *raw,size_t capacity,size_t *length,mems_codec_measurements *metrics,
    mems_2j_full_measurements *full)
{
    uint8_t tmp[MEMS_CODEC_MAX_PAYLOAD]={0};size_t n=0;mems_codec_measurements m={0};
    mems_2j_full_measurements projected;
    bool ok;ULONGLONG start;
    if(!begin_operation(s,s&&(s->j2||s->m3),full||(raw&&length&&capacity>=2u),MEMS_MANAGER_AUTO_CAP_FRAMED_READ))return false;
    start=GetTickCount64();
    ok=s->j2?mems_manager_mems2j_read_measurement(s->j2,id,tmp,sizeof(tmp),&n,metrics?&m:NULL):
        mems_manager_mems3_read_measurement(s->m3,id,tmp,sizeof(tmp),&n,metrics?&m:NULL);
    const bool invalid_payload=ok && (n<2 || n>sizeof(tmp) || tmp[0]!=0x61 || tmp[1]!=id);
    /* A failed optional projection must not reject a valid raw response. */
    if(metrics&&(m.id!=id||m.count>MEMS_CODEC_MAX_METRICS)){
        memset(&m,0,sizeof(m));m.id=id;
    }
    /* Receive into a full-size private buffer. The caller only needs room
     * for the actual reply, not the theoretical maximum. */
    const bool short_output=ok&&!invalid_payload&&!full&&n>capacity;
    const bool projection_failed=full&&ok&&!invalid_payload&&
        !(s->j2?mems2j_decode_measurement_full(id,tmp,n,&projected):
            mems3_decode_measurement_full(id,tmp,n,&projected));
    bool published=finish_operation(s,ok&&!invalid_payload&&!short_output&&!projection_failed,true,start);
    if(!published&&s->last.status!=MEMS_MANAGER_TRANSPORT_CANCELLED){
        if(invalid_payload||projection_failed)s->last.status=MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE;
        else if(short_output)s->last.status=MEMS_MANAGER_TRANSPORT_INVALID;
    }
    const bool evidence=(ok&&!invalid_payload)||(!ok&&recover_positive_read(s,0x21u,id,tmp,&n));
    record_read(s,&s->framed_read[id],evidence,n);
    retain_raw_reply(s,0x21u,id,evidence,tmp,n);
    if(!published)return false;
    if(full)*full=projected;
    else {memcpy(raw,tmp,n);*length=n;if(metrics)*metrics=m;}
    return true;
}
bool mems_manager_auto_read_measurement(mems_manager_auto_session *s,uint8_t id,
    uint8_t *raw,size_t capacity,size_t *length,mems_codec_measurements *metrics)
{
    return auto_read_measurement_impl(s,id,raw,capacity,length,metrics,NULL);
}
bool mems_manager_auto_read_measurement_full(mems_manager_auto_session *s,uint8_t id,
    mems_2j_full_measurements *out)
{
    return auto_read_measurement_impl(s,id,NULL,0,NULL,NULL,out);
}
bool mems_manager_auto_read_faults(mems_manager_auto_session *s,uint8_t *raw,size_t capacity,size_t *length)
{
    uint8_t tmp[MEMS_CODEC_MAX_PAYLOAD]={0};size_t n=0;bool ok;ULONGLONG start;
    if(!begin_operation(s,s&&(s->j2||s->m3),raw&&length&&capacity>=(s&&s->m3?1u:2u),MEMS_MANAGER_AUTO_CAP_DTC))return false;
    start=GetTickCount64();
    ok=s->j2?mems_manager_mems2j_read_faults(s->j2,tmp,sizeof(tmp),&n):
        mems_manager_mems3_read_faults(s->m3,tmp,sizeof(tmp),&n);
    const bool invalid_payload=ok && (n<1 || n>sizeof(tmp) || (s->j2 && (n<2 || tmp[0]!=0x61 || tmp[1]!=0x19)) ||
              (s->m3 && tmp[0]!=0x58));
    /* Receive into a full-size private buffer. The caller only needs room
     * for the actual reply, not the theoretical maximum. */
    const bool short_output=ok&&!invalid_payload&&n>capacity;
    bool published=finish_operation(s,ok&&!invalid_payload&&!short_output,true,start);
    if(!published&&s->last.status!=MEMS_MANAGER_TRANSPORT_CANCELLED){
        if(invalid_payload)s->last.status=MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE;
        else if(short_output)s->last.status=MEMS_MANAGER_TRANSPORT_INVALID;
    }
    const uint8_t service=s->j2?0x21u:0x18u,id=s->j2?0x19u:0u;
    const bool evidence=(ok&&!invalid_payload)||(!ok&&recover_positive_read(s,service,id,tmp,&n));
    record_read(s,s->j2?&s->framed_read[0x19u]:&s->mems3_fault_read,evidence,n);
    retain_raw_reply(s,service,id,evidence,tmp,n);
    if(!published)return false;
    memcpy(raw,tmp,n);*length=n;return true;
}
bool mems_manager_auto_keepalive(mems_manager_auto_session *s)
{
    bool ok,native;ULONGLONG start;mems_internal_trace_scope scope;
    if(!begin_operation(s,s&&(s->legacy_initialized||s->j2||s->m3),true,MEMS_MANAGER_AUTO_CAP_KEEPALIVE))return false;
    start=GetTickCount64();native=s->j2||s->m3;
    if(s->j2)ok=mems_manager_mems2j_keepalive(s->j2);
    else if(s->m3)ok=mems_manager_mems3_keepalive(s->m3);
    else {
        mems_internal_trace_begin(&scope,&s->legacy,native_trace,s);
        if(s->identity.family==MEMS_MANAGER_AUTO_19)
            ok=mems_command_kline19(&s->legacy,MEMS_Heartbeat,s->identity.local_echo!=0,NULL);
        else ok=mems_heartbeat(&s->legacy);
        mems_internal_trace_end(&scope);
    }
    return finish_operation(s,ok,native,start);
}

bool mems_manager_get_session_timeouts(mems_manager_auto_session *s,mems_manager_session_timeouts *out)
{
    if(!s||!out||InterlockedCompareExchange(&s->operation_state,0,0)!=0)return false;
    if(s->j2)return mems_internal_2j_get_timeouts(s->j2,out);
    if(s->m3)return mems_internal_3_get_timeouts(s->m3,out);
    return s->legacy_initialized&&mems_internal_port_get_timeouts(s->legacy.sd,out,0);
}
bool mems_manager_set_session_timeouts(mems_manager_auto_session *s,const mems_manager_session_timeouts *in)
{
    if(!s||!in||InterlockedCompareExchange(&s->operation_state,0,0)!=0)return false;
    /* Legacy raw transfer counts are bounded by their int16_t return
     * type; framed receivers read at most 512 bytes and write at most
     * 257 (2J) or 260 (3). No arbitrary limits on milliseconds.
     * Synchronous driver calls may delay cancellation until they return. */
    const uint32_t max_read=(s->j2||s->m3)?512u:INT16_MAX;
    const uint32_t max_write=s->j2?MEMS_CODEC_MAX_PAYLOAD+2u:
        s->m3?MEMS_CODEC_MAX_PAYLOAD+5u:INT16_MAX;
    if(!mems_internal_timeouts_valid(in,max_read,max_write))return false;
    if(s->j2)return mems_internal_2j_set_timeouts(s->j2,in);
    if(s->m3)return mems_internal_3_set_timeouts(s->m3,in);
    return s->legacy_initialized&&!in->response_ms&&mems_internal_port_set_timeouts(s->legacy.sd,in);
}
