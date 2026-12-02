#ifndef MEMS_MANAGER_ADJUSTMENT_SNAPSHOT_H
#define MEMS_MANAGER_ADJUSTMENT_SNAPSHOT_H
#include "rosco.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MEMS_ROSCO_SLOT_COUNT 31u
typedef struct mems_rosco_raw_slot {
    uint8_t command, offset, raw, present;
} mems_rosco_raw_slot;
typedef struct mems_rosco_adjustment_snapshot {
    mems_rosco_raw_slot slots[MEMS_ROSCO_SLOT_COUNT];
    uint8_t length80, length7d;
} mems_rosco_adjustment_snapshot;
/* Historical adjustment and uk fields, identified by wire offset only.
 * Frame bytes include the length byte, not the command echo. A null/zero
 * frame is absent; a nonempty frame must have exactly its declared length.
 * An invalid side is excluded with length zero; independently valid side
 * survives. If neither frame is valid, output remains unchanged.
 * A present byte of 0 or FF is not a missing byte. No scaling, inferred
 * fault, adjustment semantics or assertion of temporal coherence. */
ROSCO_API bool mems_manager_rosco_decode_adjustments(
    const uint8_t* frame80,size_t length80,const uint8_t* frame7d,size_t length7d,
    mems_rosco_adjustment_snapshot* output);
/* Acquire raw evidence from an established normal-mode ROSCO or MEMS 1.9
 * session. A complete first packet remains available if the second fails;
 * length7d==0 denotes an incomplete acquisition, not zero measurements.
 * In this case recover an uncertain transport before retry. With no valid
 * evidence output is unchanged. Caller establishes mode and adapter echo.
 * No writes to ECU settings. */
ROSCO_API bool mems_manager_rosco_read_adjustments(mems_info* info,bool kline,
    bool local_echo,mems_rosco_adjustment_snapshot* output);
/* Returns evidence availability independently from the complete-pair flag.
 * False complete_pair requires recovery before further transport requests. */
ROSCO_API bool mems_manager_rosco_read_adjustments_ex(mems_info* info,bool kline,
    bool local_echo,mems_rosco_adjustment_snapshot* output,bool* complete_pair);
#ifdef __cplusplus
}
#endif
#endif
