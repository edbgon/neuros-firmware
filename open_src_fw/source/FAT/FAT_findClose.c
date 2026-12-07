/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to close the FAT find operation.
///
/// <B>REVISION</B>
/// @li 10/15/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_FATFIND 		FATfindObj[];
extern st_FATDIRENT 	FATentryObj[];
extern st_FATDIRSEARCH 	FATcontrolObj[];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__findClose, ".fat_code")
///
/// Function releases find cotrol objects. 
///
/// @param handle
///			FAT find object handle.
///
void FAT__findClose( long handle )
{
	FATfindObj[handle]._pCtl = NULL;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
