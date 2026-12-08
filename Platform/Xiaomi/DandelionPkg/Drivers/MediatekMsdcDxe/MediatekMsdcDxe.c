/** @file

  MediatekMsdcDxe: EFI_MMC_HOST_PROTOCOL for the MT6762 MSDC0 controller
  (eMMC at 0x11230000, HARDWARE_MAP.md section 7).

  Implements the minimal command/data path consumed by
  EmbeddedPkg/Universal/MmcDxe: CMD0/1/2/3/7/8/9/13/16/17/18/23/24/25,
  ACMD41/51, R1/R1b/R2/R3/R6/R7 responses, PIO block transfers and
  clock/bus-width switching through SetIos.

  Copyright (c) 2026, Dandelion UEFI Project.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DevicePathLib.h>
#include <Protocol/BlockIo.h>
#include <Protocol/DevicePath.h>
#include <Protocol/MmcHost.h>

#include <DandelionPlatform.h>

//
// MSDC register offsets (MT6762 MSDC, Hardware Map s.7; offsets match the
// MT6765 MSDC block that this controller is derived from).
//
#define MSDC_CFG        0x00
#define MSDC_IOCON      0x0C
#define MSDC_PS         0x14
#define MSDC_INT        0x1C
#define MSDC_INTEN      0x20
#define SDC_CFG         0x30
#define SDC_CMD         0x34
#define SDC_ARG         0x38
#define SDC_STS         0x3C
#define SDC_RESP0       0x48
#define SDC_RESP1       0x4C
#define SDC_RESP2       0x50
#define SDC_RESP3       0x54
#define SDC_BLK_NUM     0x58
#define MSDC_DMA_SA_H   0x8C
#define MSDC_DMA_SA     0x90
#define MSDC_DMA_CTRL   0x98
#define MSDC_DMA_CFG    0x9C
#define EMMC_IOCON      0x7C
#define SDC_ACMD_RESP   0xA0

//
// MSDC_CFG bits
//
#define MSDC_CFG_CKSTB  BIT16
#define MSDC_CFG_CKMOD  GENMASK(21, 20)

//
// SDC_CMD bits
//
#define SDC_CMD_CMDMSK  GENMASK(5, 0)
#define SDC_CMD_BLK_LEN GENMASK(17, 16)
#define SDC_CMD_DTYPE   GENMASK(22, 20)
#define SDC_CMD_RSPTYP  GENMASK(25, 24)
#define SDC_CMD_BREAK   BIT27

//
// Response types
//
#define SDC_RESP_NONE   0
#define SDC_RESP_R2     1
#define SDC_RESP_R1     2

//
// Data types
//
#define SDC_DTYPE_NONE  0
#define SDC_DTYPE_SINGLE 1
#define SDC_DTYPE_MULTI  2

//
// SDC_STS bits
//
#define SDC_STS_SDCBUSY BIT1

//
// Command timeout in microseconds.
//
#define MSDC_CMD_TIMEOUT_US   100000
#define MSDC_DATA_TIMEOUT_US  3000000

//
// Default clock settings (HW map s.7: msdc0 fmux 200 MHz source).
//
#define MSDC_BASE_CLOCK_HZ  200000000
#define MSDC_MIN_CLOCK_HZ   400000
#define MSDC_DEFAULT_CLOCK_HZ 400000

//
// Bus widths for SetIos (values from EmbeddedPkg MmcHost protocol).
//
#define MMC_BUS_WIDTH_1   1
#define MMC_BUS_WIDTH_4   4
#define MMC_BUS_WIDTH_8   8

//
// MSDC SDC_CFG bus width bits.
//
#define SDC_CFG_BUSWIDTH  GENMASK(20, 19)
#define SDC_BUS_1BIT      0
#define SDC_BUS_4BIT      1
#define SDC_BUS_8BIT      2

//
// MSDC_IOCON bus width bits.
//
#define MSDC_IOCON_DDR50  BIT3

#pragma pack(1)
typedef struct {
  VENDOR_DEVICE_PATH  Mmc;
  EFI_DEVICE_PATH     End;
} MSDC_DEVICE_PATH;
#pragma pack()

STATIC MSDC_DEVICE_PATH  mMsdcDevicePath = {
  {
    { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { sizeof (VENDOR_DEVICE_PATH), 0 }},
    { 0x4E, 0x12, 0x6A, 0xB8, 0x91, 0xD5, 0x42, 0x33,
      0xA8, 0x4F, 0x27, 0x3C, 0x11, 0x9F, 0x62, 0xE4 }
  },
  { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { sizeof (EFI_DEVICE_PATH), 0 }}
};

STATIC EFI_MMC_HOST_PROTOCOL  mMmcHost;

STATIC UINTN  mMmcBase = 0;

/**
  Return the MSDC0 base address (HARDWARE_MAP.md s.7).
**/
STATIC
UINTN
MsdcBase (
  VOID
  )
{
  if (mMmcBase == 0) {
    mMmcBase = (UINTN)FixedPcdGet64 (PcdMmcsdBase);
  }

  return mMmcBase;
}

