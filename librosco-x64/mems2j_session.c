/*
 * Qt-free native 2J diagnostic Session. Behavioral source:
 * Session 205 mems2jprotocol.h lines 206-405.
 *
 * This file is NOT called by the existing Manager 205. No need to modify
 * Manager, its Connect button, or its source to build/test this new DLL.
 * Existing ROSCO and legacy 2J codec implementations are left unchanged.
 *
 * Protocol:
 * 10400 8N1 K-Line, 200ms idle, 25ms BREAK, 75ms settle,
 * 81 13 F7 81 0C unframed fast wake; expected C1 D5 8F;
 * 10 A0 / 50; 27 01 / 67 01 seed; 27 02 key / 67 02;
 * optional 3E / 7E, 21 09 / 61 09.
 * Read 21 XX / 61 XX. Explicit 31 CB + 15x00 / 71 CB clears faults.
 *
 * All writes and reads are synchronous, on the calling thread.
 * Optional raw file trace only when configured and no callback owns it.
 * No Qt, COM auto-discovery, programming or UI.
 */
#include "mems2j_session.h"
#include "native_trace_sink.h"
#include "session_timeouts_internal.h"
#include <stdlib.h>
#include <string.h>

#define M2J_RX_MAX 512u
#define M2J_WIRE_MAX (MEMS_CODEC_MAX_PAYLOAD + 2u)

struct mems_manager_mems2j_session {
    HANDLE port;
    bool in_callback;
    bool cycle_result_current; /* read-only access to the completed current exchange */
    uint32_t response_override_ms;
    bool ready;
    bool rom_reply_uncertain; /* service 63 does not echo the requested address */
    mems_manager_mems2j_cancel_fn cancelled;
    mems_manager_mems2j_trace_fn trace;
    void *user;
    uint8_t received[M2J_RX_MAX];
    size_t received_count;
    uint8_t sent[M2J_WIRE_MAX];
    size_t sent_count;
    unsigned int primary_position;
    unsigned int extra_position;
    mems_manager_mems2j_result last_result;
    uint8_t last_negative;
    uint32_t last_duration;
    mems_manager_exchange_timing timing;
    mems_manager_framed_reply last_reply;
};

static const uint8_t g_initial[] = {0x81,0x13,0xF7,0x81,0x0C};
static const uint8_t g_primary[] =
    {0x01,0x03,0x07,0x08,0x0A,0x0F,0x10,0x12,0x13};
static const uint8_t g_extra[] =
    {0x00,0x02,0x05,0x06,0x0B,0x0C,0x0D,0x11,0x21,0x25,0x3A,
     0x04,0x0E,0x14,0x15,0x16,0x17,0x18,0x20,0x24,0x32,0x33,0x35};

static bool port_ok(HANDLE port)
{
    return port != NULL && port != INVALID_HANDLE_VALUE;
}
static bool is_cancelled(mems_manager_mems2j_session *s)
{
    bool cancelled;
    if(!s||!s->cancelled)return false;
    if(s->in_callback)return true;
    s->in_callback=true;
    cancelled=s->cancelled(s->user);
    s->in_callback=false;
    return cancelled;
}
static void set_result(mems_manager_mems2j_session *s,
                       mems_manager_mems2j_result status,
                       uint8_t negative, uint32_t duration)
{
    if (s) {
        s->last_result = status;
        s->last_negative = negative;
        s->last_duration = duration;
    }
}
static uint32_t elapsed_ms(ULONGLONG started)
{
    ULONGLONG elapsed = GetTickCount64() - started;
    return elapsed > UINT32_MAX ? UINT32_MAX : (uint32_t)elapsed;
}
static bool delay_cancelable(mems_manager_mems2j_session *s, DWORD ms)
{
    const ULONGLONG begin = GetTickCount64();
    for (;;) {
        ULONGLONG elapsed=GetTickCount64()-begin;
        if(elapsed>=ms)break;
        ULONGLONG left=ms-elapsed;
        if (is_cancelled(s)) return false;
        Sleep((DWORD)(left < 20u ? left : 20u));
    }
    return !is_cancelled(s);
}
static void report_io(mems_manager_mems2j_session *s, int direction,
                      const uint8_t *bytes, size_t size)
{
    if(!s||s->in_callback||!bytes||!size)return;
    if(s->trace){
        s->in_callback=true;
        s->trace(s->user,direction,(uint64_t)GetTickCount64(),bytes,size);
        s->in_callback=false;
    }else MEMS_NATIVE_TRACE_FALLBACK(direction,bytes,size);
}
static void consume(mems_manager_mems2j_session *s, size_t n)
{
    if (n >= s->received_count) {
        s->received_count = 0;
        return;
    }
    memmove(s->received, s->received + n, s->received_count - n);
    s->received_count -= n;
}

