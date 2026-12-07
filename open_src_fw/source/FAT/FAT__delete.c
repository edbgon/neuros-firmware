/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to delete the directory entry.
///
/// <B>REVISION</B>
/// @li 10/17/2003 M.GAO	<br>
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
#pragma CODE_SECTION(FAT__delete, ".fat_code")
///
/// Function deletes specified file/dir under the given directory. If 
/// a directory is chosen to be deleted, it is the caller's responsiblity 
/// to make sure that the directory is empty. 
///
/// @param pOwnerDir
///			Dir/file's Owner working directory.
/// @return
///			TRUE if entry is successfully deleted, otherwise FALSE.
///
BOOL FAT__delete(st_FATFILEINFO * pInfo, st_CURWORKDIR * pOwnerDir )
{
#if 0
	unsigned long	entry;
	short			ii,jj;
	unsigned long	entbuf[256];
	unsigned long * pL;
#endif
	unsigned long	clus;
	unsigned long	sec;
	unsigned long	secOffset;
	unsigned short	wordOffset;
	unsigned short	word;
	unsigned short	numLFN;
	st_FATDISK *	pDisk = pOwnerDir->pDisk;
	
	numLFN = pInfo->numLFN;
	clus = pInfo->fstLFNclus;
	sec = pInfo->fstLFNphySec;
	secOffset = pInfo->fstLFNsecOffset;
	wordOffset = pInfo->fstLFNwordOffset;
			
	while(1)
	{
		// Delete LFN/sname entries.
		FAT__readWord(sec, wordOffset, &word, 1, FALSE, pDisk);
		word &= 0x00FF;
		word |= 0xE500;
		
		FAT__writeWord(sec, wordOffset, &word, 1, pDisk);

		if(numLFN)
		{
			numLFN--;

			wordOffset += 16;
			if(wordOffset >= 256)
			{
				// Cross sector. 
				wordOffset -= 256;		
				sec++;
				secOffset++;
				if(secOffset >= pDisk->secPerClus)
				{
					// Cross cluster.
					secOffset = 0;
					
					if( (pOwnerDir->bIsRoot != TRUE)||(pOwnerDir->pDisk->fileSysType == FAT_32) )
					{
						// Only look up FAT if owner is NOT root or it is FAT-32.
						clus = FAT__clusEntry(clus, pDisk);
						sec =  FAT__calcPhySecOfClus(clus, pDisk);
					}
				}
			}
		}
		else	break;

	}

	// No cluster associated with '.' and '..' entry.
	if( (strcmp((const char *)pInfo->lname, strDOT) == 0) || 
		(strcmp((const char *)pInfo->lname, strDOTDOT) == 0) ) return TRUE;

	// Release FAT table.
	return FAT__releaseClus(pInfo->startClus, pDisk);

}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
