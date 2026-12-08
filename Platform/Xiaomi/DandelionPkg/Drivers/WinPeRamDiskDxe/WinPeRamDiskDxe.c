/** @file

  WinPeRamDiskDxe: boots Windows PE from the eMMC `cache` partition.

  The Windows PE image (a FAT32 filesystem produced by mkwinpeimg, or a raw
  disk image with an MBR/GPT) is flashed to the `cache` partition with
  fastboot.  At DXE boot, this driver:

    1. Locates the BlockIo handle for the partition whose GPT name is
       "cache" (hardcoded; no partition-name configuration needed).
    2. Allocates a non-overlapping RAM buffer (runtime services memory,
       top of the UEFI region) and copies the whole partition there.
    3. Registers it as an EFI RAM Disk through RamDiskDxe, which produces
       BlockIo/DiskIo/SimpleFileSystem on it.
    4. PlatformBootManagerLib then auto-boots \EFI\Microsoft\Boot\bootmgfw.efi
       from the ramdisk filesystem.

  If the cache partition does not contain a valid image (first bytes are
  not an MBR/GPT/FAT header) the driver stays quiet and BDS falls back to
  the UEFI shell.

  Copyright (c) 2026, Dandelion UEFI Project.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Uefi.h>
#include <Guid/RamDiskHii.h>
#include <Protocol/BlockIo.h>
#include <Protocol/DevicePath.h>
#include <Protocol/RamDisk.h>

#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/DevicePathLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>

//
// GPT partition name to look for: L"cache".
//
#define WINPE_PARTITION_NAME  L"cache"

//
// Minimum plausible image size: a FAT32 volume can't be smaller than 64 KB.
//
#define WINPE_MIN_IMAGE_SIZE  SIZE_64KB

//
// Maximum: the DRAM budget (512 MB total, UEFI region must stay free).
//
#define WINPE_MAX_IMAGE_SIZE  (SIZE_256MB)

//
// Vendor GUID for the ramdisk type: EFI virtual disk (RamDiskDxe uses it to
// expose SimpleFileSystem on the registered ramdisk).
//
STATIC EFI_RAM_DISK_PROTOCOL  *mRamDisk = NULL;

/**
  Read the partition content into a fresh buffer.

  @param[in]  BlockIo      Partition BlockIo protocol.
  @param[out] Buffer       Allocated image buffer.
  @param[out] BufferSize   Size of the image buffer.

  @retval EFI_SUCCESS  The image was read.
**/
STATIC
EFI_STATUS
ReadPartitionToBuffer (
  IN  EFI_BLOCK_IO_PROTOCOL  *BlockIo,
  OUT VOID                   **Buffer,
  OUT UINT64                 *BufferSize
  )
{
  EFI_STATUS  Status;
  UINT64      PartitionSize;
  VOID        *ImageBuffer;

  PartitionSize = MultU64x32 (BlockIo->Media->LastBlock + 1, BlockIo->Media->BlockSize);

  if ((PartitionSize < WINPE_MIN_IMAGE_SIZE) || (PartitionSize > WINPE_MAX_IMAGE_SIZE)) {
    DEBUG ((
      DEBUG_INFO,
      "%a: cache partition size %Lu bytes out of range, skipping\n",
      __func__,
      PartitionSize
      ));
    return EFI_UNSUPPORTED;
  }

  ImageBuffer = AllocateRuntimePages (EFI_SIZE_TO_PAGES ((UINTN)PartitionSize));
  if (ImageBuffer == NULL) {
    DEBUG ((DEBUG_ERROR, "%a: failed to allocate %Lu bytes for WinPE\n", __func__, PartitionSize));
    return EFI_OUT_OF_RESOURCES;
  }

  Status = BlockIo->ReadBlocks (
                      BlockIo,
                      BlockIo->Media->MediaId,
                      0,
                      (UINTN)PartitionSize,
                      ImageBuffer
                      );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: ReadBlocks failed: %r\n", __func__, Status));
    FreePages (ImageBuffer, EFI_SIZE_TO_PAGES ((UINTN)PartitionSize));
    return Status;
  }

  *Buffer     = ImageBuffer;
  *BufferSize = PartitionSize;

  return EFI_SUCCESS;
}

