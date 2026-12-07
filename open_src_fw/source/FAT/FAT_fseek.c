/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to seek in a file.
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
#pragma CODE_SECTION(FAT_fseek, ".fat_code")
///
/// Function seeks in file.
///
/// @param file
///			File pointer.
/// @param len
///			Seek offset.
/// @param eMod
///			Seek mode.
/// @return
///			TRUE if successfully reset file pointer, otherwise FALSE.
///
BOOL FAT_fseek( File * file, long len, SEEK_MODE eMod )
{
	FOPEN_MODE 		mode = 	file->mode;

	// Seek operation is only valid under "rb" and "r_b" mode. 
	if( (mode != rb ) && ( mode != r_b) ) return FALSE;

	if(file->flag & FILE_FAT_FLUSH_PENDING)
	{
		if(FAT__fflush(file) == FALSE) return FALSE;
	}
	
	return FAT__fseek(file, len, eMod);
}
	
#define mode_rb(f)	((f)->mode == rb)

#pragma CODE_SECTION(FAT__fseek, ".fat_code")
///
/// Function seeks in file, assuming file is seekable.
///
/// @param file
///			File pointer.
/// @param len
///			Seek offset.
/// @param eMod
///			Seek mode.
/// @return
///			TRUE if successfully reset file pointer, otherwise FALSE.
///
BOOL FAT__fseek( File * file, long len, SEEK_MODE eMod )
{
	st_FATDISK *	pDisk = file->pDisk;
	unsigned long	size = 	file->size;
	unsigned long	ptr = 	file->ptr;
	unsigned long 	length;
	unsigned long	ulTmp;
	
	switch ( eMod )
	{
		case SEEK_HEAD:
			if ( (len > (long)size) || (len < 0 ) ) return FALSE;
			length = len;

			break;

		case SEEK_MID:
			if ( (((long)ptr + len) > size) || (((long)ptr + len) < 0 ) ) return FALSE;
			length = ptr + len;

			break;

		case SEEK_TAIL:
			if ( ((len + (long)size) < 0)|| (len > 0 ) ) return FALSE;
			length = size + len;

			break;
		default: return FALSE;
	}	
	
	// bobris (ROADMAP item 14): seek by whole clusters instead of one
	// sector per loop pass (a jump into a 10 MB file used to loop ~20000
	// times), and carry on from the current position when seeking forward
	// in a read-only file, so the chain is only walked from the cluster
	// we're in. The resulting state is the same as the old sector loop's:
	// rr words into the cluster, where rr is 1..wpc (a position on a cluster
	// boundary stays "at the end" of the previous cluster, so the cluster
	// after it is only looked up when it is read) or 0 at the file start.
	{
		unsigned long	wpc = ((unsigned long)pDisk->secPerClus) << 8;
		unsigned long	base;		// file position of curClus' first word
		unsigned long	n, avail, rr;

		base = ptr - ((((unsigned long)file->curSecOffsetInClus) << 8) +
					  file->curWordOffsetInSec);
		if( (mode_rb(file)) && (length >= ptr) && (base <= ptr) && (0 != file->curClus) )
		{
			rr = length - base;
		}
		else
		{
			ulTmp				= file->startClus;
			file->curClus 		= ulTmp;
			file->preBroknClus 	= ulTmp;
			file->nxtBroknClus 	= ulTmp;
			rr = length;
		}
		
		n = (0 == rr)? 0 : (rr - 1) / wpc;	// clusters to step over
		rr -= n * wpc;
		while(n)
		{
			avail = file->nxtBroknClus - file->curClus;
			if(n <= avail)
			{
				file->curClus += n;
				break;
			}
			n -= avail + 1;
			ulTmp = FAT__clusEntry(file->nxtBroknClus, pDisk);
			if(ulTmp == 0L) return FALSE;
			file->curClus 		= ulTmp;
			file->preBroknClus 	= ulTmp;
			file->nxtBroknClus 	= ulTmp + FAT__findNxtOcupdClus(ulTmp, pDisk); 
		}
		file->curSecOffsetInClus = (unsigned short)(rr >> 8);
		file->curWordOffsetInSec = (unsigned short)(rr & 0xFF);
		file->curPhySec = FAT__calcPhySecOfClus(file->curClus, pDisk) + 
						  file->curSecOffsetInClus;
		file->ptr = length;
		return TRUE;
	}
}
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
