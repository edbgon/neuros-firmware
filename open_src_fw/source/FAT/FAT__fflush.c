/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to flush specified file.
///
/// <B>REVISION</B>
/// @li 10/20/2003 M.GAO	<br>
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
#pragma CODE_SECTION(FAT__fflush, ".fat_code")
///
/// Function flushes specified file.
/// @param file
///			File to be flushed.
/// @return
///			TRUE if file successfully flushed, otherwise FALSE.
///
BOOL FAT__fflush(File * file)
{
	unsigned long 	ulTmp1, ulTmp2;
	st_FATDISK *	pDisk = file->pDisk;
	
	if(file->flushedSize < file->ptr)
	{
		// Update FAT table.
		if(file->flag & FILE_FLUSH_BROKNCLUS_PENDING)
		{
			file->flag &= ~FILE_FLUSH_BROKNCLUS_PENDING;
			FAT__updateCopyOfFAT(file->nxtPreBroknClus, file->preBroknClus, 1, 0, pDisk);
		}
			
		ulTmp1 = file->preBroknClus;
		ulTmp2 = file->curClus;
		
		FAT__updateCopyOfFAT( ulTmp1, ulTmp1+1,(unsigned short)(ulTmp2-ulTmp1), 0, pDisk);
		FAT__updateCopyOfFAT( ulTmp2, pDisk->EOC, 1, 0, pDisk);

		file->nxtBroknClus = ulTmp2;
		file->preBroknClus = ulTmp2;
		file->flushedSize = file->size;
	}

	file->flag &= ~FILE_FAT_FLUSH_PENDING;
	
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
