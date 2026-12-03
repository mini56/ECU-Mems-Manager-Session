#ifndef MEMS_MANAGER_DIAGNOSTIC_READS_H
#define MEMS_MANAGER_DIAGNOSTIC_READS_H
#include "rosco.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Existing, exclusively owned legacy ROSCO or MEMS 1.9 session only.
 * Caller supplies observed adapter echo. No firmware identity is required.
 * D1/D2 return raw ECU replies including command, not inferred fields.
 * No fixed 256-byte cap: caller capacity and established receive window
 * bound reception. Staging grows with received bytes, not the caller's
 * maximum capacity. Oversize or staging allocation failure is drained
 * within that window; no partial buffer is published as success.
 * After reception starts, a gap before the minimum reply (command
 * plus one data byte, and any local echo) does not end the exchange.
 * The original 750 ms overall limit and 350 ms idle delimiter for
 * complete minimum replies remain in force.
 * Direct F0 preserves any coherent returned mode byte; this is not mode
 * qualification. F0 is queried under the same lock before D1/D2; only
 * established normal mode permits D1/D2.
 * Outputs are unchanged on failure. Stop using the session on RESTORE_FAILED.
 * Cancellation callback is synchronous and must not call into this session. */
typedef enum mems_diagnostic_result {
    MEMS_DIAG_OK=0, MEMS_DIAG_INVALID=1, MEMS_DIAG_IO_FAILED=2,
    MEMS_DIAG_CANCELLED=3, MEMS_DIAG_TIMEOUT=4, MEMS_DIAG_BAD_REPLY=5,
    MEMS_DIAG_WRONG_MODE=6, MEMS_DIAG_BUFFER_TOO_SMALL=7,
    MEMS_DIAG_RESTORE_FAILED=8
} mems_diagnostic_result;
typedef bool (*mems_diagnostic_cancel_fn)(void*);
ROSCO_API mems_diagnostic_result mems_manager_rosco_read_f0(mems_info* info,bool local_echo,
    uint8_t* mode,mems_diagnostic_cancel_fn cancel,void* user);
ROSCO_API mems_diagnostic_result mems_manager_rosco_read_d1(mems_info* info,bool local_echo,
    uint8_t* reply,size_t capacity,size_t* length,mems_diagnostic_cancel_fn cancel,void* user);
ROSCO_API mems_diagnostic_result mems_manager_rosco_read_d2(mems_info* info,bool local_echo,
    uint8_t* reply,size_t capacity,size_t* length,mems_diagnostic_cancel_fn cancel,void* user);
/* Evidence-only read of F0, D1 or D2; no caller buffer ceiling. Each
 * received byte is delivered immediately, including local echo, partial
 * replies and bytes reported with an I/O error. command identifies the
 * actual exchange (including preliminary F0). The return value describes
 * the completed exchange/restoration, not the validity of every byte.
 * Callback is synchronous, must not re-enter the session, and shares
 * user with cancel. Same normal-mode checks as the original APIs.
 * No undocumented command is permitted. */
typedef void (*mems_diagnostic_rx_fn)(void* user,uint8_t command,uint8_t byte);
ROSCO_API mems_diagnostic_result mems_manager_rosco_read_diagnostic_wire(
    mems_info* info,bool local_echo,uint8_t command,mems_diagnostic_rx_fn receive,
    mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
