
#include <Library/BaseLib.h>
#include <Library/PciLib.h>
#include <Library/IoLib.h>
#include <Library/DebugLib.h>
#include <Library/CgBcCommandLib.h>
#include <Library/CgBcI2cLib.h>
#include <CongatecBoardController.h>


#define R_PCH_DMI14_PCR_DMIC            0x2234                ///< DMI Control
#define R_PCH_DMI_PCR_LPCIOD            0x2770                ///< LPC I/O Decode Ranges
#define R_PCH_DMI_PCR_LPCIOE            0x2774                ///< LPC I/O Enables

#define R_PCH_DMI_PCR_LPCLGIR1          0x2730                ///< LPC Generic I/O Range 1
#define R_PCH_DMI_PCR_LPCLGIR2          0x2734                ///< LPC Generic I/O Range 2
#define R_PCH_DMI_PCR_LPCLGIR3          0x2738                ///< LPC Generic I/O Range 3
#define R_PCH_DMI_PCR_LPCLGIR4          0x273C                ///< LPC Generic I/O Range 4
#define PCH_PCR_ADDRESS(Pid, Offset)    (0xFD000000 | ((UINT8)(Pid) << 16) | (UINT16)(Offset))



EFI_STATUS CgbcButtonControl(VOID)
{
    UINT8 sts;
    CGBC_CMD_BTN_CONTROL_IN ButtonControlIn = {CGBC_CMD_BTN_CONTROL, 0x00 };
    CGBC_CMD_BTN_CONTROL_OUT ButtonControlOut;

    // Disable Reset Button
    #if 0
    ButtonControlIn.parm |= CGBC_RST_BTN_INHIBIT;
    #endif

    // Disable Lid Button
    #if 0
    ButtonControlIn.parm |= CGBC_LID_BTN_INHIBIT;
    #endif

    // Disable Sleep Button
    #if 0
    ButtonControlIn.parm |= CGBC_SLP_BTN_INHIBIT;
    #endif

    // Disable Power Button
    #if 0
    ButtonControlIn.parm |= CGBC_PWR_BTN_INHIBIT;
    #endif

    CongatecBoardControllerCommand( (UINT8*)(&ButtonControlIn), sizeof(CGBC_CMD_BTN_CONTROL_IN), (UINT8*)(&ButtonControlOut), sizeof(CGBC_CMD_BTN_CONTROL_OUT), &sts );

    return EFI_SUCCESS;
}

EFI_STATUS CgbcSmbusIsolate(VOID)
{
    UINT8 sts;
    CGBC_CMD_I2C_GATE_IN SmbusIsolateIn = {CGBC_CMD_I2C_GATE, 0x0A};
    CGBC_CMD_I2C_GATE_OUT SmbusIsolateOut;


    #if 0
    // Never Isolate the SMBUS
    // CGBC_I2C_GATE_GSB | CGBC_I2C_GATE_GS0 | CGBC_I2C_GATE_GBT | CGBC_I2C_GATE_GAT | CGBC_I2C_GATE_GUP | BIT1;
    SmbusIsolateIn.parm |= 0xFA; 
    #endif

    #if 0
    // Isolate at end of post
    // CGBC_I2C_GATE_GSB | CGBC_I2C_GATE_GBT | CGBC_I2C_GATE_GUP | BIT1;
    SmbusIsolateIn.parm |= 0xAA; 
    #endif

    #if 0
    // Always Isolate the SMBUS
    // CGBC_I2C_GATE_GUP | BIT1;
    SmbusIsolateIn.parm |= 0x0A;
    #endif

    CongatecBoardControllerCommand( (UINT8*)(&SmbusIsolateIn), sizeof(CGBC_CMD_I2C_GATE_IN), (UINT8*)(&SmbusIsolateOut), sizeof(CGBC_CMD_I2C_GATE_OUT), &sts );

    return EFI_SUCCESS;
}

