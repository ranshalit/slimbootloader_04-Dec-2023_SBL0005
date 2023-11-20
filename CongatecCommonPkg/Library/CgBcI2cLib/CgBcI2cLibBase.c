//**********************************************************************
//
// Copyright (c) 2018 congatec AG
//
// This file contains proprietary and confidential information.
// All rights reserved.
//
//
// Contents: Congatec I2C Library Dxe Version
//
//**********************************************************************
#include <Library/CgBcCommandLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>

/*---------------------------------------------------------------------------
 * Name         : I2cBusGetStatus
 * Description  : This function returns the current status of the selected I2C-bus.
 * Input        : UINT8 bus   = I2C bus number
 *                UNIT8 *BusStatus = I2C bus status
 * Output       : FALSE     = Failure
 *                TRUE      = Success
 *---------------------------------------------------------------------------
 */
static BOOLEAN I2cBusGetStatus(IN UINT8 Bus, OUT UINT8 *BusStatus )
{
    UINT8 wbuf[1];

    if( Bus & ~CGBC_I2C_BUS_MSK )
    {
        // Invalid bus number
        return FALSE;
    }

    wbuf[0] = CGBC_CMD_I2C_STAT | Bus;
    return ( CongatecBoardControllerCommand(&wbuf[0], 1, NULL, 0, BusStatus) );
}


/*---------------------------------------------------------------------------
 * Name         : CgI2cReadByteProtocol
 * Description  : This function performs the I2C read byte protocol.
 * Input        : UINT8 bus   = I2C bus number
 *                UINT8 Address  = I2C device address
 *                UINT8 Index   = I2C sub-address/index/command
 *                UINT8 *Buffer = data byte target pointer
 * Output       : FALSE     = Failure
 *                TRUE      = Success
 *---------------------------------------------------------------------------
 */
BOOLEAN CgI2cReadByteProtocol(IN UINT8 Bus, IN UINT8 Address, IN UINT8 Index, OUT UINT8 *Buffer)
{
    UINT8 wbuf[5];
    UINT8 BusStatus;
    BOOLEAN retSuccess;

    if( Bus & ~CGBC_I2C_BUS_MSK )
    {
        // Invalid bus number
        return FALSE;
    }

    wbuf[0] = CGBC_CMD_I2C_START | Bus;
    wbuf[1] = CGBC_I2C_SEND_START | 2;
    wbuf[2] = 0;
    wbuf[3] = Address;
    wbuf[4] = Index;
    retSuccess = CongatecBoardControllerCommand( &wbuf[0], 5, NULL, 0, &BusStatus );
    if(retSuccess == TRUE)
    {
        do
        {
            retSuccess = I2cBusGetStatus( Bus, &BusStatus );
        } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );

        if( BusStatus == CGBC_I2C_STAT_IDL )
        {
            wbuf[0] = CGBC_CMD_I2C_START | Bus;
            wbuf[1] = CGBC_I2C_SEND_START | CGBC_I2C_SEND_STOP | 1;
            wbuf[2] = 1;
            wbuf[3] = Address | 0x01;
            retSuccess = CongatecBoardControllerCommand( &wbuf[0], 4, NULL, 0, &BusStatus );
            if(retSuccess == TRUE)
            {
                do
                {
                    retSuccess = I2cBusGetStatus( Bus, &BusStatus );
                } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );

                if( BusStatus == CGBC_I2C_STAT_DAT )
                {
                    wbuf[0] = CGBC_CMD_I2C_DATA | Bus;
                    retSuccess = CongatecBoardControllerCommand( &wbuf[0], 1, Buffer, 1, &BusStatus );
                }
            }
        }
    }
    return ( retSuccess );
}

/*---------------------------------------------------------------------------
 * Name         : CgI2cReadBlockProtocol16
 * Description  : This function performs the I2C read block protocol, using
 * 				  16bit device index addresses.
 * Input        : UINT8 Bus   = I2C Bus number
 *                UINT8 Address  = I2C device address
 *                UINT16 Index   = I2C sub-address/index/command (16bit)
 *                UINT8 Count   = data block length
 *                UINT8 *Buffer = data block target pointer
 * Output       : FALSE     = Failure
 *                TRUE      = Success
 *---------------------------------------------------------------------------
 */