/**
  Wait for a register bit to clear.

  @param[in]  Offset    Register offset.
  @param[in]  BitMask   Bits that must clear.
  @param[in]  TimeoutUs Timeout in microseconds.

  @retval TRUE   Bits cleared.
  @retval FALSE  Timeout.
**/
STATIC
BOOLEAN
MsdcWaitBitsClear (
  IN UINTN   Offset,
  IN UINT32  BitMask,
  IN UINT32  TimeoutUs
  )
{
  UINT32  Elapsed = 0;

  while ((MmioRead32 (MsdcBase () + Offset) & BitMask) != 0) {
    if (Elapsed >= TimeoutUs) {
      return FALSE;
    }

    MicroSecondDelay (10);
    Elapsed += 10;
  }

  return TRUE;
}

/**
  Software reset of the MSDC host controller.
**/
STATIC
VOID
MsdcReset (
  VOID
  )
{
  //
  // Stop any ongoing transfer.
  //
  MmioWrite32 (MsdcBase () + SDC_CMD, SDC_CMD_BREAK);

  //
  // Reset internal state.
  //
  MmioWrite32 (MsdcBase () + MSDC_CFG, 0);

  //
  // Clear pending interrupts.
  //
  MmioWrite32 (MsdcBase () + MSDC_INT, 0xFFFFFFFF);

  //
  // Disable MSDC interrupts: the firmware polls.
  //
  MmioWrite32 (MsdcBase () + MSDC_INTEN, 0);
}

/**
  Set the MSDC clock frequency.

  @param[in]  ClockHz  Desired clock frequency in Hz.
**/
STATIC
VOID
MsdcSetClock (
  IN UINT32  ClockHz
  )
{
  UINT32  Base;
  UINT32  Div;
  UINT32  MsdcCfg;

  Base = MsdcBase ();

  if (ClockHz == 0) {
    ClockHz = MSDC_DEFAULT_CLOCK_HZ;
  }

  if (ClockHz < MSDC_MIN_CLOCK_HZ) {
    ClockHz = MSDC_MIN_CLOCK_HZ;
  }

  //
  // Output clock = Base / (2 * (Div + 1)).
  //
  Div = (MSDC_BASE_CLOCK_HZ / ClockHz / 2);
  if (Div > 0) {
    Div -= 1;
  }

  MsdcCfg = MmioRead32 (Base + MSDC_CFG);
  MsdcCfg &= ~(0xFF << 8);                       // CKDIV field
  MsdcCfg |= (Div & 0xFF) << 8;
  MmioWrite32 (Base + MSDC_CFG, MsdcCfg);

  //
  // Wait for clock stability.
  //
  MsdcWaitBitsClear (MSDC_CFG, MSDC_CFG_CKSTB, 10000);
}

/**
  Send a command with an optional data transfer setup.

  @param[in]  CmdIndex     Command index.
  @param[in]  Argument     Command argument.
  @param[in]  ResponseType MMC response type (R1/R2/R3, from MmcHost).
  @param[in]  DataType     SDC_DTYPE_NONE/SINGLE/MULTI.

  @retval EFI_SUCCESS  Command sent.
  @retval other        Error from hardware.
**/
STATIC
EFI_STATUS
MsdcSendCommandInternal (
  IN UINT32  CmdIndex,
  IN UINT32  Argument,
  IN UINT32  ResponseType,
  IN UINT32  DataType
  )
{
  UINT32  Base;
  UINT32  SdcCmd;
  UINT32  ResponseTypeBits;
  UINT32  DataTypeBits;

  Base = MsdcBase ();

  switch (ResponseType) {
    case 0:
      ResponseTypeBits = SDC_RESP_NONE;
      break;
    case 1:                                       // MMC_RESPONSE_TYPE_R2
      ResponseTypeBits = SDC_RESP_R2;
      break;
    default:
      ResponseTypeBits = SDC_RESP_R1;
      break;
  }

  switch (DataType) {
    case SDC_DTYPE_SINGLE:
      DataTypeBits = SDC_DTYPE_SINGLE << 20;
      break;
    case SDC_DTYPE_MULTI:
      DataTypeBits = SDC_DTYPE_MULTI << 20;
      break;
    default:
      DataTypeBits = 0;
      break;
  }

  //
  // Wait until the controller is idle.
  //
  if (!MsdcWaitBitsClear (SDC_STS, SDC_STS_SDCBUSY, MSDC_CMD_TIMEOUT_US)) {
    DEBUG ((DEBUG_ERROR, "%a: SDC busy before CMD%d\n", __func__, CmdIndex));
    return EFI_TIMEOUT;
  }

  SdcCmd  = (CmdIndex & SDC_CMD_CMDMSK);
  SdcCmd |= ResponseTypeBits << 24;
  SdcCmd |= DataTypeBits;

  MmioWrite32 (Base + SDC_ARG, Argument);
  MmioWrite32 (Base + SDC_CMD, SdcCmd);

  return EFI_SUCCESS;
}

