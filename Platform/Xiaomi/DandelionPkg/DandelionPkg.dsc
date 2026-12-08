#
#  DandelionPkg — Xiaomi Redmi 9A (dandelion, MT6762G/Helio G25, 8x Cortex-A53)
#
#  UEFI for AArch64 built on clean upstream tianocore/edk2.
#  Boots via BootShim packed as an Android boot image (boot-uefi.img),
#  executed from the stock recovery slot (Volume Up + Power).
#
#  All hardware facts come from HARDWARE_MAP.md (Phase 1, stock binaries only).
#
#  Copyright (c) 2026, Dandelion UEFI Project.
#  SPDX-License-Identifier: BSD-2-Clause-Patent
#

################################################################################
#
# Defines Section - basic platform information
#
################################################################################

[Defines]
  PLATFORM_NAME                  = DandelionPkg
  PLATFORM_GUID                  = 8C5A2F10-3B7D-4E62-A5F4-1D9C6E8B7A02
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/DandelionPkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = DEBUG|RELEASE
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = Platform/Xiaomi/DandelionPkg/DandelionPkg.fdf

  #
  # Optional build switches (may be overridden with -D FLAG=VALUE)
  #
  DEFINE SECURE_BOOT_ENABLE      = FALSE
  DEFINE BUILD_SHELL             = TRUE

  #
  # Boot protocol: the FD is loaded at kernel_addr = 0x40080000 by the stock
  # boot loader (boot.img header), like an arm64 Linux kernel image.
  # The trampoline (arm64 Linux image header + jump) is DATA in the FDF.
  #
  DEFINE FD_SIZE_IN_MB           = 8

################################################################################
#
# Library Classes - common
#
################################################################################