EFI_STATUS ConfigureCgbcUarts(VOID)
{
    UINT8 sts=0;
    UINT32 DecodeRegister;
    CGBC_CMD_COMX_CFG_IN ConfigInStruct0 =  {   CGBC_CMD_COMX_CFG,
                                                0xD4,	// IRQ4	//	0xC0,	// No IRQ	// 0x00,	// read only
                                                0x03F8,
                                                115200,
                                                3,  
                                                0
                                            };
    CGBC_CMD_COMX_CFG_IN ConfigInStruct1 =   {  CGBC_CMD_COMX_CFG,
                                                0xD3 | BIT5,	// IRQ3	// 0xC0 | BIT5,	// No IRQ	// 0x00 | BIT5,	// read only
                                                0x02F8,
                                                115200,
                                                3,  
                                                0
                                            };
    CGBC_CMD_COMX_CFG_OUT ConfigOutStruct;

    // Set 3F8 and 2F8
    DecodeRegister = BIT4;
    PciWrite16(PCI_LIB_ADDRESS(0, 0x1f, 0, 0x80), (UINT16)DecodeRegister);
    MmioWrite32(PCH_PCR_ADDRESS(0x88, R_PCH_DMI_PCR_LPCIOD), DecodeRegister);

    // Enable COMA and COMB 
    DecodeRegister = BIT1 | BIT0;
    PciWrite16(PCI_LIB_ADDRESS(0, 0x1f, 0, 0x82), (UINT16)DecodeRegister);
    MmioWrite32(PCH_PCR_ADDRESS(0x88, R_PCH_DMI_PCR_LPCIOE), DecodeRegister);


    // Configure UART 0 and UART1
    CongatecBoardControllerCommand( (UINT8*)(&ConfigInStruct0), sizeof(CGBC_CMD_COMX_CFG_IN), (UINT8*)(&ConfigOutStruct), sizeof(CGBC_CMD_COMX_CFG_OUT), &sts );
    DEBUG ((DEBUG_INFO, "UART 0 0x%02X 0x%04X %d 0x%02X 0x%02X\n", ConfigOutStruct.parm, ConfigOutStruct.portBase, ConfigOutStruct.baudrate, ConfigOutStruct.lineCtrl, ConfigOutStruct.modemCtrl));

    CongatecBoardControllerCommand( (UINT8*)(&ConfigInStruct1), sizeof(CGBC_CMD_COMX_CFG_IN), (UINT8*)(&ConfigOutStruct), sizeof(CGBC_CMD_COMX_CFG_OUT), &sts );
    DEBUG ((DEBUG_INFO, "UART 1 0x%02X 0x%04X %d 0x%02X 0x%02X\n", ConfigOutStruct.parm, ConfigOutStruct.portBase, ConfigOutStruct.baudrate, ConfigOutStruct.lineCtrl, ConfigOutStruct.modemCtrl));

    return EFI_SUCCESS;
}

EFI_STATUS CgbcPowerLossControl(VOID)
{
    UINT8 sts = 0;
    CGBC_CMD_XINT_CONTROL_IN ControlIn = { CGBC_CMD_POWER_LOSS, CGBC_POWER_LOSS_OFF };

    #if 0
    // Power on after power loss
    ControlIn.param |= CGBC_POWER_LOSS_ON;
    #endif

    #if 0
    // Power off after power loss
    ControlIn.param |= CGBC_POWER_LOSS_OFF;
    #endif

    #if 0
    // Last state after power loss
    ControlIn.param |= CGBC_POWER_LOSS_LAST;
    #endif

    CongatecBoardControllerCommand( (UINT8*)&ControlIn, sizeof(CGBC_CMD_XINT_CONTROL_IN), NULL, 0, &sts );

    return EFI_SUCCESS;
}

