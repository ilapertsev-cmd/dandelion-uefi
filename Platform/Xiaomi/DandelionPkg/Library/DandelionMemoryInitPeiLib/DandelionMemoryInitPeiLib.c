/** @file

  Dandelion memory init PEI library.

  Declares the DRAM resource HOBs, carves out the firmware volume,
  and enables the MMU with the platform memory map.

  Copyright (c) 2026, Dandelion UEFI Project.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <PiPei.h>

#include <Library/ArmMmuLib.h>
#include <Library/ArmPlatformLib.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/PcdLib.h>

STATIC
VOID
InitMmu (
  IN ARM_MEMORY_REGION_DESCRIPTOR  *MemoryTable
  )
{
  VOID           *TranslationTableBase;
  UINTN          TranslationTableSize;
  RETURN_STATUS  Status;

  //
  // The page table lives in DRAM: permanent memory is already installed
  // before this routine is called by PrePiMain ().
  //
  Status = ArmConfigureMmu (MemoryTable, &TranslationTableBase, &TranslationTableSize);
  if (RETURN_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: failed to enable MMU: %r\n", __func__, Status));
  }
}

/**
  Declare the available system memory and enable the MMU.

  @param[in]  UefiMemoryBase  Base of the UEFI memory region.
  @param[in]  UefiMemorySize  Size of the UEFI memory region.

  @retval EFI_SUCCESS  Always.
**/
EFI_STATUS
EFIAPI
MemoryPeim (
  IN EFI_PHYSICAL_ADDRESS  UefiMemoryBase,
  IN UINT64                UefiMemorySize
  )
{
  ARM_MEMORY_REGION_DESCRIPTOR  *MemoryTable;
  EFI_RESOURCE_ATTRIBUTE_TYPE   ResourceAttributes;
  EFI_PHYSICAL_ADDRESS          FdBase;
  EFI_PHYSICAL_ADDRESS          FdTop;
  EFI_PHYSICAL_ADDRESS          SystemMemoryBase;
  EFI_PHYSICAL_ADDRESS          SystemMemoryTop;

  ArmPlatformGetVirtualMemoryMap (&MemoryTable);

  ASSERT (PcdGet64 (PcdSystemMemorySize) != 0);

  ResourceAttributes = (
                        EFI_RESOURCE_ATTRIBUTE_PRESENT |
                        EFI_RESOURCE_ATTRIBUTE_INITIALIZED |
                        EFI_RESOURCE_ATTRIBUTE_WRITE_COMBINEABLE |
                        EFI_RESOURCE_ATTRIBUTE_WRITE_THROUGH_CACHEABLE |
                        EFI_RESOURCE_ATTRIBUTE_WRITE_BACK_CACHEABLE |
                        EFI_RESOURCE_ATTRIBUTE_TESTED
                        );

  SystemMemoryBase = (EFI_PHYSICAL_ADDRESS)PcdGet64 (PcdSystemMemoryBase);
  SystemMemoryTop  = SystemMemoryBase + (EFI_PHYSICAL_ADDRESS)PcdGet64 (PcdSystemMemorySize);

  //
  // Declare the whole DRAM as system memory.
  //
  BuildResourceDescriptorHob (
    EFI_RESOURCE_SYSTEM_MEMORY,
    ResourceAttributes,
    SystemMemoryBase,
    PcdGet64 (PcdSystemMemorySize)
    );

  //
  // Carve the firmware volume out of the resource descriptor: the FD is
  // loaded in DRAM at kernel_addr, so DXE Core must not hand this range
  // out to boot services allocations.
  //
  FdBase = (EFI_PHYSICAL_ADDRESS)PcdGet64 (PcdFdBaseAddress);
  FdTop  = FdBase + (EFI_PHYSICAL_ADDRESS)PcdGet32 (PcdFdSize);

  if ((FdBase >= SystemMemoryBase) && (FdTop <= SystemMemoryTop)) {
    BuildResourceDescriptorHob (
      EFI_RESOURCE_SYSTEM_MEMORY,
      ResourceAttributes,
      FdBase,
      PcdGet32 (PcdFdSize)
      );

    BuildMemoryAllocationHob (
      FdBase,
      PcdGet32 (PcdFdSize),
      EfiBootServicesData
      );
  }

  InitMmu (MemoryTable);

  return EFI_SUCCESS;
}
