/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to release cluster link-list.
///
/// <B>REVISION</B>
/// @li 10/20/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/09/2004 M.GAO	<br>
///		freeClusNum is valid for FAT16 as well.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__releaseClus, ".fat_code")
///
/// Function releases the cluster linklist.
/// @param startClus
///			Start cluster.
/// @param pDisk
///			Disk data pointer.
/// @return
///			TRUE if list is successfully released, otherwise FALSE.
///
BOOL FAT__releaseClus(unsigned long startClus, st_FATDISK * pDisk )
{
	unsigned short   copy, offset;
	unsigned short*  pD;
	unsigned short*  pBuf;
	unsigned short*  pEndBuf;
	unsigned long    entry, clus = startClus;
	unsigned long    actvFatSec;
	unsigned long    sector;
	unsigned long    fatSecOffset;
	
	FAT_lock(pDisk->lock2);
	
	pBuf       = pDisk->fatSecBuf;
	pEndBuf    = pBuf + 256;
	actvFatSec = pDisk->curActvFatPhySec;
		
	for( copy = 0; copy < pDisk->numFATs; copy++ )
	{
		startClus = clus;
		fatSecOffset = (unsigned short)(copy*pDisk->FATsz16_32) + pDisk->brPhySec + pDisk->rsvdSecCnt;
	
	#ifndef _FAT_REMOVE_FAT12_SUPPORT
		if( FAT_12 == pDisk->fileSysType )
		{
		
		}
		else
	#endif
		if( FAT_16 == pDisk->fileSysType )	
		{
			// For FAT16, there are (1*clus) words (or 2*clus bytes) in each FAT entry 
			// sector += (FAT_curDir.pDisk->brPhySec + 
			//			FAT_curDir.pDisk->rsvdSecCnt + 
			//				(clus/FAT_curDir.pDisk->wordsPerLogSec) );
			// Following to optimize, assuming sector size fixed to 512bytes.
			sector = fatSecOffset + (startClus>>8);
			
			//offset = (unsigned short)(clus%FAT_curDir.pDisk->wordsPerLogSec); 
			offset = (unsigned short)(startClus & 0x00FF);
			
			if(sector != actvFatSec) 
		    {
				if(pDisk->flag&DISK_FATWRITE_PENDING)
							pDisk->writeSec(actvFatSec, pBuf, FALSE);
				pDisk->readSec(sector, pBuf, FALSE);
			}
			
			pD = pBuf + offset;
			entry = (*pD>>8)|(*pD<<8);
			while(1)
			{
				*pD++ = 0;
				
				// if ent is zero, meaning one cluster is free now, freeClusNum plus one.
				// otherwise, one cluster is taken, freeClusNum minus one.
				if ( copy == 0 ) 
				{
					pDisk->freeClusNum++;
				}	

				if( entry == startClus+1 )
				{
					if(pD == pEndBuf) 
					{
						pDisk->writeSec(sector++, pBuf, FALSE);
						pDisk->readSec(sector, pBuf, FALSE);
						pD     = pBuf;
					}					
				}
				else
				{
					if( (entry >= pDisk->EOC)||(entry == 0) ) 
					{
						actvFatSec              = sector;
						pDisk->curActvFatPhySec = sector;
						pDisk->flag            |= DISK_FATWRITE_PENDING;	
						break;						
					}
					
					pDisk->writeSec(sector, pBuf, FALSE);
					actvFatSec   = sector;					
					sector       = fatSecOffset + (entry>>8);
					offset       = entry & 0x0ff;
					pD 	         = pBuf + offset;
					
					if( sector != actvFatSec )
						pDisk->readSec(sector, pBuf, FALSE);										
				}
				startClus = entry;
				entry = (*pD>>8)|(*pD<<8);
			}
		}

		else if( FAT_32 == pDisk->fileSysType )
		{
			// For FAT32, there are (2*clus) words (or 4*clus bytes) in each FAT entry
			// sector += (FAT_curDir.pDisk->brPhySec + 
			//			FAT_curDir.pDisk->rsvdSecCnt + 
			//				(2*clus/FAT_curDir.pDisk->wordsPerLogSec) );
			sector = fatSecOffset + (startClus>>7);
		
			//offset = (unsigned short)(2*clus%
			//				FAT_curDir.pDisk->wordsPerLogSec); 
			offset = (unsigned short)((startClus<<1)&0x00FF);
	
			if(sector != actvFatSec) 
		    {
				if(pDisk->flag&DISK_FATWRITE_PENDING)
							pDisk->writeSec(actvFatSec, pBuf, FALSE);
				pDisk->readSec(sector, pBuf, FALSE);
			}
			
			pD = pBuf + offset;
			entry = (*pD>>8)|(*pD<<8);
			pD++;
			entry |= (unsigned long)((*pD>>8)|(*pD<<8))<<16;
			while(1)
			{	
				*pD-- = 0;
				*pD   = 0;
				pD   += 2;

				// if ent is zero, meaning one cluster is free now, freeClusNum plus one.
				// otherwise, one cluster is taken, freeClusNum minus one.
				if ( copy == 0 ) 
				{
					pDisk->freeClusNum++;
				}		

				if( entry == startClus+1 )
				{
					if(pD == pEndBuf) 
					{
						pDisk->writeSec(sector++, pBuf, FALSE);
						pDisk->readSec(sector, pBuf, FALSE);
						pD     = pBuf;
					}					
				}
				else
				{
					if( (entry >= pDisk->EOC)||(entry == 0) ) 
					{
						actvFatSec              = sector;
						pDisk->curActvFatPhySec = sector;
						pDisk->flag |= DISK_FATWRITE_PENDING;	
						break;						
					}
					
					pDisk->writeSec(sector, pBuf, FALSE);
					actvFatSec   = sector;					
					sector       = fatSecOffset + (entry>>7);
					offset       = (unsigned short)((entry<<1)&0x00FF);;
					pD 	         = pBuf + offset;
					
					if( sector != actvFatSec )
						pDisk->readSec(sector, pBuf, FALSE);										
				}
				startClus = entry;
				entry = (*pD>>8)|(*pD<<8);
				pD++;
				entry |= (unsigned long)((*pD>>8)|(*pD<<8))<<16;
			}
		}
	}
	
	FAT_unlock(pDisk->lock2);
		
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
