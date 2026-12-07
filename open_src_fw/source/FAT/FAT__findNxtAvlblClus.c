/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to find next available cluster.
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

#pragma CODE_SECTION(FAT__findNxtAvlblClus, ".fat_code")
///
/// Function finds next available clusters.
///
/// @param pClus 
///			the beginning cluster of free consecutive clusters that have been found.
/// @param count
///			the max number of free consecutive cluster to be found.
/// @return
///			how many free consecutive clusters have found. 
///
unsigned short FAT__findNxtAvlblClus(	unsigned long * 	pClus,
									 	unsigned short 		count,
									 	st_FATDISK *		pDisk)
{
	unsigned short	usNum = 0;
	BOOL			bStartSet = FALSE;
	unsigned long 	startClus = pDisk->newStartSrchClus; 
	unsigned long 	endClus;

	*pClus = 0;

	// if haven't rollover yet, find until last cluster (maxClus)
	// if already rollover, find until pStart.
	if ( pDisk->flag & DISK_CLUS_SEARCH_ROLLOVER )
		endClus = pDisk->oldStartSrchClus;
	else
		endClus = pDisk->maxClus;
		

	while(usNum < count)
	{	
		if(startClus >= endClus)
		{
			// has searched to the end, still no free entry found
			if(	(bStartSet == FALSE) && (!(pDisk->flag & DISK_CLUS_SEARCH_ROLLOVER))	 )
			{
				startClus 				= FAT_FIRSTCLUS;
				endClus 				= pDisk->oldStartSrchClus;
				pDisk->flag 		   |= DISK_CLUS_SEARCH_ROLLOVER;
			}
			else break; // no free ones or at least one found already.
		}

		if(FAT__clusEntry(startClus, pDisk) == 0)
		{
			// cluster FAT entry = 0, the cluster is free
			if(bStartSet == FALSE) 
			{
				*pClus = startClus;
				bStartSet = TRUE;
			}

			startClus++;
			usNum++;	// count the number of free entry found
		}
		else if(bStartSet == FALSE)
		{
			// keep searching the next free entry in FAT
			startClus++;
		}
		else break; // Cluster broken, return.
	}

	pDisk->newStartSrchClus = startClus;
	
	return usNum;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