EFI_STATUS CgbcClearFdo(VOID)
{
    CGBC_CMD_CFG_PINS_IN ConfigurePinsIn = {CGBC_CMD_CFG_PINS, CGBC_CFG_PINS_MODE_READ};
    CGBC_CMD_CFG_PINS_OUT ConfigurePinsOut;
    UINT8 sts;

    // Read the current pin states
    if(CongatecBoardControllerCommand( (UINT8*)&ConfigurePinsIn, sizeof(CGBC_CMD_CFG_PINS_IN), (UINT8*)&ConfigurePinsOut, sizeof(CGBC_CMD_CFG_PINS_OUT), &sts) == TRUE)
    {
        if( (ConfigurePinsOut.state & CGBC_CFG_PIN_2) == CGBC_CFG_PIN_2)
        {
            // Clear the FDO.
            ConfigurePinsIn.parm = CGBC_CFG_PINS_MODE_EEP_CUR | (ConfigurePinsOut.state & (~CGBC_CFG_PIN_2) );

            CongatecBoardControllerCommand( (UINT8*)&ConfigurePinsIn, sizeof(CGBC_CMD_CFG_PINS_IN), (UINT8*)&ConfigurePinsOut, sizeof(CGBC_CMD_CFG_PINS_OUT), &sts);
        }
    }

    return EFI_SUCCESS;
}

#if 0
static BOOLEAN CgGetEEPROMDataset(OUT EDID13_DATA *pEdidData)
{
    UINT8 i;
    UINT8 checksum = 0;

    // Right now we only support EDID 1.3 /EPI data sets. Try to read data set from EPI EEPROM
    for(i = 0; i < (UINT8) sizeof(EDID13_DATA); i++) 
    {
    	if (!CgI2cReadByteProtocol(CGBC_I2C_BUS_EPI, 0xA0, i, (UINT8*) pEdidData + i)) 
        {
        	return FALSE;
        }
    }

    // 128 bytes of data were read from EEPROM. Validate if it is valid EDID 1.3 or EPI data set

    // Check header
    if ((*((UINT32*)pEdidData) != EDID13_HEADER_SIGNATURE1) || (*(((UINT32*)pEdidData) + 1) != EDID13_HEADER_SIGNATURE2)) 
    {
        return FALSE;
    }

    // Calculate Checksum
    for (i = 0; i < (sizeof(EDID13_DATA) - 1); i++) 
    {
        checksum = checksum + *(((UINT8*)pEdidData) + i);
    }
    checksum = (UINT8)(0x100 - checksum);

    // Verify Checksum
    if (checksum != *(((UINT8*)pEdidData) + (sizeof(EDID13_DATA) - 1))) 
    {
        return FALSE;
    }

    return TRUE;
}
#endif
EFI_STATUS CgbcLvdsConfigure(VOID)
{
#if 0
    EDID13_DATA Edid;
    if(CgGetEEPROMDataset(&Edid) == TRUE)
    {
        // TBD take Edid data and program into LVDS chip
        // TBD allow access to fixed data panels setsand program into LVDS chip
    }
#endif
    return EFI_SUCCESS;
}

EFI_STATUS InitializeCgbc(VOID)
{
    UINT32 DecodeRegister = 0;

    EFI_STATUS Status;

    // Enable CGBC Decode via LPC Generic Decode
    DecodeRegister = (0xFC << 16) | 0x0E00 | 1;
    PciWrite32(PCI_LIB_ADDRESS(0, 0x1f, 0, 0x84), DecodeRegister);
    MmioWrite32(PCH_PCR_ADDRESS(0x88, R_PCH_DMI_PCR_LPCLGIR1), DecodeRegister);

	// The GEN5 board controller host command interface requires to set the index once on each boot.
	IoWrite8(0x0E20+2, 0x03);
	// The cBC seems to have an issue with this very early access.
	// Ensure that interface will work after boot (for CGOS) by ensuring that this index can really be set.
	while (IoRead8(0x0E20+2) != 0x03)
	{
		IoWrite8(0x0E20+2, 0x03);
	}
	
    // Ensure that the GEN5_HCC_ACCESS register is 0.
    IoWrite8( 0x0E00 + 0x0C, IoRead8( 0x0E00 +  0x0C) );

    // Ensure that the GEN5_HCC_ACCESS register is 0 for second range.
    IoWrite8( 0x0E10 + 0x0C, IoRead8( 0x0E10 +  0x0C) );

    Status = ConfigureCgbcUarts();
    Status = CgbcSmbusIsolate();
    Status = CgbcButtonControl();
    Status = CgbcPowerLossControl();
    Status = CgbcClearFdo();
    Status = CgbcLvdsConfigure();


    return EFI_SUCCESS;

}
