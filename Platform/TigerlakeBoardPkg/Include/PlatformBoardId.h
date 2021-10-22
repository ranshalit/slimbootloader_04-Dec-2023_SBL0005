/** @file
Defines Platform BoardIds

  Copyright (c) 2011 - 2020, Intel Corporation. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef _PLATFORM_BOARD_ID_H_
#define _PLATFORM_BOARD_ID_H_

#define FlavorMobile                        0x1
#define FlavorDesktop                       0x2


// TigerLake Board Id 0x01
#define BoardIdTglUDdr4                   0x01
#define BomIdTglUDdr4Main                 0x00


// TigerLake Board Id 0x03
#define BoardIdTglULp4Type4               0x03

// TigerLake Board Id 0x04
#define BoardIdTglUpxi11                  0x04

// TigerLake Board Id 0x0A
#define BomIdTglUDdr4Main                 0x00

// TigerLake Board Id 0x0B
#define BomIdTglUDdr4Main                 0x00

// Congatec Board IDs (must be < 0x20)				//MOD000
#define	BoardIdTglCgTCTL					0x10
#define BoardIdTglCgTCTO					0x11

#define BoardIdTglCgGATL					0x14

#define BoardIdTglCgTSTL					0x18

#define BoardIdTglCgGBTL					0x1C

#define BoardIdTglHDdr4SODimm             0x21
#define BoardIdTglULp4Gcs                 0x15

#endif
