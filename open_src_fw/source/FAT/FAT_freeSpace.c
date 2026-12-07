/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages disk free space.
///
/// <B>REVISION</B>
/// @li 01/02/2004 M.GAO	<br>
///     Initial creation.
/// @li 06/09/2004 M.GAO	<br>
///		Total disk space shall be counted based on total cluster number.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(FAT_freeSpace, ".sram0_resident")
/// 
/// Function returns disk free space.
///
/// @param disk
///			Disk specifier.
/// @return
///			Current disk free space in kilo(1024) bytes.
///
ULONG FAT_freeSpace(DISK_ID disk)
{
	if(DISK_D == disk)
	{
		return((unsigned long)FAT__freeClusNum(DISK_D)*DiskD.secPerClus>>1);
	}
	
	return(DiskC.freeClusNum*DiskC.secPerClus>>1);
}

#pragma CODE_SECTION(FAT_totalSpace, ".sram0_resident")
/// 
/// Function returns total disk space.
///
/// @param disk
///			Disk specifier.
/// @return
///			Total disk space in kilo(1024) bytes.
///
ULONG FAT_totalSpace(DISK_ID disk)
{
	st_FATDISK *	pDisk;
	
	pDisk = (DISK_D == disk)? &DiskD: &DiskC;

	return(pDisk->maxClus*pDisk->secPerClus>>1);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
