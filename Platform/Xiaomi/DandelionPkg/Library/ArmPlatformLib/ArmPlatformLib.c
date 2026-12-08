/** @file
*
*  ArmPlatformLib for Xiaomi Redmi 9A (dandelion, MT6762G).
*
*  Copyright (c) 2011-2012, ARM Limited. All rights reserved.
*  Copyright (c) 2026, Dandelion UEFI Project.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include <Library/ArmLib.h>
#include <Library/ArmPlatformLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>

#include <Ppi/ArmMpCoreInfo.h>

//
// MediaTek watchdog (HARDWARE_MAP.md section 6)
//
#define MTK_WDT_MODE_REG     0x00
#define MTK_WDT_LENGTH_REG   0x04
#define MTK_WDT_RESTART_REG  0x08
#define MTK_WDT_MODE_STOP    0x22000000
#define MTK_WDT_RESTART_VAL  0x1971

//
// 8x Cortex-A53, MPIDR 0x0..0x3 (cluster 0) and 0x100..0x103 (cluster 1).
// See HARDWARE_MAP.md section 1.  Mailboxes are unused: secondary cores are
// brought up with PSCI SMC calls.
//
STATIC ARM_CORE_INFO  mDandelionMpCoreInfoTable[] = {
  { 0x000, 0, 0, 0, 0xFFFFFFFF },
  { 0x001, 0, 0, 0, 0xFFFFFFFF },
  { 0x002, 0, 0, 0, 0xFFFFFFFF },
  { 0x003, 0, 0, 0, 0xFFFFFFFF },
  { 0x100, 0, 0, 0, 0xFFFFFFFF },
  { 0x101, 0, 0, 0, 0xFFFFFFFF },
  { 0x102, 0, 0, 0, 0xFFFFFFFF },
  { 0x103, 0, 0, 0, 0xFFFFFFFF }
};

/**
  Return the current Boot Mode

  This function returns the boot reason on the platform.

**/
EFI_BOOT_MODE
ArmPlatformGetBootMode (
  VOID
  )
{
  return BOOT_WITH_FULL_CONFIGURATION;
}

/**
  Initialize controllers that must be setup in the normal world.

  This function is called by the Dandelion PrePi implementation in the PEI
  phase.  The most important job here is to keep the MediaTek watchdog from
  resetting the device while UEFI boots.

  @param[in]  MpId   MPIDR of the calling core.

  @retval RETURN_SUCCESS  Always.

**/
RETURN_STATUS
ArmPlatformInitialize (
  IN  UINTN  MpId
  )
{
  UINTN  Base;

  Base = (UINTN)FixedPcdGet64 (PcdWatchdogBase);

  MmioWrite32 (Base + MTK_WDT_MODE_REG, MTK_WDT_MODE_STOP);
  MmioWrite32 (Base + MTK_WDT_LENGTH_REG, 0);
  MmioWrite32 (Base + MTK_WDT_RESTART_REG, MTK_WDT_RESTART_VAL);

  DEBUG ((DEBUG_INFO, "%a: MpId 0x%lx, watchdog disabled\n", __func__, MpId));

  return RETURN_SUCCESS;
}

EFI_STATUS
PrePeiCoreGetMpCoreInfo (
  OUT UINTN          *CoreCount,
  OUT ARM_CORE_INFO  **ArmCoreTable
  )
{
  if (ArmIsMpCore ()) {
    *CoreCount    = sizeof (mDandelionMpCoreInfoTable) / sizeof (ARM_CORE_INFO);
    *ArmCoreTable = mDandelionMpCoreInfoTable;
    return EFI_SUCCESS;
  } else {
    return EFI_UNSUPPORTED;
  }
}

STATIC ARM_MP_CORE_INFO_PPI  mMpCoreInfoPpi = { PrePeiCoreGetMpCoreInfo };

STATIC EFI_PEI_PPI_DESCRIPTOR  gPlatformPpiTable[] = {
  {
    EFI_PEI_PPI_DESCRIPTOR_PPI,
    &gArmMpCoreInfoPpiGuid,
    &mMpCoreInfoPpi
  }
};

VOID
ArmPlatformGetPlatformPpiList (
  OUT UINTN                   *PpiListSize,
  OUT EFI_PEI_PPI_DESCRIPTOR  **PpiList
  )
{
  if (ArmIsMpCore ()) {
    *PpiListSize = sizeof (gPlatformPpiTable);
    *PpiList     = gPlatformPpiTable;
  } else {
    *PpiListSize = 0;
    *PpiList     = NULL;
  }
}
