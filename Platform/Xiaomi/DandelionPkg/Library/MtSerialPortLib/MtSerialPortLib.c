/** @file
*
*  MediaTek MT6762 UART driver (HARDWARE_MAP.md section 5).
*
*  uart0 is a 16550-compatible block at 0x11020000, IRQ 91, with 32-bit wide
*  registers spaced 4 bytes apart.  It is the stock debug console
*  (console=ttyS0,921600n1).
*
*  Copyright (c) 2026, Dandelion UEFI Project.
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include <Base.h>
#include <Uefi/UefiBaseType.h>
#include <Library/BaseLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/SerialPortLib.h>

//
// 16550 register offsets (multiplied by the 4-byte stride)
//
#define MTK_UART_STRIDE  4

#define MTK_UART_RBR  0x00
#define MTK_UART_THR  0x00
#define MTK_UART_DLL  0x00
#define MTK_UART_IER  0x04
#define MTK_UART_DLH  0x04
#define MTK_UART_IIR  0x08
#define MTK_UART_FCR  0x08
#define MTK_UART_LCR  0x0C
#define MTK_UART_MCR  0x10
#define MTK_UART_LSR  0x14
#define MTK_UART_MSR  0x18
#define MTK_UART_SCR  0x1C

//
// Line status register bits
//
#define MTK_UART_LSR_DR    0x01
#define MTK_UART_LSR_OE    0x02
#define MTK_UART_LSR_THRE  0x20
#define MTK_UART_LSR_TEMT  0x40

//
// Line control register bits
//
#define MTK_UART_LCR_DLAB  0x80
#define MTK_UART_LCR_8N1   0x03

//
// FIFO control register bits
//
#define MTK_UART_FCR_ENABLE   0x01
#define MTK_UART_FCR_CLEAR_RX 0x02
#define MTK_UART_FCR_CLEAR_TX 0x04
#define MTK_UART_FCR_TRIGGER  0xC0

//
// Modem control register bits
//
#define MTK_UART_MCR_DTR  0x01
#define MTK_UART_MCR_RTS  0x02
#define MTK_UART_MCR_OUT2 0x08

STATIC
UINTN
MtUartBase (
  VOID
  )
{
  return (UINTN)FixedPcdGet64 (PcdSerialBase);
}

STATIC
VOID
MtUartWriteReg (
  IN UINTN  Offset,
  IN UINT32 Value
  )
{
  MmioWrite32 (MtUartBase () + Offset * MTK_UART_STRIDE, Value);
}

STATIC
UINT32
MtUartReadReg (
  IN UINTN  Offset
  )
{
  return MmioRead32 (MtUartBase () + Offset * MTK_UART_STRIDE);
}

/**
  Program the baud rate divisor.

  NOTE: the MT6762 UART baud clock is derived from clk26m (26 MHz, see
  HARDWARE_MAP.md).  921600 baud therefore needs divisor 2, which yields
  ~812500 baud on silicon.  If the console is unreadable on a board where the
  baud clock differs, override PcdSerialClock in the platform DSC.
**/
STATIC
VOID
MtUartSetBaud (
  IN UINT32  BaudRate
  )
{
  UINT32  Divisor;

  if (BaudRate == 0) {
    BaudRate = (UINT32)FixedPcdGet32 (PcdSerialBaud);
  }

  Divisor = (UINT32)FixedPcdGet32 (PcdSerialClock) / (16 * BaudRate);
  if (Divisor == 0) {
    Divisor = 1;
  }

  MtUartWriteReg (MTK_UART_LCR, MTK_UART_LCR_DLAB);
  MtUartWriteReg (MTK_UART_DLL, Divisor & 0xFF);
  MtUartWriteReg (MTK_UART_DLH, (Divisor >> 8) & 0xFF);
  MtUartWriteReg (MTK_UART_LCR, MTK_UART_LCR_8N1);
}

RETURN_STATUS
EFIAPI
SerialPortInitialize (
  VOID
  )
{
  //
  // Disable interrupts: the firmware polls.
  //
  MtUartWriteReg (MTK_UART_IER, 0x00);

  MtUartSetBaud ((UINT32)FixedPcdGet32 (PcdSerialBaud));

  //
  // Enable and reset the FIFOs.
  //
  MtUartWriteReg (
    MTK_UART_FCR,
    MTK_UART_FCR_ENABLE | MTK_UART_FCR_CLEAR_RX | MTK_UART_FCR_CLEAR_TX | MTK_UART_FCR_TRIGGER
    );

  //
  // DTR | RTS | OUT2
  //
  MtUartWriteReg (MTK_UART_MCR, MTK_UART_MCR_DTR | MTK_UART_MCR_RTS | MTK_UART_MCR_OUT2);

  return RETURN_SUCCESS;
}