[LibraryClasses]
  #
  # Base
  #
  BaseLib|MdePkg/Library/BaseLib/BaseLib.inf
  BaseMemoryLib|MdePkg/Library/BaseMemoryLib/BaseMemoryLib.inf
  BaseSortLib|MdeModulePkg/Library/BaseSortLib/BaseSortLib.inf
  PrintLib|MdePkg/Library/BasePrintLib/BasePrintLib.inf
  DebugLib|MdePkg/Library/BaseDebugLibSerialPort/BaseDebugLibSerialPort.inf
  DebugPrintErrorLevelLib|MdePkg/Library/BaseDebugPrintErrorLevelLib/BaseDebugPrintErrorLevelLib.inf
  PcdLib|MdePkg/Library/BasePcdLibNull/BasePcdLibNull.inf
  IoLib|MdePkg/Library/BaseIoLibIntrinsic/BaseIoLibIntrinsic.inf
  CpuLib|MdePkg/Library/BaseCpuLib/BaseCpuLib.inf
  CacheMaintenanceLib|MdePkg/Library/BaseCacheMaintenanceLib/BaseCacheMaintenanceLib.inf
  PeCoffLib|MdePkg/Library/BasePeCoffLib/BasePeCoffLib.inf
  PeCoffGetEntryPointLib|MdePkg/Library/BasePeCoffGetEntryPointLib/BasePeCoffGetEntryPointLib.inf
  PerformanceLib|MdePkg/Library/BasePerformanceLibNull/BasePerformanceLibNull.inf
  ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
  SynchronizationLib|MdePkg/Library/BaseSynchronizationLib/BaseSynchronizationLib.inf
  SafeIntLib|MdePkg/Library/BaseSafeIntLib/BaseSafeIntLib.inf
  #
  # ARM architecture
  #
  ArmLib|MdePkg/Library/ArmLib/ArmBaseLib.inf
  ArmMmuLib|UefiCpuPkg/Library/ArmMmuLib/ArmMmuBaseLib.inf
  ArmPlatformLib|Platform/Xiaomi/DandelionPkg/Library/ArmPlatformLib/ArmPlatformLib.inf
  ArmGenericTimerCounterLib|ArmPkg/Library/ArmGenericTimerPhyCounterLib/ArmGenericTimerPhyCounterLib.inf
  TimerLib|ArmPkg/Library/ArmArchTimerLib/ArmArchTimerLib.inf
  ArmMonitorLib|ArmPkg/Library/ArmMonitorLib/ArmMonitorLib.inf
  ResetSystemLib|ArmPkg/Library/ArmPsciResetSystemLib/ArmPsciResetSystemLib.inf
  #
  # Dandelion platform
  #
  SerialPortLib|Platform/Xiaomi/DandelionPkg/Library/MtSerialPortLib/MtSerialPortLib.inf
  #
  # Entry points / UEFI
  #
  UefiDriverEntryPoint|MdePkg/Library/UefiDriverEntryPoint/UefiDriverEntryPoint.inf
  UefiApplicationEntryPoint|MdePkg/Library/UefiApplicationEntryPoint/UefiApplicationEntryPoint.inf
  UefiLib|MdePkg/Library/UefiLib/UefiLib.inf
  UefiBootServicesTableLib|MdePkg/Library/UefiBootServicesTableLib/UefiBootServicesTableLib.inf
  UefiRuntimeServicesTableLib|MdePkg/Library/UefiRuntimeServicesTableLib/UefiRuntimeServicesTableLib.inf
  UefiRuntimeLib|MdePkg/Library/UefiRuntimeLib/UefiRuntimeLib.inf
  DevicePathLib|MdePkg/Library/UefiDevicePathLib/UefiDevicePathLib.inf
  DxeServicesTableLib|MdePkg/Library/DxeServicesTableLib/DxeServicesTableLib.inf
  DxeServicesLib|MdePkg/Library/DxeServicesLib/DxeServicesLib.inf
  FileHandleLib|MdePkg/Library/UefiFileHandleLib/UefiFileHandleLib.inf
  HiiLib|MdeModulePkg/Library/UefiHiiLib/UefiHiiLib.inf
  UefiHiiServicesLib|MdeModulePkg/Library/UefiHiiServicesLib/UefiHiiServicesLib.inf
  UefiSortLib|MdeModulePkg/Library/UefiSortLib/UefiSortLib.inf
  UefiBootManagerLib|MdeModulePkg/Library/UefiBootManagerLib/UefiBootManagerLib.inf
  BootLogoLib|MdeModulePkg/Library/BootLogoLib/BootLogoLib.inf
  CapsuleLib|MdeModulePkg/Library/DxeCapsuleLibNull/DxeCapsuleLibNull.inf
  CustomizedDisplayLib|MdeModulePkg/Library/CustomizedDisplayLib/CustomizedDisplayLib.inf
  PlatformBootManagerLib|Platform/Xiaomi/DandelionPkg/Library/PlatformBootManagerLib/PlatformBootManagerLib.inf
  #
  # Variable
  #
  TpmMeasurementLib|MdeModulePkg/Library/TpmMeasurementLibNull/TpmMeasurementLibNull.inf
  AuthVariableLib|MdeModulePkg/Library/AuthVariableLibNull/AuthVariableLibNull.inf
  VarCheckLib|MdeModulePkg/Library/VarCheckLib/VarCheckLib.inf
  VariableFlashInfoLib|MdeModulePkg/Library/BaseVariableFlashInfoLib/BaseVariableFlashInfoLib.inf
  VariablePolicyLib|MdeModulePkg/Library/VariablePolicyLib/VariablePolicyLibRuntimeDxe.inf
  VariablePolicyHelperLib|MdeModulePkg/Library/VariablePolicyHelperLib/VariablePolicyHelperLib.inf
  #
  # Misc
  #
  FrameBufferBltLib|MdeModulePkg/Library/FrameBufferBltLib/FrameBufferBltLib.inf
  TimeBaseLib|EmbeddedPkg/Library/TimeBaseLib/TimeBaseLib.inf
  RealTimeClockLib|EmbeddedPkg/Library/TemplateRealTimeClockLib/TemplateRealTimeClockLib.inf

