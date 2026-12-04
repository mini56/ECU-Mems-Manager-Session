#ifndef MEMS_MANAGER_MODE4_MEMORY_H
#define MEMS_MANAGER_MODE4_MEMORY_H
#include "diagnostic_reads.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Historical source compatibility constant, not an acquisition cap. */
#define MEMS_MODE4_MAX_READS 8u
typedef struct mems_mode4_read_request {
    uint16_t address;
    uint8_t width; /* 1 = byte, 2 = aligned little-endian word */
} mems_mode4_read_request;
/* Only for an established legacy session whose Mode 4 RAM protocol has been
 * established by the caller. No fixed firmware identity or address map.
 * No fixed number-of-requests cap; bounded windows with restoration.
 * Starts in confirmed normal mode, holds the lock, and restores normal mode
 * and serial timeouts even on cancellation. Values are published only on
 * complete success. RESTORE_FAILED: discard session, do not resume polling.
 * An unconfirmed DC/block pair also returns RESTORE_FAILED without sending
 * more bytes, because the next byte might still be interpreted as a block.
 * Requests/values may overlap; callbacks must not reenter the session.
 * No ROM programming, calibration writes or implicit use during connection. */
ROSCO_API mems_diagnostic_result mems_manager_mode4_read_ram(
    mems_info* info,bool local_echo,const mems_mode4_read_request* requests,
    size_t count,uint16_t* values,size_t capacity,
    mems_diagnostic_cancel_fn cancel,void* user);
/* Directly mapped ROM, established legacy session and word-read wire
 * contract as above. Caller independently qualifies the ROM interval,
 * including its family, physical mapping and mode/reply conventions.
 * Bounds are end exclusive, <= 0x10000; request may be odd.
 * Both bytes of every aligned word actually requested must be inside
 * this interval, even if an unused boundary is odd. No bank switch, no writes,
 * no inferred address map or firmware-name restriction. Holds one lock
 * throughout, restores and verifies normal mode between bounded sampling
 * windows (2 s to start reads), and restores original timeouts on exit.
 * No strict overall time bound; caller may cancel. Atomic output on
 * success only. Discard session on RESTORE_FAILED, including an uncertain
 * DC/block pair for which further recovery commands are deliberately avoided. */
ROSCO_API mems_diagnostic_result mems_manager_mode4_read_rom_range(mems_info* info,bool local_echo,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint8_t* output,size_t capacity,mems_diagnostic_cancel_fn cancel,void* user);
/* Evidence APIs: completed is the valid prefix length (RAM requests / ROM
 * bytes), even when a later transfer or restoration fails. Only that prefix
 * is published; remaining destination is untouched. Result still reports
 * error/cancellation; RESTORE_FAILED requires discarding the session.
 * A word request already transmitted may finish receiving within its original
 * deadline after cancellation; a pause before the complete expected word
 * is not a delimiter. Only a fully qualified quiet-delimited reply counts
 * as received. No further word request starts after cancellation.
 * Mandatory restoration remains. Buffers and completed must not overlap.
 * Qualified values may be stored directly as they arrive; inspect outputs
 * only after return, not from callbacks or another thread. RAM requests
 * are still snapshotted. No full-size private result buffer is required
 * by the partial APIs. Same qualified-address contract. */
ROSCO_API mems_diagnostic_result mems_manager_mode4_read_ram_partial(
    mems_info* info,bool local_echo,const mems_mode4_read_request* requests,
    size_t count,uint16_t* values,size_t capacity,size_t* completed,
    mems_diagnostic_cancel_fn cancel,void* user);
ROSCO_API mems_diagnostic_result mems_manager_mode4_read_rom_partial(
    mems_info* info,bool local_echo,uint32_t qualified_start,uint32_t qualified_end,
    uint32_t address,size_t length,uint8_t* output,size_t capacity,size_t* completed,
    mems_diagnostic_cancel_fn cancel,void* user);
#ifdef __cplusplus
}
#endif
#endif