static bool configure_port(HANDLE port)
{
    DCB dcb;
    COMMTIMEOUTS timeout;
    if (!port_ok(port)) return false;
    memset(&dcb, 0, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(port, &dcb) || !GetCommTimeouts(port, &timeout))
        return false;
    dcb.BaudRate = 10400;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_DISABLE;
    dcb.fRtsControl = RTS_CONTROL_DISABLE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    dcb.fNull = FALSE;
    dcb.fErrorChar = FALSE;
    dcb.fAbortOnError = FALSE;
    dcb.fDsrSensitivity = FALSE;
    timeout.ReadIntervalTimeout = 20;
    timeout.ReadTotalTimeoutMultiplier = 0;
    timeout.ReadTotalTimeoutConstant = 40;
    timeout.WriteTotalTimeoutMultiplier = 0;
    timeout.WriteTotalTimeoutConstant = 400;
    return SetCommState(port, &dcb) && SetCommTimeouts(port, &timeout);
}
static bool transmit(mems_manager_mems2j_session *s,
                     const uint8_t *bytes, size_t size,bool* transmitted)
{
    DWORD written = 0;
    if (!s || !port_ok(s->port) || !bytes ||
        size == 0 || size > sizeof(s->sent)) {
        set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,0);
        return false;
    }
    if(is_cancelled(s)){
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,0);return false;
    }
    /* Bytes already queued BEFORE transmission cannot answer this request.
     * This does not resolve a late reply arriving AFTER a new command. */
    s->received_count=0;
    if(!PurgeComm(s->port,PURGE_RXCLEAR)){
        s->ready=false;set_result(s,is_cancelled(s)?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_PORT_FAILURE,0,0);return false;
    }
    /* Cancellation can arrive while clearing the receive queue. */
    if(is_cancelled(s)){
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,0);return false;
    }
    /* Record first: the response may include this command as USB echo. */
    memcpy(s->sent, bytes, size);
    s->sent_count = size;
    BOOL wrote=WriteFile(s->port, bytes, (DWORD)size, &written, NULL);
    /* Even a failed or partial write can have reached the ECU. A zero
     * driver-reported transfer, however, cannot replace prior RX evidence. */
    *transmitted=written!=0u;
    if(wrote&&written==size){
        s->timing.tx_complete_ms=GetTickCount64();
        s->timing.flags|=MEMS_EXCHANGE_TX_COMPLETE;
    }
    if (written && written<=size) report_io(s,1,bytes,written);
    /* Synchronous WriteFile already waits for completion within the configured timeout.
     * FlushFileBuffers on a serial port has no write timeout. */
    if (!wrote || written != size) {
        s->ready=false;
        set_result(s,is_cancelled(s)?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_WRITE_FAILURE,0,0);
        return false;
    }
    return true;
}

/* The 2J wire may echo an unframed five-byte wake or a KWP packet,
 * possibly fragmented across several USB reads. Preserve partial echo
 * until enough bytes arrive to decide. Decode only length-checked frames.
 * Negative 7F SERVICE 78 (response pending) is not a failure.
 */