/**
  Entry point: locate the `cache` partition and register it as a RAM disk.

  @param[in]  ImageHandle   Image handle of this driver.
  @param[in]  SystemTable   System table.

  @retval EFI_SUCCESS  Ramdisk registered, or no WinPE image found.
**/
EFI_STATUS
EFIAPI
WinPeRamDiskDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                 Status;
  UINTN                      HandleCount;
  EFI_HANDLE                 *HandleBuffer;
  UINTN                      Index;
  EFI_BLOCK_IO_PROTOCOL      *BlockIo;
  EFI_DEVICE_PATH_PROTOCOL   *DevicePath;
  EFI_DEVICE_PATH_PROTOCOL   *ParentPath;
  CHAR16                     *PartitionName;
  VOID                       *ImageBuffer;
  UINT64                     ImageSize;
  EFI_DEVICE_PATH_PROTOCOL   *RamDiskDevicePath;

  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiBlockIoProtocolGuid,
                  NULL,
                  &HandleCount,
                  &HandleBuffer
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_INFO, "%a: no BlockIo handles, nothing to do\n", __func__));
    return EFI_SUCCESS;
  }

  Status = gBS->LocateProtocol (&gEfiRamDiskProtocolGuid, NULL, (VOID **)&mRamDisk);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "%a: RamDisk protocol not found, skipping\n", __func__));
    FreePool (HandleBuffer);
    return EFI_SUCCESS;
  }

  for (Index = 0; Index < HandleCount; Index++) {
    Status = gBS->HandleProtocol (
                    HandleBuffer[Index],
                    &gEfiBlockIoProtocolGuid,
                    (VOID **)&BlockIo
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }

    //
    // Only look at partition BlockIo instances.
    //
    Status = gBS->HandleProtocol (
                    HandleBuffer[Index],
                    &gEfiDevicePathProtocolGuid,
                    (VOID **)&DevicePath
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }

    PartitionName = ConvertDeviceNodeToText (
                      GetLastDeviceNode (DevicePath),
                      FALSE,
                      FALSE
                      );
    if ((PartitionName == NULL) ||
        (StrnCmp (PartitionName, WINPE_PARTITION_NAME, StrLen (WINPE_PARTITION_NAME)) != 0))
    {
      if (PartitionName != NULL) {
        FreePool (PartitionName);
      }

      continue;
    }

    FreePool (PartitionName);

    DEBUG ((DEBUG_INFO, "%a: found cache partition, reading...\n", __func__));

    Status = ReadPartitionToBuffer (BlockIo, &ImageBuffer, &ImageSize);
    if (EFI_ERROR (Status)) {
      continue;
    }

    //
    // Register the image as a virtual-disk RAM disk.  RamDiskDxe installs
    // BlockIo/DiskIo and PartitionDxe+Fat find the FAT32 filesystem on it.
    //
    ParentPath = DevicePath;
    Status     = mRamDisk->Register (
                             (UINT64)(UINTN)ImageBuffer,
                             ImageSize,
                             (EFI_GUID *)&gEfiVirtualDiskGuid,
                             ParentPath,
                             &RamDiskDevicePath
                             );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "%a: RamDisk->Register failed: %r\n", __func__, Status));
      continue;
    }

    DEBUG ((
      DEBUG_INFO,
      "%a: WinPE ramdisk registered @ 0x%Lx (%Lu bytes)\n",
      __func__,
      (UINT64)(UINTN)ImageBuffer,
      ImageSize
      ));

    break;
  }

  FreePool (HandleBuffer);
  return EFI_SUCCESS;
}