BOOLEAN CgI2cReadBlockProtocol16(IN UINT8  Bus, IN UINT8 Address, IN UINT16 Index, IN UINT8 Count, OUT UINT8 *Buffer)
{
    UINT8 wbuf[6];
    UINT8 BusStatus;
    UINT8 i;
    BOOLEAN retSuccess;
    UINT8 splitBlockSize;

    if( Bus & ~CGBC_I2C_BUS_MSK )
    {
        // Invalid bus number
        return FALSE;
    }

    wbuf[0] = CGBC_CMD_I2C_START | Bus;
    wbuf[1] = CGBC_I2C_SEND_START | 3;
    wbuf[2] = 0;
    wbuf[3] = Address;
    wbuf[4] = (UINT8)(Index>>8);
    wbuf[5] = (UINT8)(Index);

    retSuccess = CongatecBoardControllerCommand( &wbuf[0], 6, NULL, 0, &BusStatus );
    if(retSuccess==TRUE)
    {
        do
        {
            retSuccess = I2cBusGetStatus( Bus, &BusStatus );
        } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );

        if( BusStatus == CGBC_I2C_STAT_IDL )
        {

           /*
            * STM32 based board controllers have a problem when the splitting
            * up of long I2C read transfers into 32 byte blocks causes a last
            * block with 1,2 or 3 bytes only. The following code checks this
            * situation and avoids the problem by reducing the size of the
            * first block to 29 bytes only. Thus the last block is guaranteed
            * to have at least 4 bytes.
            */
            if( (Count > 32) && (Count & 0x1F) && ((Count & 0x1F) < 4) )
            {
                splitBlockSize = 29;
            }
            else
            {
                splitBlockSize = 32;
            }
            for( i=Count, retSuccess = TRUE; (retSuccess==TRUE) && i; Buffer+=splitBlockSize )

            {
                wbuf[0] = CGBC_CMD_I2C_START | Bus;
                if( i==Count )
                {
                    wbuf[1] = CGBC_I2C_SEND_START | 1;
                    wbuf[3] = Address | 0x01;
                }
                else
                {
                    wbuf[1] = 0;
                }
                if( i<=32 )
                {
                    wbuf[1] |= CGBC_I2C_SEND_STOP;
                    wbuf[2] = i;
                }
                else
                {
                    wbuf[2] = CGBC_I2C_SEND_LAST_ACK | splitBlockSize;
                }
                retSuccess = CongatecBoardControllerCommand( &wbuf[0], (UINT8)((Count==i) ? 4 : 3), NULL, 0, &BusStatus );
                if( retSuccess==TRUE )
                {
                    do
                    {
                        retSuccess = I2cBusGetStatus( Bus, &BusStatus );
                    } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );
                    if( BusStatus == CGBC_I2C_STAT_DAT )
                    {
                        wbuf[0] = CGBC_CMD_I2C_DATA | Bus;
                        retSuccess = CongatecBoardControllerCommand( &wbuf[0], 1, Buffer,
                                   (UINT8)(wbuf[2] & 0x3F), &BusStatus );
                        if( retSuccess==TRUE )
                        {
                            if( BusStatus == (wbuf[2] & 0x3F) )
                            {
                                i -= wbuf[2] & 0x3F;
                                splitBlockSize = 32;
                            }
                            else
                            {
                                retSuccess = FALSE;
                            }
                        }
                    }
                }
            }
        }
    }
    return( retSuccess );
}
/*---------------------------------------------------------------------------
 * Name         : CgI2cReadBlockProtocol
 * Description  : This function performs the I2C read block protocol.
 * Input        : UINT8 Bus   = I2C bus number
 *                UINT8 Address  = I2C device address
 *                UINT8 Index   = I2C sub-address/index/command
 *                UINT8 Count   = data block length
 *                UINT8 *Buffer = data block target pointer
 * Output       : FALSE     = Failure
 *                TRUE      = Success
 *---------------------------------------------------------------------------
 */
