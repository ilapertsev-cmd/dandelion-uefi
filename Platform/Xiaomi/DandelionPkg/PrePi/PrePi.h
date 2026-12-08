/** @file
*
*  Copyright (c) 2011-2023, Arm Limited. All rights reserved.
*  Copyright (c) 2026, Dandelion UEFI Project.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#pragma once

#include <PiPei.h>

#include <Library/PcdLib.h>
#include <Library/ArmLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/HobLib.h>
#include <Library/SerialPortLib.h>

#define SerialPrint(txt)  SerialPortWrite (txt, AsciiStrLen(txt)+1);

VOID
PrePiMain (
  IN  UINTN   UefiMemoryBase,
  IN  UINTN   StacksBase,
  IN  UINT64  StartTimeStamp
  );

EFI_STATUS
EFIAPI
MemoryPeim (
  IN EFI_PHYSICAL_ADDRESS  UefiMemoryBase,
  IN UINT64                UefiMemorySize
  );

EFI_STATUS
EFIAPI
PlatformPeim (
  VOID
  );

//
// Either implemented by PrePiLib or by MemoryInitPei
//
VOID
BuildMemoryTypeInformationHob (
  VOID
  );

//
// Initialize the architecture specific controllers
//
VOID
ArchInitialize (
  VOID
  );

//
// Dandelion platform early bring-up
//
VOID
DandelionDisableWatchdog (
  VOID
  );

VOID
DandelionSetTimerFrequency (
  VOID
  );
