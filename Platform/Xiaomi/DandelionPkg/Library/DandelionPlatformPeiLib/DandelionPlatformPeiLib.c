/** @file

  Dandelion platform PEI library.

  Called by PrePi (PlatformPeim ()) after the permanent memory is installed.
  Builds the platform HOBs (FV HOB) without any FDT parsing: every value is
  fixed at build time from HARDWARE_MAP.md.

  Copyright (c) 2026, Dandelion UEFI Project.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiPei.h>

#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/PcdLib.h>

/**
  Build the platform HOBs required by DXE Core.

  @retval EFI_SUCCESS  Always.
**/
EFI_STATUS
EFIAPI
PlatformPeim (
  VOID
  )
{
  //
  // Publish the FV that contains SEC + the compressed FVMAIN.  DXE Core
  // discovers the DXE firmware volumes through this HOB.
  //
  BuildFvHob (PcdGet64 (PcdFvBaseAddress), PcdGet32 (PcdFvSize));

  DEBUG ((
    DEBUG_INFO,
    "%a: FV @ 0x%Lx (0x%x bytes)\n",
    __func__,
    PcdGet64 (PcdFvBaseAddress),
    PcdGet32 (PcdFvSize)
    ));

  return EFI_SUCCESS;
}
