//**********************************************************************
// 
// Copyright (c) 2021 congatec AG
//
// This file contains proprietary and confidential information.
// All rights reserved.
//
// Contents: Congatec I2C Library Functions
//
//**********************************************************************
#include <Library/CgBcCommandLib.h>
#include <Include/CongatecBoardController.h>
#include <Library/PcdLib.h>
#include <Library/PciLib.h>
#include <Library/IoLib.h>

/**
  Get serial port stride register size.

  @retval  The serial port register stride size.

**/
UINT8 EFIAPI GetSerialPortStrideSize (VOID)
{
    return 1;
}
  

/**
  Get serial port register base address.

  @retval  The serial port register base address.

**/
UINT32
EFIAPI
GetSerialPortBase (
  VOID
  ){return 0x3F8;}



// PORTING REQUIRED
#define R_PCH_DMI_PCR_LPCLGIR2          0x2734                ///< LPC Generic I/O Range 2
#define R_PCH_DMI_PCR_LPCLGIR3          0x2738                ///< LPC Generic I/O Range 3
#define PCH_PCR_ADDRESS(Pid, Offset)    (0xFD000000 | ((UINT8)(Pid) << 16) | (UINT16)(Offset))

VOID CgGen5UartPlatformDecodes(VOID)
{
    UINT32 DecodeRegister;

    // Enable CGBC Decode via LPC Generic Decode 2   
    DecodeRegister = 0xFC << 16 | 0x0E00 | 1;
    PciWrite32(PCI_LIB_ADDRESS(0, 0x1f, 0, 0x88), DecodeRegister);
    MmioWrite32(PCH_PCR_ADDRESS(0x88, R_PCH_DMI_PCR_LPCLGIR2), DecodeRegister);
    
    // Enable LPC decode for PcdSerialRegisterBase PCD value
    DecodeRegister = 0x04 << 16 | (UINT16)PcdGet64(PcdSerialRegisterBase) | 1;
    PciWrite32(PCI_LIB_ADDRESS(0, 0x1f, 0, 0x8C), DecodeRegister);
    MmioWrite32(PCH_PCR_ADDRESS(0x88, R_PCH_DMI_PCR_LPCLGIR3), DecodeRegister);


	// The GEN5 board controller host command interface requires to set the index once on each boot.
	// GWETDO: Make sure that this is called on S3 resume as well !
	IoWrite8(0x0E20+2, 0x03);
	
    // Ensure that the GEN5_HCC_ACCESS register is 0.
    IoWrite8( 0x0E00 + 0x0C, IoRead8( 0x0E00 +  0x0C) );

    // Ensure that the GEN5_HCC_ACCESS register is 0 for second range.
    IoWrite8( 0x0E10 + 0x0C, IoRead8( 0x0E10 +  0x0C) );

}

/**
  Performs platform specific initialization required for the CPU to access
  the hardware associated with a SerialPortLib instance.  This function does
  not intiailzie the serial port hardware itself.  Instead, it initializes
  hardware devices that are required for the CPU to access the serial port
  hardware.  This function may be called more than once.

  @retval RETURN_SUCCESS       The platform specific initialization succeeded.
  @retval RETURN_DEVICE_ERROR  The platform specific initialization could not be completed.

**/
#define CGUART_LINE_CONTROL     0x03
#define CGUART_MODEM_CONTROL    0x00 

RETURN_STATUS EFIAPI PlatformHookSerialPortInitialize(VOID)
{
    // Board controller command/data transfer buffers 
    UINT8 wbuf[10]= {0};                     
    UINT8 rbuf[10]= {0};
    UINT8 sts=0;
    
    // CGBC UART parameter split
    UINT8   *cgbcCommand = &(wbuf[0]);                                          
    UINT8   *comxConfig = &(wbuf[1]);
    UINT16  *baseAddr = (UINT16*)(&(wbuf[2]));
    UINT32  *baudrate = (UINT32*)(&(wbuf[4]));
    UINT8   *lineControl = &(wbuf[8]);
    UINT8   *modemControl = &(wbuf[9]);
CpuDeadLoop();
#if 1
    CgGen5UartPlatformDecodes();
#else

    // CGBC Communication needs the 0x0E00 - 0x0EFF
    PchLpcGenIoRangeSet(0x0E00, 256);

    // 0:3 - 3F8 for COMA
    // 6:4 - 2F8 for COMB
    PchLpcIoDecodeRangesSet( (0x01 << 4) | (0x00 << 0) );


    // Enable decode for COMA and COMB (bit 0 and bit 1)
    PchLpcIoEnableDecodingSet( BIT1 | BIT0);
#endif

    // Configure CGBC UART0
    *cgbcCommand = CGBC_CMD_COMX_CFG;
    *comxConfig = 0x00;                         //UART0

    // Enable and configure UART0
    *comxConfig = (*comxConfig) | 0xC0;

    // Set I/O base address
    *baseAddr = (UINT16)PcdGet64(PcdSerialRegisterBase);
    // Set baudrate
    *baudrate = PcdGet32(PcdSerialBaudRate);
    // Set line control to fix value
    *lineControl = CGUART_LINE_CONTROL;
    // Set modem control to fix value
    *modemControl = CGUART_MODEM_CONTROL;

    CongatecBoardControllerCommand( &wbuf[0], 10, &rbuf[0], 9, &sts );

    return  RETURN_SUCCESS;
}