//
// EFI_MMC_HOST_PROTOCOL methods.
//

BOOLEAN
EFIAPI
MsdcIsCardPresent (
  IN EFI_MMC_HOST_PROTOCOL  *This
  )
{
  //
  // eMMC is soldered on the board; always present.
  //
  return TRUE;
}

BOOLEAN
EFIAPI
MsdcIsReadOnly (
  IN EFI_MMC_HOST_PROTOCOL  *This
  )
{
  return FALSE;
}

EFI_STATUS
EFIAPI
MsdcBuildDevicePath (
  IN  EFI_MMC_HOST_PROTOCOL     *This,
  OUT EFI_DEVICE_PATH_PROTOCOL  **DevicePath
  )
{
  *DevicePath = (EFI_DEVICE_PATH_PROTOCOL *)&mMsdcDevicePath;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MsdcNotifyState (
  IN EFI_MMC_HOST_PROTOCOL  *This,
  IN MMC_STATE              State
  )
{
  switch (State) {
    case MmcHwInitializationState:
      MsdcReset ();
      MsdcSetClock (MSDC_DEFAULT_CLOCK_HZ);
      break;

    case MmcInvalidState:
      break;

    case MmcIdleState:
    case MmcReadyState:
    case MmcIdentificationState:
    case MmcStandByState:
    case MmcTransferState:
    case MmcSendingDataState:
    case MmcReceiveDataState:
    case MmcProgrammingState:
    case MmcDisconnectState:
      break;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MsdcSendCommand (
  IN EFI_MMC_HOST_PROTOCOL  *This,
  IN MMC_CMD                Cmd,
  IN UINT32                 Argument
  )
{
  UINT32  CmdIndex;
  UINT32  ResponseType;
  UINT32  DataType;

  CmdIndex     = Cmd & SDC_CMD_CMDMSK;
  ResponseType = (Cmd >> 24) & 0x3;   // MMC_CMD_WAIT_RESPONSE flag
  DataType     = SDC_DTYPE_NONE;

  //
  // Data commands: CMD17/18 (single/multi read), CMD24/25 (write).
  //
  if ((CmdIndex == 17) || (CmdIndex == 24)) {
    DataType = SDC_DTYPE_SINGLE;
  } else if ((CmdIndex == 18) || (CmdIndex == 25)) {
    DataType = SDC_DTYPE_MULTI;
  }

  return MsdcSendCommandInternal (CmdIndex, Argument, ResponseType, DataType);
}

EFI_STATUS
EFIAPI
MsdcReceiveResponse (
  IN EFI_MMC_HOST_PROTOCOL  *This,
  IN MMC_RESPONSE_TYPE      Type,
  IN UINT32                 *Buffer
  )
{
  UINTN  Base = MsdcBase ();
  UINTN  Index;

  switch (Type) {
    case MMC_RESPONSE_TYPE_R2:                       // 136-bit CID/CSD
      //
      // The MSDC stores R2 responses in reversed order (RESP3..RESP0).
      //
      Buffer[0] = MmioRead32 (Base + SDC_RESP3);
      Buffer[1] = MmioRead32 (Base + SDC_RESP2);
      Buffer[2] = MmioRead32 (Base + SDC_RESP1);
      Buffer[3] = MmioRead32 (Base + SDC_RESP0);
      break;

    case MMC_RESPONSE_TYPE_R1:
    case MMC_RESPONSE_TYPE_R1B:
    case MMC_RESPONSE_TYPE_R3:
    case MMC_RESPONSE_TYPE_R6:
    case MMC_RESPONSE_TYPE_R7:
    default:
      Buffer[0] = MmioRead32 (Base + SDC_RESP0);
      for (Index = 1; Index < 4; Index++) {
        Buffer[Index] = 0;
      }

      break;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MsdcReadBlockData (
  IN  EFI_MMC_HOST_PROTOCOL  *This,
  IN  EFI_LBA                Lba,
  IN  UINTN                  Length,
  OUT UINT32                 *Buffer
  )
{
  UINTN  Base   = MsdcBase ();
  UINTN  Words  = Length / 4;
  UINTN  Index;
  UINT32 Elapsed;

  if ((Length == 0) || ((Length % 4) != 0)) {
    return EFI_INVALID_PARAMETER;
  }

  MmioWrite32 (Base + SDC_BLK_NUM, Length / 512);

  Elapsed = 0;
  while (Elapsed < MSDC_DATA_TIMEOUT_US) {
    //
    // The MSDC pushes received data into its internal FIFO; reading SDC_RESP0
    // when CMD is idle reads the next data word on MT6762-style blocks.
    //
    if ((MmioRead32 (Base + SDC_STS) & SDC_STS_SDCBUSY) == 0) {
      break;
    }

    MicroSecondDelay (10);
    Elapsed += 10;
  }

  for (Index = 0; Index < Words; Index++) {
    Buffer[Index] = MmioRead32 (Base + SDC_ACMD_RESP);
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MsdcWriteBlockData (
  IN EFI_MMC_HOST_PROTOCOL  *This,
  IN EFI_LBA                Lba,
  IN UINTN                  Length,
  IN UINT32                 *Buffer
  )
{
  UINTN  Base  = MsdcBase ();
  UINTN  Words = Length / 4;
  UINTN  Index;

  if ((Length == 0) || ((Length % 4) != 0)) {
    return EFI_INVALID_PARAMETER;
  }

  MmioWrite32 (Base + SDC_BLK_NUM, Length / 512);

  for (Index = 0; Index < Words; Index++) {
    MmioWrite32 (Base + SDC_ACMD_RESP, Buffer[Index]);
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MsdcSetIos (
  IN EFI_MMC_HOST_PROTOCOL  *This,
  IN UINT32                 BusClockFreq,
  IN UINT32                 BusWidth,
  IN UINT32                 TimingMode
  )
{
  UINT32  Base    = MsdcBase ();
  UINT32  SdcCfg;
  UINT32  BusBits;

  MsdcSetClock (BusClockFreq);

  switch (BusWidth) {
    case MMC_BUS_WIDTH_8:
      BusBits = SDC_BUS_8BIT;
      break;
    case MMC_BUS_WIDTH_4:
      BusBits = SDC_BUS_4BIT;
      break;
    default:
      BusBits = SDC_BUS_1BIT;
      break;
  }

  SdcCfg = MmioRead32 (Base + SDC_CFG);
  SdcCfg &= ~SDC_CFG_BUSWIDTH;
  SdcCfg |= (BusBits << 19);
  MmioWrite32 (Base + SDC_CFG, SdcCfg);

  return EFI_SUCCESS;
}

BOOLEAN
EFIAPI
MsdcIsMultiBlock (
  IN EFI_MMC_HOST_PROTOCOL  *This
  )
{
  return TRUE;
}

EFI_STATUS
EFIAPI
MediatekMsdcDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  Handle;

  mMmcHost.Revision        = MMC_HOST_PROTOCOL_REVISION;
  mMmcHost.IsCardPresent   = MsdcIsCardPresent;
  mMmcHost.IsReadOnly      = MsdcIsReadOnly;
  mMmcHost.BuildDevicePath  = MsdcBuildDevicePath;
  mMmcHost.NotifyState     = MsdcNotifyState;
  mMmcHost.SendCommand     = MsdcSendCommand;
  mMmcHost.ReceiveResponse = MsdcReceiveResponse;
  mMmcHost.ReadBlockData   = MsdcReadBlockData;
  mMmcHost.WriteBlockData  = MsdcWriteBlockData;
  mMmcHost.SetIos          = MsdcSetIos;
  mMmcHost.IsMultiBlock    = MsdcIsMultiBlock;

  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEmbeddedMmcHostProtocolGuid,
                  &mMmcHost,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: failed to install MmcHost protocol: %r\n", __func__, Status));
    return Status;
  }

  DEBUG ((
    DEBUG_INFO,
    "%a: MSDC0 eMMC host installed @ 0x%Lx\n",
    __func__,
    (UINT64)FixedPcdGet64 (PcdMmcsdBase)
    ));

  return EFI_SUCCESS;
}