[LibraryClasses.common.SEC]
  PcdLib|MdePkg/Library/BasePcdLibNull/BasePcdLibNull.inf
  MemoryAllocationLib|EmbeddedPkg/Library/PrePiMemoryAllocationLib/PrePiMemoryAllocationLib.inf
  HobLib|EmbeddedPkg/Library/PrePiHobLib/PrePiHobLib.inf
  PrePiHobListPointerLib|ArmPlatformPkg/Library/PrePiHobListPointerLib/PrePiHobListPointerLib.inf
  PrePiLib|EmbeddedPkg/Library/PrePiLib/PrePiLib.inf
  ExtractGuidedSectionLib|EmbeddedPkg/Library/PrePiExtractGuidedSectionLib/PrePiExtractGuidedSectionLib.inf
  MemoryInitPeiLib|Platform/Xiaomi/DandelionPkg/Library/DandelionMemoryInitPeiLib/DandelionMemoryInitPeiLib.inf
  PlatformPeiLib|Platform/Xiaomi/DandelionPkg/Library/DandelionPlatformPeiLib/DandelionPlatformPeiLib.inf

[LibraryClasses.common.PEI_CORE]
  PeiCoreEntryPoint|MdePkg/Library/PeiCoreEntryPoint/PeiCoreEntryPoint.inf
  PeiServicesLib|MdePkg/Library/PeiServicesLib/PeiServicesLib.inf
  PeiServicesTablePointerLib|ArmPkg/Library/PeiServicesTablePointerLib/PeiServicesTablePointerLib.inf
  MemoryAllocationLib|MdePkg/Library/PeiMemoryAllocationLib/PeiMemoryAllocationLib.inf
  HobLib|MdePkg/Library/PeiHobLib/PeiHobLib.inf
  ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
  ResourcePublicationLib|MdePkg/Library/PeiResourcePublicationLib/PeiResourcePublicationLib.inf

[LibraryClasses.common.DXE_CORE]
  HobLib|MdePkg/Library/DxeCoreHobLib/DxeCoreHobLib.inf
  MemoryAllocationLib|MdeModulePkg/Library/DxeCoreMemoryAllocationLib/DxeCoreMemoryAllocationLib.inf
  ExtractGuidedSectionLib|MdePkg/Library/DxeExtractGuidedSectionLib/DxeExtractGuidedSectionLib.inf
  DxeCoreEntryPoint|MdePkg/Library/DxeCoreEntryPoint/DxeCoreEntryPoint.inf
  ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
  PerformanceLib|MdeModulePkg/Library/DxeCorePerformanceLib/DxeCorePerformanceLib.inf

[LibraryClasses.common.DXE_DRIVER]
  ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
  MemoryAllocationLib|MdePkg/Library/UefiMemoryAllocationLib/UefiMemoryAllocationLib.inf
  ExtractGuidedSectionLib|MdePkg/Library/DxeExtractGuidedSectionLib/DxeExtractGuidedSectionLib.inf
  SecurityManagementLib|MdeModulePkg/Library/DxeSecurityManagementLib/DxeSecurityManagementLib.inf

[LibraryClasses.common.UEFI_DRIVER]
  ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
  MemoryAllocationLib|MdePkg/Library/UefiMemoryAllocationLib/UefiMemoryAllocationLib.inf
  ExtractGuidedSectionLib|MdePkg/Library/DxeExtractGuidedSectionLib/DxeExtractGuidedSectionLib.inf

[LibraryClasses.common.UEFI_APPLICATION]
  ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
  MemoryAllocationLib|MdePkg/Library/UefiMemoryAllocationLib/UefiMemoryAllocationLib.inf
  ExtractGuidedSectionLib|MdePkg/Library/DxeExtractGuidedSectionLib/DxeExtractGuidedSectionLib.inf

################################################################################
#
# Pcd Section - list of all PCDs needed by this platform
#
################################################################################

