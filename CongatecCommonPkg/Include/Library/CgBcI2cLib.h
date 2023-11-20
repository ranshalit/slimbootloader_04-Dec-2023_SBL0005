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

#ifndef _CG_BC_I2C_LIB_
#define _CG_BC_I2C_LIB_

#include <CongatecBoardController.h>

BOOLEAN CgI2cReadByteProtocol(IN UINT8 Bus, IN UINT8 Address, IN UINT8 Index, OUT UINT8 *Buffer);
BOOLEAN CgI2cReadBlockProtocol16(IN UINT8  Bus, IN UINT8 Address, IN UINT16 Index, IN UINT8 Count, OUT UINT8 *Buffer);
BOOLEAN CgI2cReadBlockProtocol(IN UINT8 Bus, IN UINT8 Address, IN UINT8 Index, IN UINT8 Count, OUT UINT8 *Buffer);
BOOLEAN CgI2cWriteBlockProtocol(IN UINT8 Bus, IN UINT8 Address, IN UINT8 Index, IN UINT8 Count, OUT UINT8 *Buffer);

#endif
