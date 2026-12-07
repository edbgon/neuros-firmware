/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to find next occupied cluster.
///
/// <B>REVISION</B>
/// @li 10/18/2003 M.GAO	<br>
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
#pragma CODE_SECTION(FAT__findNxtOcupdClus, ".fat_code")
/// 
/// Function finds next occupied clusters from FAT.
/// @param startClus 
///			the beginning of cluster to start searching consecutive occupied 
///			cluster.
/// @param pDisk
///			Active disk data pointer.
/// @return
///			The occupied clusters that have been found, excluding the startClus.
///
unsigned short FAT__findNxtOcupdClus(unsigned long startClus, st_FATDISK * pDisk)
{
	unsigned short	usNum = 0;
	unsigned short 	maxFndClus 	= pDisk->maxFndClus;
	unsigned long	EOC 		= pDisk->EOC;
	unsigned long	clus;

	while(1)
	{
		clus = FAT__clusEntry(startClus, pDisk);
		if( (clus == 0)||(clus>=EOC) ) break;

		startClus++;
		if(clus == startClus) 
		{
			usNum++;
			if(usNum >= maxFndClus) 	break;
		}
		else break;
	}

	return usNum;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
