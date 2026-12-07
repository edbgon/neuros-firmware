/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to close file object.
///
/// <B>REVISION</B>
/// @li 10/20/2003 M.GAO	<br>
///     Initial creation.
/// @li 11/12/2003 M.GAO	<br>
///		Added runtime file handle ID supprot.
/// @li 03/08/2004 M.GAO	<br>
///		Do not modify file size field.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_fclose, ".fat_code")
///
/// Function closes file and flushes disk.
///
/// @param file
///			File pointer.
/// @return
///			TRUE if successfully closed file object, otherwise FALSE.
///
BOOL FAT_fclose(File * file )
{
	FOPEN_MODE		mode = file->mode;
	unsigned short 	tmpClusHi, tmpClusLo, tmpSizeHi, tmpSizeLo;
	st_FATDISK * 	pDisk = file->pDisk;
	unsigned long	phySec;
	unsigned short 	wordOffset;

	if(FALSE == FAT__isHdlValid(file)) return FALSE;

	if( (wb==mode)||(ab==mode)||(r_b==mode) )
	{
		unsigned long size = file->size<<1;
		
		// Byte-swap to match "PC endian"
		tmpClusHi = (unsigned short)((file->startClus >>16) & 0x0000FFFF);
		tmpClusHi = ((tmpClusHi<<8) & 0xFF00) | ((tmpClusHi>>8) & 0x00FF);
	
		tmpClusLo = (unsigned short)(file->startClus & 0x0000FFFF);
		tmpClusLo = ((tmpClusLo<<8) & 0xFF00) | ((tmpClusLo>>8) & 0x00FF);
	
		tmpSizeHi = (unsigned short)((size >>16) & 0x0000FFFF);
		tmpSizeHi = ((tmpSizeHi<<8) & 0xFF00) | ((tmpSizeHi>>8) & 0x00FF);
	
		tmpSizeLo = (unsigned short)((size) & 0x0000FFFF);
		tmpSizeLo = ((tmpSizeLo<<8) & 0xFF00) | ((tmpSizeLo>>8) & 0x00FF);

		// Update dir entry.
		phySec 		= file->dirEntphySec;
		wordOffset 	= file->dirEntwordOffset;
				
		// start cluster low.
		FAT__writeWord(phySec, (unsigned short)(wordOffset + 13), &tmpClusLo, 1, pDisk);
				
		// start cluster high.
		FAT__writeWord(phySec, (unsigned short)(wordOffset + 10), &tmpClusHi, 1, pDisk);

		// size LOW 
		FAT__writeWord(phySec, (unsigned short)(wordOffset + 14), &tmpSizeLo, 1, pDisk);

		// size HIGH 
		FAT__writeWord(phySec, (unsigned short)(wordOffset + 15), &tmpSizeHi, 1, pDisk);

		// check to minimize the fragmentation.
		if( (file->curClus < file->nxtBroknClus)&&(file->curClus < pDisk->minAvlblClus) )
		{
			pDisk->minAvlblClus = file->curClus;
		}
		
		// Update FAT table.
		FAT__fflush(file);
		
		if(file->size == 0)
		{
			// To support zero-sized file.
			FAT__updateCopyOfFAT(file->startUpdtClus, pDisk->EOC, 1, 0, pDisk);
		}
		
		// We are now done with the preallocated clusters, really don't have to clear
		// this flag, just to make code clean. Upon closing, file flag shall be all
		// cleared.
		file->flag &= ~FILE_CLUS_PREALLOCATED;
		                           
		FAT__updateSecondCopyOfFAT(file->startUpdtClus, pDisk);
	}

	FAT__flush(pDisk);

	if((wb==mode)||(ab==mode)||(r_b==mode))
	{
		pDisk->wrFileNum--;
		if( 0 == pDisk->wrFileNum )
		{
			pDisk->newStartSrchClus = (file->curClus<pDisk->minAvlblClus)? 
										file->curClus:pDisk->minAvlblClus;
			pDisk->minAvlblClus 	= pDisk->maxClus;
		}
	}
	
	FAT__releaseHdlID(file);
	
	if(file->flag & FILE_OBJ_ALLOCATED)	free(file);
	
	return TRUE;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