[PcdsFixedAtBuild.common]
  #
  # Serial console (uart0 @ 0x11020000, 921600 8N1 — HARDWARE_MAP.md section 5)
  #
  gEfiMdePkgTokenSpaceGuid.PcdUartDefaultBaudRate|921600
  gEfiMdePkgTokenSpaceGuid.PcdUartDefaultDataBits|8
  gEfiMdePkgTokenSpaceGuid.PcdUartDefaultParity|1
  gEfiMdePkgTokenSpaceGuid.PcdUartDefaultStopBits|1
  gEfiMdePkgTokenSpaceGuid.PcdDefaultTerminalType|4   # VT100

  #
  # ARM generic timer (13 MHz; PPIs sec=13 ns=14 virt=11 hyp=10 — HW map s.3)
  # Values are direct GIC interrupt IDs as used by the PCDs (PPI numbers).
  #
  gArmTokenSpaceGuid.PcdArmArchTimerSecIntrNum|29
  gArmTokenSpaceGuid.PcdArmArchTimerIntrNum|30
  gArmTokenSpaceGuid.PcdArmArchTimerVirtIntrNum|27
  gArmTokenSpaceGuid.PcdArmArchTimerHypIntrNum|26

  #
  # GICv3 (HARDWARE_MAP.md section 2)
  #
  gArmTokenSpaceGuid.PcdGicDistributorBase|0x0C000000
  gArmTokenSpaceGuid.PcdGicRedistributorsBase|0x0C100000

  #
  # DRAM (HARDWARE_MAP.md section 1): 0x40000000 + 0x20000000 (512 MB as
  # exposed to Linux; larger SKUs must be verified on device).
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x40000000
  gArmTokenSpaceGuid.PcdSystemMemorySize|0x20000000

  #
  # FD location: loaded by the stock bootloader at kernel_addr (HW map s.11).
  # Overridden at runtime by PrePi if the image is relocated.
  #
  gArmTokenSpaceGuid.PcdFdBaseAddress|0x40080000
  gArmTokenSpaceGuid.PcdFdSize|0x00800000

  #
  # FV location: FVMAIN_COMPACT starts after the 0x8000-byte arm64 header /
  # BootShim trampoline at the base of the FD.
  #
  gArmTokenSpaceGuid.PcdFvBaseAddress|0x40088000
  gArmTokenSpaceGuid.PcdFvSize|0x00780000

  #
  # PEI / DXE stack and heap (128 MiB UEFI region inside 512 MB DRAM)
  #
  gArmPlatformTokenSpaceGuid.PcdSystemMemoryUefiRegionSize|0x08000000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x00100000

  #
  # PrePi CPU IO size (ARM GIC and MMIO access granularity)
  #
  gEmbeddedTokenSpaceGuid.PcdPrePiCpuIoSize|16

  #
  # PSCI 1.0 via SMC (HW map s.4) — ArmPkg default conduit is SMC.
  #
  gArmTokenSpaceGuid.PcdMonitorConduitHvc|FALSE

  #
  # CPU core identification (8x Cortex-A53, MPIDR 0x0..3 / 0x100..103)
  #
  gArmTokenSpaceGuid.PcdArmPrimaryCoreMask|0xF03
  gArmTokenSpaceGuid.PcdArmPrimaryCore|0

  #
  # Dandelion platform PCDs
  #
  gDandelionPlatformTokenSpaceGuid.PcdMmcsdBase|0x11230000
  gDandelionPlatformTokenSpaceGuid.PcdWatchdogBase|0x10007000
  gDandelionPlatformTokenSpaceGuid.PcdSerialBase|0x11020000
  gDandelionPlatformTokenSpaceGuid.PcdSerialBaud|921600

[PcdsFixedAtBuild]
  gEfiMdeModulePkgTokenSpaceGuid.PcdFirmwareVendor|L"Dandelion UEFI (edk2)"
  gEfiMdeModulePkgTokenSpaceGuid.PcdFirmwareRevision|0x00010000

