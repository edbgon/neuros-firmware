/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module calculate starting physical sector of given cluster.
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
#pragma CODE_SECTION(FAT__calcPhySecOfClus, ".fat_code")
///
/// Function returns starting physical sector of given cluster.
///
/// @param clus
///			cluster number.
/// @param pDisk
///			Disk structure pointer.
/// @return
///			Starting physical sector number.
///
unsigned long FAT__calcPhySecOfClus( 	unsigned long 	clus,
										st_FATDISK *	pDisk )
{	
	unsigned long sec;

	FAT_assert( clus <= pDisk->maxClus, FAT__CALCPHYSECOFCLUS );
	
	sec = (unsigned long)(clus - 2)*pDisk->secPerClus + 
			pDisk->dataStartSec + pDisk->brPhySec;
	
	return sec;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
