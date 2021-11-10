// 
// Copyright (c) 2021 congatec AG
//
// This file contains proprietary and confidential information.
// All rights reserved.
//
// Contents: Congatec Board Controller Command Library
//
//**********************************************************************
#ifndef _CG_BC_COMMAND_LIB_H_
#define _CG_BC_COMMAND_LIB_H_

#include <CongatecBoardController.h>

BOOLEAN CongatecBoardControllerCommand
(
    IN UINT8    *CommandPointer,
    IN UINT8    CommandSize,
    OUT UINT8   *DataBuffer,
    IN UINT8    DataSize,
    OUT UINT8   *ReturnStatus 
);

#endif //_CG_BC_COMMAND_LIB_H_
