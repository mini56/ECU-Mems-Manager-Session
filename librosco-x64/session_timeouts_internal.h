#ifndef MEMS_INTERNAL_SESSION_TIMEOUTS_H
#define MEMS_INTERNAL_SESSION_TIMEOUTS_H
#include "rosco.h"
#include "session_timeouts.h"
#include "mems2j_session.h"
#include "mems3_session.h"
/* Internal, not exports. Read/write the actual driver's timeout values.
 * Check representability using the largest actual synchronous transfer,
 * not a policy ceiling on individual milliseconds. MAXDWORD has special
 * Win32 read semantics, independent of the ordinary multiplier formula. */
static inline bool mems_internal_timeout_total(uint32_t constant,uint32_t multiplier,uint32_t bytes)
{
    return (constant||multiplier)&&
        (uint64_t)constant+(uint64_t)multiplier*bytes<=UINT32_MAX;
}
static inline bool mems_internal_timeouts_valid(const mems_manager_session_timeouts* in,
    uint32_t read_bytes,uint32_t write_bytes)
{
    if(!in||!read_bytes||!write_bytes)return false;
    bool read_valid;
    if(in->read_interval_ms==UINT32_MAX&&in->read_multiplier_ms==0&&in->read_constant_ms==0)
        read_valid=true; /* immediate return of currently available bytes */
    else if(in->read_interval_ms==UINT32_MAX&&in->read_multiplier_ms==UINT32_MAX)
        read_valid=in->read_constant_ms!=0&&in->read_constant_ms!=UINT32_MAX;
    else read_valid=mems_internal_timeout_total(in->read_constant_ms,in->read_multiplier_ms,read_bytes);
    return read_valid&&mems_internal_timeout_total(in->write_constant_ms,in->write_multiplier_ms,write_bytes);
}
static inline bool mems_internal_port_get_timeouts(HANDLE port,mems_manager_session_timeouts *out,uint32_t response)
{
    COMMTIMEOUTS t;
    if(!out||!GetCommTimeouts(port,&t))return false;
    out->read_interval_ms=t.ReadIntervalTimeout;
    out->read_multiplier_ms=t.ReadTotalTimeoutMultiplier;
    out->read_constant_ms=t.ReadTotalTimeoutConstant;
    out->write_multiplier_ms=t.WriteTotalTimeoutMultiplier;
    out->write_constant_ms=t.WriteTotalTimeoutConstant;
    out->response_ms=response;return true;
}
static inline bool mems_internal_port_set_timeouts(HANDLE port,const mems_manager_session_timeouts *in)
{
    COMMTIMEOUTS t;
    if(!in)return false;
    t.ReadIntervalTimeout=in->read_interval_ms;
    t.ReadTotalTimeoutMultiplier=in->read_multiplier_ms;
    t.ReadTotalTimeoutConstant=in->read_constant_ms;
    t.WriteTotalTimeoutMultiplier=in->write_multiplier_ms;
    t.WriteTotalTimeoutConstant=in->write_constant_ms;
    return SetCommTimeouts(port,&t)==TRUE;
}
bool mems_internal_2j_get_timeouts(const mems_manager_mems2j_session*,mems_manager_session_timeouts*);
bool mems_internal_2j_set_timeouts(mems_manager_mems2j_session*,const mems_manager_session_timeouts*);
bool mems_internal_3_get_timeouts(const mems_manager_mems3_session*,mems_manager_session_timeouts*);
bool mems_internal_3_set_timeouts(mems_manager_mems3_session*,const mems_manager_session_timeouts*);
#endif
