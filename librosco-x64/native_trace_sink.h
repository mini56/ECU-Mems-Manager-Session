#ifndef MEMS_NATIVE_TRACE_SINK_H
#define MEMS_NATIVE_TRACE_SINK_H
#include <stddef.h>
#include <stdint.h>
/* Direct native sessions use the same opt-in raw file as the legacy ABI
 * when no callback owns the event. Synthetic tests substitute a sink;
 * production uses the existing recorder, never a new file location. */
#ifndef MEMS_NATIVE_TRACE_FALLBACK
#ifdef ROSCO_BUILD_DLL
#include "manager_trace_io.h"
#endif
static inline void mems_native_trace_file(int direction,const uint8_t* bytes,size_t size)
{
#ifdef ROSCO_BUILD_DLL
    if(direction==1||direction==2)
        ecu_trace_bytes(direction==1?"TX":"RX",bytes,size);
#else
    (void)direction;(void)bytes;(void)size;
#endif
}
#define MEMS_NATIVE_TRACE_FALLBACK mems_native_trace_file
#endif
#endif
