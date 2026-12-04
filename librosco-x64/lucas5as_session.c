#include "lucas5as_internal.h"
#include "native_trace_sink.h"
#include <stdlib.h>
#include <string.h>

/* Independent read-only Lucas 5AS NORMAL diagnostics transport.
 * Source parity: Session 205 lucas5asreader.h. The session is separate
 * from historical mems_info and NEVER opened by the old Manager API.
 *
 * Prerequisite: physical Lucas 5AS-specific, electrically adapted cable.
 * USB identification is NOT proof of 5AS cable electrical compatibility.
 * No EEPROM, fob learning, output actuation or SRS mutations in this file.
 * Real ECU verification is outstanding; return connected only after a
 * physical 55 83 76 wake AND a complete documented 83 response.
 */

static bool serial_usable(HANDLE handle)
{
    return handle != NULL && handle != INVALID_HANDLE_VALUE;
}

static bool configure_serial(HANDLE handle)
{
    DCB dcb;
    COMMTIMEOUTS timeouts;
    if (!serial_usable(handle))
        return false;
    memset(&dcb, 0, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(handle, &dcb))
        return false;
    dcb.BaudRate = CBR_9600;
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
    if (!SetCommState(handle, &dcb) ||
        !GetCommTimeouts(handle, &timeouts))
        return false;
    timeouts.ReadIntervalTimeout = 20;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 40;
    timeouts.WriteTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 500;
    return SetCommTimeouts(handle, &timeouts) == TRUE;
}

static bool pause_until(ULONGLONG target)
{
    /* One clock for all 10 cells avoids accumulating scheduling drift. */
    while (GetTickCount64() < target) {
        const ULONGLONG now = GetTickCount64();
        ULONGLONG remaining;
        if (now >= target)
            break;
        remaining = target - now;
        Sleep((DWORD)(remaining < 20u ? remaining : 20u));
    }
    return true;
}

static bool transmit_slow_address(HANDLE handle)
{
    const ULONGLONG start = GetTickCount64();
    int index;
    for (index = 0; index < 10; ++index) {
        bool high = false;
        if (!mems_manager_lucas5as_slow_bit_high(index, &high))
            return false;
        if (high) {
            if (!ClearCommBreak(handle))
                return false;
        } else if (!SetCommBreak(handle)) {
            return false;
        }
        pause_until(start + (ULONGLONG)(index + 1) * 200u);
    }
    return ClearCommBreak(handle) == TRUE;
}

static void observe_open(mems_manager_lucas5as_open_trace_fn trace,void* user,
    int direction,const uint8_t* bytes,size_t length)
{
    if(!bytes||!length)return;
    if(trace)trace(user,direction,(uint64_t)GetTickCount64(),bytes,length);
    else MEMS_NATIVE_TRACE_FALLBACK(direction,bytes,length);
}
static bool wait_normal_wake(HANDLE handle,mems_manager_lucas5as_open_trace_fn trace,void* user)
{
    uint8_t bytes[96];
    size_t n = 0;
    const ULONGLONG start = GetTickCount64();
    while (GetTickCount64() - start < 2200u) {
        DWORD got = 0;
        if (n >= sizeof(bytes)) {
            memmove(bytes, bytes + n - 48u, 48u);
            n = 48u;
        }
        const size_t room=sizeof(bytes)-n;
        const BOOL ok=ReadFile(handle,bytes+n,(DWORD)room,&got,NULL);
        if(got&&got<=room)observe_open(trace,user,2,bytes+n,got);
        if(!ok||got>room)return false;
        n += (size_t)got;
        if (mems_manager_lucas5as_has_normal_wake(bytes, n))
            return true;
        if (got == 0)
            Sleep(10);
    }
    return false;
}

