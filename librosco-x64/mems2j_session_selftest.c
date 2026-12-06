/*
 * Offline native MEMS2J full handshake/transport regression.
 * Production mems2j_session.c included verbatim, every Win32 serial,
 * clock and Sleep function intercepted ONLY inside this test executable.
 * No Windows COM port or physical ECU opened.
 */
#include "mems2j_session.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    ULONGLONG clock_ms;
    uint8_t queue[4096];
    size_t total, cursor;
    unsigned int opens, closes, break_on, break_off;
    unsigned int init_count, start_count, seed_count, key_count;
    unsigned int keepalives, read_count, clear_count, total_writes;
    unsigned int trace_tx, trace_rx;
    unsigned int callback_results, callback_positive, callback_raw_only;
    unsigned int callback_negative_evidence;
    unsigned int ports_10400;
    bool echo;
    bool no_wake;
    bool no_key;
    bool zero_seed;
    bool fail_port;
    bool fail_break;
    bool fail_write;
    DWORD failed_write_bytes; /* Fake driver-reported count on write failure. */
    unsigned fail_write_after;
    bool fail_read;
    bool partial_failed_read;
    bool cancel_on_failed_read;
    bool cancelled_by_read;
    bool cancel_on_complete_read,expire_on_complete_read;
    unsigned read_calls;
    bool fail_purge;
    bool cancel_on_purge;
    bool cancel_on_failed_write;
    bool cancelled_by_write;
    bool cancelled_by_purge;
    bool cancel_pulse_on_keepalive;
    bool cancel_pulse_seen;
    bool pending_first,long_reply;
    bool force_ram_reply;
    bool advance_reply_clock;
    bool pending_used;
    unsigned identity_fixture; /* Only synthetic test replies, zero disables. */
    bool negative_faults,negative_all_reads,quiet_except_id;
    uint8_t only_read_id;
    bool extended_negative;
    bool negative_rpm;
    bool negative_clear;
    bool wrong_key;
    bool reject_everything;
    unsigned int cancel_after;
    uint8_t readings[512];
    size_t reading_count;
    uint8_t key_hi,key_lo;
} mock_2j;
static mock_2j g;
static int failures;
#define CHECK(p) do { if (!(p)) { \
 fprintf(stderr,"MEMS2J_SESSION_SELFTEST_FAIL line %d %s\n",__LINE__,#p); \
 failures++; \
} } while(0)

