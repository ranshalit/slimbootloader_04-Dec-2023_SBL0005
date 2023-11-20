//**********************************************************************
//
// Copyright (c) 2021 congatec AG
//
// This file contains proprietary and confidential information.
// All rights reserved.
//
//
// Contents: Congatec CgBcCommandLib Dxe Version
//
//**********************************************************************
#include <CongatecBoardController.h>

#include <Library/IoLib.h>
#include <Library/DebugLib.h>


#define HCC0_BASE (0x0E00)
BOOLEAN CongatecBoardControllerCommand
(
    IN UINT8    *CommandPointer,
    IN UINT8    CommandSize,
    OUT UINT8   *DataBuffer,
    IN UINT8    DataSize,
    OUT UINT8   *ReturnStatus 
)
{
    BOOLEAN retSuccess = TRUE;
    UINT8   sts = 0x00;
    UINT8   chk, chksum;
    UINT16  uiTmp;
    UINT16  i, uiModChgIdx=0;
    UINT8 gen5ClientNum = 0x01;

    // Request access.
    do
    {       
        IoWrite8( HCC0_BASE + GEN5_HCC_ACCESS, gen5ClientNum );
        // TODO:  Check whether back-to-back write and read back is okay.
        uiTmp = IoRead8( HCC0_BASE + GEN5_HCC_ACCESS );
    } while( uiTmp != gen5ClientNum );                                          // TODO:  Add timeout handling.

    // Write command packet.
    while( IoRead8( HCC0_BASE + GEN5_HCC_STROBE ) != 0);                       // TODO:  Add timeout handling. 
    uiModChgIdx = (UINT16)(-1);
    if( CommandSize <= 2 )
    {
        IoWrite8( HCC0_BASE + GEN5_HCC_INDEX, 0x00 | GEN5_HCC_INDEX_CBM_MAN8 );
    }
    else
    {
        IoWrite8( HCC0_BASE + GEN5_HCC_INDEX, 0x00 | GEN5_HCC_INDEX_CBM_AUTO32 );
        if( (CommandSize % 4) != 0x03 )
        {
            uiModChgIdx = (CommandSize & 0xFFFC) - 1;
        }
    }
    for( chksum=0, i=0; i<CommandSize; i++ )
    {
        IoWrite8( HCC0_BASE + GEN5_HCC_DATA + (i % 4), CommandPointer[i] );
        chksum ^= CommandPointer[i];
        if( i == uiModChgIdx )
        {
            IoWrite8( HCC0_BASE + GEN5_HCC_INDEX,  (UINT8) ((i+1) | GEN5_HCC_INDEX_CBM_MAN8) );
        }
    }

    // Append checksum byte.
    IoWrite8( HCC0_BASE + GEN5_HCC_DATA + (i % 4), chksum );

    // Perform command strobe.
    IoWrite8( HCC0_BASE + GEN5_HCC_STROBE, gen5ClientNum );

    // Rewind HCC buffer index.
    IoWrite8( HCC0_BASE + GEN5_HCC_INDEX, 0x00 | GEN5_HCC_INDEX_CBM_AUTO32 );

    // Wait for command complete.
    while( IoRead8( HCC0_BASE + GEN5_HCC_STROBE ) != 0);                       // TODO:  Add timeout handling.
        
    // Determine command status.  Note!  It is not necessary to rewind the
    // GEN5_HCC_INDEX here because this is automatically done by the BC before
    // notifying 'command complete'. */
    sts = IoRead8( HCC0_BASE + GEN5_HCC_DATA );
    chksum = sts;
  
    switch( sts & CGBC_STAT_MSK )
    {
        case CGBC_DAT_STAT: 
            if( sts > DataSize )
            {
                sts = DataSize;
            }
            for( i=0; i<sts; i++ )
            {
                DataBuffer[i] = IoRead8( HCC0_BASE + GEN5_HCC_DATA + ((i+1) % 4) );
                chksum ^= DataBuffer[i];
            }
            chk = IoRead8( HCC0_BASE + GEN5_HCC_DATA + ((i+1) % 4) );
            sts = sts & CGBC_DAT_CNT_MSK;
            break;

      case CGBC_RDY_STAT:
          chk = IoRead8( HCC0_BASE + GEN5_HCC_DATA + 1 );
          sts = sts & CGBC_ERR_COD_MSK;
          break;
  
      case CGBC_ERR_STAT:
          chk = IoRead8( HCC0_BASE + GEN5_HCC_DATA + 1 );
          sts = sts & CGBC_ERR_COD_MSK;
          retSuccess = FALSE;    
          break;
  
      default:
          chk = IoRead8( HCC0_BASE + GEN5_HCC_DATA + 1 );
          sts = sts & CGBC_ERR_COD_MSK;
          retSuccess = FALSE;    
          break;
    }

    // Release HCC.
    IoWrite8( HCC0_BASE + GEN5_HCC_ACCESS, gen5ClientNum );

    // Final checksum verification.
    if( (retSuccess == TRUE) && (chksum != chk) )
    {
        retSuccess = FALSE;
    }
      
    // Return board controller command status
    *ReturnStatus = sts;
    return( retSuccess ); 
}