[PcdsFeatureFlag.common]
  gEmbeddedTokenSpaceGuid.PcdPrePiProduceMemoryTypeInformationHob|TRUE

[PcdsFixedAtBuild, PcdsPatchableInModule, PcdsDynamic, PcdsDynamicEx]
  #
  # Emulated non-volatile variable mode: no NOR flash is available for the
  # runtime variable store (Android owns the eMMC), so variables live in RAM
  # and are re-initialized every boot. Boot entries are (re)created by
  # PlatformBootManagerLib each boot.
  #
  gEfiMdeModulePkgTokenSpaceGuid.PcdEmuVariableNvModeEnable|TRUE

################################################################################
#
# Components Section - list of all DXE/PEI/SEC modules
#
################################################################################

[Components]
  #
  # SEC / PrePi: runs from the FD loaded at kernel_addr, builds HOBs,
  # configures the MMU, decompresses FvMain and hands over to DXE Core.
  #
  Platform/Xiaomi/DandelionPkg/PrePi/PrePi.inf

  #
  # DXE Core
  #
  MdeModulePkg/Core/Dxe/DxeMain.inf

  #
  # Architectural protocols / core DXE
  #
  MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  MdeModulePkg/Universal/PCD/Dxe/Pcd.inf
  MdeModulePkg/Universal/Metronome/Metronome.inf
  MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  MdeModulePkg/Universal/MonotonicCounterRuntimeDxe/MonotonicCounterRuntimeDxe.inf
  MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf
  MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf
  MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf {
    <LibraryClasses>
      NULL|MdeModulePkg/Library/VarCheckUefiLib/VarCheckUefiLib.inf
      NULL|EmbeddedPkg/Library/NvVarStoreFormattedLib/NvVarStoreFormattedLib.inf
  }

  #
  # CPU / GIC / timers
  #
  ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  #
  # Serial console
  #
  MdeModulePkg/Universal/SerialDxe/SerialDxe.inf
  MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf
  MdeModulePkg/Universal/Console/TerminalDxe/TerminalDxe.inf
  MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf
  MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf
  MdeModulePkg/Universal/SetupBrowserDxe/SetupBrowserDxe.inf
  MdeModulePkg/Universal/DisplayEngineDxe/DisplayEngineDxe.inf
  MdeModulePkg/Universal/PrintDxe/PrintDxe.inf

  #
  # Display (SimpleFbDxe for 720x1600 BGRA8888)
  #
  Platform/Xiaomi/DandelionPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf

  #
  # Storage (eMMC MSDC0) + FAT + partitions
  #
  Platform/Xiaomi/DandelionPkg/Drivers/MediatekMsdcDxe/MediatekMsdcDxe.inf
  EmbeddedPkg/Universal/MmcDxe/MmcDxe.inf
  MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf
  MdeModulePkg/Universal/Disk/RamDiskDxe/RamDiskDxe.inf
  FatPkg/EnhancedFatDxe/Fat.inf

  #
  # Windows PE ramdisk loader
  #
  Platform/Xiaomi/DandelionPkg/Drivers/WinPeRamDiskDxe/WinPeRamDiskDxe.inf

  #
  # ACPI tables
  #
  Platform/Xiaomi/DandelionPkg/AcpiTables/AcpiTables.inf

  #
  # Bds (Boot Device Selection)
  #
  MdeModulePkg/Universal/BdsDxe/BdsDxe.inf
  MdeModulePkg/Application/UiApp/UiApp.inf
  MdeModulePkg/Application/BootManagerMenuApp/BootManagerMenuApp.inf

  #
  # UEFI Shell (interactive debugging)
  #
!if $(BUILD_SHELL) == TRUE
  ShellPkg/Application/shell/Shell.inf
!endif

################################################################################
#
# Build options
#
################################################################################

[BuildOptions]
  #
  # AARCH64 GCC5: enable strict alignment checks off, standard C11.
  #
  GCC:*_*_AARCH64_CC_FLAGS = -Wno-unused-but-set-variable -Wno-unused-function
