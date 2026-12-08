/** @file

  PlatformBootManagerLib for Dandelion (Redmi 9A).

  Console: serial (uart0) + GOP (SimpleFbDxe).  Boot policy: auto-boot
  \EFI\Microsoft\Boot\bootmgfw.efi (Windows PE ramdisk) without waiting for
  a keypress; fall back to the boot manager menu (UiApp) and the shell.

  Copyright (c) 2026, Dandelion UEFI Project.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Guid/SerialPortLibVendor.h>
#include <Guid/TtyTerm.h>
#include <Library/BaseMemoryLib.h>
#include <Library/BootLogoLib.h>
#include <Library/DebugLib.h>
#include <Library/DevicePathLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/PlatformBootManagerLib.h>
#include <Library/UefiBootManagerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>

//
// Windows Boot Manager path, appended to a filesystem device path.
//
STATIC CONST CHAR16  mWindowsBootManagerPath[] = L"\\EFI\\Microsoft\\Boot\\bootmgfw.efi";
STATIC CONST CHAR16  mWindowsBootDescription[] = L"Windows PE (RAM Disk)";

//
// Serial console device path (uart0 @ 0x11020000, HARDWARE_MAP.md s.5):
// SerialDxe vendor node + UART node + terminal type + end node.
//
#pragma pack(1)
typedef struct {
  VENDOR_DEVICE_PATH           Vendor;
  UART_DEVICE_PATH             Uart;
  VENDOR_DEFINED_DEVICE_PATH   TermType;
  EFI_DEVICE_PATH_PROTOCOL     End;
} PLATFORM_SERIAL_CONSOLE;
#pragma pack()

STATIC PLATFORM_SERIAL_CONSOLE  mSerialConsole = {
  //
  // VENDOR_DEVICE_PATH SerialDxe
  //
  {
    { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { sizeof (VENDOR_DEVICE_PATH), 0 }},
    EDKII_SERIAL_PORT_LIB_VENDOR_GUID
  },
  //
  // UART_DEVICE_PATH Uart
  //
  {
    { MESSAGING_DEVICE_PATH, MSG_UART_DP, { sizeof (UART_DEVICE_PATH), 0 }},
    0,                                    // Reserved
    FixedPcdGet64 (PcdUartDefaultBaudRate),
    FixedPcdGet8 (PcdUartDefaultDataBits),
    FixedPcdGet8 (PcdUartDefaultParity),
    FixedPcdGet8 (PcdUartDefaultStopBits)
  },
  //
  // TermType GUID: filled in dynamically (VT100 terminal).
  //
  {
    { MESSAGING_DEVICE_PATH, MSG_VENDOR_DP, { sizeof (VENDOR_DEFINED_DEVICE_PATH), 0 }}
  },
  //
  // End
  //
  {
    { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 }}
  }
};

/**
  Connect every handle that exposes the given protocol.

  @param[in]  Protocol  Protocol GUID to filter by.
**/
STATIC
VOID
ConnectAllMatchingProtocol (
  IN EFI_GUID  *Protocol
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  *Handles;
  UINTN       HandleCount;
  UINTN       Index;

  Status = gBS->LocateHandleBuffer (ByProtocol, Protocol, NULL, &HandleCount, &Handles);
  if (EFI_ERROR (Status)) {
    return;
  }

  for (Index = 0; Index < HandleCount; Index++) {
    gBS->ConnectController (Handles[Index], NULL, NULL, TRUE);
  }

  FreePool (Handles);
}

/**
  Add a device path to the given console variable.

  @param[in]  ConsoleType  Console variable to update.
  @param[in]  DevicePath   Device path to append.
**/
STATIC
VOID
AddConsoleVariable (
  IN CONSOLE_TYPE              ConsoleType,
  IN EFI_DEVICE_PATH_PROTOCOL  *DevicePath
  )
{
  EfiBootManagerUpdateConsoleVariable (ConsoleType, DevicePath, NULL);
}