static void record_matching_reply(mems_manager_mems2j_session* s,bool terminal,bool positive,uint8_t negative)
{
    mems_manager_exchange_timing* t=&s->timing;
    const uint64_t now=GetTickCount64();
    if(!(t->flags&MEMS_EXCHANGE_FIRST_MATCH)){
        t->first_match_ms=now;t->flags|=MEMS_EXCHANGE_FIRST_MATCH;
    }
    if(!terminal){
        if(t->pending_count<UINT32_MAX)++t->pending_count;
        return;
    }
    t->terminal_ms=now;t->flags|=MEMS_EXCHANGE_TERMINAL|
        (positive?MEMS_EXCHANGE_POSITIVE:MEMS_EXCHANGE_NEGATIVE);
    t->negative_code=negative;
}
static bool receive_expected(mems_manager_mems2j_session *s,
                             const uint8_t *positive_prefix,
                             size_t prefix_count, uint8_t requested_service,
                             DWORD timeout_ms, uint8_t *payload,
                             size_t payload_capacity, size_t *payload_size)
{
    ULONGLONG started;
    uint8_t decoded[MEMS_CODEC_MAX_PAYLOAD];
    size_t decoded_n = 0;
    bool received_negative = false;
    uint8_t negative_code = 0;
    if (!s || !positive_prefix || prefix_count == 0 ||
        !payload || !payload_size)
        return false;
    started = GetTickCount64();
    set_result(s,MEMS_MANAGER_2J_TIMEOUT,0,0);
    bool stopped_cancel=false,stopped_timeout=false;
    for (;;) {
        DWORD got = 0;
        /* Always qualify already buffered bytes, even after the caller
         * cancels or the deadline passes. This is purely local parsing:
         * no additional ReadFile is allowed after either stop condition. */
        stopped_cancel=stopped_cancel||is_cancelled(s);
        stopped_timeout=stopped_timeout||elapsed_ms(started)>=timeout_ms;
        while (s->received_count) {
            stopped_cancel=stopped_cancel||is_cancelled(s);
            stopped_timeout=stopped_timeout||elapsed_ms(started)>=timeout_ms;
            /* Incomplete echo prefix: do not consume as a fake frame. */
            size_t n = s->received_count < s->sent_count
                ? s->received_count : s->sent_count;
            if (n && memcmp(s->received,s->sent,n) == 0) {
                if (s->received_count < s->sent_count)
                    break;
                consume(s,s->sent_count);
                continue;
            }
            if (s->received[0] == 0) {
                consume(s,1);
                continue;
            }
            {
                const size_t wire_len=(size_t)s->received[0]+2u;
                if (s->received_count < wire_len)
                    break; /* A genuine length-framed reply may be split. */
                if (!mems2j_frame_decode(s->received,wire_len,decoded,
                                         sizeof(decoded),&decoded_n)) {
                    consume(s,1); /* checksum failure: resynchronise */
                    continue;
                }
                consume(s,wire_len);
                if (decoded_n >= prefix_count &&
                    memcmp(decoded,positive_prefix,prefix_count)==0) {
                    record_matching_reply(s,true,true,0);
                    s->last_reply.length=(uint16_t)decoded_n;
                    s->last_reply.terminal=1;
                    memcpy(s->last_reply.bytes,decoded,decoded_n);
                    if(stopped_cancel||stopped_timeout){
                        set_result(s,stopped_cancel?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_TIMEOUT,0,elapsed_ms(started));
                        return false;
                    }
                    if (decoded_n > payload_capacity) {
                        set_result(s,MEMS_MANAGER_2J_PROTOCOL_FAILURE,0,
                                   elapsed_ms(started));
                        return false;
                    }
                    memcpy(payload,decoded,decoded_n);
                    *payload_size=decoded_n;
                    set_result(s,MEMS_MANAGER_2J_OK,0,elapsed_ms(started));
                    return true;
                }
                if (decoded_n >= 3 && decoded[0] == 0x7F &&
                    decoded[1] == requested_service) {
                    s->last_reply.length=(uint16_t)decoded_n;
                    s->last_reply.terminal=(uint8_t)(decoded[2]!=0x78u);
                    memcpy(s->last_reply.bytes,decoded,decoded_n);
                    if (decoded[2] == 0x78){
                        record_matching_reply(s,false,false,0);continue;
                    }
                    record_matching_reply(s,true,false,decoded[2]);
                    negative_code=decoded[2];
                    received_negative=true;
                    break;
                }
                /* Ignore stale reply from a previous request, do not
                 * mislabel another service's reply as this one's. */
            }
        }
        stopped_cancel=stopped_cancel||is_cancelled(s);
        stopped_timeout=stopped_timeout||elapsed_ms(started)>=timeout_ms;
        if(stopped_cancel||stopped_timeout){
            /* The host stop and a received terminal ECU refusal are
             * independent facts. Keep the actual NRC, never pending 78. */
            set_result(s,stopped_cancel?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_TIMEOUT,
                       received_negative?negative_code:0,elapsed_ms(started));
            return false;
        }
        if (received_negative) {
            set_result(s,MEMS_MANAGER_2J_NEGATIVE_RESPONSE,negative_code,
                       elapsed_ms(started));
            return false;
        }
        if (s->received_count >= sizeof(s->received)) {
            set_result(s,MEMS_MANAGER_2J_PROTOCOL_FAILURE,0,
                       elapsed_ms(started));
            return false;
        }
        /* Read only a limited chunk; with COMMTIMEOUTS it returns within
         * 40 ms when no incoming bytes arrive. Do not spin at 100% CPU. */
        const BOOL read_ok=ReadFile(s->port,s->received+s->received_count,
                      (DWORD)(sizeof(s->received)-s->received_count),
                      &got,NULL);
        /* Retain bounded driver-reported RX bytes, even on failure.
         * Failed bytes are never added to the protocol receive queue. */
        if (got && got <= sizeof(s->received)-s->received_count)
            report_io(s,2,s->received+s->received_count,got);
        if (!read_ok || got > sizeof(s->received)-s->received_count) {
            s->ready=false;
            set_result(s,is_cancelled(s)?MEMS_MANAGER_2J_CANCELLED:MEMS_MANAGER_2J_PORT_FAILURE,0,elapsed_ms(started));
            return false;
        }
        if (got) {
            s->received_count+=(size_t)got;
        } else if (!delay_cancelable(s,10u)) {
            set_result(s,MEMS_MANAGER_2J_CANCELLED,0,elapsed_ms(started));
            return false;
        }
    }
}
static bool exchange_frame(mems_manager_mems2j_session *s,
                           const uint8_t *frame, size_t frame_n,
                           const uint8_t *positive, size_t positive_n,
                           uint8_t service, DWORD timeout_ms,
                           uint8_t *payload, size_t capacity,size_t *got)
{
    if(!s)return false;
    uint64_t sequence=s->timing.sequence+1u;
    if(!sequence)sequence=1u;
    memset(&s->timing,0,sizeof(s->timing));
    s->timing.sequence=sequence;s->timing.requested_service=service;
    s->timing.start_ms=GetTickCount64();
    bool transmitted=false;
    bool ok=transmit(s,frame,frame_n,&transmitted);
    /* Keep the last actual payload through pre-transmission failure.
     * Its original sequence, service and status must remain unchanged.
     * A reported wire attempt replaces it, even if the write failed. */
    if(transmitted){
        memset(&s->last_reply,0,sizeof(s->last_reply));
        s->last_reply.sequence=sequence;s->last_reply.requested_service=service;
    }
    if(ok){
        /* Address-less 63 reply becomes uncertain only after transmission. */
        if(service==0x23u)s->rom_reply_uncertain=true;
        ok=receive_expected(s,positive,positive_n,service,
                            s->response_override_ms?s->response_override_ms:timeout_ms,payload,capacity,got);
    }
    s->timing.finish_ms=GetTickCount64();s->timing.wire_result=(uint32_t)s->last_result;
    if(transmitted){
        s->last_reply.wire_result=s->timing.wire_result;
        s->last_reply.call_result=s->timing.wire_result;
    }
    return ok;
}
static bool exchange(mems_manager_mems2j_session *s,
                     const uint8_t *service_payload,size_t payload_n,
                     const uint8_t *positive,size_t positive_n,
                     DWORD timeout_ms,uint8_t *response,
                     size_t capacity,size_t *got)
{
    uint8_t wire[M2J_WIRE_MAX];
    size_t n=0;
    if (!mems2j_frame_encode(service_payload,payload_n,wire,sizeof(wire),&n)) {
        set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,0);
        return false;
    }
    return exchange_frame(s,wire,n,positive,positive_n,service_payload[0],
                          timeout_ms,response,capacity,got);
}
#include "mems2j_transaction.inc"

