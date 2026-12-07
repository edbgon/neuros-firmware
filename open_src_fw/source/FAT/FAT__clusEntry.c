/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to read FAT table.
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
#pragma CODE_SECTION(FAT__clusEntry, ".fat_code")
///
/// Function returns FAT cluster entry of specified cluster.
/// 
/// @param Clus
///			cluster number.
/// @return
///			FAT cluster entry.
///
unsigned long FAT__clusEntry(unsigned long Clus, st_FATDISK * pDisk)
{
	unsigned long	entry;
	unsigned long	sector;
#ifndef _FAT_REMOVE_FAT12_SUPPORT
	unsigned long	jj, kk = 0;
#endif
	unsigned short	offset;
	unsigned short  usTmp;

	switch(pDisk->fileSysType)
	{

#ifndef _FAT_REMOVE_FAT12_SUPPORT
		case FAT_12:

			jj = Clus + (Clus/2);	// bytes 

			sector = pDisk->brPhySec + pDisk->rsvdSecCnt + 
				(jj/(pDisk->wordsPerLogSec<<1));
			
			// word offset within the sector 
			offset = (unsigned short)((jj>>1)%pDisk->wordsPerLogSec); 
			jj = FAT__readWord(sector, offset, FALSE, pDisk);

			// To see if cross-sector happens. 
			if(offset == (pDisk->wordsPerLogSec-1) )
			{
				kk = FAT__readWord(sector+1, 0, FALSE, pDisk);
			}
			else
			{
				kk = FAT__readWord(sector, 
						(unsigned short)(offset+1), FALSE, pDisk);
			}

			switch(Clus % 4)
			{
				case 0:
						entry = jj >> 4;

						break;
				case 1:
						entry = ((jj&0xF)<<8) | (kk>>8);

						break;
				case 2:
						entry = ((jj&0xFF)<<4 ) | (kk >> 12);

						break;
				case 3:
						entry = jj & 0xFFF;

						break;					
			}
			break;
#endif // end of _FAT_REMOVE_FAT12_SUPPORT. 

		case FAT_16:

			// For FAT16, there are (Clus) words (or 2*Clus bytes) in the FAT 
			//sector = pDisk->brPhySec + pDisk->rsvdSecCnt + 
			//	(Clus/pDisk->wordsPerLogSec);
			//offset = (unsigned short)(Clus%pDisk->wordsPerLogSec); 
			sector = pDisk->brPhySec + pDisk->rsvdSecCnt + (Clus >> 8);
			offset = (unsigned short)(Clus&0x00ff); 

			// The AND mask here is for safe to work around CCS bug.
			FAT__readFatWord(sector, offset, &usTmp, 1, TRUE, pDisk);
			entry = (unsigned long)usTmp;

			break;

		case FAT_32:

			// For FAT32, there are (2*Clus) words (or 4*Clus bytes) in the FAT
			//sector = pDisk->brPhySec + pDisk->rsvdSecCnt + 
			//	(long)(2*Clus/pDisk->wordsPerLogSec);
			//offset = (unsigned short)((unsigned long)(2*Clus)%pDisk->wordsPerLogSec); 

			sector = pDisk->brPhySec + pDisk->rsvdSecCnt + (Clus>>7);
			offset = (unsigned short)((unsigned long)(Clus<<1)&0x00ff); 

			// read 1st 2-byte of the 32-bit entry
			FAT__readFatWord(sector, offset, (unsigned short *)&entry, 2, TRUE, pDisk );
			entry = ((entry>>16)&0x0ffff)|((entry<<16)&0x0ffff0000);
			break;

		default: SYS_die(FAT__CLUSENTRY);

	}
 
	return entry;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
