/** @file
*
*  Virtual memory map for Xiaomi Redmi 9A (dandelion, MT6762G).
*
*  The map is deliberately conservative: the firmware identity-maps the whole
*  32-bit physical address space it can ever touch.  DRAM is mapped as normal
*  write-back memory; everything else is device memory.  All addresses come
*  from HARDWARE_MAP.md.
*
*  Copyright (c) 2026, Dandelion UEFI Project.
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include <Library/ArmLib.h>
#include <Library/ArmPlatformLib.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>

//
// The descriptors must be sorted and must not overlap.  Each region is
// aligned to the largest possible translation block so that ArmConfigureMmu()
// can emit 1 GB / 2 MB block descriptors instead of 4 KB pages.
//
STATIC ARM_MEMORY_REGION_DESCRIPTOR  mVirtualMemoryTable[] = {
  //
  // 0x00000000 - 0x3FFFFFFF: low MMIO.
  //   GIC distributor      0x0C000000
  //   GIC redistributors   0x0C100000
  //   watchdog             0x10007000
  //   keypad               0x10010000
  //   uart0                0x11020000
  //   USB                  0x11200000 / 0x11CC0000
  //   eMMC (MSDC0)         0x11230000
  //   MIPI TX (D-PHY)      0x11C80000
  //   DDP / DSI            0x14000000 / 0x14014000
  //
  {
    0x00000000,
    0x00000000,
    SIZE_1GB,
    ARM_MEMORY_REGION_ATTRIBUTE_DEVICE
  },
  //
  // 0x40000000 - 0x5FFFFFFF: DRAM (PcdSystemMemoryBase/Size).
  //
  {
    0x40000000,
    0x40000000,
    SIZE_512MB,
    ARM_MEMORY_REGION_ATTRIBUTE_WRITE_BACK
  },
  //
  // 0x60000000 - 0xFFFFFFFF: remaining 32-bit MMIO space.
  //
  {
    0x60000000,
    0x60000000,
    SIZE_512MB,
    ARM_MEMORY_REGION_ATTRIBUTE_DEVICE
  },
  {
    0x80000000,
    0x80000000,
    SIZE_1GB,
    ARM_MEMORY_REGION_ATTRIBUTE_DEVICE
  },
  {
    0xC0000000,
    0xC0000000,
    SIZE_1GB,
    ARM_MEMORY_REGION_ATTRIBUTE_DEVICE
  },
  //
  // Terminator: zero-filled entry.
  //
  {
    0,
    0,
    0,
    (ARM_MEMORY_REGION_ATTRIBUTES)0
  }
};

/**
  Return the Virtual Memory Map of the platform.

  @param[out]  VirtualMemoryMap  Array of ARM_MEMORY_REGION_DESCRIPTOR
                                 describing a Physical-to-Virtual memory
                                 mapping.  Terminated by a zero-filled entry.

**/
VOID
ArmPlatformGetVirtualMemoryMap (
  OUT ARM_MEMORY_REGION_DESCRIPTOR  **VirtualMemoryMap
  )
{
  ASSERT (VirtualMemoryMap != NULL);

  *VirtualMemoryMap = mVirtualMemoryTable;
}
