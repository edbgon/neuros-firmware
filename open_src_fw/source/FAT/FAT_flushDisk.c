/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to flush FAT disk interface.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_flushDisk, ".fat_code")
/// 
/// Function flushes the FAT disk and makes all change final.
/// 
/// @param disk
///			Disk ID.
/// @return
///			TRUE if successfully flushed, otherwise FALSE.
///
BOOL FAT_flushDisk( DISK_ID disk )
{
	if(disk == DISK_D)
	{
		if(FAT__flush(&DiskD) == TRUE)
		{
			return NAND_flush();
		}
	}
	else
	{
		if(FAT__flush(&DiskC) == TRUE)
		{
			return HDD_flush();
		}
	}
		
	return FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