static bool request_status(mems_manager_lucas5as_session *session,
                           uint8_t *frame, size_t capacity, size_t *written,
                           mems_manager_lucas5as_open_trace_fn trace,void* user)
{
    uint8_t full[MEMS_MANAGER_LUCAS5AS_MAX_PACKET];
    mems_manager_lucas5as_status decoded;
    size_t output=0,offset=0;
    DWORD sent=0;
    const uint8_t request=0x83u;
    if(!session||!serial_usable(session->serial)||!frame||!written||!capacity)return false;
    if(!PurgeComm(session->serial,PURGE_RXCLEAR)){
        session->connected=false;return false;
    }
    /* Retain earlier received evidence when no new byte is reported
     * transmitted. A transmitted request starts a new wire record even
     * when the driver reports an error. */
    const BOOL wrote=WriteFile(session->serial,&request,1,&sent,NULL);
    if(sent){session->last_wire_length=0;session->last_wire_valid=false;session->last_wire_extra_present=false;}
    if(sent==1)observe_open(trace,user,1,&request,1);
    if(!wrote||sent!=1){session->connected=false;return false;}
    const ULONGLONG start=GetTickCount64();
    ULONGLONG last=start;
    while(GetTickCount64()-start<2000u){
        DWORD got=0;
        /* The buffer can be exactly full at the end of a valid reply.
         * Use one byte of inline evidence to observe the next read, so
         * an idle read never depends on allocating another buffer.
         * A received extra byte remains accessible even if growth fails. */
        const size_t room=session->last_wire_capacity-session->last_wire_length;
        if(!room&&session->last_wire_length==SIZE_MAX){
            session->connected=false;return false;
        }
        const DWORD chunk=room?(DWORD)(room<256u?room:256u):1u;
        uint8_t* dest=room?session->last_wire+session->last_wire_length:&session->last_wire_extra;
        const BOOL read_ok=ReadFile(session->serial,dest,chunk,&got,NULL);
        if(got&&got<=chunk)observe_open(trace,user,2,dest,got);
        if(got<=chunk){
            if(room)session->last_wire_length+=got;
            else session->last_wire_extra_present=got==1u;
        }
        if(!read_ok||got>chunk){
            session->connected=false;return false;
        }
        if(session->last_wire_extra_present){
            const size_t old=session->last_wire_capacity;
            const size_t next=!old?256u:old<=SIZE_MAX/2u?old*2u:SIZE_MAX;
            uint8_t* expanded=(uint8_t*)realloc(session->last_wire,next);
            if(!expanded){session->connected=false;return false;}
            session->last_wire=expanded;session->last_wire_capacity=next;
            session->last_wire[session->last_wire_length++]=session->last_wire_extra;
            session->last_wire_extra_present=false;
        }
        if(got)last=GetTickCount64();
        else{
            /* Settle echo/length ambiguity after the same configured
             * 40 ms idle receive interval; no premature short projection.
             * The absolute request deadline remains 2000 ms. */
            if(session->last_wire_length&&GetTickCount64()-last>=40u){
                if(mems_manager_lucas5as_extract_status(session->last_wire,
                    session->last_wire_length,full,sizeof(full),&output,&offset,&decoded)){
                    session->last_wire_valid=true;
                    if(capacity<output)return false;
                    memcpy(frame,full,output);*written=output;return true;
                }
            }
            Sleep(10);
        }
    }
    /* Even an unresolved or truncated stream remains accessible. */
    if(mems_manager_lucas5as_extract_status(session->last_wire,
        session->last_wire_length,full,sizeof(full),&output,&offset,&decoded)){
        session->last_wire_valid=true;
        if(capacity<output)return false;
        memcpy(frame,full,output);*written=output;return true;
    }
    return false;
}
bool mems_manager_lucas5as_last_wire_status(const mems_manager_lucas5as_session* s,
    uint8_t* out,size_t capacity,size_t* written,bool* frame_valid)
{
    if(!s||s->busy||!written||!frame_valid||(!out&&capacity))return false;
    const size_t length=s->last_wire_length+(s->last_wire_extra_present?1u:0u);
    if(out&&capacity<length)return false;
    if(out){
        if(s->last_wire_length)memcpy(out,s->last_wire,s->last_wire_length);
        if(s->last_wire_extra_present)out[s->last_wire_length]=s->last_wire_extra;
    }
    *written=length;*frame_valid=s->last_wire_valid;return true;
}

bool mems_manager_lucas5as_open_normal_observed(
    const char *device_path, mems_manager_lucas5as_session **session,
    mems_manager_lucas5as_open_trace_fn trace,void* user)
{
    mems_manager_lucas5as_session *opened;
    if (!session) return false;
    *session = NULL;
    if (!device_path || !device_path[0]) return false;
    opened = (mems_manager_lucas5as_session*)calloc(1, sizeof(*opened));
    if (!opened)
        return false;
    opened->serial = INVALID_HANDLE_VALUE;
    opened->serial = CreateFileA(device_path, GENERIC_READ | GENERIC_WRITE,
                                 0, NULL, OPEN_EXISTING,
                                 FILE_ATTRIBUTE_NORMAL, NULL);
    if (!serial_usable(opened->serial))
        goto fail;
    if (!configure_serial(opened->serial) ||
        !PurgeComm(opened->serial, PURGE_RXCLEAR | PURGE_TXCLEAR) ||
        !ClearCommBreak(opened->serial))
        goto fail;
    Sleep(300); /* Same pre-wake settling period as Session 205. */
    if (!transmit_slow_address(opened->serial))
        goto fail;
    if (!wait_normal_wake(opened->serial,trace,user))
        goto fail;
    if (!request_status(opened, opened->initial_packet,
                        sizeof(opened->initial_packet),
                        &opened->initial_length,trace,user))
        goto fail;
    opened->connected = true;
    *session = opened;
    return true;

fail:
    mems_manager_lucas5as_close(opened);
    return false;
}

bool mems_manager_lucas5as_open_normal(
    const char* device_path,mems_manager_lucas5as_session** session)
{
    return mems_manager_lucas5as_open_normal_observed(device_path,session,NULL,NULL);
}
bool mems_manager_lucas5as_initial_status(
    const mems_manager_lucas5as_session *session,
    uint8_t *frame, size_t capacity, size_t *written)
{
    if (!session || session->busy || !frame || !written ||
        !session->initial_length || capacity < session->initial_length)
        return false;
    memcpy(frame, session->initial_packet, session->initial_length);
    *written = session->initial_length;
    return true;
}

bool mems_manager_lucas5as_read_status(
    mems_manager_lucas5as_session *session,
    uint8_t *frame, size_t capacity, size_t *written)
{
    if (!session || session->busy || session->learning_phase!=MEMS_5AS_LEARNING_IDLE || !session->connected)
        return false;
    return request_status(session,frame,capacity,written,NULL,NULL);
}

void mems_manager_lucas5as_close(
    mems_manager_lucas5as_session *session)
{
    if (!session || session->busy)
        return;
    if(session->learning_phase!=MEMS_5AS_LEARNING_IDLE)
        (void)mems_manager_lucas5as_stop_fob_learning(session);
    session->connected = false;
    if (serial_usable(session->serial)) {
        ClearCommBreak(session->serial);
        CloseHandle(session->serial);
        session->serial = INVALID_HANDLE_VALUE;
    }
    free(session->last_wire);
    free(session);
}
