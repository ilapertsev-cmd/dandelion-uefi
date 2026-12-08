/*
 * BootShim for Xiaomi Redmi 9A (dandelion, MT6762G).
 *
 * Packed in place of the arm64 Linux image header at FD offset 0x0
 * (DRAM 0x40080000).  Entry conditions from the stock bootloader/LK:
 *   - MMU and caches OFF, running at EL1 (or EL2 if LK left it there)
 *   - x0 = 0 or DTB pointer (ignored: all platform data is compiled in)
 *
 * Actions, in order:
 *   1. Preserve x0/x1 (DTB / load base) in callee-saved registers.
 *   2. Clean+invalidate D-cache and invalidate I-cache over the FD image
 *      (identity-mapped, caches on).
 *   3. Write CNTFRQ_EL0 = 13 MHz (MT6762 generic timer frequency).
 *   4. Disable the MediaTek TOP_RGU watchdog at 0x10007000.
 *   5. Disable MMU and D-cache at the current exception level (no EL change),
 *      invalidate the TLB and branch to the EDK2 FD payload at 0x40088000
 *      (FV base = FD base + 0x8000 trampoline).
 *
 * Built as a raw binary with BootShim.lds, padded to exactly 0x8000 bytes by
 * pack_boot_img.py.
 *
 * Copyright (c) 2026, Dandelion UEFI Project.
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */

    .section .text.bootshim, "ax"
    .globl  _start
_start:
    /* x0 = DTB, x1 = load base (both ignored, but keep them alive) */
    mov     x28, x0
    mov     x29, x1

    /* --------------------------------------------------------------
     * 1. Cache maintenance over the FD image (0x40080000, 8 MiB).
     *    The FD was written to DRAM with the MMU off; make sure the
     *    unified view is coherent before EDK2 executes from it.
     * ------------------------------------------------------------ */
    ldr     x2, =0x40080000        /* FD base                            */
    mov     x3, #0x8000            /* chunk: 32 KiB per DC CIVAC step    */
    mov     x4, #(0x00800000)      /* FD size: 8 MiB                     */
    mov     x5, x2
    add     x6, x2, x4             /* end = base + size                  */
1:  dc      civac, x5              /* clean+invalidate D to PoC          */
    add     x5, x5, x3
    cmp     x5, x6
    blo     1b
    dsb     sy

    mov     x5, x2
2:  ic      ivau, x5               /* invalidate I-cache to PoU          */
    add     x5, x5, x3
    cmp     x5, x6
    blo     2b
    dsb     sy
    isb

    /* --------------------------------------------------------------
     * 2. CNTFRQ_EL0 = 13 MHz.  ArmArchTimerLib reads the frequency
     *    from this register; LK may have left another value.
     * ------------------------------------------------------------ */
    ldr     x2, =13000000
    msr     cntfrq_el0, x2

    /* --------------------------------------------------------------
     * 3. Disable the MediaTek watchdog (TOP_RGU @ 0x10007000).
     *    WDT_MODE (+0x00) = 0x22000000: unlock key 0x22 in bits 31:24,
     *    MODE bit 0 = 0 (disabled).  Then WDT_RESTART (+0x08) = 0x1971
     *    to apply.
     * ------------------------------------------------------------ */
    ldr     x2, =0x10007000
    ldr     w3, =0x22000000
    str     w3, [x2, #0x00]        /* WDT_MODE: disable + unlock          */
    ldr     w3, =0x1971
    str     w3, [x2, #0x08]        /* WDT_RESTART: apply new mode         */
    ldr     w3, =0
    str     w3, [x2, #0x04]        /* WDT_LENGTH: no timeout              */

    /* --------------------------------------------------------------
     * 4. Turn off MMU + D-cache at the current EL, keep the EL.
     *    SCTLR_ELx layout: bit 0 = M (MMU), bit 2 = C (D-cache),
     *    bit 12 = I (I-cache, kept on for the branch below after the
     *    invalidate we just performed).
     * ------------------------------------------------------------ */
    mrs     x2, CurrentEL
    cmp     x2, #0xc               /* EL3?                                */
    b.hs    9f                     /* unsupported: park                   */
    cmp     x2, #0x8               /* EL2?                                */
    b.hs    3f

    /* EL1 path */
    mrs     x2, sctlr_el1
    bic     x2, x2, #1             /* M  = 0                              */
    bic     x2, x2, #4             /* C  = 0                              */
    bic     x2, x2, #2             /* A  = 0 (unaligned access OK)        */
    msr     sctlr_el1, x2
    b       4f

3:  /* EL2 path */
    mrs     x2, sctlr_el2
    bic     x2, x2, #1
    bic     x2, x2, #4
    bic     x2, x2, #2
    msr     sctlr_el2, x2

4:  dsb     sy
    tlbi    vmalle1                /* flush stale identity mappings       */
    dsb     sy
    isb

    /* --------------------------------------------------------------
     * 5. Branch into the EDK2 FD payload: FV base 0x40088000.
     *    GenFv patched the first FV word with an ARM64 B to the SEC
     *    entry point, so a plain branch is enough.
     * ------------------------------------------------------------ */
    ldr     x2, =0x40088000
    br      x2

9:  /* Unsupported exception level: park (watchdog is already dead). */
10: wfe
    b       10b

    .pool