bool mems_manager_mems2j_connect(
    const char *device_path, mems_manager_mems2j_session **out_session,
    mems_manager_mems2j_cancel_fn cancel,
    mems_manager_mems2j_trace_fn trace, void *user,
    mems_manager_mems2j_result *failure_reason)
{
    mems_manager_mems2j_session *s;
    uint8_t response[MEMS_CODEC_MAX_PAYLOAD];
    uint8_t key_request[4] = {0x27,0x02,0,0};
    size_t n=0;
    const uint8_t start_service[]={0x10,0xA0};
    const uint8_t seed_service[]={0x27,0x01};
    const uint8_t live_service[]={0x3E};
    const uint8_t rpm_service[]={0x21,0x09};
    const uint8_t positive_init[]={0xC1,0xD5,0x8F};
    const uint8_t positive_start[]={0x50};
    const uint8_t positive_seed[]={0x67,0x01};
    const uint8_t positive_key[]={0x67,0x02};
    const uint8_t positive_live[]={0x7E};
    const uint8_t positive_rpm[]={0x61,0x09};
    uint16_t key;
    if (failure_reason) *failure_reason = MEMS_MANAGER_2J_INVALID_ARGUMENT;
    if (!out_session) return false;
    *out_session = NULL;
    if (!device_path || !device_path[0]) return false;
    s=(mems_manager_mems2j_session*)calloc(1,sizeof(*s));
    if (!s) {
        if (failure_reason) *failure_reason = MEMS_MANAGER_2J_PORT_FAILURE;
        return false;
    }
    s->port=INVALID_HANDLE_VALUE;
    s->cancelled=cancel;
    s->trace=trace;
    s->user=user;
    set_result(s,MEMS_MANAGER_2J_NOT_CONNECTED,0,0);
    if (is_cancelled(s)) {
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,0);
        goto fail;
    }
    s->port=CreateFileA(device_path,GENERIC_READ|GENERIC_WRITE,0,NULL,
                        OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (!port_ok(s->port) || !configure_port(s->port) ||
        !PurgeComm(s->port,PURGE_RXCLEAR|PURGE_TXCLEAR) ||
        !ClearCommBreak(s->port)) {
        set_result(s,MEMS_MANAGER_2J_PORT_FAILURE,0,0);
        goto fail;
    }
    if (!delay_cancelable(s,200u)) {
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,0);
        goto fail;
    }
    if (!SetCommBreak(s->port)) {
        set_result(s,MEMS_MANAGER_2J_WAKE_FAILURE,0,0);
        goto fail;
    }
    if (!delay_cancelable(s,25u)) {
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,0);
        goto fail;
    }
    if (!ClearCommBreak(s->port)) {
        set_result(s,MEMS_MANAGER_2J_WAKE_FAILURE,0,0);
        goto fail;
    }
    if (!delay_cancelable(s,75u)) {
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,0);
        goto fail;
    }
    /* Init is intentionally UNFRAMED, unlike every subsequent command. */
    if (!exchange_frame(s,g_initial,sizeof(g_initial),positive_init,
                        sizeof(positive_init),0x81u,1200,
                        response,sizeof(response),&n))
        goto fail;
    if (!exchange(s,start_service,sizeof(start_service),positive_start,
                  sizeof(positive_start),900,response,sizeof(response),&n))
        goto fail;
    if (!exchange(s,seed_service,sizeof(seed_service),positive_seed,
                  sizeof(positive_seed),900,response,sizeof(response),&n) ||
        n < 4u) {
        if (s->last_result == MEMS_MANAGER_2J_OK)
            set_result(s,MEMS_MANAGER_2J_PROTOCOL_FAILURE,0,s->last_duration);
        goto fail;
    }
    /* Current Manager 2J sends a zero key when the ECU seed is zero. */
    key=(uint16_t)(((uint16_t)response[2]<<8)|response[3]);
    if(key!=0)key=mems2j_seed_key(key);
    key_request[2]=(uint8_t)(key>>8);
    key_request[3]=(uint8_t)key;
    if (!exchange(s,key_request,sizeof(key_request),positive_key,
                  sizeof(positive_key),900,response,sizeof(response),&n))
        goto fail;

    /* The ECU is authenticated. Keepalive and one RPM sensor are only
     * probes; a 2J variant may reject an individual measurement.
     * Such refusal MUST NOT invalidate a real established session. */
    (void)exchange(s,live_service,sizeof(live_service),positive_live,
                   sizeof(positive_live),350,response,sizeof(response),&n);
    if (s->last_result==MEMS_MANAGER_2J_CANCELLED || is_cancelled(s)) {
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,s->last_duration);
        goto fail;
    }
    if (s->last_result==MEMS_MANAGER_2J_PORT_FAILURE ||
        s->last_result==MEMS_MANAGER_2J_WRITE_FAILURE)goto fail;
    (void)exchange(s,rpm_service,sizeof(rpm_service),positive_rpm,
                   sizeof(positive_rpm),900,response,sizeof(response),&n);
    if (s->last_result==MEMS_MANAGER_2J_CANCELLED || is_cancelled(s)) {
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,s->last_duration);
        goto fail;
    }
    if (s->last_result==MEMS_MANAGER_2J_PORT_FAILURE ||
        s->last_result==MEMS_MANAGER_2J_WRITE_FAILURE)goto fail;
    s->ready=true;
    *out_session=s;
    if (failure_reason) *failure_reason=MEMS_MANAGER_2J_OK;
    return true;
