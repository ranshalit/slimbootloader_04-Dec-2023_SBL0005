/** @file

  Copyright (c) 2008 - 2021, Intel Corporation. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <PiPei.h>
#include <Library/BaseLib.h>
#include <Library/BoardInitLib.h>
#include <FsptUpd.h>
#include <Library/BootloaderCoreLib.h>
#include <Library/SerialPortLib.h>
#include <Library/PlatformHookLib.h>
#include <Library/DebugPrintErrorLevelLib.h>
#include <PlatformData.h>
#include <CpuRegs.h>
#include <PchAccess.h>
#include <Library/GpioLib.h>
#include <GpioConfig.h>
#include <GpioPinsVer2Lp.h>
#include <Library/ConfigDataLib.h>
#include <PlatformBoardId.h>
#include <Library/CgInitializationLib.h>

#define UCODE_REGION_BASE   FixedPcdGet32(PcdUcodeBase)
#define UCODE_REGION_SIZE   FixedPcdGet32(PcdUcodeSize)
#define CODE_REGION_BASE    0xFFD00000
#define CODE_REGION_SIZE    0x00300000


const
FSPT_UPD TempRamInitParams = {
  .FspUpdHeader = {
    .Signature = FSPT_UPD_SIGNATURE,
    .Revision  = 1,
    .Reserved  = {0},
  },
  .FsptCoreUpd = {
    .MicrocodeRegionBase   = UCODE_REGION_BASE,
    .MicrocodeRegionSize   = UCODE_REGION_SIZE,
    .CodeRegionBase        = CODE_REGION_BASE,
    .CodeRegionSize        = CODE_REGION_SIZE,
    .Reserved              = {0},
  }, 
  .FsptConfig = {  
    .PcdSerialIoUartDebugEnable = 1,
    .PcdSerialIoUartNumber      = FixedPcdGet32 (PcdDebugPortNumber) < PCH_MAX_SERIALIO_UART_CONTROLLERS ? \
                                    FixedPcdGet32 (PcdDebugPortNumber) : 2,
    .PcdSerialIoUartMode        = 4, // SerialIoUartSkipInit, let SBL init UART
    .PcdSerialIoUartBaudRate    = 115200,
    .PcdPciExpressBaseAddress   = FixedPcdGet32 (PcdPciMmcfgBase),
    .PcdPciExpressRegionLength  = 0x10000000,
    .PcdSerialIoUartParity      = 1, // NoParity
    .PcdSerialIoUartDataBits    = 8,
    .PcdSerialIoUartStopBits    = 1,
    .PcdSerialIoUartAutoFlow    = 0,
    .PcdSerialIoUartRxPinMux    = 0,
    .PcdSerialIoUartTxPinMux    = 0,
    .PcdSerialIoUartRtsPinMux   = 0,
    .PcdSerialIoUartCtsPinMux   = 0,
    .PcdLpcUartDebugEnable      = 1,
  },
 /* CGMOD000: option ?
  .FsptConfig = {  
    .PcdSerialIoUartDebugEnable = 0,
    .PcdSerialIoUartNumber      = 0,
    .PcdSerialIoUartMode        = 0, // SerialIoUartSkipInit, let SBL init UART
    .PcdSerialIoUartBaudRate    = 0,
    .PcdPciExpressBaseAddress   = 0,
    .PcdPciExpressRegionLength  = 0,
    .PcdSerialIoUartParity      = 0, // NoParity
    .PcdSerialIoUartDataBits    = 0,
    .PcdSerialIoUartStopBits    = 0,
    .PcdSerialIoUartAutoFlow    = 0,
    .PcdSerialIoUartRxPinMux    = 0,
    .PcdSerialIoUartTxPinMux    = 0,
    .PcdSerialIoUartRtsPinMux   = 0,
    .PcdSerialIoUartCtsPinMux   = 0,
    .PcdLpcUartDebugEnable      = 0,
  },
  */
  .UpdTerminator = 0x55AA,
};

