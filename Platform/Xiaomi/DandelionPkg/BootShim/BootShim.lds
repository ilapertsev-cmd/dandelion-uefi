/*
 * Linker script for the Dandelion BootShim.
 *
 * Produces a position-absolute raw binary destined for 0x40080000 (the FD
 * base / kernel_addr).  Only .text is emitted; pack_boot_img.py pads the
 * result to exactly 0x8000 bytes.
 *
 * Copyright (c) 2026, Dandelion UEFI Project.
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */

OUTPUT_ARCH(aarch64)
ENTRY(_start)

SECTIONS
{
    . = 0x40080000;

    .text : {
        *(.text.bootshim)
        *(.text.*)
        *(.rodata*)
    }

    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.dynsym*) *(.dynstr*) }
}
