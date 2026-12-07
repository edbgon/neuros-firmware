/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to write to a file.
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
#pragma CODE_SECTION(FAT_fwrite, ".fat_code")
///
/// Function writes to file and return number of written words. 
///
/// @param file
///			File pointer.
/// @param pBuf
///			Data buffer.
/// @param len
///			Data length in words.
/// @return
///			Number of words written, -1 indicates error.
///
short FAT_fwrite(File * file, unsigned short * pBuf, short len )
{
	unsigned short		ii;
	unsigned short		wordOffset;
	short				length = len;
	st_FATDISK *		pDisk = file->pDisk;
	FOPEN_MODE			mode;
	unsigned long		ulTmp;

	mode = file->mode;
	if( ((mode != wb)&&(mode != r_b)&&(mode!= ab))||(file->flag&FILE_DISK_FULL) ) return 0;

	// check if file length over 4G limit.
	if ( file->ptr > 0x80000000L ) return 0;

	file->flag |= FILE_FAT_FLUSH_PENDING;
	
	while(1)
	{
		if(file->curSecOffsetInClus >= pDisk->secPerClus)
		{
			// Cross cluster boundary. 
			file->curSecOffsetInClus = 0;
			file->curWordOffsetInSec = 0;

			if( (mode == r_b) && (file->ptr < file->flushedSize) )
			{
				// No preallocation needed at this time.
			}
			else
			{
				if( file->curClus == file->centClus )
				{
					if(file->flag & FILE_FLUSH_BROKNCLUS_PENDING)
					{
						file->flag &= ~FILE_FLUSH_BROKNCLUS_PENDING;

						FAT__updateCopyOfFAT(	file->nxtPreBroknClus,
												file->preBroknClus, 
												1,
												0,
												pDisk);
					}

					if( !(file->flag&FILE_CLUS_PREALLOCATED) )
					{
						// Preallocate next available clusters.
						file->preAllocatedClusNum = 
							FAT__findNxtAvlblClus(	&file->nxtPreBroknClus,
													pDisk->maxFndClus,
													pDisk);
						file->flag |= FILE_CLUS_PREALLOCATED;
					}
				}
			}
				
			if(file->curClus < file->nxtBroknClus )	file->curClus++;
			else 
			{
				if( (mode == r_b) && (file->ptr < file->flushedSize) )
				{
					file->preBroknClus = FAT__clusEntry(file->nxtBroknClus, pDisk);
					
					// Note that at least one cluster has been found here, even
					// this is the last available cluster in file.
					file->preAllocatedClusNum = 
							FAT__findNxtOcupdClus(	file->preBroknClus, pDisk) + 1;
				}
				else
				{
					// Update FAT table
					FAT__updateCopyOfFAT(	file->preBroknClus, 
											file->preBroknClus+1,
											(unsigned short)(file->curClus - file->preBroknClus),
											0,
											pDisk );

					// Normally, this flag should have been set before coming here. 
					// But there are cases that it is not set yet, for example, in r_b mode,
					// seek to the end of file before any writing happens.
					if( !(file->flag&FILE_CLUS_PREALLOCATED) )
					{
						// Preallocate next available clusters.
						file->preAllocatedClusNum = 
							FAT__findNxtAvlblClus(	&file->nxtPreBroknClus,
													pDisk->maxFndClus,
													pDisk);
						file->flag |= FILE_CLUS_PREALLOCATED;
					}

					if( file->preAllocatedClusNum == 0 )
					{
						// Disk Full!
						
						// clusters from preBroknClus to curClus have been 
						// updated to FAT already.
						file->preBroknClus = file->curClus;
						file->flag |= FILE_DISK_FULL;

						file->size = file->ptr;
						return (len-length);
					}
						
					file->preBroknClus = file->nxtPreBroknClus;
							
					// Remember that file->nxtBroknClus has not been flushed yet. 
					file->flag |= FILE_FLUSH_BROKNCLUS_PENDING;
							
					// Remember which cluster needs to be flushed.
					file->nxtPreBroknClus = file->nxtBroknClus;							
					file->flag &= ~FILE_CLUS_PREALLOCATED;		
				}
					
				ulTmp				= file->preBroknClus;
				file->curClus 		= ulTmp;
				file->nxtBroknClus  = ulTmp + file->preAllocatedClusNum - 1;
				file->centClus		= ulTmp + file->preAllocatedClusNum/2;
				file->curPhySec = FAT__calcPhySecOfClus(ulTmp, pDisk);
			}				
		}
	
		wordOffset = file->curWordOffsetInSec;
		
		if( (wordOffset != 0)||(length < 256) )
		{
			ii = 256-wordOffset;
			if( ii >= length )	ii = (unsigned short)length;	
			
			FAT__writeWord(file->curPhySec, wordOffset, pBuf, ii, pDisk);
			
			file->curWordOffsetInSec 	+= ii;
			pBuf					 	+= ii;
	
			if(file->curWordOffsetInSec == 256)
			{		
				file->curWordOffsetInSec = 0;	
				file->curPhySec++;			
				file->curSecOffsetInClus++;
			}
			
			if(length == ii)
			{	
				file->ptr += len;
				
				// Check to update file size.
				if(mode == r_b)
				{
					if(file->ptr > file->flushedSize) file->size = file->ptr;
				}
				else file->size = file->ptr;
								
				return len;
			}
			else length -= ii;	
		}
		
		else
		{
			// bobris: write the whole-sector run up to the end of this cluster
			// with one multi-sector command, where the disk supports it
			// (mirrors FAT_fread).
			unsigned short	nSec = (unsigned short)length >> 8;
			unsigned short	left = pDisk->secPerClus - file->curSecOffsetInClus;
			if(nSec > left) nSec = left;
			if(nSec > 32)	nSec = 32;

			if( (nSec > 1) && (pDisk->writeSecs != 0) )
			{
				pDisk->writeSecs(file->curPhySec, nSec, pBuf);
			}
			else
			{
				nSec = 1;
				pDisk->writeSec(file->curPhySec, pBuf, FALSE);
			}

			pBuf += (unsigned short)nSec << 8;
			length -= (short)(nSec << 8);

			file->curPhySec += nSec;
			file->curSecOffsetInClus += nSec;
				
			if(length == 0)
			{				
				file->ptr += len;
				
				// Check to update file size.
				if(mode == r_b)
				{
					if(file->ptr > file->flushedSize) file->size = file->ptr;
				}
				else file->size = file->ptr;
				
			 	return len;
			}		
		}				
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
