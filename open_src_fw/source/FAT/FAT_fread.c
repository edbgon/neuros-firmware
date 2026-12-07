/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to read from a file.
///
/// <B>REVISION</B>
/// @li 10/20/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/05/2004 M.GAO	<br>
///		Abort if FAT is detected to be corrupted.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_fread, ".fat_code")
///
/// Function read file and return number of read words. If returned length is 
/// not equal to specified length, it is either due to end of file or disk
/// operation error. It is the caller's responsibility to handle any errors.
///
/// @param file
///			File pointer.
/// @param pBuf
///			Data buffer.
/// @param len
///			Data length in words.
/// @return
///			Number of words read.
///
short FAT_fread(File * file, unsigned short * pBuf, short len )
{
	unsigned short		ii;
	short				length;
	st_FATDISK *		pDisk 	= file->pDisk;
	unsigned short 		wordOffset;
	unsigned long		ulTmp;
	unsigned long		size 	= file->size;
	unsigned long		ptr		= file->ptr;

	ii = file->mode;	
	if( ((ii != rb)&&(ii != r_b))||(ptr >= size) ) return 0;

	if(ii == r_b)
	{
		if(file->flag & FILE_FAT_FLUSH_PENDING)
		{
			if(FAT__fflush(file) == FALSE) return -1;
		}
	}

	size 	= file->size;
	ptr 	= file->ptr;

	if(len >= (long)(size - ptr)) len = (short)(size - ptr);
	length = len;
	
	while(1)
	{
		if(file->curSecOffsetInClus >= pDisk->secPerClus)
		{
			// Cross cluster boundary.
			file->curSecOffsetInClus = 0;
			file->curWordOffsetInSec = 0;
			
			if(file->curClus < file->nxtBroknClus )	file->curClus++;
			else
			{
				ulTmp 				= FAT__clusEntry(file->nxtBroknClus, pDisk);
				if(0L == ulTmp) 	
				{
					file->ptr += (len-length);
					file->curSecOffsetInClus = pDisk->secPerClus;
					return(len - length);
				}
				
				file->curClus 		= ulTmp;
				file->preBroknClus 	= ulTmp;

				file->nxtBroknClus  = ulTmp + FAT__findNxtOcupdClus(ulTmp, pDisk);
				file->curPhySec 	= FAT__calcPhySecOfClus(ulTmp, pDisk);
			}				
		}
		
		wordOffset = file->curWordOffsetInSec;
		
		if( (wordOffset != 0)||(length < 256) )
		{
			ii = 256-wordOffset;
			if( ii >= length )	ii = (unsigned short)length;	
			
			FAT__readWord(file->curPhySec, wordOffset, pBuf, ii, FALSE, pDisk);
			
			file->curWordOffsetInSec += ii;
			pBuf					 += ii;
	
			if(file->curWordOffsetInSec == 256)
			{		
				file->curWordOffsetInSec = 0;	
				file->curPhySec++;			
				file->curSecOffsetInClus++;
			}
			
			if(length == ii)
			{	
				file->ptr += len;
				return len;
			}
			else length -= ii;	
		}

		else
		{		
			// bobris: read the whole-sector run up to the end of this cluster
			// with one multi-sector command, where the disk supports it.
			unsigned short	nSec = (unsigned short)length >> 8;
			unsigned short	left = pDisk->secPerClus - file->curSecOffsetInClus;
			if(nSec > left) nSec = left;
			if(nSec > 32)	nSec = 32;

			if( (nSec > 1) && (pDisk->readSecs != 0) )
			{
				pDisk->readSecs(file->curPhySec, nSec, pBuf);
			}
			else
			{
				nSec = 1;
				pDisk->readSec(file->curPhySec, pBuf, FALSE);
			}

			pBuf += (unsigned short)nSec << 8;
			length -= (short)(nSec << 8);

			file->curPhySec += nSec;
			file->curSecOffsetInClus += nSec;
				
			if(length == 0)
			{				
				file->ptr += len;
			 	return len;
			}		
		}	
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
