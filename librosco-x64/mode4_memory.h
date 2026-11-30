#ifndef MEMS_MANAGER_MODE4_MEMORY_H
#define MEMS_MANAGER_MODE4_MEMORY_H
#include "diagnostic_reads.h"
#ifdef __cplusplus
extern "C" {
#endif
#define MEMS_MODE4_MAX_READS 8u
typedef struct mems_mode4_read_request {
    uint16_t address;
    uint8_t width; /* 1 = byte, 2 = aligned little-endian word */
} mems_mode4_read_request;
/* Only for an established legacy session whose Mode 4 RAM protocol has been
 * established by the caller. No fixed firmware identity or address map.
 * Starts in confirmed normal mode, holds the lock, and restores normal mode
 * and serial timeouts even on cancellation. Values are published only on
 * complete success. RESTORE_FAILED: discard session, do not resume polling.
 * Requests/values may overlap; callbacks must not reenter the session.
 * No ROM programming, calibration writes or implicit use during connection. */
ROSCO_API mems_diagnostic_result mems_manager_mode4_read_ram(
    mems_info* info,bool local_echo,const mems_mode4_read_request* requests,
    size_t count,uint16_t* values,size_t capacity,
    mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
