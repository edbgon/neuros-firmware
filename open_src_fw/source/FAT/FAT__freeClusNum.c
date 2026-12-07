/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides functions to return disk free cluster number.
///
/// <B>REVISION</B>
/// @li 10/08/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/19/2004 M.GAO	<br>
/// 	More check on sector size before reporting memory allocation error.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__freeClusNum, ".fat_code")
/// 
/// Function returns the free cluster number of the specified disk. 
/// @param disk
///				Disk ID.
/// @return
///				Free cluster number.
///
unsigned long FAT__freeClusNum(DISK_ID 	disk)
{
	unsigned short 		ii, usTmp;
	unsigned short	* 	pBuf, * pBufStart;

	unsigned long 		fatStartPhySec, fatEndPhySec;
	unsigned long 		fatCurrentPhySec;
	unsigned long 		usedClusCnt = 0;
	st_FATDISK *		pDisk;
	unsigned long 		frClus;
	
#ifndef _FAT_REMOVE_FAT12_SUPPORT
	unsigned long 		jj, kk, entry, savedLastWord, sector;
	unsigned short 		offset;
	unsigned long 		Clus = 2;
	BOOL 				bFourBitsSaved = FALSE;
#endif
	
	pDisk = (DISK_C == disk)? &DiskC : &DiskD;
	
	if ( FAT_32 == pDisk->fileSysType )
	{		
		// lookup FSInfo Sector to get disk free space
		FAT__readWord( pDisk->fsInfoSec, 488>>1, &usTmp, 1, TRUE, pDisk);
		frClus = (unsigned long)usTmp;
		FAT__readWord( pDisk->fsInfoSec, 490>>1, &usTmp, 1, TRUE, pDisk);
		frClus |= (unsigned long)usTmp << 16;
		
		if ( frClus < pDisk->maxClus ) 
		{
			// if it larger than maxClus, then it has to go thru whole fat table.
			return frClus;
		}
	}

	// Start sector number of FAT itself
	fatStartPhySec = pDisk->brPhySec + pDisk->rsvdSecCnt;	
	fatEndPhySec = fatStartPhySec + (pDisk->FATsz16_32) - 1;

	fatCurrentPhySec = fatStartPhySec;
	
	// Assuming logical sector always has a size of 512bytes.
	if(pDisk->wordsPerLogSec != 256) return 0xffffffff;
	
	if ( (pBufStart = (unsigned short *)malloc(pDisk->wordsPerLogSec*sizeof(short))) == NULL )
		// Out of memory, fatal error.
		SYS_die(FAT__FREECLUSNUM);

	while( (fatCurrentPhySec <= fatEndPhySec) && (usedClusCnt < pDisk->maxClus) ) 
	{
		pBuf = pBufStart;
		
		if( fatCurrentPhySec == pDisk->curActvPhySec)
		{
			memcpy(pBuf, pDisk->secBuf, 256);
		}
		else pDisk->readSec(fatCurrentPhySec, pBuf, FALSE);
		
		fatCurrentPhySec++;

		switch ( pDisk->fileSysType ) 
		{

#ifndef _FAT_REMOVE_FAT12_SUPPORT
			case FAT_12:

				// 12-bit/entry, 340 or 341 entries/sector depending on the
				// bits alignment. The remaining 4 or 8 bits and the 8 or 4
				// bits from the 1st byte of the next sector form the
				// following entry.
				jj = Clus + (Clus/2);	// bytes

				// word offset within the sector
				offset = (unsigned short)((jj>>1)%pDisk->wordsPerLogSec); 

				while ( offset <= (pDisk->wordsPerLogSec-1) ) 
				{
					jj = Clus + (Clus/2);	// bytes
									
					sector = pDisk->brPhySec + pDisk->rsvdSecCnt + 
					(jj/(pDisk->wordsPerLogSec<<1));
			
					// word offset within the sector
					offset = (unsigned short)((jj>>1)%pDisk->wordsPerLogSec); 

					jj = pBuf[offset];

					// To see if cross-sector happens.
					if(offset == (pDisk->wordsPerLogSec-1) )
					{
						kk = FAT__readWord(sector+1, 0, FALSE, pDisk);
					}
					else
					{
						kk = pBuf[offset+1];
					}

					switch(Clus % 4) 
					{
						case 0:
							entry = jj >> 4;
							if ( offset == (pDisk->wordsPerLogSec-1) )
							{ 
								// save 4 LSBs of the last word 
								// of the current sector.
								savedLastWord = jj;
								bFourBitsSaved = TRUE;
							}
							break;

						case 1:

							if ( (offset == 0) && (bFourBitsSaved == TRUE) )
							{								
								entry = ((savedLastWord&0x000F)<<8) | (jj&0x00FF);
								bFourBitsSaved = FALSE;
							}
							else 
							{
								entry = ((jj&0xF)<<8) | (kk>>8);
							}
							break;

						case 2:
							entry = ((jj&0xFF)<<4 ) | (kk >> 12);
							break;

						case 3:
							entry = jj & 0xFFF;
							break;
					}

					if ( entry != 0 ) usedClusCnt++;
					Clus++;
				}
				break;
#endif // end of _FAT_REMOVE_FAT12_SUPPORT. 

			case FAT_16:
				// One word (16-bit)/entry, 256 entries/sector
				for ( ii = 0; ii < 256; ii++ ) 
				{
					if ( *pBuf++ != 0 ) usedClusCnt++;
				}
				break;

			case FAT_32:
				// Two words (32-bit)/entry, 128 entries/sector
				//for ( ii = 0; ii < 256; ii+=2 ) 
				for ( ii = 0; ii < 128; ii++ ) 
				{
					//if ( ( *(pBuf+ii) != 0 ) || ( *(pBuf+ii+1) != 0 ) ) 
					if ( ((*pBuf++)|(*pBuf++)) != 0 ) 
					{					
						usedClusCnt++;
					}
				}
				break;

			default:	break;
		}
	}

	free ( pBufStart );

	if (usedClusCnt > pDisk->maxClus) 
	{
		// should never happen
		usedClusCnt = pDisk->maxClus;
	}

	return ( pDisk->maxClus - usedClusCnt );
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
