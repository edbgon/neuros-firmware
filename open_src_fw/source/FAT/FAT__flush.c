/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to flush specified disk.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/01/2004 M.GAO	<br>
///		Added code to monitor free cluster number change.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__flush, ".fat_code")
///
/// Function flushes the specified disk.
///
/// @param disk
///			Disk structure pointer.
/// @return
///			TRUE if successfully flushed, otherwise FALSE.
///
BOOL FAT__flush(st_FATDISK * pDisk)
{
	unsigned short	usTmp;
	unsigned long	sec, ulTmp;
	BOOL            ret = TRUE;

	if ( (FAT_32 == pDisk->fileSysType)&&(pDisk->oldFreeClusNum != pDisk->freeClusNum) )
	{
		sec = pDisk->fsInfoSec;
		
		/** update freeClusNum to Fat table **/
		ulTmp = pDisk->freeClusNum;
		usTmp = (unsigned short)(((ulTmp & 0x000000FF)<<8)|
								((ulTmp>>8) & 0x000000FF));
								
		FAT__writeWord( sec, 488>>1, &usTmp, 1, pDisk);

		usTmp = (unsigned short)(((ulTmp>>8)&0x0000FF00)|
								((ulTmp>>24) & 0x000000FF));
								
		FAT__writeWord( sec, 490>>1, &usTmp, 1, pDisk);

								   
		/* FSI_Nxt_Free */
		ulTmp = pDisk->newStartSrchClus;
		usTmp = (unsigned short)(((ulTmp & 0x000000FF)<<8)|
								((ulTmp>>8) & 0x000000FF));
								
		FAT__writeWord( sec, 492>>1, &usTmp, 1, pDisk);

		usTmp = (unsigned short)(((ulTmp>> 8) & 0x0000FF00) |
								((ulTmp>>24) & 0x000000FF));
								
		FAT__writeWord( sec, 494>>1, &usTmp, 1, pDisk);
		
		pDisk->oldFreeClusNum = pDisk->freeClusNum;
	}
		
	if( pDisk->flag & DISK_FATWRITE_PENDING )
	{
			ret = pDisk->writeSec(	pDisk->curActvFatPhySec, 
										pDisk->fatSecBuf, 
										FALSE);
			pDisk->flag &= ~DISK_FATWRITE_PENDING;
	}

	if( (pDisk->flag&DISK_WRITE_PENDING) && (ret == TRUE) )
	{
			ret = pDisk->writeSec(	pDisk->curActvPhySec, 
										pDisk->secBuf, 
										FALSE);
			pDisk->flag &= ~DISK_WRITE_PENDING;
	}

	return ret;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
