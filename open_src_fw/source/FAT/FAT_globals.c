/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module defines all FAT globals.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
st_FATDISK	DiskC;
st_FATDISK	DiskD;

const char  strDISKD[] = "D:/";
const char  strDISKC[] = "C:/";
const char 	strDOT[]   = ".";		
const char 	strDOTDOT[]= "..";

st_FATFIND 		FATfindObj[MAX_CONCURRENT_FIND];
st_FATDIRENT 	FATentryObj[MAX_CONCURRENT_FIND];
st_FATDIRSEARCH FATcontrolObj[MAX_CONCURRENT_FIND];

st_CURWORKDIR sysWORKDIR[MAX_CONCURRENT_WORKDIR];
st_WORKDIRREG workdirREG[MAX_CONCURRENT_WORKDIR];

/*-- FUNCTIONS --------------------------------------------------------------*/

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
