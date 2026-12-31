/* SPDX-License-Identifier: GPL-2.0-only */
/* No framebuffer, no overlay, no storage writes. Return the verified DTB address.
 * Called by the pinned Cascadia ARM trampoline. Experimental, not executed on K94.
 */
#include "k94-staging-generated.h"
    .arch armv7-a
    .syntax unified
    .arm
    .section .text.main, "ax"
    .global main
    .type main,%function
main:
    ldr r0, =K94_DTB_PHYS
    bx lr
    .ltorg
    .size main, . - main
    .section .note.GNU-stack,"",%progbits