static void reset_fake(void)
{
    memset(&g,0,sizeof(g));
    g.echo=true;
}
static bool push_bytes(const uint8_t* b,size_t count)
{
    if (!b || g.total+count>sizeof(g.queue))return false;
    memcpy(g.queue+g.total,b,count);
    g.total+=count;
    return true;
}
static bool push_reply(const uint8_t* payload,size_t count)
{
    uint8_t frame[MEMS_CODEC_MAX_PAYLOAD+2u],sum;
    if(!payload||!count||count>MEMS_CODEC_MAX_PAYLOAD)return false;
    frame[0]=(uint8_t)count;sum=frame[0];
    for(size_t i=0;i<count;++i){frame[i+1]=payload[i];sum=(uint8_t)(sum+payload[i]);}
    frame[count+1]=sum;
    return push_bytes(frame,count+2);
}
static HANDLE WINAPI FakeCreateFileA(LPCSTR path,DWORD access,DWORD sharing,
                                      LPSECURITY_ATTRIBUTES security,
                                      DWORD mode,DWORD attr,HANDLE template_file)
{
    (void)access;(void)sharing;(void)security;(void)mode;
    (void)attr;(void)template_file;
    g.opens++;
    if (g.fail_port || !path || strcmp(path,"INVALID")==0)
        return INVALID_HANDLE_VALUE;
    return (HANDLE)(uintptr_t)0xC0FFEE;
}
static BOOL WINAPI FakeCloseHandle(HANDLE h)
{
    (void)h;
    g.closes++;
    return TRUE;
}
static BOOL WINAPI FakeGetCommState(HANDLE h,LPDCB dcb)
{
    (void)h;
    return dcb && dcb->DCBlength==sizeof(*dcb);
}
static BOOL WINAPI FakeSetCommState(HANDLE h,LPDCB dcb)
{
    (void)h;
    if(!dcb)return FALSE;
    if(dcb->BaudRate==10400 && dcb->ByteSize==8 &&
       dcb->Parity==NOPARITY && dcb->StopBits==ONESTOPBIT)
        g.ports_10400++;
    else return FALSE;
    return TRUE;
}
static BOOL WINAPI FakeGetCommTimeouts(HANDLE h,LPCOMMTIMEOUTS t)
{
    (void)h;
    if(!t)return FALSE;
    memset(t,0,sizeof(*t));
    return TRUE;
}
static BOOL WINAPI FakeSetCommTimeouts(HANDLE h,LPCOMMTIMEOUTS t)
{
    (void)h;
    return t && t->ReadTotalTimeoutConstant==40 &&
           t->WriteTotalTimeoutConstant==400;
}
static BOOL WINAPI FakePurgeComm(HANDLE h,DWORD mask)
{
    (void)h;
    if(g.cancel_on_purge)g.cancelled_by_purge=true;
    if(g.fail_purge)return FALSE;
    if(mask & PURGE_RXCLEAR)g.total=g.cursor=0;
    if(g.cancel_on_purge)g.cancelled_by_purge=true;
    return TRUE;
}
static BOOL WINAPI FakeSetCommBreak(HANDLE h)
{
    (void)h;
    g.break_on++;
    return !g.fail_break;
}
static BOOL WINAPI FakeClearCommBreak(HANDLE h)
{
    (void)h;
    g.break_off++;
    return !g.fail_break;
}
static ULONGLONG WINAPI FakeGetTickCount64(void){return g.clock_ms;}
static VOID WINAPI FakeSleep(DWORD n) {g.clock_ms+=(n?n:1);}
static BOOL WINAPI FakeFlushFileBuffers(HANDLE h)
{
    (void)h;
    return TRUE;
}
static BOOL WINAPI FakeWriteFile(HANDLE h,LPCVOID bytes,DWORD n,
                                 LPDWORD written,LPOVERLAPPED o)
{
    const uint8_t *wire=(const uint8_t*)bytes;
    uint8_t cmd[96];
    size_t cmd_n=0;
    (void)h;(void)o;
    if(g.fail_write&&g.cancel_on_failed_write)g.cancelled_by_write=true;
    if (!wire || !written) return FALSE;
    if(g.fail_write){*written=g.failed_write_bytes;return FALSE;}
    if(g.reject_everything ||
        (g.fail_write_after && g.total_writes>=g.fail_write_after))return FALSE;
    *written=n;
    g.total_writes++;
    /* Some KKL devices echo every byte. Echo may arrive fragmented. */
    if (g.echo && !push_bytes(wire,n))return FALSE;
    if (n==5 && memcmp(wire,"\x81\x13\xf7\x81\x0c",5)==0) {
        const uint8_t ack[]={0xC1,0xD5,0x8F};
        g.init_count++;
        if (!g.no_wake && !push_reply(ack,sizeof(ack)))return FALSE;
        return TRUE;
    }
    /* Independent ECU request decoder: do not use the production codec. */
    if(n<3||wire[0]<1||wire[0]>sizeof(cmd)||n!=(DWORD)wire[0]+2u)return FALSE;
    {uint8_t sum=0;for(DWORD i=0;i<n-1;++i)sum=(uint8_t)(sum+wire[i]);
     if(sum!=wire[n-1])return FALSE;}
    cmd_n=wire[0];memcpy(cmd,wire+1,cmd_n);
    if (cmd_n>=2 && cmd[0]==0x10 && cmd[1]==0xA0) {
        const uint8_t ack[]={0x50};
        g.start_count++;
        return push_reply(ack,sizeof(ack));
    }
    if (cmd_n>=2 && cmd[0]==0x27 && cmd[1]==0x01) {
        uint8_t ack[]={0x67,0x01,0x12,0x34};
        if(g.zero_seed)ack[2]=ack[3]=0;
        g.seed_count++;
        if(g.no_key)return TRUE;
        return push_reply(ack,sizeof(ack));
    }
    if (cmd_n>=4 && cmd[0]==0x27 && cmd[1]==0x02) {
        const uint8_t ack[]={0x67,0x02};
        g.key_count++;
        g.key_hi=cmd[2]; g.key_lo=cmd[3];
        if (g.wrong_key ||
            ((uint16_t)cmd[2]<<8 | cmd[3])!=(g.zero_seed?0:0x8247))
            return TRUE;
        return push_reply(ack,sizeof(ack));
    }
    if (cmd_n && cmd[0]==0x3E) {
        const uint8_t ack[]={0x7E};
        g.keepalives++;
        return push_reply(ack,sizeof(ack));
    }
    if(cmd_n==5&&cmd[0]==0x23){
        if(g.force_ram_reply&&cmd[1]==0&&cmd[2]==2&&cmd[3]==0x30&&cmd[4]==8){
            const uint8_t payload[]={0x63,0,0,1,0x0A,0,0,1,0x12};
            return push_reply(payload,sizeof(payload));
        }
        return TRUE; /* default intentionally no reply */
    }
    if (cmd_n>=2 && cmd[0]==0x21) {
        uint8_t reply[]={0x61,0,0x0B,0xB8};
        const uint8_t pending[]={0x7F,0x21,0x78};
        const uint8_t denied[]={0x7F,0x21,0x31};
        g.read_count++;
        if(g.reading_count<sizeof(g.readings))
            g.readings[g.reading_count++]=cmd[1];
        if(g.pending_first && !g.pending_used) {
            g.pending_used=true;
            if(!push_reply(pending,sizeof(pending)))return FALSE;
        }
        if(g.quiet_except_id&&cmd[1]!=g.only_read_id)return TRUE;
        if(g.negative_all_reads||(g.negative_faults && cmd[1]==0x19) ||
           (g.negative_rpm && cmd[1]==0x09))
        {
            const uint8_t extended[]={0x7F,0x21,0x31,0x01};
            return g.extended_negative?push_reply(extended,sizeof(extended)):push_reply(denied,sizeof(denied));
        }
        if(g.identity_fixture&&(cmd[1]==0x0Eu||cmd[1]==0x32u||cmd[1]==0x33u)){
            uint8_t id[18]={0x61,cmd[1]};
            if(g.identity_fixture==1u)return push_reply(denied,sizeof(denied));
            if(g.identity_fixture==2u)return push_reply(id,2);
            if(g.identity_fixture==3u){memset(id+2,0xFF,16);return push_reply(id,sizeof(id));}
            const char* name=g.identity_fixture==6u?"ADJMP002":
                g.identity_fixture==5u&&cmd[1]==0x33u?"OTHER001":"UNKNOWN1";
            if(cmd[1]==0x0Eu){
                for(unsigned k=0;k<8u;++k)id[2u+2u*k]=id[3u+2u*k]=(uint8_t)name[k];
            }else if(cmd[1]==0x32u){memcpy(id+2,name,8);memcpy(id+10,"CALIB001",8);}
            else {memcpy(id+2,"CALIB001",8);memcpy(id+10,name,8);}
            return push_reply(id,sizeof(id));
        }
        if(g.long_reply){
            uint8_t long_reply[MEMS_CODEC_MAX_PAYLOAD]={0x61,0};
            long_reply[1]=cmd[1];
            for(size_t i=2;i<sizeof(long_reply);++i)long_reply[i]=(uint8_t)(i^0xA5u);
            return push_reply(long_reply,sizeof(long_reply));
        }
        reply[1]=cmd[1];
        if(cmd[1]==0x19) {
            const uint8_t raw_faults[]={0x61,0x19,0x00,0x00,0x12};
            return push_reply(raw_faults,sizeof(raw_faults));
        }
        return push_reply(reply,sizeof(reply));
    }
    if (cmd_n>=2 && cmd[0]==0x31 && cmd[1]==0xCB) {
        const uint8_t positive[]={0x71,0xCB};
        const uint8_t negative[]={0x7F,0x31,0x22};
        g.clear_count++;
        CHECK(cmd_n==17);
        return g.negative_clear ?
            push_reply(negative,sizeof(negative)):
            push_reply(positive,sizeof(positive));
    }
    return FALSE;
}
static BOOL WINAPI FakeReadFile(HANDLE h,LPVOID out,DWORD max,LPDWORD got,
                                LPOVERLAPPED o)
{
    size_t n;
    (void)h;(void)o;
    ++g.read_calls;
    if(g.fail_read&&g.cancel_on_failed_read)g.cancelled_by_read=true;
    if (!out || !got)return FALSE;
    if(g.fail_read && g.partial_failed_read && max>=2){
        ((uint8_t*)out)[0]=0xA5;((uint8_t*)out)[1]=0x5A;*got=2;return FALSE;
    }
    if(g.fail_read)return FALSE;
    n=g.total-g.cursor;
    if(n>max)n=max;
    if(n>3)n=3; /* Split initial command, echo, pending, data packets. */
    if(n)memcpy(out,g.queue+g.cursor,n);
    if(n&&g.advance_reply_clock)g.clock_ms+=3;
    g.cursor+=n;
    if(n&&g.cursor==g.total){
        if(g.cancel_on_complete_read)g.cancelled_by_read=true;
        if(g.expire_on_complete_read)g.clock_ms+=60001u;
    }
    *got=(DWORD)n;
    return TRUE;
}

