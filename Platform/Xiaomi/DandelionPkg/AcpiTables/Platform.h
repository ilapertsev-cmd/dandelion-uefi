/** @file

  Dandelion (Xiaomi Redmi 9A, MT6762G) ACPI platform definitions.

  All values from HARDWARE_MAP.md (Phase 1, extracted from stock binaries).

  Copyright (c) 2026, Dandelion UEFI Project.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef DANDELION_ACPI_PLATFORM_H_
#define DANDELION_ACPI_PLATFORM_H_

//
// ACPI table signature / OEM identifiers.
//
#define EFI_ACPI_OEM_ID               'D','A','N','D','E','L'
#define EFI_ACPI_OEM_TABLE_ID         SIGNATURE_64 ('D','A','N','D','E','L','I','O')
#define EFI_ACPI_OEM_REVISION         0x00000001
#define EFI_ACPI_CREATOR_ID           SIGNATURE_32 ('E','D','K','2')
#define EFI_ACPI_CREATOR_REVISION     0x00010000

//
// SoC identity (HARDWARE_MAP.md section 1).
//
#define DANDELION_CPU_COUNT           8

//
// GICv3 (HARDWARE_MAP.md section 2).
//
#define DANDELION_GICD_BASE           0x0C000000
#define DANDELION_GICD_SIZE           0x00010000
#define DANDELION_GICR_BASE           0x0C100000
#define DANDELION_GICR_SIZE           0x00020000

//
// ARM generic timer: 13 MHz, PPIs (HARDWARE_MAP.md section 3).
// ACPI GSIVs are direct interrupt IDs; SPIs add 32, PPIs stay raw.
//
#define DANDELION_TIMER_FREQUENCY     13000000
#define DANDELION_TIMER_SEC_PPI       13
#define DANDELION_TIMER_NS_PPI        14
#define DANDELION_TIMER_VIRT_PPI      11
#define DANDELION_TIMER_HYP_PPI       10

//
// Debug serial port: uart0, 16550-compatible 32-bit stride (HW map s.5).
//
#define DANDELION_UART0_BASE          0x11020000
#define DANDELION_UART0_SIZE          0x1000
#define DANDELION_UART0_BAUD          921600

//
// MediaTek watchdog (toprgu) — HW map s.6.  Exposed so that a future
// DSDT/SDT can describe it; the firmware kills it early in boot.
//
#define DANDELION_WDT_BASE            0x10007000

//
// Power management: PSCI 1.0 through SMC (HW map s.4).
//
#define DANDELION_PSCI_COMPLIANT      1
#define DANDELION_PSCI_HVC            0

#endif // DANDELION_ACPI_PLATFORM_H_
