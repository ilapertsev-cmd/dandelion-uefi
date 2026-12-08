/** @file

  DSDT for Dandelion (Xiaomi Redmi 9A, MT6762G) targeting Windows on ARM64.

  Scope follows the ACPI 6.0 convention used by Windows ARM64 platforms:
    \_SB  - system bus with the CPU cluster (PROC objects required by the
            Windows ARM64 processor topology).
    \_SB_.UART0 - debug serial console (matches DBG2 namespace).

  All resources come from HARDWARE_MAP.md (Phase 1, stock binaries only).

  Copyright (c) 2026, Dandelion UEFI Project.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

DefinitionBlock (
  "Dsdt.aml",
  "DSDT",
  0x02,                                    // DSDT revision: ACPI 2.0+
  "DANDEL",                                // OEM ID (4 chars, padded)
  "DANDELION",                             // OEM table ID
  0x00000001                               // OEM revision
  )
{
  //
  // Processor hierarchy for 8x Cortex-A53 (MPIDR from HW map s.1).
  // _UID matches the AcpiProcessorUid used in MADT.
  //
  Scope (\_SB)
  {
    Device (CP00)
    {
      Name (_HID, "ACPI0007")              // Processor device
      Name (_UID, 0x00)
      Name (_STA, 0x0F)
    }

    Device (CP01)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x01)
      Name (_STA, 0x0F)
    }

    Device (CP02)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x02)
      Name (_STA, 0x0F)
    }

    Device (CP03)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x03)
      Name (_STA, 0x0F)
    }

    Device (CP04)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x04)
      Name (_STA, 0x0F)
    }

    Device (CP05)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x05)
      Name (_STA, 0x0F)
    }

    Device (CP06)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x06)
      Name (_STA, 0x0F)
    }

    Device (CP07)
    {
      Name (_HID, "ACPI0007")
      Name (_UID, 0x07)
      Name (_STA, 0x0F)
    }

    //
    // uart0 debug console (0x11020000, IRQ 91 = SPI 91, HW map s.5).
    // Matches the DBG2 namespace "\\_SB.UART0".
    //
    Device (UART0)
    {
      Name (_HID, "PRP0001")
      Name (_UID, 0x00)
      Name (_DDN, "MediaTek MT6762 debug UART")
      Name (_STA, 0x0F)
      Name (_CRS, ResourceTemplate ()
      {
        Memory32Fixed (ReadWrite, 0x11020000, 0x00001000)
        Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 91 }
      })
    }
  }

  //
  // Global: PSCI conduit hint for OS debug (SMC per HW map s.4).
  //
  Method (\_PIC, 1, NotSerialized)
  {
    // Arg0 = interrupt model: 0 = PIC, 1 = APIC.  GICv3 only; no-op.
  }
}