/* This fake input/test compile contains the EXACT production module with
 * every external Win32 call intercepted by deterministic fake functions. */
#define CreateFileA FakeCreateFileA
#define CloseHandle FakeCloseHandle
#define GetCommState FakeGetCommState
#define SetCommState FakeSetCommState
#define GetCommTimeouts FakeGetCommTimeouts
#define SetCommTimeouts FakeSetCommTimeouts
#define PurgeComm FakePurgeComm
#define SetCommBreak FakeSetCommBreak
#define ClearCommBreak FakeClearCommBreak
#define GetTickCount64 FakeGetTickCount64
#define Sleep FakeSleep
#define FlushFileBuffers FakeFlushFileBuffers
#define WriteFile FakeWriteFile
#define ReadFile FakeReadFile
static unsigned direct_tx,direct_rx;
static void capture_direct(int direction,const uint8_t* bytes,size_t length)
{
    CHECK(bytes&&length);
    if(direction==1)++direct_tx;
    else if(direction==2)++direct_rx;
    else CHECK(false);
}
#define MEMS_NATIVE_TRACE_FALLBACK capture_direct
#include "mems2j_session.c"
#undef CreateFileA
#undef CloseHandle
#undef GetCommState
#undef SetCommState
#undef GetCommTimeouts
#undef SetCommTimeouts
#undef PurgeComm
#undef SetCommBreak
#undef ClearCommBreak
#undef GetTickCount64
#undef Sleep
#undef FlushFileBuffers
#undef WriteFile
#undef ReadFile

static bool fake_cancel(void* ctx)
{
    (void)ctx;
    if(g.cancel_pulse_on_keepalive && g.keepalives && !g.cancel_pulse_seen){
        g.cancel_pulse_seen=true;return true;
    }
    return g.cancelled_by_read || g.cancelled_by_write || g.cancelled_by_purge || (g.cancel_after!=0 && g.clock_ms>=g.cancel_after);
}
static void collect_trace(void* user,int direction,uint64_t at,
                          const uint8_t* bytes,size_t n)
{
    (void)user;
    CHECK(n>0 && bytes!=NULL && at==g.clock_ms);
    if (direction==1)g.trace_tx++;
    else if(direction==2){
        g.trace_rx++;
        if(g.fail_read && g.partial_failed_read)CHECK(n==2 && bytes[0]==0xA5 && bytes[1]==0x5A);
    }
    else CHECK(0);
}
static void collect_cycle(void* user,uint8_t id,bool ok,
                          const uint8_t* bytes,size_t n)
{
    (void)id;
    if(user){
        mems_manager_mems2j_session *active=(mems_manager_mems2j_session*)user;
        unsigned writes=g.total_writes;
        mems_manager_exchange_timing t={0};
        mems_manager_framed_reply ev={0};
        const bool current=mems_manager_mems2j_get_exchange_timing(active,&t);
        const bool have=mems_manager_mems2j_get_last_reply(active,&ev);
        if(current)CHECK(t.sequence==active->timing.sequence&&t.requested_service==0x21u);
        if(ok)CHECK(current&&have&&ev.terminal&&ev.length==n&&
                    ev.sequence==t.sequence&&bytes&&!memcmp(ev.bytes,bytes,n));
        if(have){
            CHECK(current&&ev.sequence==t.sequence&&ev.requested_service==t.requested_service);
            if(ev.length>=3u&&ev.bytes[0]==0x7Fu&&ev.terminal){
                CHECK(!ok&&ev.bytes[1]==0x21u&&ev.bytes[2]==0x31u);
                ++g.callback_negative_evidence;
            }
        }
        CHECK(!mems_manager_mems2j_keepalive(active));
        mems_manager_mems2j_close(active);
        CHECK(g.total_writes==writes&&g.closes==0);
    }
    g.callback_results++;
    if(ok) {
        CHECK(bytes!=NULL && n>=2 && bytes[0]==0x61 && bytes[1]==id);
        g.callback_positive++;
        if(id==0x00)g.callback_raw_only++;
    }else CHECK(n==0 && bytes==NULL);
}