BOOLEAN CgI2cReadBlockProtocol(IN UINT8 Bus, IN UINT8 Address, IN UINT8 Index, IN UINT8 Count, OUT UINT8 *Buffer)
{
    UINT8 wbuf[5];
    UINT8 BusStatus;
    UINT8 i;
    BOOLEAN retSuccess;
    UINT8 splitBlockSize;

    if( Bus & ~CGBC_I2C_BUS_MSK )
    {
        // Invalid bus number
        return FALSE;
    }

    wbuf[0] = CGBC_CMD_I2C_START | Bus;
    wbuf[1] = CGBC_I2C_SEND_START | 2;
    wbuf[2] = 0;
    wbuf[3] = Address;
    wbuf[4] = Index;

    retSuccess = CongatecBoardControllerCommand( &wbuf[0], 5, NULL, 0, &BusStatus );
    if(retSuccess==TRUE)
    {
        do
        {
            retSuccess = I2cBusGetStatus( Bus, &BusStatus );
        } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );

        if( BusStatus == CGBC_I2C_STAT_IDL )
        {
           /*
            * STM32 based board controllers have a problem when the splitting
            * up of long I2C read transfers into 32 byte blocks causes a last
            * block with 1,2 or 3 bytes only. The following code checks this
            * situation and avoids the problem by reducing the size of the
            * first block to 29 bytes only. Thus the last block is guaranteed
            * to have at least 4 bytes.
            */
            if( (Count > 32) && (Count & 0x1F) && ((Count & 0x1F) < 4) )
            {
                splitBlockSize = 29;
            }
            else
            {
                splitBlockSize = 32;
            }
            for( i=Count, retSuccess = TRUE; (retSuccess==TRUE) && i; Buffer+=splitBlockSize )
            {
                wbuf[0] = CGBC_CMD_I2C_START | Bus;
                if( i==Count )
                {
                    wbuf[1] = CGBC_I2C_SEND_START | 1;
                    wbuf[3] = Address | 0x01;
                }
                else
                {
                    wbuf[1] = 0;
                }
                if( i<=32 )
                {
                    wbuf[1] |= CGBC_I2C_SEND_STOP;
                    wbuf[2] = i;
                }
                else
                {
                    wbuf[2] = CGBC_I2C_SEND_LAST_ACK | splitBlockSize;
                }
                retSuccess = CongatecBoardControllerCommand( &wbuf[0], (UINT8)((Count==i) ? 4 : 3), NULL, 0, &BusStatus );
                if( retSuccess==TRUE )
                {
                    do
                    {
                        retSuccess = I2cBusGetStatus( Bus, &BusStatus );
                    } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );
                    if( BusStatus == CGBC_I2C_STAT_DAT )
                    {
                        wbuf[0] = CGBC_CMD_I2C_DATA | Bus;
                        retSuccess = CongatecBoardControllerCommand( &wbuf[0], 1, Buffer,
                                   (UINT8)(wbuf[2] & 0x3F), &BusStatus );
                        if( retSuccess==TRUE )
                        {
                            if( BusStatus == (wbuf[2] & 0x3F) )
                            {
                                i -= wbuf[2] & 0x3F;
                                splitBlockSize = 32;
                            }
                            else
                            {
                                retSuccess = FALSE;
                            }
                        }
                    }
                }
            }
        }
    }
    return( retSuccess );
}

/*---------------------------------------------------------------------------
 * Name         : CgI2cWriteBlockProtocol
 * Description  : This function performs the I2C write block protocol.
 * Input        : UINT8 Bus   = I2C Bus number
 *                UINT8 Address  = I2C device address
 *                UINT8 Index   = I2C sub-address/index/command
 *                UINT8 Count   = data block length
 *                UINT8 *Buffer = data block pointer
 * Output       : FALSE     = Failure
 *                TRUE      = Success
 *---------------------------------------------------------------------------
 */
BOOLEAN CgI2cWriteBlockProtocol(IN UINT8 Bus, IN UINT8 Address, IN UINT8 Index, IN UINT8 Count, OUT UINT8 *Buffer)
{
    UINT8 wbuf[5+32];
    UINT8 BusStatus;
    UINT8 i;
    BOOLEAN retSuccess;
    UINT8 thisCount;

    if( Bus & ~CGBC_I2C_BUS_MSK )
    {
        // Invalid Bus number
        return FALSE;
    }

    if( Count <= 32 )
    {
        thisCount = Count;
    }
    else
    {
        thisCount = 32;
    }

    wbuf[0] = CGBC_CMD_I2C_START | Bus;
    wbuf[1] = CGBC_I2C_SEND_START | (2 + thisCount);
    if( thisCount == Count )
    {
        wbuf[1] |= CGBC_I2C_SEND_STOP;
    }
    wbuf[2] = 0;
    wbuf[3] = Address;
    wbuf[4] = Index;
    CopyMem( &wbuf[5], Buffer, thisCount );

    retSuccess = CongatecBoardControllerCommand( &wbuf[0], (UINT8)(5+thisCount), NULL, 0, &BusStatus );
    if( retSuccess==TRUE )
    {
        do
        {
            retSuccess = I2cBusGetStatus( Bus, &BusStatus );
        } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );

        if( BusStatus == CGBC_I2C_STAT_IDL )
        {
            Buffer += thisCount;
            for( i=Count-thisCount, retSuccess = TRUE; (retSuccess==TRUE) && i; Buffer+=32 )
            {
                if( i > 32 )
                {
                    thisCount = 32;
                    wbuf[1] = 32;
                }
                else
                {
                    thisCount = i;
                    wbuf[1] = i | CGBC_I2C_SEND_STOP;
                }
                CopyMem( &wbuf[3], Buffer, thisCount );
                retSuccess = CongatecBoardControllerCommand( &wbuf[0], (UINT8)(3+thisCount), NULL, 0, &BusStatus );
                if( retSuccess==TRUE )
                {
                    do
                    {
                        retSuccess = I2cBusGetStatus( Bus, &BusStatus );
                    } while( (retSuccess == TRUE) && (BusStatus == CGBC_I2C_STAT_BSY) );

                    if( BusStatus == CGBC_I2C_STAT_IDL )
                    {
                        i = i - thisCount;
                        retSuccess = TRUE;
                    }
                    else
                    {
                        retSuccess = FALSE;
                    }
                }
            }
        }
        else
        {
            retSuccess = FALSE;
        }
    }
    return( retSuccess );
}