fail:
    if (s->last_result != MEMS_MANAGER_2J_CANCELLED && is_cancelled(s))
        set_result(s,MEMS_MANAGER_2J_CANCELLED,0,s->last_duration);
    if (failure_reason) *failure_reason=s->last_result;
    mems_manager_mems2j_close(s);
    return false;
}

bool mems_manager_mems2j_get_exchange_timing(const mems_manager_mems2j_session* s,mems_manager_exchange_timing* out)
{
    if(!s||!out||(s->in_callback&&!s->cycle_result_current)||!s->timing.sequence)return false;
    *out=s->timing;return true;
}
bool mems_manager_mems2j_is_open(const mems_manager_mems2j_session *s)
{
    return s && s->ready && port_ok(s->port);
}
bool mems_manager_mems2j_last_transaction(
    const mems_manager_mems2j_session *s,
    mems_manager_mems2j_result *result,
    uint8_t *negative_response_code, uint32_t *duration_ms)
{
    if (!s)
        return false;
    if (result) *result=s->last_result;
    if (negative_response_code) *negative_response_code=s->last_negative;
    if (duration_ms) *duration_ms=s->last_duration;
    return true;
}
static bool read_id(mems_manager_mems2j_session *s, uint8_t id,
                    uint8_t *raw,size_t capacity,size_t *written,
                    DWORD timeout)
{
    uint8_t request[2]={0x21,id};
    uint8_t positive[2]={0x61,id};
    size_t n=0;
    uint8_t response[MEMS_CODEC_MAX_PAYLOAD];
    if (!s || !mems_manager_mems2j_is_open(s)) {
        set_result(s,MEMS_MANAGER_2J_NOT_CONNECTED,0,0);
        return false;
    }
    if (!raw || !written || capacity<2) {
        set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,0);
        return false;
    }
    if (!exchange(s,request,sizeof(request),positive,sizeof(positive),
                  timeout,response,sizeof(response),&n))
        return false;
    if (capacity<n) {
        set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,s->last_duration);s->last_reply.call_result=MEMS_MANAGER_2J_INVALID_ARGUMENT;
        return false;
    }
    memcpy(raw,response,n);
    *written=n;
    return true;
}
bool mems_manager_mems2j_read_measurement(
    mems_manager_mems2j_session *s,uint8_t id,
    uint8_t *raw,size_t capacity,size_t *written,
    mems_codec_measurements *measurements)
{
    if(s&&s->in_callback)return false;
    mems_codec_measurements decoded;
    size_t n=0;
    uint8_t response[MEMS_CODEC_MAX_PAYLOAD];
    if (!raw || !written || capacity<2u) {
        set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,0);
        return false; /* Invalid output cannot trigger a wire transaction. */
    }
    if (!read_id(s,id,response,sizeof(response),&n,400u))
        return false;
    if (capacity<n) {
        set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,s->last_duration);s->last_reply.call_result=MEMS_MANAGER_2J_INVALID_ARGUMENT;
        return false;
    }
    /* A short or unknown reply is still valid raw ECU data. Never
     * invent a conversion just to return a value. */
    memset(&decoded,0,sizeof(decoded));
    decoded.id=id;
    if (measurements &&
        !mems2j_decode_measurement(id,response,n,&decoded)) {
        memset(&decoded,0,sizeof(decoded));
        decoded.id=id;
    }
    memcpy(raw,response,n);
    *written=n;
    if (measurements) *measurements=decoded;
    return true;
}
bool mems_manager_mems2j_read_faults(
    mems_manager_mems2j_session *s,uint8_t *raw,
    size_t capacity,size_t *written)
{
    if(s&&s->in_callback)return false;
    return read_id(s,0x19u,raw,capacity,written,400u);
}
bool mems_manager_mems2j_keepalive(mems_manager_mems2j_session *s)
{
    if(s&&s->in_callback)return false;
    const uint8_t cmd[]={0x3E};
    const uint8_t positive[]={0x7E};
    uint8_t received[MEMS_CODEC_MAX_PAYLOAD];
    size_t n=0;
    if (!mems_manager_mems2j_is_open(s)) {
        set_result(s,MEMS_MANAGER_2J_NOT_CONNECTED,0,0);
        return false;
    }
    return exchange(s,cmd,sizeof(cmd),positive,sizeof(positive),350u,
                    received,sizeof(received),&n);
}
bool mems_manager_mems2j_clear_faults(mems_manager_mems2j_session *s)
{
    if(s&&s->in_callback)return false;
    uint8_t frame[M2J_WIRE_MAX];
    uint8_t response[MEMS_CODEC_MAX_PAYLOAD];
    size_t frame_n=0;
    size_t received_n=0;
    const uint8_t positive[]={0x71,0xCB};
    if (!mems_manager_mems2j_is_open(s)) {
        set_result(s,MEMS_MANAGER_2J_NOT_CONNECTED,0,0);
        return false;
    }
    if (!mems2j_make_clear_fault_request(frame,sizeof(frame),&frame_n)) {
        set_result(s,MEMS_MANAGER_2J_PROTOCOL_FAILURE,0,0);
        return false;
    }
    return exchange_frame(s,frame,frame_n,positive,sizeof(positive),
                          0x31u,1000u,response,sizeof(response),&received_n);
}
static bool read_cycle_impl(
    mems_manager_mems2j_session *s,
    mems_manager_mems2j_cycle_fn on_result,void *user,
    unsigned int *success_count,mems_manager_cycle_coverage* coverage)
{
    if(s&&s->in_callback)return false;
    unsigned int good=0,positive_count=0,negative_count=0,attempted=0;
    bool stopped_reply=false;
    bool cycle_cancelled=false,responded=false;
    size_t i;
    if (success_count) *success_count=0;
    if (!mems_manager_mems2j_is_open(s)) {
        set_result(s,MEMS_MANAGER_2J_NOT_CONNECTED,0,0);
        if(coverage){mems_manager_cycle_coverage empty={0};*coverage=empty;}
        return false;
    }

    /* Current Manager pollPlan: RPM, DTC, four primary and two extra
     * slots, followed by every remaining documented read ID if no ECU
     * response has yet been obtained. All 256 IDs remain available via
     * read_measurement; this is a polling schedule, not an allowlist. */
    const size_t primary_count=sizeof(g_primary)/sizeof(g_primary[0]);
    const size_t extra_count=sizeof(g_extra)/sizeof(g_extra[0]);
    enum { scheduled=8 };
    uint8_t plan[2+sizeof(g_primary)+sizeof(g_extra)]={0x09u,0x19u};
    bool included[256]={false};
    size_t plan_count=2;
    included[0x09u]=included[0x19u]=true;
    for(size_t k=0;k<4u;++k){
        uint8_t id=g_primary[(s->primary_position%primary_count+k)%primary_count];
        plan[plan_count++]=id;included[id]=true;
    }
    for(size_t k=0;k<2u;++k){
        uint8_t id=g_extra[(s->extra_position%extra_count+k)%extra_count];
        plan[plan_count++]=id;included[id]=true;
    }
    for(size_t k=0;k<primary_count;++k)if(!included[g_primary[k]]){
        const uint8_t id=g_primary[k];plan[plan_count++]=id;included[id]=true;
    }
    for(size_t k=0;k<extra_count;++k)if(!included[g_extra[k]]){
        const uint8_t id=g_extra[k];plan[plan_count++]=id;included[id]=true;
    }

    for (i=0;i<plan_count&&(i<scheduled||!responded);++i) {
        uint8_t raw[MEMS_CODEC_MAX_PAYLOAD];
        size_t n=0;
        bool ok;
        if(is_cancelled(s)){
            cycle_cancelled=true;set_result(s,MEMS_MANAGER_2J_CANCELLED,0,0);break;
        }
        const uint8_t id=plan[i];
        const uint64_t before=s->timing.sequence;
        ++attempted;
        ok=read_id(s,id,raw,sizeof(raw),&n,400u);
        /* Advance only when the request actually went out. Cancellation
         * before a scheduled slot must not skip the unrequested sensor. */
        if(s->timing.sequence!=before&&(s->timing.flags&MEMS_EXCHANGE_TX_COMPLETE)){
            if(i>=2u&&i<6u)s->primary_position=(unsigned)((s->primary_position%primary_count+1u)%primary_count);
            else if(i>=6u&&i<scheduled)s->extra_position=(unsigned)((s->extra_position%extra_count+1u)%extra_count);
        }
        if (!ok && s->last_result==MEMS_MANAGER_2J_CANCELLED)cycle_cancelled=true;
        if (ok) ++good;
        /* A complete terminal positive reply can survive a stopped call.
         * Deliver that exact exchange's raw evidence before it is replaced
         * by the next request. Never promote the overall call result. */
        const mems_manager_framed_reply* r=&s->last_reply;
        const uint8_t service=0x21u;
        bool positive=ok;
        if(!ok&&s->timing.sequence!=before&&r->sequence==s->timing.sequence&&
           (s->timing.flags&MEMS_EXCHANGE_POSITIVE)&&r->terminal&&
           r->requested_service==service&&r->length<=sizeof(raw)&&
           (service==0x21u?(r->length>=2u&&r->bytes[0]==0x61u&&r->bytes[1]==id):
                            (r->length>=1u&&r->bytes[0]==0x58u))){
            n=r->length;memcpy(raw,r->bytes,n);positive=true;
        }
        if(positive)++positive_count;
        /* A terminal refusal also proves communication. Pending 78,
         * silence and local failures do not suppress the fallback plan.
         * Do not change the existing bool/success_count contracts. */
        const bool refused=s->timing.sequence!=before&&r->sequence==s->timing.sequence&&
            (s->timing.flags&MEMS_EXCHANGE_NEGATIVE)&&r->terminal&&
            r->requested_service==0x21u&&r->length>=3u&&
            r->bytes[0]==0x7Fu&&r->bytes[1]==0x21u&&r->bytes[2]!=0x78u;
        responded=responded||positive||refused;
        if(refused)++negative_count;
        const bool terminal_stopped=(positive||refused)&&!ok&&
            s->last_result!=MEMS_MANAGER_2J_NEGATIVE_RESPONSE;
        stopped_reply=stopped_reply||terminal_stopped;
        if (on_result) {
            /* The callback may copy settled raw reply/timing evidence
             * before the next request replaces it. No current exchange
             * means no access to the old record in this callback.
             * All I/O and close remain prohibited by in_callback. */
            s->cycle_result_current=s->timing.sequence!=before;
            s->in_callback=true;
            on_result(user,id,positive,positive?raw:NULL,positive?n:0);
            s->cycle_result_current=false;
            s->in_callback=false;
        }
        if (cycle_cancelled || is_cancelled(s)) {
            cycle_cancelled=true;
            /* Preserve the completed exchange's diagnostics. A cycle
             * cancellation does not erase its real response or duration. */
            set_result(s,MEMS_MANAGER_2J_CANCELLED,s->last_negative,s->last_duration);
            break;
        }
        if(!s->ready||(coverage&&terminal_stopped))break;
    }
    if (success_count) *success_count=positive_count;
    if(coverage){
        mems_manager_cycle_coverage result={0};
        result.attempted=attempted;result.successful=good;
        result.positive=positive_count;result.negative=negative_count;
        result.other=attempted-positive_count-negative_count;
        result.responded=(uint8_t)(positive_count||negative_count);
        result.transport_open=(uint8_t)mems_manager_mems2j_is_open(s);
        result.cancelled=(uint8_t)cycle_cancelled;
        result.stopped_reply=(uint8_t)stopped_reply;
        *coverage=result;
        return result.responded&&result.transport_open&&!result.cancelled&&!result.stopped_reply;
    }
    return good>0 && s->ready && !cycle_cancelled;
}
bool mems_manager_mems2j_read_cycle(
    mems_manager_mems2j_session *s,
    mems_manager_mems2j_cycle_fn on_result,void *user,
    unsigned int *success_count)
{
    return read_cycle_impl(s,on_result,user,success_count,NULL);
}
bool mems_manager_mems2j_read_cycle_coverage(
    mems_manager_mems2j_session* s,mems_manager_mems2j_cycle_fn on_result,void* user,
    mems_manager_cycle_coverage* coverage)
{
    if(!coverage)return false;
    return read_cycle_impl(s,on_result,user,NULL,coverage);
}
void mems_manager_mems2j_close(mems_manager_mems2j_session *s)
{
    if(s&&s->in_callback)return;
    if (!s) return;
    s->ready=false;
    if (port_ok(s->port)) {
        ClearCommBreak(s->port);
        CloseHandle(s->port);
        s->port=INVALID_HANDLE_VALUE;
    }
    free(s);
}

/* Internal session timeout access; only generic exports are public. */
bool mems_internal_2j_get_timeouts(const mems_manager_mems2j_session *s,mems_manager_session_timeouts *out)
{
    return s&&s->ready&&mems_internal_port_get_timeouts(s->port,out,s->response_override_ms);
}
bool mems_internal_2j_set_timeouts(mems_manager_mems2j_session *s,const mems_manager_session_timeouts *in)
{
    if(!s||s->in_callback||!s->ready||!in||!mems_internal_port_set_timeouts(s->port,in))return false;
    s->response_override_ms=in->response_ms;return true;
}

bool mems_manager_mems2j_get_last_reply(const mems_manager_mems2j_session* s,mems_manager_framed_reply* out)
{
    if(!s||!out||!s->last_reply.length)return false;
    if(s->in_callback&&(!s->cycle_result_current||s->last_reply.sequence!=s->timing.sequence))return false;
    *out=s->last_reply;
    return true;
}
