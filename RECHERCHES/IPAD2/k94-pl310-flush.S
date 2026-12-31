/* SPDX-License-Identifier: GPL-2.0-only */
/* K94-only replacement for the tail l2x0_flush_all in the pinned trampoline.
 * Normal PL310 path: select actual ways, wait for the full busy mask,
 * and complete cache sync. No NAND, GPIO, PMU or framebuffer access.
 * This is still experimental; silicon errata and hardware are not qualified.
 */
l2x0_flush_all:
    push {r0, r1, r2, r3, lr}
    ldr r0, =PL310_BASE
    ldr r1, [r0]
    and r2, r1, #0x3c0         /* PL310 cache ID part bits */
    cmp r2, #0xc0
    bne .Lk94_l2_hold          /* unexpected controller: do not hand off */
    and r12, r1, #0x3f         /* RTL revision */
    ldr r1, [r0, #0x100]
    tst r1, #1
    beq .Lk94_l2_done          /* disabled L2: no maintenance writes */
    ldr r1, [r0, #0x104]       /* auxiliary control: associativity bit 16 */
    tst r1, #0x10000
    mov r3, #0xff
    orrne r3, r3, #0xff00      /* 8 or 16 active ways */
    dsb sy
    mov r2, #0x01000000        /* bounded by iterations, not a time estimate */
.Lk94_l2_wait_ready:
    ldr r1, [r0, #0x7fc]
    tst r1, r3
    beq .Lk94_l2_start
    subs r2, r2, #1
    bne .Lk94_l2_wait_ready
    b .Lk94_l2_hold
.Lk94_l2_start:
    str r3, [r0, #0x7fc]
    dsb sy
    mov r2, #0x01000000
.Lk94_l2_wait_all:
    ldr r1, [r0, #0x7fc]
    tst r1, r3                /* do not exit when only way 0 clears */
    beq .Lk94_l2_sync
    subs r2, r2, #1
    bne .Lk94_l2_wait_all
    b .Lk94_l2_hold
.Lk94_l2_sync:
    mov r1, #0
    cmp r12, #5                /* r3p0, Linux workaround for erratum 753970 */
    streq r1, [r0, #0x740]     /* dummy register instead of CACHE_SYNC */
    beq .Lk94_l2_done
    str r1, [r0, #0x730]
    dsb sy
    mov r2, #0x01000000
.Lk94_l2_wait_sync:
    ldr r1, [r0, #0x730]
    tst r1, #1
    beq .Lk94_l2_done
    subs r2, r2, #1
    bne .Lk94_l2_wait_sync
    b .Lk94_l2_hold
.Lk94_l2_done:
    dsb sy
    pop {r0, r1, r2, r3, pc}
.Lk94_l2_hold:
    dsb sy
    wfi
    b .Lk94_l2_hold           /* no jump into Linux on a failed maintenance */
