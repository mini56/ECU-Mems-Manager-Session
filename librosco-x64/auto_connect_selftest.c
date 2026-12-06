/* Deterministic dispatcher tests. All hardware-facing calls replaced. */
#include "auto_connect.h"
#include "mems19_wakeup.h"
#include "mems2j_session.h"
#include "mems3_session.h"
#include "legacy_trace.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static int failures;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"AUTO_CONNECT_FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
static struct {
    unsigned count,logs[32],n,live,closed,cancel_after;
    unsigned success_family,success_port;
    unsigned enumeration_calls,fail_enumeration_at,cancel_enumeration_at;
    bool enumeration_grows,enumeration_cancel_seen;
    unsigned enumeration_growth_stop;
    unsigned realloc_calls,fail_realloc_at;
    bool kline,enumeration_error,pulse_native,pulse_observed,probe_trace,cancel_after_link;
} g;
static void reset(void){memset(&g,0,sizeof(g));g.count=1;}
static unsigned port_no(const char *p){return strstr(p,"COM2")?2:1;}
static bool log_attempt(unsigned f,const char *p){
    unsigned port=port_no(p);CHECK(g.live==0);g.logs[g.n++]=port*100+f;
    return g.success_family==f&&g.success_port==port;
}
static bool fake_list(const char *preferred,mems_manager_serial_adapter *out,size_t cap,size_t *total){
    (void)preferred;++g.enumeration_calls;
    if(g.enumeration_error||g.fail_enumeration_at==g.enumeration_calls)return false;
    unsigned growth=g.enumeration_calls-1;
    if(g.enumeration_growth_stop&&growth>g.enumeration_growth_stop)growth=g.enumeration_growth_stop;
    *total=g.count+(g.enumeration_grows?growth:0);
    for(size_t i=0;i<*total&&i<cap;++i){
        memset(out+i,0,sizeof(*out));snprintf(out[i].port,sizeof(out[i].port),"COM%u",(unsigned)i+1);
        snprintf(out[i].device_path,sizeof(out[i].device_path),"\\\\.\\COM%u",(unsigned)i+1);
        out[i].prefers_kline_first=(uint8_t)g.kline;
    }return true;
}
static void fake_init(mems_info *i){i->mutex=(HANDLE)(uintptr_t)1;i->sd=INVALID_HANDLE_VALUE;}
static bool legacy_reply;
static const uint8_t *test_d0_id;
static bool fake_connect(mems_info *i,const char *p){
    legacy_reply=log_attempt(1,p);i->sd=(HANDLE)(uintptr_t)2;++g.live;return true;
}
static bool fake_link(mems_info *i,uint8_t *id){
    if(g.probe_trace){
        const uint8_t bytes[]={1,0xA5};
        mems_internal_trace_bytes(i->sd,1,1,bytes,1);
        mems_internal_trace_bytes(i->sd,2,2,bytes+1,1);
        if(g.cancel_after_link)g.cancel_after=g.n;
    }
    if(test_d0_id)memcpy(id,test_d0_id,4);else memset(id,0x42,4);return legacy_reply;
}
static void fake_cleanup(mems_info *i){
    if(i->sd!=INVALID_HANDLE_VALUE){--g.live;++g.closed;}i->sd=INVALID_HANDLE_VALUE;i->mutex=NULL;
}
static bool fake19(mems_info *i,const char *p,uint8_t *id,bool *echo,
    mems_manager_mems19_wakeup_result *r,mems_manager_mems19_cancel_fn cb,void *user){
    (void)r;(void)cb;(void)user;if(!log_attempt(19,p))return false;
    i->sd=(HANDLE)(uintptr_t)2;++g.live;if(test_d0_id)memcpy(id,test_d0_id,4);else memset(id,0x19,4);*echo=true;return true;
}
static bool fake2(const char *p,mems_manager_mems2j_session **s,
    mems_manager_mems2j_cancel_fn cb,mems_manager_mems2j_trace_fn tr,void *u,mems_manager_mems2j_result *r){
    (void)r;bool ok=log_attempt(20,p);
    if(g.probe_trace&&tr){
        const uint8_t bytes[]={20,0xA5};
        tr(u,1,3,bytes,1);tr(u,2,4,bytes+1,1);
    }
    if(g.pulse_native&&cb&&cb(u))return false;
    if(!ok)return false;
    *s=(mems_manager_mems2j_session*)(uintptr_t)3;++g.live;return true;
}
static bool fake3(const char *p,mems_manager_mems3_session **s,
    mems_manager_mems3_cancel_fn cb,mems_manager_mems3_trace_fn tr,void *u,mems_manager_mems3_result *r){
    (void)cb;(void)r;
    const bool ok=log_attempt(30,p);
    if(g.probe_trace&&tr){
        const uint8_t bytes[]={30,0xA5};
        tr(u,1,5,bytes,1);tr(u,2,6,bytes+1,1);
    }
    if(!ok)return false;
    *s=(mems_manager_mems3_session*)(uintptr_t)4;++g.live;return true;
}
static mems_manager_auto_session *active;
static bool cancel_in_read,fail_read,close_in_read,bad_measurement,bad_projection,partial_faults,header_only_faults;
static unsigned pair_calls,pair_missing;
static bool pair_short,pair_report_tx;
static bool fake_partial(mems_info* i,bool kline,bool echo,mems_raw_frames* raw,mems_legacy_measurements* out)
{
    (void)i;CHECK(kline==(g.success_family==19)&&echo==kline);++pair_calls;
    memset(raw,0,sizeof(*raw));memset(out,0,sizeof(*out));
    if(pair_report_tx){const uint8_t cmd=0x80;mems_internal_trace_bytes(i->sd,1,GetTickCount64(),&cmd,1);}
    if(pair_missing!=2&&!fail_read){
        const uint16_t rpm=pair_short?0x1234u:1234u;
        raw->frame80[0]=pair_short?3u:(uint8_t)sizeof(mems_data_frame_80);
        raw->frame80[1]=(uint8_t)(rpm>>8);raw->frame80[2]=(uint8_t)rpm;
        out->data.engine_rpm=rpm;
        memset(out->present+offsetof(mems_data,engine_rpm),1,sizeof(out->data.engine_rpm));
        if(!pair_missing)raw->frame7d[0]=pair_short?1u:(uint8_t)sizeof(mems_data_frame_7d);
    }
    if(close_in_read)mems_manager_disconnect_auto(active);
    if(cancel_in_read)CHECK(mems_manager_cancel_current(active));
    return pair_missing==0&&!fail_read;
}
static unsigned raw_calls;
static bool raw_report_tx,raw_no_tx;
static uint8_t raw_length,raw_command;
static bool fake_raw_frame(mems_info* i,bool kline,bool echo,uint8_t command,
    uint8_t* raw,size_t capacity,size_t* length)
{
    (void)i;CHECK(kline==(g.success_family==19)&&echo==kline&&capacity==255);
    ++raw_calls;raw_command=command;
    if(raw_no_tx)return false;
    if(raw_report_tx)mems_internal_trace_bytes(i->sd,1,GetTickCount64(),&command,1);
    raw[0]=raw_length;
    for(unsigned k=1;k<raw_length;++k)raw[k]=(uint8_t)(k^command);
    *length=raw_length;
    if(cancel_in_read)CHECK(mems_manager_cancel_current(active));
    return !fail_read;
}
static bool fake_heartbeat(mems_info *i){(void)i;return true;}
static bool fake19_cmd(mems_info *i,uint8_t cmd,bool echo,uint8_t *reply){
    (void)i;(void)reply;CHECK(echo&&cmd==MEMS_Heartbeat);return true;
}
static uint64_t fake_exchange_sequence;
static bool native_abort_after_reply,native_stale_reply,native_wrong_reply,native_negative_after_reply;
static bool native_no_tx,native_zero_byte_exchange;
static uint8_t native_cached_raw[255],native_cached_service;
static size_t native_cached_length;
static bool fake_measure(uint8_t id,uint8_t *raw,size_t cap,size_t *n,mems_codec_measurements *m){
    if(native_no_tx)return false;
    ++fake_exchange_sequence;
    if(native_zero_byte_exchange)return false;
    CHECK(cap>=4);raw[0]=0x61;raw[1]=bad_measurement?(uint8_t)(id+1):id;raw[2]=0x01;raw[3]=0x02;*n=4;
    if(m){memset(m,0,sizeof(*m));m->id=id;if(bad_projection)m->count=255;}
    native_cached_service=0x21;native_cached_length=*n;
    memcpy(native_cached_raw,raw,*n);
    if(cancel_in_read)CHECK(mems_manager_cancel_current(active));
    if(native_abort_after_reply){*n=0;return false;}
    return !fail_read;
}
static bool fake2_measure(mems_manager_mems2j_session *s,uint8_t id,uint8_t *raw,size_t cap,size_t *n,mems_codec_measurements *m){
    (void)s;return fake_measure(id,raw,cap,n,m);
}
static bool fake3_measure(mems_manager_mems3_session *s,uint8_t id,uint8_t *raw,size_t cap,size_t *n,mems_codec_measurements *m){
    (void)s;return fake_measure(id,raw,cap,n,m);
}
static bool fake2_fault(mems_manager_mems2j_session *s,uint8_t *raw,size_t cap,size_t *n){
    return fake2_measure(s,0x19,raw,cap,n,NULL);
}
static bool fake3_fault(mems_manager_mems3_session *s,uint8_t *raw,size_t cap,size_t *n){
    (void)s;if(native_no_tx)return false;++fake_exchange_sequence;
    if(native_zero_byte_exchange)return false;
    const uint8_t partial[]={0x58,0,0x12,0x32,0x61,0x06,0x50};
    size_t count=header_only_faults?1:partial_faults?sizeof(partial):2;
    if(cap<count)return false;
    memcpy(raw,partial,count);*n=count;
    native_cached_service=0x18;native_cached_length=count;memcpy(native_cached_raw,raw,count);
    if(native_abort_after_reply){if(cancel_in_read)CHECK(mems_manager_cancel_current(active));*n=0;return false;}
    return !fail_read;
}
static bool fake2_keep(mems_manager_mems2j_session *s){(void)s;++fake_exchange_sequence;return true;}
static bool fake3_keep(mems_manager_mems3_session *s){(void)s;++fake_exchange_sequence;return true;}
static bool fake2_last(const mems_manager_mems2j_session *s,mems_manager_mems2j_result *r,uint8_t *neg,uint32_t *ms){
    (void)s;(void)ms;*r=fail_read?MEMS_MANAGER_2J_NEGATIVE_RESPONSE:native_abort_after_reply?MEMS_MANAGER_2J_TIMEOUT:MEMS_MANAGER_2J_OK;*neg=fail_read?0x31:0;return true;
}
static bool fake3_last(const mems_manager_mems3_session *s,mems_manager_mems3_result *r,uint8_t *neg,uint32_t *ms){
    (void)s;(void)ms;*r=fail_read?MEMS_MANAGER_3_NEGATIVE_RESPONSE:native_abort_after_reply?MEMS_MANAGER_3_TIMEOUT:MEMS_MANAGER_3_OK;*neg=fail_read?0x31:0;return true;
}
static bool fake_exchange_timing(mems_manager_exchange_timing *out){
    if(!fake_exchange_sequence)return false;
    memset(out,0,sizeof(*out));out->sequence=fake_exchange_sequence;
    if(!native_zero_byte_exchange)
        out->flags=MEMS_EXCHANGE_TX_COMPLETE|MEMS_EXCHANGE_FIRST_MATCH|MEMS_EXCHANGE_TERMINAL|MEMS_EXCHANGE_POSITIVE;
    return true;
}
static bool fake_reply(mems_manager_framed_reply* out){
    if(native_zero_byte_exchange)return false;
    memset(out,0,sizeof(*out));
    out->sequence=fake_exchange_sequence;out->requested_service=0x21;out->terminal=1;
    if(native_abort_after_reply&&!fail_read){
        out->requested_service=native_cached_service;out->length=(uint16_t)native_cached_length;
        memcpy(out->bytes,native_cached_raw,native_cached_length);
        if(native_stale_reply)--out->sequence;
        if(native_wrong_reply)out->bytes[0]^=1;
        if(native_negative_after_reply){
            out->length=3;out->bytes[0]=0x7F;out->bytes[1]=out->requested_service;out->bytes[2]=0x31;
        }
        return true;
    }
    out->length=fail_read?3:4;
    out->bytes[0]=fail_read?0x7F:0x61;out->bytes[1]=fail_read?0x21:9;
    out->bytes[2]=fail_read?0x31:1;out->bytes[3]=2;
    return true;
}
static bool fake2_reply(const mems_manager_mems2j_session* s,mems_manager_framed_reply* out){(void)s;return fake_reply(out);}
static bool fake3_reply(const mems_manager_mems3_session* s,mems_manager_framed_reply* out){(void)s;return fake_reply(out);}
static bool fake2_timing(const mems_manager_mems2j_session *s,mems_manager_exchange_timing *out){(void)s;return fake_exchange_timing(out);}
static bool fake3_timing(const mems_manager_mems3_session *s,mems_manager_exchange_timing *out){(void)s;return fake_exchange_timing(out);}
static void close2(mems_manager_mems2j_session *s){CHECK(s!=NULL);--g.live;++g.closed;}
static void close3(mems_manager_mems3_session *s){CHECK(s!=NULL);--g.live;++g.closed;}
static bool cancel(void *user){
    (void)user;
    if(g.cancel_enumeration_at&&g.enumeration_calls>=g.cancel_enumeration_at&&!g.enumeration_cancel_seen){g.enumeration_cancel_seen=true;return true;}
    if(g.pulse_native&&g.n>=2&&!g.pulse_observed){g.pulse_observed=true;return true;}
    return g.cancel_after&&g.n>=g.cancel_after;
}
#define mems_manager_list_serial_adapters fake_list
#define mems_init fake_init
#define mems_connect fake_connect
#define mems_init_link fake_link
#define mems_cleanup fake_cleanup
#define mems_manager_mems19_connect_identify fake19
#define mems_manager_mems2j_connect fake2
#define mems_manager_mems3_connect fake3
#define mems_manager_mems2j_close close2
#define mems_manager_mems3_close close3
#define mems_manager_rosco_read_frame fake_raw_frame
#define mems_manager_rosco_read_partial fake_partial
#define mems_heartbeat fake_heartbeat
#define mems_command_kline19 fake19_cmd
#define mems_manager_mems2j_read_measurement fake2_measure
#define mems_manager_mems3_read_measurement fake3_measure
#define mems_manager_mems2j_read_faults fake2_fault
#define mems_manager_mems3_read_faults fake3_fault
#define mems_manager_mems2j_keepalive fake2_keep
#define mems_manager_mems3_keepalive fake3_keep
#define mems_manager_mems2j_last_transaction fake2_last
#define mems_manager_mems3_last_transaction fake3_last
#define mems_manager_mems2j_get_exchange_timing fake2_timing
#define mems_manager_mems2j_get_last_reply fake2_reply
#define mems_manager_mems3_get_last_reply fake3_reply
#define mems_manager_mems3_get_exchange_timing fake3_timing
static COMMTIMEOUTS fake_timeouts={100,0,100,0,400};
static uint32_t fake_response_timeout;
static BOOL WINAPI fake_get_timeouts(HANDLE h,LPCOMMTIMEOUTS p){(void)h;*p=fake_timeouts;return TRUE;}
static BOOL WINAPI fake_set_timeouts(HANDLE h,LPCOMMTIMEOUTS p){(void)h;fake_timeouts=*p;return TRUE;}
static bool fake_native_get(mems_manager_session_timeouts *p){
    p->read_interval_ms=fake_timeouts.ReadIntervalTimeout;p->read_multiplier_ms=fake_timeouts.ReadTotalTimeoutMultiplier;
    p->read_constant_ms=fake_timeouts.ReadTotalTimeoutConstant;p->write_multiplier_ms=fake_timeouts.WriteTotalTimeoutMultiplier;
    p->write_constant_ms=fake_timeouts.WriteTotalTimeoutConstant;p->response_ms=fake_response_timeout;return true;
}
static bool fake_native_set(const mems_manager_session_timeouts *p){
    fake_timeouts.ReadIntervalTimeout=p->read_interval_ms;fake_timeouts.ReadTotalTimeoutMultiplier=p->read_multiplier_ms;
    fake_timeouts.ReadTotalTimeoutConstant=p->read_constant_ms;fake_timeouts.WriteTotalTimeoutMultiplier=p->write_multiplier_ms;
    fake_timeouts.WriteTotalTimeoutConstant=p->write_constant_ms;fake_response_timeout=p->response_ms;return true;
}
static bool fake2_get(const mems_manager_mems2j_session *s,mems_manager_session_timeouts *p){(void)s;return fake_native_get(p);}
static bool fake2_set(mems_manager_mems2j_session *s,const mems_manager_session_timeouts *p){(void)s;return fake_native_set(p);}
static bool fake3_get(const mems_manager_mems3_session *s,mems_manager_session_timeouts *p){(void)s;return fake_native_get(p);}
static bool fake3_set(mems_manager_mems3_session *s,const mems_manager_session_timeouts *p){(void)s;return fake_native_set(p);}
#define GetCommTimeouts fake_get_timeouts
#define SetCommTimeouts fake_set_timeouts
#define mems_internal_2j_get_timeouts fake2_get
#define mems_internal_2j_set_timeouts fake2_set
#define mems_internal_3_get_timeouts fake3_get
#define mems_internal_3_set_timeouts fake3_set
static uint8_t fallback_bytes[16],fallback_directions[16];
static size_t fallback_count;
static void capture_fallback(int direction,const uint8_t* bytes,size_t length)
{
    CHECK(bytes&&length==1&&fallback_count<sizeof(fallback_bytes));
    if(bytes&&length==1&&fallback_count<sizeof(fallback_bytes)){
        fallback_bytes[fallback_count]=bytes[0];
        fallback_directions[fallback_count++]=(uint8_t)direction;
    }
}
static void* fake_adapter_realloc(void* ptr,size_t n)
{
    ++g.realloc_calls;
    if(g.fail_realloc_at==g.realloc_calls)return NULL;
    return realloc(ptr,n);
}
#define realloc fake_adapter_realloc
#define MEMS_NATIVE_TRACE_FALLBACK capture_fallback
#include "auto_connect.c"
#undef realloc
static size_t callback_count;
static void capture_failed_probe(void* user,int direction,uint64_t tick,const uint8_t* bytes,size_t length)
{
    (void)user;(void)tick;
    CHECK(bytes&&length==1&&(direction==1||direction==2));
    ++callback_count;
}
int main(void){
    mems_manager_auto_session *s=NULL;mems_manager_auto_identity id;mems_manager_auto_result r;
    for(unsigned call=1;call<=7;++call){
        for(unsigned fail=0;fail<=1;++fail){
            reset();g.enumeration_grows=true;g.cancel_enumeration_at=call;
            if(fail)g.fail_enumeration_at=call;
            CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
            CHECK(r==MEMS_MANAGER_AUTO_CANCELLED&&!s&&!g.n&&!g.live);
            CHECK(g.enumeration_calls==call&&g.enumeration_cancel_seen);
        }
    }
    reset();g.enumeration_grows=true;g.enumeration_growth_stop=6;g.success_family=1;g.success_port=1;
    CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_OK);
    CHECK(g.enumeration_calls==8&&g.n==1&&g.live==1);
    mems_manager_disconnect_auto(s);s=NULL;
    /* A successful prefix is not erased by a subsequent failed refresh
     * or realloc. No-port/no-ECU cannot certify incomplete discovery. */
    for(unsigned fault=0;fault<2u;++fault)for(unsigned success=0;success<2u;++success){
        reset();g.count=2;g.enumeration_grows=true;
        if(fault)g.fail_realloc_at=2;
        else g.fail_enumeration_at=3;
        if(success){g.success_port=2;g.success_family=19;}
        CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)==(success!=0));
        CHECK(r==(success?MEMS_MANAGER_AUTO_OK:fault?MEMS_MANAGER_AUTO_RESOURCE_FAILED:MEMS_MANAGER_AUTO_ENUMERATION_FAILED));
        CHECK(g.n==(success?6u:8u)&&g.logs[0]==101&&g.logs[4]==201);
        if(success){CHECK(mems_manager_get_session_identity(s,&id)&&!strcmp(id.adapter.port,"COM2")&&id.family==19);
            mems_manager_disconnect_auto(s);s=NULL;}
        CHECK(!g.live&&!s);
    }
    for(unsigned fault=0;fault<2u;++fault){
        reset();g.enumeration_grows=true;
        if(fault)g.fail_realloc_at=1;else g.fail_enumeration_at=2;
        CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
        CHECK(r==(fault?MEMS_MANAGER_AUTO_RESOURCE_FAILED:MEMS_MANAGER_AUTO_ENUMERATION_FAILED)&&!g.n&&!s&&!g.live);
    }
    reset();g.success_family=1;g.success_port=1;
    CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_OK);
    CHECK(g.n==1&&g.logs[0]==101&&g.live==1);
    CHECK(mems_manager_get_session_family(s)==MEMS_MANAGER_AUTO_ROSCO_1X);
    CHECK(mems_manager_get_session_identity(s,&id)&&id.has_d0_id&&id.d0_id[0]==0x42);
    CHECK(mems_manager_get_session_capabilities(s)&MEMS_MANAGER_AUTO_CAP_LEGACY_READ);
    mems_manager_disconnect_auto(s);s=NULL;CHECK(!g.live&&g.closed==1);
    reset();g.kline=true;g.success_family=19;g.success_port=1;
    CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
    CHECK(g.n==1&&g.logs[0]==119);
    CHECK(mems_manager_get_session_identity(s,&id)&&id.has_d0_id&&id.local_echo&&id.d0_id[0]==0x19);
    mems_manager_disconnect_auto(s);s=NULL;CHECK(!g.live);
    {
        const unsigned families[]={1,19};
        const uint8_t ids[][4]={{0x21,0x32,0x43,0x54},{0xA5,0xC3,0x7E,0x19},{0x90,0x08,0x72,0x01},
                    {0,0,0,0},{255,255,255,255},{0x98,0,2,0},{0x98,0,2,255}};
        for(size_t i=0;i<sizeof(families)/sizeof(families[0]);++i){
            for(size_t j=0;j<sizeof(ids)/sizeof(ids[0]);++j){
                mems_data data;
                reset();g.success_family=families[i];g.success_port=1;
                g.kline=families[i]==19;test_d0_id=ids[j];
                CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
                CHECK(mems_manager_get_session_identity(s,&id)&&id.family==families[i]&&id.has_d0_id);
                CHECK(memcmp(id.d0_id,ids[j],4)==0);
                CHECK(mems_manager_auto_read_legacy(s,&data)&&data.engine_rpm==1234);
                mems_manager_disconnect_auto(s);s=NULL;CHECK(!g.live);
            }
        }
        test_d0_id=NULL;
    }
    reset();g.count=2;g.success_family=30;g.success_port=2;
    CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
    CHECK(g.n==8&&g.logs[0]==101&&g.logs[1]==119&&g.logs[2]==120&&g.logs[3]==130&&g.logs[4]==201&&g.logs[5]==219&&g.logs[6]==220&&g.logs[7]==230);
    CHECK(mems_manager_get_session_identity(s,&id)&&!id.has_d0_id&&id.family==30);
    {
        mems_2j_full_measurements full;
        uint64_t seq=fake_exchange_sequence;
        CHECK(mems_manager_auto_read_measurement_full(s,0x21,&full)&&fake_exchange_sequence==seq+1);
        CHECK(full.length==4&&full.count==1&&full.metrics[0].raw==258u&&
              full.metrics[0].value==258&&!strcmp(full.metrics[0].key,"rpm_deviation_raw"));
        CHECK(mems_manager_auto_read_measurement_full(s,9,&full)&&full.length==4&&full.count==0);
    }
    {
        uint8_t raw[96];size_t n=0;
        partial_faults=true;
        CHECK(mems_manager_auto_read_faults(s,raw,sizeof(raw),&n));
        CHECK(n==7&&raw[0]==0x58&&raw[5]==0x06&&raw[6]==0x50);
        partial_faults=false;
        header_only_faults=true;
        uint8_t one=0xAA;n=987;
        CHECK(mems_manager_auto_read_faults(s,&one,1,&n)&&n==1&&one==0x58);
        header_only_faults=false;
    }
    CHECK(mems_manager_get_session_capabilities(s)&MEMS_MANAGER_AUTO_CAP_WIRE_TRACE);
    mems_manager_disconnect_auto(s);s=NULL;CHECK(!g.live);
    reset();g.kline=true;g.success_family=20;g.success_port=1;
    CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&g.n==2&&g.logs[0]==119&&g.logs[1]==120);
    mems_manager_disconnect_auto(s);s=NULL;CHECK(!g.live);
    reset();CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_NO_ECU&&g.n==4&&!g.live&&!s);
    reset();g.cancel_after=1;
    CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_CANCELLED&&g.n==1&&!g.live&&!s);
    reset();g.kline=true;g.pulse_native=true;g.success_family=20;g.success_port=1;
    CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
    CHECK(r==MEMS_MANAGER_AUTO_CANCELLED&&g.pulse_observed&&g.n==2&&!g.live&&!s);
    {
        const uint8_t expected[]={1,0xA5,20,0xA5,30,0xA5};
        const uint8_t directions[]={1,2,1,2,1,2};
        reset();g.probe_trace=true;fallback_count=0;
        CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_NO_ECU&&!s);
        CHECK(fallback_count==sizeof(expected)&&!memcmp(fallback_bytes,expected,sizeof(expected))&&
            !memcmp(fallback_directions,directions,sizeof(directions)));
        /* Cancellation after opening COM but before link: no wire event. */
        reset();g.probe_trace=true;g.cancel_after=1;fallback_count=0;
        CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_CANCELLED&&!s);
        CHECK(!fallback_count&&g.n==1&&!g.live);
        /* Cancellation after actual link TX/RX: retain both events. */
        reset();g.probe_trace=true;g.cancel_after_link=true;fallback_count=0;
        CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_CANCELLED&&!s);
        CHECK(g.n==1&&!g.live);
        CHECK(fallback_count==2&&!memcmp(fallback_bytes,expected,2)&&!memcmp(fallback_directions,directions,2));
        reset();g.probe_trace=true;fallback_count=callback_count=0;
        CHECK(!mems_manager_auto_connect(NULL,&s,cancel,capture_failed_probe,NULL,&r)&&r==MEMS_MANAGER_AUTO_NO_ECU&&!s);
        CHECK(!fallback_count&&callback_count==sizeof(expected));
        reset();g.probe_trace=true;g.success_family=30;g.success_port=1;fallback_count=0;
        CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&s);
        CHECK(!fallback_count);
        for(size_t j=0;j<sizeof(expected);++j){
            mems_manager_trace_event event;
            CHECK(mems_manager_get_next_trace_event(s,&event)&&event.length==1&&
                event.direction==directions[j]&&event.bytes[0]==expected[j]);
        }
        mems_manager_disconnect_auto(s);s=NULL;CHECK(!fallback_count&&!g.live);
    }
    reset();g.count=0;CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_NO_PORT);
    reset();g.enumeration_error=true;CHECK(!mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_ENUMERATION_FAILED);
    CHECK(!mems_manager_auto_connect(NULL,NULL,NULL,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_INVALID);
    CHECK(!mems_manager_get_session_identity(NULL,&id)&&!mems_manager_get_session_capabilities(NULL));
    mems_manager_disconnect_auto(NULL);
    {
        mems_data data;mems_manager_transport_error error;uint32_t duration;
        uint8_t raw[96],b[2]={0x61,0x09};size_t n;mems_codec_measurements metrics;
        mems_manager_trace_event ev;
        reset();g.success_family=1;g.success_port=1;
        CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
        active=s;CHECK(!mems_manager_cancel_current(s));
        {
            mems_manager_session_timeouts tm,back;
            CHECK(mems_manager_get_session_timeouts(s,&tm)&&tm.read_constant_ms==100&&tm.response_ms==0);
            tm.read_constant_ms=0;tm.read_interval_ms=100;
            CHECK(!mems_manager_set_session_timeouts(s,&tm));
            tm.read_constant_ms=150;tm.write_constant_ms=0;
            CHECK(!mems_manager_set_session_timeouts(s,&tm));
            tm.write_constant_ms=400;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            CHECK(mems_manager_get_session_timeouts(s,&back)&&back.read_constant_ms==150);
            tm.response_ms=600;CHECK(!mems_manager_set_session_timeouts(s,&tm));
            tm.response_ms=0;
            tm.read_constant_ms=60001;tm.write_constant_ms=90000;
            tm.read_multiplier_ms=1001;tm.write_multiplier_ms=2000;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            CHECK(mems_manager_get_session_timeouts(s,&back)&&back.read_constant_ms==60001&&back.write_constant_ms==90000&&back.read_multiplier_ms==1001&&back.write_multiplier_ms==2000);
            tm.read_constant_ms=0;tm.write_constant_ms=0;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            tm.read_multiplier_ms=UINT32_MAX;CHECK(!mems_manager_set_session_timeouts(s,&tm));
            tm.read_interval_ms=UINT32_MAX;tm.read_multiplier_ms=0;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            tm.read_multiplier_ms=UINT32_MAX;tm.read_constant_ms=123;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            tm.read_constant_ms=UINT32_MAX;CHECK(!mems_manager_set_session_timeouts(s,&tm));
            tm.read_interval_ms=100;tm.read_multiplier_ms=0;tm.read_constant_ms=150;
            tm.write_multiplier_ms=0;tm.write_constant_ms=400;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
        }
        CHECK(!mems_manager_get_transport_error(s,&error));
        CHECK(mems_manager_auto_read_legacy(s,&data)&&data.engine_rpm==1234);
        CHECK(mems_manager_get_response_timing(s,&duration));
        close_in_read=true;
        CHECK(mems_manager_auto_read_legacy(s,&data)&&g.live==1);
        close_in_read=false;
        CHECK(mems_manager_auto_keepalive(s));
        CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,&metrics));
        CHECK(mems_manager_get_transport_error(s,&error)&&error.status==MEMS_MANAGER_TRANSPORT_UNSUPPORTED&&!error.has_timing);
        cancel_in_read=true;data.engine_rpm=999;
        CHECK(!mems_manager_auto_read_legacy(s,&data)&&data.engine_rpm==999);
        CHECK(mems_manager_get_transport_error(s,&error)&&error.status==MEMS_MANAGER_TRANSPORT_CANCELLED);
        cancel_in_read=false;
        CHECK(mems_manager_auto_read_legacy(s,&data)&&data.engine_rpm==1234);
        mems_manager_disconnect_auto(s);s=NULL;
        reset();g.kline=true;g.success_family=20;g.success_port=1;
        CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));active=s;
        {
            mems_manager_session_timeouts tm,back;
            CHECK(mems_manager_get_session_timeouts(s,&tm));
            tm.response_ms=700;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            CHECK(mems_manager_get_session_timeouts(s,&back)&&back.response_ms==700);
            tm.response_ms=UINT32_MAX;CHECK(mems_manager_set_session_timeouts(s,&tm));
            tm.read_multiplier_ms=1000000;tm.write_multiplier_ms=1000000;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            tm.read_multiplier_ms=UINT32_MAX/512u+1u;
            CHECK(!mems_manager_set_session_timeouts(s,&tm));
            tm.read_multiplier_ms=tm.write_multiplier_ms=0;
            CHECK(mems_manager_set_session_timeouts(s,&tm));
            CHECK(mems_manager_get_session_timeouts(s,&back)&&back.response_ms==UINT32_MAX);
            tm.response_ms=0;CHECK(mems_manager_set_session_timeouts(s,&tm));
        }
        CHECK(mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,&metrics)&&n==4&&raw[1]==9&&metrics.id==9);
        {
            mems_2j_full_measurements full,old;
            uint64_t seq=fake_exchange_sequence;
            CHECK(mems_manager_auto_read_measurement_full(s,9,&full)&&fake_exchange_sequence==seq+1);
            CHECK(full.length==4&&full.id==9&&full.count==1&&full.metrics[0].raw==258u&&full.metrics[0].value==258);
            CHECK(mems_manager_auto_read_measurement_full(s,0xFE,&full)&&full.length==4&&full.count==0&&full.raw[1]==0xFE);
            memset(&old,0x5A,sizeof(old));memcpy(&full,&old,sizeof(full));
            seq=fake_exchange_sequence;CHECK(!mems_manager_auto_read_measurement_full(s,9,NULL)&&fake_exchange_sequence==seq);
            bad_measurement=true;
            CHECK(!mems_manager_auto_read_measurement_full(s,9,&full)&&!memcmp(&full,&old,sizeof(full)));
            bad_measurement=false;
            cancel_in_read=true;
            CHECK(!mems_manager_auto_read_measurement_full(s,9,&full)&&!memcmp(&full,&old,sizeof(full)));
            cancel_in_read=false;
            mems_manager_raw_reply received;
            CHECK(mems_manager_auto_get_last_raw_reply(s,&received)&&received.length==4&&received.id==9&&received.operation_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
        }
        CHECK(mems_manager_auto_read_faults(s,raw,sizeof(raw),&n)&&raw[1]==0x19);
        {
            uint8_t short_buffer[4]={0xAA,0xAA,0xAA,0xAA};
            CHECK(mems_manager_auto_read_measurement(s,9,short_buffer,sizeof(short_buffer),&n,&metrics)&&n==4&&short_buffer[1]==9);
            CHECK(mems_manager_auto_read_faults(s,short_buffer,sizeof(short_buffer),&n)&&n==4&&short_buffer[1]==0x19);
            memset(short_buffer,0xAA,sizeof(short_buffer));n=987;metrics.id=0xEE;
            CHECK(!mems_manager_auto_read_measurement(s,9,short_buffer,3,&n,&metrics));
            CHECK(n==987&&short_buffer[0]==0xAA&&short_buffer[3]==0xAA&&metrics.id==0xEE);
            mems_manager_raw_reply retained;
            CHECK(mems_manager_auto_get_last_raw_reply(s,&retained)&&retained.family==20&&retained.length==4&&retained.service==0x21&&retained.id==9&&retained.bytes[3]==2&&retained.operation_status==MEMS_MANAGER_TRANSPORT_INVALID);
            CHECK(mems_manager_get_transport_error(s,&error)&&error.status==MEMS_MANAGER_TRANSPORT_INVALID&&error.has_native_status&&error.native_status==MEMS_MANAGER_2J_OK&&error.has_timing);
            CHECK(!mems_manager_auto_read_faults(s,short_buffer,3,&n));
            CHECK(n==987&&short_buffer[0]==0xAA&&short_buffer[3]==0xAA);
            CHECK(mems_manager_get_transport_error(s,&error)&&error.status==MEMS_MANAGER_TRANSPORT_INVALID);
            CHECK(mems_manager_auto_read_faults(s,short_buffer,4,&n)&&n==4);
        }
        bad_measurement=true;n=987;raw[0]=0xAA;
        CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,&metrics)&&n==987&&raw[0]==0xAA);
        CHECK(mems_manager_get_transport_error(s,&error)&&error.status==MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE&&error.has_native_status&&error.native_status==MEMS_MANAGER_2J_OK&&error.has_timing);
        bad_measurement=false;
        mems_manager_raw_reply retained;
        CHECK(!mems_manager_auto_get_last_raw_reply(s,&retained));
        bad_projection=true;
        CHECK(mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,&metrics)&&n==4&&metrics.id==9&&!metrics.count&&raw[3]==2);
        bad_projection=false;
        CHECK(mems_manager_auto_keepalive(s));
        fail_read=true;n=999;
        CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL)&&n==999);
        CHECK(mems_manager_get_transport_error(s,&error)&&error.status==MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE&&error.has_native_status&&error.negative_response_code==0x31);
        fail_read=false;cancel_in_read=true;
        CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL)&&n==999);
        cancel_in_read=false;
        CHECK(mems_manager_auto_get_last_raw_reply(s,&retained)&&retained.length==4&&retained.operation_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
        CHECK(mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL)&&n==4);
        mems_manager_clear_trace(s);
        for(unsigned i=0;i<MEMS_MANAGER_TRACE_EVENTS+3;++i)native_trace(s,2,i,b,sizeof(b));
        for(unsigned i=0;i<MEMS_MANAGER_TRACE_EVENTS+3;++i){
            CHECK(mems_manager_get_next_trace_event(s,&ev)&&ev.dropped_total==0&&ev.family==20&&ev.length==2&&ev.bytes[1]==9&&strcmp(ev.port,"COM1")==0);
            CHECK(ev.tick_ms==i);
        }
        CHECK(!mems_manager_get_next_trace_event(s,&ev));
        uint8_t long_trace[1200];for(unsigned i=0;i<sizeof(long_trace);++i)long_trace[i]=(uint8_t)i;
        native_trace(s,2,17,long_trace,sizeof(long_trace));
        size_t seen=0;
        while(mems_manager_get_next_trace_event(s,&ev)){
            CHECK(ev.tick_ms==17&&ev.length<=sizeof(ev.bytes)&&seen+ev.length<=sizeof(long_trace));
            CHECK(!memcmp(ev.bytes,long_trace+seen,ev.length));seen+=ev.length;
        }
        CHECK(seen==sizeof(long_trace));
        mems_manager_clear_trace(s);CHECK(!mems_manager_get_next_trace_event(s,&ev));
        mems_manager_disconnect_auto(s);s=NULL;CHECK(!g.live);
    }
    {
        mems_manager_wire_timing w;mems_manager_session_observations obs;
        uint8_t bytes[]={0x61,0x09};
        reset();g.success_family=1;g.success_port=1;
        CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
        CHECK(mems_manager_get_session_observations(s,&obs)&&!obs.observed&&!obs.last_attempted);
        CHECK(!mems_manager_get_wire_timing(s,&w));
        CHECK(begin_operation(s,true,true,MEMS_MANAGER_AUTO_CAP_LEGACY_READ));
        native_trace(s,2,0,bytes,1);
        native_trace(s,1,1,bytes,2);
        native_trace(s,2,4,bytes,2);
        native_trace(s,1,6,bytes,1);
        native_trace(s,2,9,bytes,1);
        CHECK(!mems_manager_get_wire_timing(s,&w));
        CHECK(!mems_manager_get_session_observations(s,&obs));
        CHECK(finish_operation(s,true,false,GetTickCount64()));
        CHECK(mems_manager_get_wire_timing(s,&w)&&w.first_rx_ms==0&&w.first_tx_ms==1&&w.last_tx_ms==6&&w.first_rx_after_tx_ms==4&&w.last_rx_ms==9);
        CHECK(w.tx_events==2&&w.rx_events==3&&w.tx_bytes==3&&w.rx_bytes==4);
        CHECK(w.flags==(MEMS_WIRE_HAS_TX|MEMS_WIRE_HAS_RX|MEMS_WIRE_HAS_RX_AFTER_TX));
        CHECK(mems_manager_get_session_observations(s,&obs)&&obs.observed==(MEMS_MANAGER_AUTO_CAP_LEGACY_READ|MEMS_MANAGER_AUTO_CAP_WIRE_TRACE));
        CHECK(obs.last_success==MEMS_MANAGER_AUTO_CAP_LEGACY_READ);
        mems_manager_clear_trace(s);CHECK(mems_manager_get_wire_timing(s,&w)&&w.rx_events==3);
        CHECK(begin_operation(s,true,true,MEMS_MANAGER_AUTO_CAP_KEEPALIVE));
        native_trace(s,1,9,bytes,1);native_trace(s,2,8,bytes,1);
        CHECK(!finish_operation(s,false,false,GetTickCount64()));
        CHECK(mems_manager_get_wire_timing(s,&w)&&(w.flags&MEMS_WIRE_NON_MONOTONIC)&&w.operation_status==MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE);
        CHECK(mems_manager_get_session_observations(s,&obs)&&!obs.last_success&&!(obs.observed&MEMS_MANAGER_AUTO_CAP_KEEPALIVE));
        CHECK(!begin_operation(s,false,true,MEMS_MANAGER_AUTO_CAP_FRAMED_READ));
        CHECK(!mems_manager_get_wire_timing(s,&w));
        CHECK(mems_manager_get_session_observations(s,&obs)&&!obs.last_success);
        mems_manager_disconnect_auto(s);s=NULL;
    }
    {
        uint8_t raw[255],before[255];size_t length;mems_manager_transport_error err;
        mems_manager_session_observations obs;
        for(unsigned mode=0;mode<2;++mode){
            reset();g.success_family=mode?19:1;g.success_port=1;g.kline=mode!=0;
            CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));active=s;raw_calls=0;
            for(unsigned n=1;n<=255;++n){
                raw_length=(uint8_t)n;
                for(unsigned which=0;which<2;++which){
                    uint8_t cmd=which?0x7D:0x80;
                    memset(raw,0xCC,sizeof(raw));length=0;
                    CHECK(mems_manager_auto_read_legacy_frame(s,cmd,raw,n,&length));
                    CHECK(length==n&&raw[0]==n&&raw_command==cmd);
                    for(unsigned k=1;k<n;++k)CHECK(raw[k]==(uint8_t)(k^cmd));
                    CHECK(mems_manager_get_session_observations(s,&obs)&&obs.last_success==MEMS_MANAGER_AUTO_CAP_LEGACY_READ);
                    /* DTC2 arrives at 7D/05, before DTC0 at 80/0D.
                     * Observation persists even during later short reads. */
                    CHECK(!!(obs.observed&MEMS_MANAGER_AUTO_CAP_DTC)==(n>6u||(n==6u&&which==1u)));
                }
            }
            {
                mems_raw_frames pair;
                mems_legacy_measurements evidence;
                pair_calls=0;pair_short=true;
                mems_raw_frames cached_pair;uint32_t pair_status=999;
                memset(&cached_pair,0xCC,sizeof(cached_pair));
                CHECK(!mems_manager_auto_get_last_legacy_pair(s,&cached_pair,&pair_status)&&pair_status==999&&cached_pair.frame80[0]==0xCC);
                for(pair_missing=0;pair_missing<3;++pair_missing){
                    memset(&pair,0xCC,sizeof(pair));memset(&evidence,0xCC,sizeof(evidence));
                    CHECK(mems_manager_auto_read_legacy_partial(s,&pair,&evidence)==(pair_missing==0));
                    CHECK(pair.frame80[0]==(pair_missing==2?0:3)&&pair.frame7d[0]==(pair_missing==0?1:0));
                    CHECK(evidence.present[offsetof(mems_data,engine_rpm)]==(pair_missing!=2));
                    CHECK(mems_manager_get_transport_error(s,&err)&&err.status==(pair_missing?MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE:MEMS_MANAGER_TRANSPORT_OK));
                    CHECK(mems_manager_auto_get_last_legacy_pair(s,&cached_pair,&pair_status));
                    if(pair_missing<2u)CHECK(!memcmp(&cached_pair,&pair,sizeof(pair))&&pair_status==err.status);
                    else CHECK(cached_pair.frame80[0]==3&&cached_pair.frame7d[0]==0&&pair_status==MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE);
                }
                mems_manager_read_observation pair80,pair7d;
                CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&pair80)&&pair80.attempts==258&&pair80.positive==257&&pair80.other==1);
                CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&pair7d)&&pair7d.attempts==257&&pair7d.positive==256&&pair7d.other==1);
                pair_missing=0;cancel_in_read=true;
                CHECK(!mems_manager_auto_read_legacy_partial(s,&pair,&evidence)&&pair.frame80[0]==3&&pair.frame7d[0]==1);
                CHECK(mems_manager_get_transport_error(s,&err)&&err.status==MEMS_MANAGER_TRANSPORT_CANCELLED);
                cancel_in_read=false;
                CHECK(!mems_manager_auto_read_legacy_partial(s,NULL,&evidence)&&pair_calls==4);
                CHECK(evidence.data.engine_rpm==0x1234);
                CHECK(mems_manager_auto_get_last_legacy_pair(s,&cached_pair,&pair_status)&&pair_status==MEMS_MANAGER_TRANSPORT_CANCELLED&&!memcmp(&cached_pair,&pair,sizeof(pair)));
                CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&pair80)&&pair80.attempts==259&&pair80.positive==258&&pair80.last_payload_length==3&&pair80.last_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
                CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&pair7d)&&pair7d.attempts==258&&pair7d.positive==257&&pair7d.last_payload_length==1&&pair7d.last_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
                /* Historical paired reads must also count coherent short
                 * replies without publishing missing fields as zero. */
                mems_data data;memset(&data,0xA5,sizeof(data));
                mems_data old;memcpy(&old,&data,sizeof(old));
                CHECK(!mems_manager_auto_read_legacy(s,&data)&&!memcmp(&data,&old,sizeof(data)));
                CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&pair80)&&pair80.attempts==260&&pair80.positive==259&&pair80.last_payload_length==3&&pair80.last_status==MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE);
                CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&pair7d)&&pair7d.attempts==259&&pair7d.positive==258&&pair7d.last_payload_length==1);
                pair_short=false;
                pair_missing=1;
                CHECK(!mems_manager_auto_read_legacy(s,&data)&&!memcmp(&data,&old,sizeof(data)));
                CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&pair80)&&pair80.attempts==261&&pair80.positive==260&&pair80.last_payload_length==sizeof(mems_data_frame_80));
                CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&pair7d)&&pair7d.attempts==260&&pair7d.other==2&&pair7d.last_payload_length==0);
                pair_missing=2;
                CHECK(!mems_manager_auto_read_legacy(s,&data)&&!memcmp(&data,&old,sizeof(data)));
                CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&pair80)&&pair80.attempts==262&&pair80.other==2);
                CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&pair7d)&&pair7d.attempts==260);
                pair_missing=0;cancel_in_read=true;
                CHECK(!mems_manager_auto_read_legacy(s,&data)&&!memcmp(&data,&old,sizeof(data)));
                CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&pair80)&&pair80.attempts==263&&pair80.positive==261&&pair80.last_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
                CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&pair7d)&&pair7d.attempts==261&&pair7d.positive==259);
                cancel_in_read=false;
                CHECK(mems_manager_auto_read_legacy(s,&data)&&data.engine_rpm==1234);
                CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&pair80)&&pair80.attempts==264&&pair80.positive==262&&pair80.last_status==MEMS_MANAGER_TRANSPORT_OK);
                CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&pair7d)&&pair7d.attempts==262&&pair7d.positive==260);
                CHECK(pair_calls==9);
                CHECK(mems_manager_auto_get_last_legacy_pair(s,&cached_pair,&pair_status)&&pair_status==MEMS_MANAGER_TRANSPORT_OK&&cached_pair.frame80[0]==sizeof(mems_data_frame_80)&&cached_pair.frame7d[0]==sizeof(mems_data_frame_7d));
                pair_short=true;
                CHECK(!mems_manager_auto_read_legacy(s,&data));
                CHECK(mems_manager_auto_get_last_legacy_pair(s,&cached_pair,&pair_status)&&pair_status==MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE&&cached_pair.frame80[0]==3&&cached_pair.frame7d[0]==1);
                pair_missing=2;pair_report_tx=true;
                CHECK(!mems_manager_auto_read_legacy(s,&data));
                CHECK(!mems_manager_auto_get_last_legacy_pair(s,&cached_pair,&pair_status)&&pair_status==MEMS_MANAGER_TRANSPORT_LEGACY_FAILURE&&cached_pair.frame80[0]==3);
                pair_report_tx=false;pair_missing=0;pair_short=false;
            }
            CHECK(raw_calls==510);
            memset(raw,0xCC,sizeof(raw));memcpy(before,raw,sizeof(raw));length=777;
            CHECK(!mems_manager_auto_read_legacy_frame(s,0xCC,raw,sizeof(raw),&length)&&raw_calls==510);
            CHECK(!mems_manager_auto_read_legacy_frame(s,0x80,raw,254,&length));
            CHECK(mems_manager_get_transport_error(s,&err)&&err.status==MEMS_MANAGER_TRANSPORT_INVALID);
            fail_read=true;CHECK(!mems_manager_auto_read_legacy_frame(s,0x80,raw,sizeof(raw),&length));fail_read=false;
            cancel_in_read=true;CHECK(!mems_manager_auto_read_legacy_frame(s,0x7D,raw,sizeof(raw),&length));cancel_in_read=false;
            CHECK(mems_manager_get_transport_error(s,&err)&&err.status==MEMS_MANAGER_TRANSPORT_CANCELLED);
            CHECK(length==777&&!memcmp(raw,before,sizeof(raw)));
            mems_manager_raw_reply retained;
            CHECK(mems_manager_auto_get_last_raw_reply(s,&retained)&&retained.family==(mode?19u:1u)&&retained.length==255&&retained.service==0x7D&&retained.operation_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
            mems_manager_disconnect_auto(s);s=NULL;active=NULL;
        }
        reset();g.success_family=20;g.success_port=1;
        CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));raw_calls=0;
        CHECK(!mems_manager_auto_read_legacy_frame(s,0x80,raw,sizeof(raw),&length)&&!raw_calls);
        CHECK(mems_manager_get_transport_error(s,&err)&&err.status==MEMS_MANAGER_TRANSPORT_UNSUPPORTED);
        mems_manager_disconnect_auto(s);s=NULL;
    }
    {
        mems_manager_exchange_timing t;uint8_t raw[96];size_t n=0;
        for(unsigned family=20;family<=30;family+=10){
            reset();g.success_family=family;g.success_port=1;fake_exchange_sequence=10;
            CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
            CHECK(!mems_manager_auto_get_exchange_timing(s,&t));
            CHECK(mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL));
            CHECK(mems_manager_auto_get_exchange_timing(s,&t)&&t.sequence==11);
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,2,&n,NULL));
            CHECK(mems_manager_auto_get_exchange_timing(s,&t)&&t.sequence==12);
            mems_manager_framed_reply evidence;
            CHECK(mems_manager_auto_get_framed_reply(s,&evidence)&&evidence.sequence==12&&evidence.length==4);
            ++fake_exchange_sequence;
            CHECK(!mems_manager_auto_get_framed_reply(s,&evidence)&&evidence.sequence==12);
            --fake_exchange_sequence;
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,1,&n,NULL));
            CHECK(!mems_manager_auto_get_exchange_timing(s,&t));
            CHECK(mems_manager_auto_keepalive(s));
            CHECK(mems_manager_auto_get_exchange_timing(s,&t)&&t.sequence==13);
            fail_read=true;CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL));
            CHECK(mems_manager_auto_get_framed_reply(s,&evidence)&&evidence.sequence==14&&evidence.length==3&&evidence.bytes[0]==0x7F&&evidence.bytes[2]==0x31);fail_read=false;
            /* Native false with complete positive evidence: the caller's
             * outputs stay atomic and the individual raw cache retains it. */
            active=s;native_abort_after_reply=true;
            mems_manager_raw_reply cached;
            mems_manager_read_observation observation;
            n=987;memset(raw,0xCC,sizeof(raw));
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL)&&n==987&&raw[0]==0xCC);
            CHECK(mems_manager_auto_get_last_raw_reply(s,&cached)&&cached.service==0x21&&cached.id==9&&cached.length==4&&cached.bytes[3]==2&&cached.operation_status==MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE);
            CHECK(mems_manager_auto_get_read_observation(s,0x21,9,&observation)&&observation.last_payload_length==4);
            cancel_in_read=true;
            CHECK(!mems_manager_auto_read_faults(s,raw,sizeof(raw),&n)&&n==987&&raw[0]==0xCC);
            CHECK(mems_manager_auto_get_last_raw_reply(s,&cached)&&cached.service==(family==20?0x21:0x18)&&cached.id==(family==20?0x19:0)&&cached.operation_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
            CHECK(cached.length==(family==20?4:2)&&cached.bytes[0]==(family==20?0x61:0x58));
            cancel_in_read=false;
            native_stale_reply=true;
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL)&&!mems_manager_auto_get_last_raw_reply(s,&cached));
            native_stale_reply=false;native_wrong_reply=true;
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL)&&!mems_manager_auto_get_last_raw_reply(s,&cached));
            native_wrong_reply=false;native_negative_after_reply=true;
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL)&&!mems_manager_auto_get_last_raw_reply(s,&cached));
            CHECK(mems_manager_auto_get_read_observation(s,0x21,9,&observation)&&observation.negative==2&&observation.negative_code==0x31&&observation.last_status==MEMS_MANAGER_TRANSPORT_NATIVE_FAILURE);
            native_negative_after_reply=false;native_abort_after_reply=false;active=NULL;
            mems_manager_disconnect_auto(s);s=NULL;
        }
    }
    {
        /* Raw cache must survive a failed attempt with zero reported TX,
         * and must not survive a new transmitted but unsuccessful read. */
        const unsigned families[]={1,19,20,30};
        for(unsigned j=0;j<4u;++j){
            reset();g.success_family=families[j];g.success_port=1;g.kline=j!=0;
            CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
            active=s;raw_length=4;
            uint8_t raw[255];size_t n=0;mems_manager_raw_reply saved,actual;
            mems_manager_read_observation before,after;
            const bool legacy=j<2u;
            const uint8_t service=legacy?0x80u:0x21u,id=legacy?0u:9u;
            CHECK(legacy?mems_manager_auto_read_legacy_frame(s,service,raw,sizeof(raw),&n):
                mems_manager_auto_read_measurement(s,id,raw,sizeof(raw),&n,NULL));
            CHECK(mems_manager_auto_get_last_raw_reply(s,&saved));
            CHECK(mems_manager_auto_get_read_observation(s,service,id,&before));
            raw_no_tx=true;native_no_tx=true;fail_read=true;n=999;
            CHECK(!(legacy?mems_manager_auto_read_legacy_frame(s,service,raw,sizeof(raw),&n):
                mems_manager_auto_read_measurement(s,id,raw,sizeof(raw),&n,NULL))&&n==999);
            CHECK(mems_manager_auto_get_last_raw_reply(s,&actual)&&!memcmp(&saved,&actual,sizeof(saved)));
            CHECK(mems_manager_auto_get_read_observation(s,service,id,&after)&&after.negative==before.negative&&after.other==before.other+1u&&
                !after.has_native_status&&!after.negative_code&&!after.last_native_status);
            mems_manager_transport_error no_exchange;
            CHECK(mems_manager_get_transport_error(s,&no_exchange)&&!no_exchange.has_native_status&&
                !no_exchange.negative_response_code&&!no_exchange.native_status&&no_exchange.has_timing);
            raw_no_tx=false;native_no_tx=false;
            if(!legacy){
                native_zero_byte_exchange=true;fail_read=false;
                CHECK(!mems_manager_auto_read_measurement(s,id,raw,sizeof(raw),&n,NULL)&&n==999);
                CHECK(mems_manager_auto_get_last_raw_reply(s,&actual)&&!memcmp(&saved,&actual,sizeof(saved)));
                native_zero_byte_exchange=false;
            }
            raw_report_tx=true;fail_read=true;
            CHECK(!(legacy?mems_manager_auto_read_legacy_frame(s,service,raw,sizeof(raw),&n):
                mems_manager_auto_read_measurement(s,id,raw,sizeof(raw),&n,NULL)));
            CHECK(!mems_manager_auto_get_last_raw_reply(s,&actual));
            raw_report_tx=false;fail_read=false;active=NULL;
            mems_manager_disconnect_auto(s);s=NULL;
        }
    }
    {
        const unsigned families[]={19,20,30};
        for(unsigned j=0;j<3;++j)for(unsigned hint=0;hint<2;++hint){
            reset();g.count=3;g.success_port=2;g.success_family=families[j];g.kline=hint!=0;
            CHECK(mems_manager_auto_connect_on_port("COM2",MEMS_MANAGER_CABLE_KLINE,&s,cancel,NULL,NULL,&r));
            CHECK(g.n==j+1&&g.logs[0]==219);
            if(j>=1)CHECK(g.logs[1]==220);
            if(j>=2)CHECK(g.logs[2]==230);
            CHECK(mems_manager_get_session_identity(s,&id)&&!strcmp(id.adapter.port,"COM2")&&id.family==families[j]);
            mems_manager_disconnect_auto(s);s=NULL;CHECK(!g.live);
        }
        reset();g.count=3;g.success_port=1;g.success_family=19;
        CHECK(!mems_manager_auto_connect_on_port("COM2",MEMS_MANAGER_CABLE_KLINE,&s,cancel,NULL,NULL,&r));
        CHECK(r==MEMS_MANAGER_AUTO_NO_ECU&&!s&&g.n==3&&g.logs[0]==219&&g.logs[1]==220&&g.logs[2]==230);
        reset();g.count=3;g.success_port=2;g.success_family=1;
        CHECK(mems_manager_auto_connect_on_port("COM2",MEMS_MANAGER_CABLE_ROSCO,&s,cancel,NULL,NULL,&r)&&g.n==1&&g.logs[0]==201);
        mems_manager_disconnect_auto(s);s=NULL;
        reset();g.count=2;g.success_port=2;g.success_family=20;g.cancel_after=1;
        CHECK(!mems_manager_auto_connect_on_port("COM2",MEMS_MANAGER_CABLE_KLINE,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_CANCELLED&&g.n==1&&!s&&!g.live);
        /* A caller-selected port stays usable even if enumeration is
         * unavailable, empty or returns a different port. */
        for(unsigned mode=0;mode<3;++mode)for(unsigned cable=1;cable<=2;++cable){
            reset();g.count=mode==1?0:1;g.enumeration_error=mode==0;
            g.success_port=2;g.success_family=cable==MEMS_MANAGER_CABLE_ROSCO?1:19;
            CHECK(mems_manager_auto_connect_on_port("COM2",(uint8_t)cable,&s,cancel,NULL,NULL,&r));
            CHECK(g.enumeration_calls==1&&g.n==1&&g.logs[0]==200+g.success_family);
            CHECK(mems_manager_get_session_identity(s,&id)&&!strcmp(id.adapter.port,"COM2")&&
                  !strcmp(id.adapter.device_path,"\\\\.\\COM2")&&!id.adapter.detected_by_system&&
                  id.adapter.family==MEMS_MANAGER_ADAPTER_CONFIGURED);
            mems_manager_disconnect_auto(s);s=NULL;
        }
        reset();g.enumeration_error=true;g.cancel_enumeration_at=1;
        CHECK(!mems_manager_auto_connect_on_port("COM2",MEMS_MANAGER_CABLE_KLINE,&s,cancel,NULL,NULL,&r)&&
              r==MEMS_MANAGER_AUTO_CANCELLED&&!s&&!g.n);
        reset();
        const char *aliases[]={"com2","COM02"," COM2 ","\\\\.\\com2"};
        for(unsigned j=0;j<sizeof(aliases)/sizeof(aliases[0]);++j){
            reset();g.count=3;g.success_port=2;g.success_family=19;
            CHECK(mems_manager_auto_connect_on_port(aliases[j],MEMS_MANAGER_CABLE_KLINE,&s,cancel,NULL,NULL,&r));
            CHECK(g.n==1&&g.logs[0]==219);
            mems_manager_disconnect_auto(s);s=NULL;
        }
        reset();
        const char *invalid[]={NULL,"","COM","COM0","COM65536","COM2X","COM99999999999"};
        for(unsigned j=0;j<sizeof(invalid)/sizeof(invalid[0]);++j)
            CHECK(!mems_manager_auto_connect_on_port(invalid[j],MEMS_MANAGER_CABLE_KLINE,&s,cancel,NULL,NULL,&r)&&r==MEMS_MANAGER_AUTO_INVALID&&!s&&!g.n&&!g.enumeration_calls);
        CHECK(!mems_manager_auto_connect_on_port("COM2",0,&s,cancel,NULL,NULL,&r)&&!g.enumeration_calls);
    }
    {
        mems_manager_read_observation o;
        uint8_t raw[255];size_t n=0;
        for(unsigned family=20;family<=30;family+=10){
            reset();g.success_family=family;g.success_port=1;
            CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));active=s;
            for(unsigned id=0;id<256u;++id){
                CHECK(mems_manager_auto_get_read_observation(s,0x21,(uint8_t)id,&o)&&!o.attempts);
                CHECK(mems_manager_auto_read_measurement(s,(uint8_t)id,raw,sizeof(raw),&n,NULL));
                CHECK(mems_manager_auto_get_read_observation(s,0x21,(uint8_t)id,&o)&&o.attempts==1&&o.positive==1&&!o.negative&&!o.other&&o.last_payload_length==4);
            }
            fail_read=true;CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL));fail_read=false;
            CHECK(mems_manager_auto_get_read_observation(s,0x21,9,&o)&&o.attempts==2&&o.positive==1&&o.negative==1&&o.negative_code==0x31&&!o.last_payload_length);
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,2,&n,NULL));
            CHECK(mems_manager_auto_get_read_observation(s,0x21,9,&o)&&o.attempts==3&&o.positive==2&&o.last_status==MEMS_MANAGER_TRANSPORT_INVALID&&o.last_payload_length==4&&o.has_native_status&&o.last_native_status==0);
            CHECK(!mems_manager_auto_read_measurement(s,9,raw,1,&n,NULL));
            CHECK(mems_manager_auto_get_read_observation(s,0x21,9,&o)&&o.attempts==3);
            cancel_in_read=true;CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL));cancel_in_read=false;
            CHECK(mems_manager_auto_get_read_observation(s,0x21,9,&o)&&o.attempts==4&&o.positive==3&&o.last_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
            bad_measurement=true;CHECK(!mems_manager_auto_read_measurement(s,9,raw,sizeof(raw),&n,NULL));bad_measurement=false;
            CHECK(mems_manager_auto_get_read_observation(s,0x21,9,&o)&&o.attempts==5&&o.other==1);
            CHECK(mems_manager_auto_read_faults(s,raw,sizeof(raw),&n));
            CHECK(mems_manager_auto_get_read_observation(s,family==20?0x21:0x18,family==20?0x19:0,&o)&&o.positive==(family==20?2u:1u));
            /* The native result is independent of the output capacity.
             * Exercise both dedicated fault-read protocols. */
            size_t prior_length=n;
            uint8_t prior_byte=raw[0];
            CHECK(!mems_manager_auto_read_faults(s,raw,family==20?2u:1u,&n));
            CHECK(n==prior_length&&raw[0]==prior_byte);
            CHECK(mems_manager_auto_get_read_observation(s,family==20?0x21:0x18,family==20?0x19:0,&o)&&
                  o.has_native_status&&o.last_native_status==0&&o.last_status==MEMS_MANAGER_TRANSPORT_INVALID&&
                  o.last_payload_length==(family==20?4u:2u));
            CHECK(!mems_manager_auto_get_read_observation(s,0x80,0,&o));
            mems_manager_disconnect_auto(s);s=NULL;active=NULL;
        }
        for(unsigned family=1;family<=19;family+=18){
            reset();g.success_family=family;g.success_port=1;raw_length=15;
            CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));active=s;
            CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&o)&&!o.attempts);
            CHECK(mems_manager_auto_read_legacy_frame(s,0x80,raw,sizeof(raw),&n));
            CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&o)&&o.positive==1&&o.last_payload_length==15);
            CHECK(!mems_manager_auto_read_legacy_frame(s,0x80,raw,14,&n));
            CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&o)&&o.positive==2&&o.last_status==MEMS_MANAGER_TRANSPORT_INVALID);
            fail_read=true;CHECK(!mems_manager_auto_read_legacy_frame(s,0x80,raw,sizeof(raw),&n));fail_read=false;
            CHECK(mems_manager_auto_get_read_observation(s,0x80,0,&o)&&o.attempts==3&&o.other==1&&!o.negative);
            CHECK(mems_manager_auto_get_read_observation(s,0x7D,0,&o)&&!o.attempts);
            CHECK(!mems_manager_auto_get_read_observation(s,0x80,1,&o)&&!mems_manager_auto_get_read_observation(s,0x21,0,&o));
            mems_manager_disconnect_auto(s);s=NULL;active=NULL;
        }
    }
    {
        /* Start with fresh sessions so a previous successful read cannot
         * hide loss of the very first valid response in observed. */
        const unsigned families[]={1,19,20,30};
        for(unsigned j=0;j<4u;++j){
            reset();g.success_family=families[j];g.success_port=1;g.kline=j!=0;
            CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));active=s;
            mems_manager_session_observations obs;
            mems_manager_read_observation evidence;
            uint8_t raw[255];memset(raw,0xCC,sizeof(raw));size_t n=999;
            const bool legacy=j<2u;
            const uint32_t cap=legacy?MEMS_MANAGER_AUTO_CAP_LEGACY_READ:MEMS_MANAGER_AUTO_CAP_FRAMED_READ;
            const uint8_t service=legacy?0x80u:0x21u,id=legacy?0u:9u;
            raw_length=4;
            CHECK(mems_manager_get_session_observations(s,&obs)&&!(obs.observed&cap));
            fail_read=true;
            CHECK(!(legacy?mems_manager_auto_read_legacy_frame(s,service,raw,sizeof(raw),&n):
                mems_manager_auto_read_measurement(s,id,raw,sizeof(raw),&n,NULL)));
            fail_read=false;
            CHECK(mems_manager_get_session_observations(s,&obs)&&!(obs.observed&cap)&&!obs.last_success);
            CHECK(!(legacy?mems_manager_auto_read_legacy_frame(s,service,raw,2,&n):
                mems_manager_auto_read_measurement(s,id,raw,2,&n,NULL)));
            CHECK(n==999&&raw[0]==0xCC);
            CHECK(mems_manager_auto_get_read_observation(s,service,id,&evidence)&&evidence.positive==1&&evidence.last_payload_length==4&&evidence.last_status==MEMS_MANAGER_TRANSPORT_INVALID);
            CHECK(mems_manager_get_session_observations(s,&obs)&&(obs.observed&cap)&&obs.last_attempted==cap&&!obs.last_success);
            CHECK(!(obs.observed&MEMS_MANAGER_AUTO_CAP_DTC));
            mems_manager_disconnect_auto(s);s=NULL;active=NULL;

            reset();g.success_family=families[j];g.success_port=1;g.kline=j!=0;
            CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));active=s;
            n=999;cancel_in_read=true;
            if(legacy){
                pair_missing=1;pair_short=true;
                mems_data data;memset(&data,0xCC,sizeof(data));
                CHECK(!mems_manager_auto_read_legacy(s,&data)&&data.engine_rpm==0xCCCCu);
                pair_missing=0;pair_short=false;
            }else{
                native_abort_after_reply=true;
                CHECK(!mems_manager_auto_read_measurement(s,id,raw,sizeof(raw),&n,NULL)&&n==999);
                native_abort_after_reply=false;
            }
            cancel_in_read=false;
            CHECK(mems_manager_auto_get_read_observation(s,service,id,&evidence)&&evidence.positive==1&&evidence.last_status==MEMS_MANAGER_TRANSPORT_CANCELLED);
            CHECK(mems_manager_get_session_observations(s,&obs)&&(obs.observed&cap)&&!obs.last_success);
            CHECK(!(obs.observed&MEMS_MANAGER_AUTO_CAP_DTC));
            mems_manager_disconnect_auto(s);s=NULL;active=NULL;
        }
        /* 2J 21/19 is the same diagnostic read through both entry points.
         * MEMS3 21/19 is not its DTC service. Do not mix the families. */
        for(unsigned family=20;family<=30;family+=10){
            for(unsigned dedicated=0;dedicated<2u;++dedicated){
                reset();g.success_family=family;g.success_port=1;g.kline=true;
                CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));active=s;
                mems_manager_session_observations obs;
                uint8_t raw[255];size_t n=999;
                const uint32_t cap=dedicated?MEMS_MANAGER_AUTO_CAP_DTC:MEMS_MANAGER_AUTO_CAP_FRAMED_READ;
                CHECK(!(dedicated?mems_manager_auto_read_faults(s,raw,family==20?2u:1u,&n):
                    mems_manager_auto_read_measurement(s,0x19,raw,2,&n,NULL)));
                CHECK(n==999);
                CHECK(mems_manager_get_session_observations(s,&obs)&&
                    (obs.observed&(MEMS_MANAGER_AUTO_CAP_FRAMED_READ|MEMS_MANAGER_AUTO_CAP_DTC))==
                    (family==20?(MEMS_MANAGER_AUTO_CAP_FRAMED_READ|MEMS_MANAGER_AUTO_CAP_DTC):cap)&&
                    obs.last_attempted==cap&&!obs.last_success);
                mems_manager_disconnect_auto(s);s=NULL;active=NULL;
            }
        }
    }
    {
        reset();g.success_family=1;g.success_port=1;
        CHECK(mems_manager_auto_connect(NULL,&s,cancel,NULL,NULL,&r));
        mems_manager_clear_trace(s);
        uint64_t seq=0,queued=0,dropped=0,base=0;
        CHECK(mems_manager_auto_get_trace_counts(s,&base,&queued,&dropped)&&!queued&&!dropped);
        const uint8_t bytes[]={1,2};
        native_trace(s,2,1,bytes,sizeof(bytes));
        CHECK(mems_manager_auto_get_trace_counts(s,&seq,&queued,&dropped)&&seq==base+1&&queued==1&&!dropped);
        mems_manager_trace_event event;
        CHECK(mems_manager_get_next_trace_event(s,&event));
        /* Simulate a resource-loss counter with no queued record. */
        s->trace_dropped=3;
        CHECK(mems_manager_auto_get_trace_counts(s,&seq,&queued,&dropped)&&!queued&&dropped==3);
        mems_manager_clear_trace(s);
        CHECK(mems_manager_auto_get_trace_counts(s,&seq,&queued,&dropped)&&seq==base+1&&!queued&&!dropped);
        mems_manager_disconnect_auto(s);s=NULL;
    }
    if(failures)return 1;
    puts("AUTO_CONNECT_SELFTEST_PASS: protocol order, ECU confirmation, fallback, cleanup, cancellation, identity and capabilities");
    return 0;
}
