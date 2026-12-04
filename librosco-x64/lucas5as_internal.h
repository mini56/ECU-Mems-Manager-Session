#ifndef MEMS_MANAGER_LUCAS5AS_INTERNAL_H
#define MEMS_MANAGER_LUCAS5AS_INTERNAL_H
#include "lucas5as.h"
/* Owner-thread-only. Busy protects synchronous callbacks from reentry. */
struct mems_manager_lucas5as_session {
    HANDLE serial;
    uint8_t initial_packet[MEMS_MANAGER_LUCAS5AS_MAX_PACKET];
    size_t initial_length;
    uint8_t* last_wire;
    size_t last_wire_length,last_wire_capacity;
    bool last_wire_valid;
    /* Inline overflow byte preserves the driver-reported transfer even
     * if the backing allocation cannot grow. */
    bool last_wire_extra_present;
    uint8_t last_wire_extra;
    bool connected;
    bool busy;
    uint8_t learning_phase;
};
#endif