/**
  Register a boot option for \EFI\Microsoft\Boot\bootmgfw.efi on the first
  filesystem that actually contains it.
**/
STATIC
VOID
DandelionRegisterWindowsBootOption (
  VOID
  )
{
  EFI_STATUS                       Status;
  UINTN                            HandleCount;
  EFI_HANDLE                       *Handles;
  UINTN                            Index;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *FileSystem;
  EFI_FILE_PROTOCOL                *Root;
  EFI_FILE_PROTOCOL                *Bootmgfw;
  EFI_BOOT_MANAGER_LOAD_OPTION     Option;
  EFI_DEVICE_PATH_PROTOCOL         *DevicePath;
  CHAR16                           *FullPath;

  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiSimpleFileSystemProtocolGuid,
                  NULL,
                  &HandleCount,
                  &Handles
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_INFO, "%a: no filesystems yet\n", __func__));
    return;
  }

  for (Index = 0; Index < HandleCount; Index++) {
    Status = gBS->HandleProtocol (
                    Handles[Index],
                    &gEfiSimpleFileSystemProtocolGuid,
                    (VOID **)&FileSystem
                    );
    if (EFI_ERROR (Status)) {
      continue;
    }

    Status = FileSystem->OpenVolume (FileSystem, &Root);
    if (EFI_ERROR (Status)) {
      continue;
    }

    Status = Root->Open (
                    Root,
                    &Bootmgfw,
                    (CHAR16 *)mWindowsBootManagerPath,
                    EFI_FILE_MODE_READ,
                    0
                    );
    Root->Close (Root);
    if (EFI_ERROR (Status)) {
      continue;
    }

    Bootmgfw->Close (Bootmgfw);

    //
    // The filesystem carries \EFI\Microsoft\Boot\bootmgfw.efi: register it
    // as the first boot option so BDS launches it without key presses.
    //
    FullPath   = CatSPrint (NULL, L"%s", mWindowsBootManagerPath);
    DevicePath = FileDevicePath (Handles[Index], FullPath);
    FreePool (FullPath);

    Status = EfiBootManagerInitializeLoadOption (
               &Option,
               0,
               LoadOptionTypeBoot,
               LOAD_OPTION_ACTIVE,
               (CHAR16 *)mWindowsBootDescription,
               DevicePath,
               NULL,
               0
               );
    FreePool (DevicePath);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "%a: InitializeLoadOption failed: %r\n", __func__, Status));
      continue;
    }

    EfiBootManagerAddLoadOptionVariable (&Option, 0);
    EfiBootManagerFreeLoadOption (&Option);

    DEBUG ((DEBUG_INFO, "%a: Windows PE boot option registered\n", __func__));
    break;
  }

  FreePool (Handles);
}

/**
  Do the platform specific action before the console is connected.
**/
VOID
EFIAPI
PlatformBootManagerBeforeConsole (
  VOID
  )
{
  //
  // Signal EndOfDxe: locks the firmware, dispatches deferred images.
  //
  EfiEventGroupSignal (&gEfiEndOfDxeEventGroupGuid);
  EfiBootManagerDispatchDeferredImages ();

  //
  // Connect the GOP display (produced by SimpleFbDxe) and add it to ConOut.
  //
  ConnectAllMatchingProtocol (&gEfiGraphicsOutputProtocolGuid);

  //
  // Serial console on uart0: ConIn + ConOut + ErrOut.
  //
  CopyGuid (&mSerialConsole.TermType.Guid, &gEfiTtyTermGuid);

  AddConsoleVariable (ConIn,  (EFI_DEVICE_PATH_PROTOCOL *)&mSerialConsole);
  AddConsoleVariable (ConOut, (EFI_DEVICE_PATH_PROTOCOL *)&mSerialConsole);
  AddConsoleVariable (ErrOut, (EFI_DEVICE_PATH_PROTOCOL *)&mSerialConsole);
}

/**
  After console: connect everything, refresh boot options (auto-boot Windows
  PE from the ramdisk filesystem).
**/
VOID
EFIAPI
PlatformBootManagerAfterConsole (
  VOID
  )
{
  //
  // Show the firmware splash on the framebuffer (no-op without GOP).
  //
  BootLogoEnableLogo ();

  //
  // Connect all devices so PartitionDxe/Fat expose filesystems (including
  // the Windows PE ramdisk registered by WinPeRamDiskDxe).
  //
  EfiBootManagerConnectAll ();

  //
  // Refresh Boot#### variables, then prepend the Windows PE boot option.
  //
  EfiBootManagerRefreshAllBootOption ();
  DandelionRegisterWindowsBootOption ();
}

/**
  Called every second while BDS waits for the boot timeout.
**/
VOID
EFIAPI
PlatformBootManagerWaitCallback (
  IN UINT16  TimeoutRemain
  )
{
  //
  // Unattended boot: PcdPlatformBootTimeOut is 0, callback never fires.
  //
}

/**
  Called when no boot option launched.  Fall back to the boot manager menu.
**/
VOID
EFIAPI
PlatformBootManagerUnableToBoot (
  VOID
  )
{
  EFI_STATUS                    Status;
  EFI_BOOT_MANAGER_LOAD_OPTION  BootManagerMenu;

  //
  // A filesystem may have appeared late: reconnect and retry once.
  //
  EfiBootManagerConnectAll ();
  EfiBootManagerRefreshAllBootOption ();
  DandelionRegisterWindowsBootOption ();

  Status = EfiBootManagerGetBootManagerMenu (&BootManagerMenu);
  if (!EFI_ERROR (Status)) {
    EfiBootManagerBoot (&BootManagerMenu);
    EfiBootManagerFreeLoadOption (&BootManagerMenu);
  }

  DEBUG ((DEBUG_ERROR, "%a: no boot option, parking\n", __func__));
  CpuDeadLoop ();
}
