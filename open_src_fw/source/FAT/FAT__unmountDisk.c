/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to unmount specified disk.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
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

#pragma CODE_SECTION(FAT__unmountDisk, ".fatinit_code")
///
/// Function unmounts disk to flush.
///
/// @param disk
///			Disk specifier.
/// @return
///			TRUE if successfully unmounted, otherwise FALSE.
///
BOOL FAT__unmountDisk( DISK_ID disk )
{
	st_FATDISK * 	pDisk;
	
	if( DISK_C == disk)
	{
		pDisk = &DiskC;		
	}
	else if( DISK_D == disk )
	{
		pDisk = &DiskD;
	}
	else return FALSE;

	FAT__flush(pDisk);
	
	if(DISK_C == disk) 	return HDD_unmount();
	else 				return NAND_unmount();
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