UINTN
EFIAPI
SerialPortWrite (
  IN UINT8  *Buffer,
  IN UINTN  NumberOfBytes
  )
{
  UINTN  Index;

  if (Buffer == NULL) {
    return 0;
  }

  for (Index = 0; Index < NumberOfBytes; Index++) {
    //
    // Wait until the transmit holding register is empty.
    //
    while ((MtUartReadReg (MTK_UART_LSR) & MTK_UART_LSR_THRE) == 0) {
    }

    MtUartWriteReg (MTK_UART_THR, Buffer[Index]);
  }

  return NumberOfBytes;
}

UINTN
EFIAPI
SerialPortRead (
  OUT UINT8  *Buffer,
  IN  UINTN  NumberOfBytes
  )
{
  UINTN  Index;

  if (Buffer == NULL) {
    return 0;
  }

  for (Index = 0; Index < NumberOfBytes; Index++) {
    if ((MtUartReadReg (MTK_UART_LSR) & MTK_UART_LSR_DR) == 0) {
      break;
    }

    Buffer[Index] = (UINT8)MtUartReadReg (MTK_UART_RBR);
  }

  return Index;
}

BOOLEAN
EFIAPI
SerialPortPoll (
  VOID
  )
{
  return (BOOLEAN)((MtUartReadReg (MTK_UART_LSR) & MTK_UART_LSR_DR) != 0);
}

RETURN_STATUS
EFIAPI
SerialPortSetControl (
  IN UINT32  Control
  )
{
  UINT32  Mcr;

  Mcr = MtUartReadReg (MTK_UART_MCR);

  if ((Control & EFI_SERIAL_REQUEST_TO_SEND) != 0) {
    Mcr |= MTK_UART_MCR_RTS;
  } else {
    Mcr &= ~MTK_UART_MCR_RTS;
  }

  if ((Control & EFI_SERIAL_DATA_TERMINAL_READY) != 0) {
    Mcr |= MTK_UART_MCR_DTR;
  } else {
    Mcr &= ~MTK_UART_MCR_DTR;
  }

  MtUartWriteReg (MTK_UART_MCR, Mcr);

  return RETURN_SUCCESS;
}

RETURN_STATUS
EFIAPI
SerialPortGetControl (
  OUT UINT32  *Control
  )
{
  UINT32  Mcr;

  if (Control == NULL) {
    return RETURN_INVALID_PARAMETER;
  }

  *Control = 0;

  Mcr = MtUartReadReg (MTK_UART_MCR);
  if ((Mcr & MTK_UART_MCR_RTS) != 0) {
    *Control |= EFI_SERIAL_REQUEST_TO_SEND;
  }

  if ((Mcr & MTK_UART_MCR_DTR) != 0) {
    *Control |= EFI_SERIAL_DATA_TERMINAL_READY;
  }

  return RETURN_SUCCESS;
}

RETURN_STATUS
EFIAPI
SerialPortSetAttributes (
  IN OUT UINT64              *BaudRate,
  IN OUT UINT32              *ReceiveFifoDepth,
  IN OUT UINT32              *Timeout,
  IN OUT EFI_PARITY_TYPE     *Parity,
  IN OUT UINT8               *DataBits,
  IN OUT EFI_STOP_BITS_TYPE  *StopBits
  )
{
  if ((BaudRate == NULL) || (Parity == NULL) || (DataBits == NULL) || (StopBits == NULL)) {
    return RETURN_INVALID_PARAMETER;
  }

  //
  // The firmware console is fixed at 8N1; only the baud rate is honoured.
  //
  if (*BaudRate != 0) {
    MtUartSetBaud ((UINT32)*BaudRate);
    *BaudRate = (UINT64)FixedPcdGet32 (PcdSerialBaud);
  }

  if (ReceiveFifoDepth != NULL) {
    *ReceiveFifoDepth = 0;
  }

  if (Timeout != NULL) {
    *Timeout = 0;
  }

  *Parity   = NoParity;
  *DataBits = 8;
  *StopBits = OneStopBit;

  return RETURN_SUCCESS;
}