CONST GPIO_INIT_CONFIG mUartGpioTable[] = {
  {GPIO_VER2_LP_GPP_C8,  {GpioPadModeNative1, GpioHostOwnGpio, GpioDirNone,  GpioOutDefault, GpioIntDis, GpioHostDeepReset,  GpioTermNone}},//SERIALIO_UART0_RXD
  {GPIO_VER2_LP_GPP_C9,  {GpioPadModeNative1, GpioHostOwnGpio, GpioDirNone,  GpioOutDefault, GpioIntDis, GpioHostDeepReset,  GpioTermNone}},//SERIALIO_UART0_TXD
  {GPIO_VER2_LP_GPP_C12, {GpioPadModeNative1, GpioHostOwnGpio, GpioDirNone,  GpioOutDefault, GpioIntDis, GpioHostDeepReset,  GpioTermNone}},//SERIALIO_UART1_RXD
  {GPIO_VER2_LP_GPP_C13, {GpioPadModeNative1, GpioHostOwnGpio, GpioDirNone,  GpioOutDefault, GpioIntDis, GpioHostDeepReset,  GpioTermNone}},//SERIALIO_UART1_TXD
  {GPIO_VER2_LP_GPP_C20, {GpioPadModeNative1, GpioHostOwnGpio, GpioDirNone,  GpioOutDefault, GpioIntDis, GpioHostDeepReset,  GpioTermNone}},//SERIALIO_UART2_RXD
  {GPIO_VER2_LP_GPP_C21, {GpioPadModeNative1, GpioHostOwnGpio, GpioDirNone,  GpioOutDefault, GpioIntDis, GpioHostDeepReset,  GpioTermNone}},//SERIALIO_UART2_TXD
};

/**
  Stitching process might pass some specific platform data to be
  consumed pretty early. This will be used to guide the platform initialization
  even before CFGDATA is available.

**/
VOID
EarlyPlatformDataCheck (
  VOID
  )
{
  STITCH_DATA          *StitchData;

  // Stitching process might pass some plafform specific data.
  StitchData = (STITCH_DATA *)(UINTN)0xFFFFFFF4;
/*
  if (StitchData->Marker != 0xAA) {
    // PlatformID will be deferred to be detected
    SetDebugPort ( PcdGet8 (PcdDebugPortNumber));
  } else {
    SetDebugPort  (StitchData->DebugUart);
    if ((StitchData->PlatformId > 0) && (StitchData->PlatformId < 32)) {
      SetPlatformId (StitchData->PlatformId);
    }
  }
*/
//CGMOD000 v			
  SetDebugPort (0x04);				// External (cBC UART) 115200 8 data bits, no parity, 1 stop bit, no flow control
//  SetPlatformId (BoardIdTglCgTCTO);	// congatec TCTO
  SetPlatformId (BoardIdTglCgTCTL);	// congatec TCTL


//#if defined(CG_BC_BEHIND_ESPI_BRIDGE) && CG_BC_BEHIND_ESPI_BRIDGE == 1
//#if (defined(CGBC_UART0_SUPPORT) && CGBC_UART0_SUPPORT == 1) || (defined(CGBC_UART1_SUPPORT) && CGBC_UART1_SUPPORT == 1)
    // Initial support for ECE1200 eSPI to LPC bridge as used on TCTL and TCTO
    // See Intel doc 620778 tgl ComExpress Mdoule PoC
    IoWrite8(0x8c, 0x55); // Enable configuration mode in ECE1200
    IoWrite8(0x8c, 0x07); // Device Select
    IoWrite8(0x8d, 0x01); // Device 0x00 = eSPI 0x01 = Lpc
    
    IoWrite8(0x8c, 0x40); // SERIRQ_Enable
    // BIT[7] SIRQ_EN 0/1 (default 0)
    // BIT[6] SIRQ_MD 0: Quiet Mode 1: Continuous Mode (hardware default 0)
    // BIT[5..2] FORMAT: Read only register, default 0100
    // BIT[1..0] Start Pules Width 00: 4 clocks 01: 6 clocks 10: 8 clocks 11: reserved
    IoWrite8(0x8d, 0xD0); // First set SIRQ_EN and SIRQ_MD both to 1 to initialize SERIRQ functionality (see 6.8.4 in ECE1200 manual) 
    IoWrite8(0x8d, 0x10);        // Then set both to 0 again and after that set what is configured in setup
    IoWrite8(0x8d, (0x10 | 0xC0)); // SIRQ_EN=1 SIRQ_MD=1 FORMAT=0100(default) START_PW=00(default)
    
    IoWrite8(0x8c, 0x3C); // CLKRUN Control
    IoWrite8(0x8d, 0x01); // CLKRUN Enabled
    
    IoWrite8(0x8c, 0xAA); // Disable configuration mode in ECE1200
//#endif // CGBC_UART0_SUPPORT || CGBC_UART1_SUPPORT
//#endif // CG_BC_BEHIND_ESPI_BRIDGE
//CGMOD000 ^

}