int main(void)
{
    mems_manager_mems2j_session *s=NULL;
    mems_manager_mems2j_result result;
    uint8_t neg=0,raw[MEMS_CODEC_MAX_PAYLOAD];
    uint32_t timing=0;
    size_t length=0;
    unsigned int success=0;
    mems_codec_measurements decoded;
    /* Exercise the production dispatcher with and without a consumer.
     * Each wire event is delivered to exactly one sink. */
    {
        mems_manager_mems2j_session probe={0};
        const uint8_t tx[]={0xA5},rx[]={0x5A,0x33};
        direct_tx=direct_rx=0;
        report_io(&probe,1,tx,sizeof(tx));report_io(&probe,2,rx,sizeof(rx));
        CHECK(direct_tx==1&&direct_rx==1);
        probe.trace=collect_trace;
        report_io(&probe,1,tx,sizeof(tx));report_io(&probe,2,rx,sizeof(rx));
        CHECK(direct_tx==1&&direct_rx==1);
        probe.timing.sequence=1;probe.last_reply.sequence=1;probe.last_reply.length=3;
        mems_manager_exchange_timing t={0};
        mems_manager_framed_reply ev={0};
        probe.in_callback=true;
        CHECK(!mems_manager_mems2j_get_exchange_timing(&probe,&t)&&!mems_manager_mems2j_get_last_reply(&probe,&ev));
        CHECK(!t.sequence&&!ev.length);
        report_io(&probe,1,tx,sizeof(tx));
        CHECK(direct_tx==1&&direct_rx==1);
    }

    /* A session uses actual protocol replies, never documentary identity.
     * Exercise optional identity requests through the real native receiver
     * before measurements, DTC, keepalive and the existing clear command. */
    for(unsigned fixture=1;fixture<=6u;++fixture)for(unsigned echo=0;echo<2u;++echo){
        static const uint8_t ids[]={0x0E,0x32,0x33};
        uint8_t packets[3][MEMS_CODEC_MAX_PAYLOAD];
        size_t lengths[3]={0};
        mems_2j_identity_evidence identity={0};
        reset_fake();g.echo=echo!=0;g.identity_fixture=fixture;
        CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,collect_trace,NULL,&result)&&s&&result==MEMS_MANAGER_2J_OK);
        if(!s)continue;
        CHECK(g.reading_count==1u&&g.readings[0]==0x09u);
        for(unsigned k=0;k<3u;++k){
            const bool ok=mems_manager_mems2j_read_measurement(s,ids[k],packets[k],sizeof(packets[k]),&lengths[k],NULL);
            CHECK(ok==(fixture!=1u));
            CHECK(mems_manager_mems2j_is_open(s));
            if(ok)CHECK(lengths[k]==(fixture==2u?2u:18u)&&packets[k][0]==0x61u&&packets[k][1]==ids[k]);
            else CHECK(!lengths[k]&&mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE&&neg==0x31u);
        }
        CHECK(mems2j_decode_identity_evidence(packets[0],lengths[0],packets[1],lengths[1],packets[2],lengths[2],&identity)==(fixture!=1u));
        if(fixture!=1u){
            CHECK(identity.packet_mask==7u&&identity.candidate_mask==(fixture>=4u?7u:0u));
            CHECK(identity.conflict==(fixture==5u));
            CHECK(identity.candidate_count==(fixture>=4u?3u:0u));
            for(unsigned k=0;k<3u;++k)CHECK(identity.length[k]==lengths[k]&&!memcmp(identity.raw[k],packets[k],lengths[k]));
            if(fixture>=4u)CHECK(!strcmp(identity.display_name,fixture==6u?"ADJMP002":"UNKNOWN1"));
        }
        CHECK(mems_manager_mems2j_read_measurement(s,0x09,raw,sizeof(raw),&length,&decoded)&&length==4u&&decoded.count==1u&&decoded.metrics[0].value==3000);
        CHECK(mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length)&&length==5u&&raw[4]==0x12u);
        CHECK(mems_manager_mems2j_keepalive(s)&&mems_manager_mems2j_clear_faults(s)&&g.clear_count==1u);
        mems_manager_mems2j_close(s);s=NULL;CHECK(g.closes==1u);
    }

    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,collect_trace,NULL,&result));
    CHECK(s!=NULL && result==MEMS_MANAGER_2J_OK);
    CHECK(mems_manager_mems2j_is_open(s));
    CHECK(g.opens==1 && g.closes==0 && g.ports_10400==1);
    CHECK(g.break_on==1 && g.break_off>=2);
    CHECK(g.init_count==1 && g.start_count==1 && g.seed_count==1 && g.key_count==1);
    CHECK(g.key_hi==0x82 && g.key_lo==0x47);
    CHECK(g.keepalives==1 && g.read_count==1 && g.clear_count==0);
    CHECK(g.trace_tx>=6 && g.trace_rx>=6);
    CHECK(mems_manager_mems2j_read_measurement(
        s,0x09,raw,sizeof(raw),&length,&decoded));
    CHECK(length==4 && raw[0]==0x61 && raw[1]==0x09);
    CHECK(decoded.count==1 && decoded.metrics[0].value==3000);
    CHECK(mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(length==5 && raw[1]==0x19 && raw[4]==0x12);
    CHECK(mems_manager_mems2j_clear_faults(s) && g.clear_count==1);
    CHECK(mems_manager_mems2j_keepalive(s));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,&timing));
    CHECK(result==MEMS_MANAGER_2J_OK && neg==0 && timing<=350);
    CHECK(mems_manager_mems2j_read_cycle(s,collect_cycle,s,&success));
    CHECK(success==8 && g.callback_results==8 && g.callback_positive==8);
    CHECK(g.reading_count>=8 && g.readings[g.reading_count-8]==0x09);
    CHECK(g.readings[g.reading_count-7]==0x19);
    CHECK(g.callback_raw_only==1); /* first 'extra' = 0x00 */
    /* Maximum one-byte payload, fragmented at the actual transport boundary. */
    g.long_reply=true;
    CHECK(mems_manager_mems2j_read_measurement(s,0xE7,raw,sizeof(raw),&length,&decoded));
    CHECK(length==MEMS_CODEC_MAX_PAYLOAD&&raw[0]==0x61&&raw[1]==0xE7&&decoded.count==0);
    for(size_t i=2;i<length;++i)CHECK(raw[i]==(uint8_t)(i^0xA5u));
    {
        mems_manager_framed_reply evidence;
        size_t short_length=999;
        uint8_t short_buffer[2]={0xCD,0xCD};
        CHECK(!mems_manager_mems2j_read_measurement(s,0xE7,short_buffer,sizeof(short_buffer),&short_length,NULL));
        CHECK(short_length==999&&short_buffer[0]==0xCD&&short_buffer[1]==0xCD);
        CHECK(mems_manager_mems2j_get_last_reply(s,&evidence)&&evidence.length==255&&evidence.terminal&&evidence.requested_service==0x21);
        CHECK(evidence.wire_result==MEMS_MANAGER_2J_OK&&evidence.call_result==MEMS_MANAGER_2J_INVALID_ARGUMENT);
        CHECK(evidence.bytes[0]==0x61&&evidence.bytes[1]==0xE7);
        for(size_t j=2;j<255;++j)CHECK(evidence.bytes[j]==(uint8_t)(j^0xA5u));
        CHECK(!mems_manager_mems2j_read_measurement(s,0xE7,NULL,0,&short_length,NULL));
        mems_manager_framed_reply copy;
        CHECK(mems_manager_mems2j_get_last_reply(s,&copy)&&copy.sequence==evidence.sequence&&copy.length==evidence.length&&copy.call_result==evidence.call_result&&!memcmp(copy.bytes,evidence.bytes,255));
        CHECK(mems_manager_mems2j_read_measurement(s,0xE7,raw,sizeof(raw),&length,NULL));
        CHECK(mems_manager_mems2j_get_last_reply(s,&evidence)&&evidence.call_result==MEMS_MANAGER_2J_OK);
        CHECK(!mems_manager_mems2j_read_measurement(s,0xE7,NULL,0,&short_length,NULL));
        CHECK(mems_manager_mems2j_get_last_reply(s,&copy)&&copy.sequence==evidence.sequence&&copy.call_result==MEMS_MANAGER_2J_OK);
    }
    g.long_reply=false;
    mems_manager_mems2j_close(s);s=NULL;
    CHECK(g.closes==1);

    reset_fake();g.zero_seed=true;
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(g.key_count==1 && g.key_hi==0 && g.key_lo==0);
    mems_manager_mems2j_close(s);s=NULL;

    /* No echo is a legitimate cable mode; sensor 09 may be rejected
     * during optional Connect probe without invalidating the session. */
    reset_fake();
    g.echo=false; g.negative_rpm=true;
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,collect_trace,NULL,&result));
    CHECK(mems_manager_mems2j_is_open(s) && g.clear_count==0);
    g.negative_rpm=false;
    g.negative_faults=true;
    length=1984;
    CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(length==1984);
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,&timing));
    CHECK(result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE && neg==0x31);
    {
        mems_manager_framed_reply evidence;
        CHECK(mems_manager_mems2j_get_last_reply(s,&evidence)&&evidence.terminal&&evidence.length>=3&&evidence.bytes[0]==0x7F&&evidence.bytes[2]==0x31);
        CHECK(evidence.wire_result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE);
    }
    g.extended_negative=true;
    length=1984;
    CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(length==1984&&mems_manager_mems2j_is_open(s));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,&timing));
    CHECK(result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE&&neg==0x31);
    g.extended_negative=false;
    g.negative_faults=false;
    g.pending_first=true;
    CHECK(mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,&timing));
    CHECK(length==5 && result==MEMS_MANAGER_2J_OK && neg==0);
    /* A pre-existing queued positive reply must not hide a new rejection. */
    {const uint8_t stale[]={0x61,0x19,0x00,0x00,0xEE};CHECK(push_reply(stale,sizeof(stale)));}
    g.negative_faults=true;length=1984;
    CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(length==1984);
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL));
    CHECK(result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE&&neg==0x31);
    g.negative_faults=false;
    g.negative_clear=true;
    CHECK(!mems_manager_mems2j_clear_faults(s));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL));
    CHECK(result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE && neg==0x22);
    mems_manager_mems2j_close(s);s=NULL;

    reset_fake();
    g.no_wake=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL && result==MEMS_MANAGER_2J_TIMEOUT && g.closes==1);
    CHECK(g.start_count==0 && g.clear_count==0);

    reset_fake();
    g.no_key=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL && result==MEMS_MANAGER_2J_TIMEOUT && g.closes==1);
    CHECK(g.key_count==0);

    reset_fake();
    g.wrong_key=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL && result==MEMS_MANAGER_2J_TIMEOUT && g.closes==1);
    CHECK(g.clear_count==0);

    /* Cancellation during an optional probe remains a failure even
     * if the predicate is true for only one invocation. */
    reset_fake();g.cancel_pulse_on_keepalive=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    CHECK(s==NULL&&result==MEMS_MANAGER_2J_CANCELLED&&g.cancel_pulse_seen&&g.closes==1);
    CHECK(g.keepalives==1&&g.clear_count==0&&g.read_count==0);

    /* Hardware failures during optional post-authentication probes must
     * never be reported as a successful connection. */
    reset_fake();g.fail_write_after=4;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL&&result==MEMS_MANAGER_2J_WRITE_FAILURE&&g.closes==1);
    reset_fake();g.fail_write_after=5;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL&&result==MEMS_MANAGER_2J_WRITE_FAILURE&&g.closes==1);

    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    {
        unsigned before=g.total_writes;
        g.cancel_on_purge=true;
        length=1984;
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(g.total_writes==before&&length==1984);
        CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_CANCELLED);
        g.cancel_on_purge=false;g.cancelled_by_purge=false;
        g.fail_purge=true;
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(g.total_writes==before&&length==1984&&!mems_manager_mems2j_is_open(s));
        CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_PORT_FAILURE);
    }
    mems_manager_mems2j_close(s);s=NULL;
    /* Prior positive/negative payloads survive a zero-byte failed attempt
     * without becoming evidence of the failed transaction. */
    for(unsigned historical=0;historical<2u;++historical)
    for(unsigned failure=0;failure<6u;++failure){
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
        if(!s)continue;
        g.negative_faults=historical!=0u;
        CHECK(mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length)==!historical);
        mems_manager_framed_reply saved={0},copy={0};
        CHECK(mems_manager_mems2j_get_last_reply(s,&saved)&&saved.terminal);
        CHECK(saved.wire_result==(historical?MEMS_MANAGER_2J_NEGATIVE_RESPONSE:MEMS_MANAGER_2J_OK));
        const unsigned before=g.total_writes;
        if(failure==0u)g.cancelled_by_purge=true;
        else if(failure==1u)g.cancel_on_purge=true;
        else if(failure==2u)g.fail_purge=true;
        else {g.fail_write=true;g.failed_write_bytes=failure==3u?0u:failure==4u?1u:4u;}
        length=999;memset(raw,0xCD,sizeof(raw));
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(length==999&&raw[0]==0xCD&&g.total_writes==before);
        CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==
            (failure<2u?MEMS_MANAGER_2J_CANCELLED:failure==2u?MEMS_MANAGER_2J_PORT_FAILURE:MEMS_MANAGER_2J_WRITE_FAILURE));
        mems_manager_exchange_timing timing={0};
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&timing)&&timing.sequence!=saved.sequence);
        CHECK(!(timing.flags&MEMS_EXCHANGE_TX_COMPLETE));
        if(failure<4u){
            CHECK(mems_manager_mems2j_get_last_reply(s,&copy)&&!memcmp(&copy,&saved,sizeof(copy)));
            s->in_callback=true;s->cycle_result_current=true;
            CHECK(!mems_manager_mems2j_get_last_reply(s,&copy));
            s->cycle_result_current=false;s->in_callback=false;
        }else{
            memset(&copy,0xCD,sizeof(copy));
            unsigned char untouched[sizeof(copy)];memcpy(untouched,&copy,sizeof(copy));
            CHECK(!mems_manager_mems2j_get_last_reply(s,&copy)&&!memcmp(&copy,untouched,sizeof(copy)));
        }
        if(failure<2u){
            g.cancel_on_purge=false;g.cancelled_by_purge=false;g.negative_faults=false;
            CHECK(mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
            CHECK(mems_manager_mems2j_get_last_reply(s,&copy)&&copy.sequence!=saved.sequence&&copy.wire_result==MEMS_MANAGER_2J_OK);
        }
        mems_manager_mems2j_close(s);s=NULL;
    }
    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    g.fail_write_after=g.total_writes+1;
    CHECK(!mems_manager_mems2j_read_cycle(s,collect_cycle,s,&success));
    CHECK(success==1&&!mems_manager_mems2j_is_open(s));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_WRITE_FAILURE);
    {
        mems_manager_framed_reply preserved={0};
        mems_manager_exchange_timing current={0};
        CHECK(mems_manager_mems2j_get_last_reply(s,&preserved)&&preserved.terminal);
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&current)&&current.sequence!=preserved.sequence);
        CHECK(preserved.wire_result==MEMS_MANAGER_2J_OK&&current.wire_result==MEMS_MANAGER_2J_WRITE_FAILURE);
    }
    mems_manager_mems2j_close(s);s=NULL;
    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    g.cancel_on_purge=true;g.fail_purge=true;length=1984;
    {
        unsigned before=g.total_writes;
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(g.total_writes==before&&length==1984&&!mems_manager_mems2j_is_open(s));
        CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_CANCELLED);
    }
    mems_manager_mems2j_close(s);s=NULL;
    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    g.cancel_on_failed_write=true;g.fail_write=true;length=1984;
    CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(length==1984&&!mems_manager_mems2j_is_open(s));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_CANCELLED);
    mems_manager_mems2j_close(s);s=NULL;

    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    g.cancel_on_failed_read=true;g.fail_read=true;length=1984;
    CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(length==1984&&!mems_manager_mems2j_is_open(s));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_CANCELLED);
    mems_manager_mems2j_close(s);s=NULL;

    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    g.fail_read=true;length=1984;
    CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
    CHECK(length==1984&&!mems_manager_mems2j_is_open(s));
    CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_PORT_FAILURE);
    mems_manager_mems2j_close(s);s=NULL;

    /* A failed partial read is traced but must not publish any measurement. */
    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,collect_trace,NULL,&result));
    g.fail_read=true;g.partial_failed_read=true;
    {
        unsigned prior_rx=g.trace_rx;
        length=1984;memset(raw,0xCD,sizeof(raw));
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(length==1984 && raw[0]==0xCD && g.trace_rx==prior_rx+1);
        CHECK(!mems_manager_mems2j_is_open(s));
        CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,NULL)&&result==MEMS_MANAGER_2J_PORT_FAILURE);
    }
    mems_manager_mems2j_close(s);s=NULL;

    /* A complete, successful driver read can race cancellation or the
     * deadline. Retain the actual qualified payload, without publishing
     * a successful operation or performing another driver read. */
    for(unsigned stop=0;stop<2;++stop)for(unsigned negative=0;negative<2;++negative){
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
        g.negative_faults=negative!=0;
        g.cancel_on_complete_read=stop==0;g.expire_on_complete_read=stop==1;
        g.advance_reply_clock=true;
        length=1984;memset(raw,0xCD,sizeof(raw));
        const unsigned prior_reads=g.read_calls;
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(length==1984&&raw[0]==0xCD&&g.cursor==g.total);
        CHECK(g.read_calls-prior_reads==(unsigned)((g.total+2u)/3u));
        CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,&timing)&&result==(stop?MEMS_MANAGER_2J_TIMEOUT:MEMS_MANAGER_2J_CANCELLED));
        CHECK(neg==(negative?0x31u:0u)&&timing>0);
        mems_manager_framed_reply ev;
        CHECK(mems_manager_mems2j_get_last_reply(s,&ev)&&ev.terminal&&ev.length==(negative?3u:5u));
        CHECK(ev.bytes[0]==(negative?0x7Fu:0x61u)&&ev.wire_result==(uint32_t)result);
        if(negative)CHECK(ev.bytes[2]==0x31);
        mems_manager_mems2j_close(s);s=NULL;
    }

    /* A cycle must deliver the same terminal raw evidence as a direct read,
     * but must not claim a successful cycle after cancellation or all timeouts. */
    for(unsigned stop=0;stop<2u;++stop)for(unsigned negative=0;negative<2u;++negative){
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
        g.negative_rpm=negative!=0;
        g.cancel_on_complete_read=stop==0;g.expire_on_complete_read=stop==1;
        g.advance_reply_clock=true;
        const unsigned prior_writes=g.total_writes;
        success=999;
        CHECK(!mems_manager_mems2j_read_cycle(s,collect_cycle,s,&success));
        CHECK(g.callback_results==(stop?8u:1u));
        CHECK(success==g.callback_positive);
        CHECK(g.callback_positive==(stop?8u-negative:1u-negative));
        CHECK(g.callback_negative_evidence==negative);
        CHECK(g.total_writes-prior_writes==(stop?8u:1u));
        CHECK(mems_manager_mems2j_last_transaction(s,&result,&neg,&timing)&&result==(stop?MEMS_MANAGER_2J_TIMEOUT:MEMS_MANAGER_2J_CANCELLED));
        CHECK(neg==(!stop&&negative?0x31u:0u)&&timing>0);
        mems_manager_mems2j_close(s);s=NULL;
    }

    /* Stopping before any scheduled primary/extra read must not consume
     * those rotation positions; the next full cycle resumes the sequence. */
    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    g.cancel_on_complete_read=true;
    CHECK(!mems_manager_mems2j_read_cycle(s,collect_cycle,s,&success));
    CHECK(s->primary_position==0u&&s->extra_position==0u);
    g.cancel_on_complete_read=false;g.cancelled_by_read=false;
    const size_t before_cycle=g.reading_count;
    CHECK(mems_manager_mems2j_read_cycle(s,NULL,NULL,&success)&&success==8u);
    CHECK(g.reading_count==before_cycle+8u);
    for(size_t k=0;k<4u;++k)CHECK(g.readings[before_cycle+2u+k]==g_primary[k]);
    CHECK(g.readings[before_cycle+6u]==g_extra[0]&&g.readings[before_cycle+7u]==g_extra[1]&&
          s->primary_position==4u&&s->extra_position==2u);
    mems_manager_mems2j_close(s);s=NULL;

    /* Independent current Manager ID list; all slots must be reached
     * automatically, not merely accepted by the direct read API. */
    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    const uint8_t expected_ids[]={0x09,0x19,0x01,0x03,0x07,0x08,0x0A,0x0F,0x10,0x12,0x13,
        0x00,0x02,0x05,0x06,0x0B,0x0C,0x0D,0x11,0x21,0x25,0x3A,
        0x04,0x0E,0x14,0x15,0x16,0x17,0x18,0x20,0x24,0x32,0x33,0x35};
    bool seen[256]={false};
    g.reading_count=0;
    for(unsigned cycle=0;cycle<12u;++cycle){
        CHECK(mems_manager_mems2j_read_cycle(s,NULL,NULL,&success)&&success==8u);
        CHECK(g.reading_count==(cycle+1u)*8u);
    }
    for(size_t k=0;k<g.reading_count;++k)seen[g.readings[k]]=true;
    for(size_t k=0;k<sizeof(expected_ids);++k)CHECK(seen[expected_ids[k]]);
    for(unsigned id=0;id<256u;++id){
        bool expected=false;
        for(size_t k=0;k<sizeof(expected_ids);++k)if(expected_ids[k]==id)expected=true;
        CHECK(seen[id]==expected);
    }
    mems_manager_mems2j_close(s);s=NULL;

    /* No reply in the normal schedule: reach the last documented extra
     * ID without repeating any request. A refusal proves communication
     * but must not be counted as a positive read or successful cycle. */
    for(unsigned mode=0;mode<3u;++mode){
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
        g.reading_count=0;g.quiet_except_id=mode!=2u;
        g.only_read_id=mode==0u?0x35u:0xFEu;g.negative_all_reads=mode==2u;
        CHECK(mems_manager_mems2j_read_cycle(s,collect_cycle,NULL,&success)==(mode==0u));
        CHECK(success==(mode==0u?1u:0u));
        CHECK(g.reading_count==(mode==2u?8u:sizeof(expected_ids)));
        CHECK(g.callback_results==g.reading_count);
        memset(seen,0,sizeof(seen));
        for(size_t k=0;k<g.reading_count;++k){
            CHECK(!seen[g.readings[k]]);seen[g.readings[k]]=true;
        }
        if(mode!=2u)for(size_t k=0;k<sizeof(expected_ids);++k)CHECK(seen[expected_ids[k]]);
        CHECK(mems_manager_mems2j_is_open(s));
        mems_manager_mems2j_close(s);s=NULL;
    }

    /* Failed initial purge must preserve concurrent cancellation. */
    reset_fake();g.fail_purge=true;g.cancel_on_purge=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    CHECK(s==NULL&&result==MEMS_MANAGER_2J_CANCELLED&&g.closes==1&&g.total_writes==0);
    reset_fake();g.fail_purge=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    CHECK(s==NULL&&result==MEMS_MANAGER_2J_PORT_FAILURE&&g.closes==1&&g.total_writes==0);

    reset_fake();
    g.fail_port=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL && result==MEMS_MANAGER_2J_PORT_FAILURE);

    reset_fake();
    g.fail_break=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL && result==MEMS_MANAGER_2J_PORT_FAILURE && g.closes==1);

    reset_fake();
    g.fail_write=true;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    CHECK(s==NULL && result==MEMS_MANAGER_2J_WRITE_FAILURE && g.closes==1);

    reset_fake();
    g.cancel_after=220;
    CHECK(!mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    CHECK(s==NULL && result==MEMS_MANAGER_2J_CANCELLED);
    CHECK(g.clear_count==0 && g.closes==1);

    reset_fake();
    CHECK(!mems_manager_mems2j_connect(NULL,&s,NULL,NULL,NULL,&result));
    CHECK(result==MEMS_MANAGER_2J_INVALID_ARGUMENT);
    CHECK(!mems_manager_mems2j_connect("COM99",NULL,NULL,NULL,NULL,&result));
    CHECK(!mems_manager_mems2j_is_open(NULL));
    CHECK(!mems_manager_mems2j_keepalive(NULL));
    CHECK(!mems_manager_mems2j_clear_faults(NULL));
    mems_manager_mems2j_close(NULL);

    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
    {
        const uint8_t request[]={0x21,0x09},prefix[]={0x61,0x09};
        mems_2j_transaction_report report;
        CHECK(mems_manager_mems2j_transaction(s,request,2,prefix,2,500,raw,sizeof(raw),&length,&report));
        CHECK(length==4&&raw[2]==0x0B&&raw[3]==0xB8&&report.result==MEMS_MANAGER_2J_OK);
        g.negative_rpm=true;length=999;
        CHECK(!mems_manager_mems2j_transaction(s,request,2,prefix,2,500,raw,sizeof(raw),&length,&report));
        CHECK(length==999&&report.result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE&&report.negative_response_code==0x31);
    }
    mems_manager_mems2j_close(s);s=NULL;
    /* Base wire identity and caller data expectations are independent.
     * Exercise both exported read APIs through the actual native receiver
     * with fragmented echo and checksum-valid positive payloads. */
    for(unsigned svc=0;svc<3u;++svc)for(unsigned checked=0;checked<2u;++checked)
    for(unsigned scenario=0;scenario<3u;++scenario){
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
        if(!s)continue;
        const uint8_t requests[3][5]={{0x21,0x09},{0x3E},{0x23,0,2,0x30,8}};
        const uint8_t replies[3][9]={{0x61,0x09,0x0B,0xB8},{0x7E},{0x63,0,0,1,0x0A,0,0,1,0x12}};
        const size_t request_sizes[]={2,1,5},reply_sizes[]={4,1,9};
        const size_t base_prefix=svc==0u?2u:1u;
        uint8_t prefix[10]={0};
        memcpy(prefix,replies[svc],reply_sizes[svc]);
        const size_t prefix_size=scenario==0u?base_prefix:base_prefix+1u;
        if(scenario==2u)prefix[base_prefix]^=0xFFu;
        const bool valid=scenario==0u||(scenario==1u&&svc!=1u);
        g.force_ram_reply=true;
        const unsigned prior=g.total_writes;
        length=999;memset(raw,0xCD,sizeof(raw));
        mems_2j_transaction_report tr;
        const bool ok=checked?mems_manager_mems2j_transaction_checked(s,requests[svc],request_sizes[svc],
            prefix,prefix_size,500,prefix_size,sizeof(raw),raw,sizeof(raw),&length,&tr):
            mems_manager_mems2j_transaction(s,requests[svc],request_sizes[svc],
            prefix,prefix_size,500,raw,sizeof(raw),&length,&tr);
        CHECK(ok==valid&&g.total_writes==prior+1u);
        CHECK(tr.result==(valid?MEMS_MANAGER_2J_OK:MEMS_MANAGER_2J_PROTOCOL_FAILURE)&&!tr.negative_response_code);
        CHECK(length==(valid?reply_sizes[svc]:999u));
        CHECK(valid?!memcmp(raw,replies[svc],reply_sizes[svc]):raw[0]==0xCD);
        mems_manager_exchange_timing tm={0};
        mems_manager_framed_reply ev={0};
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&tm)&&mems_manager_mems2j_get_last_reply(s,&ev));
        CHECK(ev.sequence==tm.sequence&&ev.terminal&&ev.requested_service==requests[svc][0]&&
            ev.length==reply_sizes[svc]&&!memcmp(ev.bytes,replies[svc],reply_sizes[svc]));
        CHECK(tm.wire_result==MEMS_MANAGER_2J_OK&&ev.wire_result==MEMS_MANAGER_2J_OK&&ev.call_result==tr.result);
        CHECK((tm.flags&(MEMS_EXCHANGE_TX_COMPLETE|MEMS_EXCHANGE_TERMINAL|MEMS_EXCHANGE_POSITIVE))==
            (MEMS_EXCHANGE_TX_COMPLETE|MEMS_EXCHANGE_TERMINAL|MEMS_EXCHANGE_POSITIVE));
        CHECK(s->rom_reply_uncertain==(svc==2u&&!valid));
        if(svc==2u&&!valid){
            const unsigned stopped=g.total_writes;
            CHECK(!mems_manager_mems2j_transaction(s,requests[svc],5,prefix,1,500,raw,sizeof(raw),&length,&tr));
            CHECK(tr.result==MEMS_MANAGER_2J_PROTOCOL_FAILURE&&g.total_writes==stopped);
            CHECK(mems_manager_mems2j_read_measurement(s,0x09,raw,sizeof(raw),&length,NULL));
        }
        mems_manager_mems2j_close(s);s=NULL;
    }
    /* A cancelled request before transmission must not poison ROM reads;
     * a transmitted 23 with no terminal reply must never be retried on
     * the same session, even while ordinary diagnostic reads still work. */
    reset_fake();
    CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
    {
        const uint8_t request[]={0x23,0x10,0,0,1},prefix[]={0x63};
        mems_2j_transaction_report tr;
        unsigned before=g.total_writes;
        g.cancel_on_purge=true;length=999;
        CHECK(!mems_manager_mems2j_transaction_checked(s,request,5,prefix,1,100,2,2,raw,sizeof(raw),&length,&tr));
        CHECK(tr.result==MEMS_MANAGER_2J_CANCELLED&&g.total_writes==before&&!s->rom_reply_uncertain);
        g.cancel_on_purge=false;g.cancelled_by_purge=false;
        CHECK(!mems_manager_mems2j_transaction_checked(s,request,5,prefix,1,100,2,2,raw,sizeof(raw),&length,&tr));
        CHECK(tr.result==MEMS_MANAGER_2J_TIMEOUT&&g.total_writes==before+1&&s->rom_reply_uncertain&&length==999);
        before=g.total_writes;
        CHECK(!mems_manager_mems2j_transaction_checked(s,request,5,prefix,1,100,2,2,raw,sizeof(raw),&length,&tr));
        CHECK(tr.result==MEMS_MANAGER_2J_PROTOCOL_FAILURE&&g.total_writes==before&&length==999);
        CHECK(mems_manager_mems2j_read_measurement(s,0x09,raw,sizeof(raw),&length,NULL)&&s->rom_reply_uncertain);
    }
    mems_manager_mems2j_close(s);s=NULL;
    {
        mems_manager_exchange_timing a,b;
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&a)&&a.sequence);
        g.advance_reply_clock=true;g.pending_first=true;g.pending_used=false;
        CHECK(mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&b)&&b.sequence==a.sequence+1u&&b.requested_service==0x21u);
        CHECK(b.flags==(MEMS_EXCHANGE_TX_COMPLETE|MEMS_EXCHANGE_FIRST_MATCH|MEMS_EXCHANGE_TERMINAL|MEMS_EXCHANGE_POSITIVE));
        CHECK(b.pending_count==1u&&b.wire_result==MEMS_MANAGER_2J_OK&&b.negative_code==0);
        CHECK(b.start_ms<=b.tx_complete_ms&&b.tx_complete_ms<b.first_match_ms&&b.first_match_ms<=b.terminal_ms&&b.terminal_ms<=b.finish_ms);
        a=b;g.pending_first=false;g.negative_faults=true;
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&b)&&b.sequence==a.sequence+1u);
        CHECK(b.flags==(MEMS_EXCHANGE_TX_COMPLETE|MEMS_EXCHANGE_FIRST_MATCH|MEMS_EXCHANGE_TERMINAL|MEMS_EXCHANGE_NEGATIVE));
        CHECK(!b.pending_count&&b.negative_code==0x31&&b.first_match_ms==b.terminal_ms&&b.wire_result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE);
        a=b;g.negative_faults=false;
        CHECK(!mems_manager_mems2j_read_faults(s,NULL,sizeof(raw),&length));
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&b)&&b.sequence==a.sequence);
        g.cancel_on_purge=true;
        CHECK(!mems_manager_mems2j_read_faults(s,raw,sizeof(raw),&length));
        CHECK(mems_manager_mems2j_get_exchange_timing(s,&b)&&b.sequence==a.sequence+1u&&!b.flags&&b.wire_result==MEMS_MANAGER_2J_CANCELLED);
        mems_manager_mems2j_close(s);s=NULL;
    }
    /* The coverage API separates communication from successful reads
     * without changing the historical cycle's boolean or positive count. */
    for(unsigned scenario=0;scenario<7u;++scenario){
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,fake_cancel,NULL,NULL,&result));
        if(!s)continue;
        const unsigned prior_writes=g.total_writes;
        mems_manager_cycle_coverage report;
        memset(&report,0xCC,sizeof(report));
        g.negative_all_reads=scenario==1u;
        g.quiet_except_id=scenario==2u;g.only_read_id=0xFEu;
        if(scenario==3u){g.negative_faults=true;g.negative_rpm=true;}
        if(scenario>=4u){
            g.advance_reply_clock=true;
            g.cancel_on_complete_read=scenario==4u;
            g.expire_on_complete_read=scenario>=5u;
            g.negative_rpm=scenario==6u;
        }
        const bool responsive=mems_manager_mems2j_read_cycle_coverage(s,collect_cycle,s,&report);
        const unsigned attempts=scenario==2u?34u:scenario>=4u?1u:8u;
        const unsigned negs=scenario==1u?8u:scenario==3u?2u:scenario==6u?1u:0u;
        const unsigned positives=scenario==0u?8u:scenario==3u?6u:
            scenario==4u||scenario==5u?1u:0u;
        CHECK(responsive==(scenario==0u||scenario==1u||scenario==3u));
        CHECK(report.attempted==attempts&&report.positive==positives&&report.negative==negs&&
            report.other==attempts-positives-negs&&report.successful==(scenario>=4u?0u:positives));
        CHECK(report.responded==(positives||negs)&&report.transport_open&&
            report.cancelled==(scenario==4u)&&report.stopped_reply==(scenario>=4u));
        CHECK(g.callback_results==attempts&&g.callback_positive==positives&&
            g.callback_negative_evidence==negs&&g.total_writes-prior_writes==attempts);
        if(scenario==1u){
            success=999;const unsigned old_writes=g.total_writes;
            CHECK(!mems_manager_mems2j_read_cycle(s,NULL,NULL,&success)&&success==0u&&g.total_writes-old_writes==8u);
        }
        mems_manager_mems2j_close(s);s=NULL;
    }
    {
        mems_manager_cycle_coverage report;
        memset(&report,0xCC,sizeof(report));
        CHECK(!mems_manager_mems2j_read_cycle_coverage(NULL,NULL,NULL,&report));
        CHECK(!report.attempted&&!report.responded&&!report.transport_open);
        reset_fake();
        CHECK(mems_manager_mems2j_connect("COM99",&s,NULL,NULL,NULL,&result));
        if(s){
            const unsigned writes=g.total_writes;
            CHECK(!mems_manager_mems2j_read_cycle_coverage(s,NULL,NULL,NULL)&&g.total_writes==writes);
            s->in_callback=true;report.attempted=999;
            CHECK(!mems_manager_mems2j_read_cycle_coverage(s,NULL,NULL,&report)&&report.attempted==999&&g.total_writes==writes);
            s->in_callback=false;mems_manager_mems2j_close(s);s=NULL;
        }
    }
    if(failures){
        fprintf(stderr,"MEMS2J_SESSION_SELFTEST_FAIL %d\n",failures);
        return 1;
    }
    puts("MEMS2J_SESSION_SELFTEST_PASS: 10400/8N1 25ms BREAK, full auth, echo, 21xx, DTC, 31CB, pending, errors and trace");
    return 0;
}