/**
  Board specific hook points.

  Implement board specific initialization during the boot flow.

  @param[in] InitPhase             Current phase in the boot flow.

**/
VOID
EFIAPI
BoardInit (
  IN  BOARD_INIT_PHASE  InitPhase
)
{
  UINT32                    MsrIdx;
  UINT32                    ImgLen;
  UINT32                    AdjLen;
  UINT64                    MskLen;
  UINT8                     DebugPort;

  switch (InitPhase) {
  case PostTempRamInit:
    DisableWatchDogTimer ();

    EarlyPlatformDataCheck ();
    DebugPort = GetDebugPort ();
    if (DebugPort < PCH_MAX_SERIALIO_UART_CONTROLLERS) {
      ConfigureGpio (CDATA_NO_TAG, 2, (UINT8 *)(mUartGpioTable + DebugPort * 2));
    }

    PlatformHookSerialPortInitialize ();
    SerialPortInitialize ();

    InitializeCgbc();	// CGMOD000: May be moved to stage 1B for easier debugging

    // Enlarge the code cache region to cover full flash for non-BootGuard case only
    if ((AsmReadMsr64(MSR_BOOT_GUARD_SACM_INFO) & B_BOOT_GUARD_SACM_INFO_NEM_ENABLED) == 0) {
      // WHL FSP-T does not allow to enable full flash code cache due to cache size restriction.
      // Here, MTRR is patched to enable full flash region cache to avoid performance penalty.
      // However, the SBL code flow should ensure only limited flash regions will be accessed
      // before FSP TempRamExit() is called. The combined DATA and CODE cache size should satisfy
      // the BWG requirement.
      MskLen = (AsmReadMsr64(MSR_CACHE_VARIABLE_MTRR_BASE + 1) | (SIZE_4GB - 1)) + 1;
      MsrIdx = MSR_CACHE_VARIABLE_MTRR_BASE + 1 * 2;
      ImgLen = PcdGet32(PcdFlashSize);
      AdjLen = GetPowerOfTwo32(ImgLen);
      if (ImgLen > AdjLen) {
        AdjLen <<= 1;
      }
      AsmWriteMsr64(MsrIdx, (SIZE_4GB - AdjLen) | CACHE_WRITEPROTECTED);
      AsmWriteMsr64(MsrIdx + 1, (MskLen - AdjLen) | B_CACHE_MTRR_VALID);
    }
    break;
  default:
    break;
  }
}

/**
  Get size of Platform Specific Data

  @param[in] none

  @retval    UINT32     Size of Platform Specific Data

**/
UINT32
EFIAPI
GetPlatformDataSize (
  IN  VOID
  )
{
  return sizeof (PLATFORM_DATA);
}

