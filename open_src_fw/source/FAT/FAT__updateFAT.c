/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to update FAT table.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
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
#pragma CODE_SECTION(FAT__updateFAT, ".fat_code")
///
/// Function updates both copies of FAT.
///
/// @param clus
///			cluster number.
///	@param ent
///			cluster entry.
/// @param num
///			Contiguous number of entry.
/// @param pDisk
///			Disk structure pointer.
/// @return
///			TRUE if FAT successfully updated, otherwise FALSE.
///
BOOL FAT__updateFAT(	unsigned long 	clus, 
						unsigned long 	ent, 
						unsigned short 	num,
						st_FATDISK *	pDisk)
{

	unsigned short ii;

	for(ii=0; ii<pDisk->numFATs; ii++)
	{	
		FAT__updateCopyOfFAT(clus, ent, num, ii, pDisk);
	}

	return TRUE;
}

#pragma CODE_SECTION(FAT__updateCopyOfFAT, ".fat_code")
///
/// Function updates specified copy of FAT.
///
/// @param clus
///			cluster number.
///	@param ent
///			cluster entry.
/// @param num
///			Contiguous number of entry.
/// @param copy
///			FAT copy number.
/// @param pDisk
///			Disk structure pointer.
/// @return
///			TRUE if FAT successfully updated, otherwise FALSE.
///
BOOL FAT__updateCopyOfFAT(	unsigned long 	clus,
							unsigned long 	ent, 
							unsigned short 	num,
							unsigned short 	copy,
							st_FATDISK *	pDisk)
{
	unsigned long	sector;
	unsigned long	fatSecOffset;
	unsigned long 	actvFatSec; 
	unsigned short* pD;
	unsigned short* pEndBuf;
	unsigned short* pBuf;
	unsigned short	offset;	

	if( 0 == num ) return TRUE;
	
	FAT_lock(pDisk->lock2);
	
	fatSecOffset = (unsigned short)(copy*pDisk->FATsz16_32);
	
	// Following to optimize, but only support TWO copies of FAT.
	//fatSecOffset = (copy)? FAT_curDir.pDisk->FATsz16_32 : 0;	

	pBuf       = pDisk->fatSecBuf;
	pEndBuf    = pBuf + 256;
	actvFatSec = pDisk->curActvFatPhySec;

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
		sector = fatSecOffset + (pDisk->brPhySec + pDisk->rsvdSecCnt + (clus>>8) );
		
		//offset = (unsigned short)(clus%FAT_curDir.pDisk->wordsPerLogSec); 
		offset = (unsigned short)(clus & 0x00FF);
		
		if(sector != actvFatSec) 
	    {
			if(pDisk->flag&DISK_FATWRITE_PENDING)
						pDisk->writeSec(actvFatSec, pBuf, FALSE);
			pDisk->readSec(sector, pBuf, FALSE);
		}
		
		if( copy == 0 )	pDisk->freeClusNum -= num;

		while(num)
		{
			pD = pBuf + offset;
			
			while(pD < pEndBuf)
			{
				*pD++ = ((ent & 0x000000FFL)<<8)|((ent & 0x0000FF00L)>>8);
				
				offset++;
				num--;
				if( 0 == num ) break;
				
				ent++;
			}
			
			if( pD == pEndBuf) 
			{
				pDisk->writeSec(sector, pBuf, FALSE);
				if( num )
				{
					sector++;
					pDisk->readSec(sector, pBuf, FALSE);
				}
				offset = 0;
			}
		}
	}
	else if( FAT_32 == pDisk->fileSysType )
	{
		// For FAT32, there are (2*clus) words (or 4*clus bytes) in each FAT entry
		// sector += (FAT_curDir.pDisk->brPhySec + 
		//			FAT_curDir.pDisk->rsvdSecCnt + 
		//				(2*clus/FAT_curDir.pDisk->wordsPerLogSec) );
		sector = fatSecOffset + (pDisk->brPhySec + pDisk->rsvdSecCnt + (clus>>7) );
	
		//offset = (unsigned short)(2*clus%
		//				FAT_curDir.pDisk->wordsPerLogSec); 
		offset = (unsigned short)((clus<<1)&0x00FF);

		if(sector != actvFatSec) 
	    {
			if(pDisk->flag&DISK_FATWRITE_PENDING)
					pDisk->writeSec(actvFatSec, pBuf, FALSE);
			
			pDisk->readSec(sector, pBuf, FALSE);
		}

		if( copy == 0 )	pDisk->freeClusNum -= num;

		while(num)
		{	
			pD = pBuf + offset;
			
			while(pD < pEndBuf)
			{
				*pD++ = ((ent & 0x000000FFL)<<8)|((ent & 0x0000FF00L)>>8);
				*pD++ = ((ent>>8) & 0x0000FF00L)|((ent>>24) & 0x000000FFL);
				offset+= 2;
				
				num--;
				if( 0 == num ) break;
				
				ent++;
			}

			if( pD == pEndBuf) 
			{
				pDisk->writeSec(sector, pBuf, FALSE);
				if( num )
				{
					sector++;
					pDisk->readSec(sector, pBuf, FALSE);
				}
				offset = 0;				
			}
		}
	}

	pDisk->curActvFatPhySec = sector;
	if(offset)	pDisk->flag |= DISK_FATWRITE_PENDING;
	else		pDisk->flag &= ~DISK_FATWRITE_PENDING;

	FAT_unlock(pDisk->lock2);
		
	return TRUE;
}


#pragma CODE_SECTION(FAT__updateSecondCopyOfFAT, ".fat_code")
///
/// Function updates the second copy of FAT based on FAT entry in first copy.
/// @param startClus
///			Start cluster.
/// @param pDisk
///			Disk data pointer.
/// @return
///			TRUE if second copy FAT is successfully updated, otherwise FALSE.
///
BOOL FAT__updateSecondCopyOfFAT(unsigned long 	startClus, st_FATDISK *	pDisk )
{
	unsigned long		EOC = pDisk->EOC;
	unsigned long		entry;
	unsigned long		startUpdtClus;
	unsigned short		contiguousClusNum;
	unsigned short		kk;
	unsigned short		numFATs = pDisk->numFATs;

	startUpdtClus     = startClus;
	contiguousClusNum = 0;
	while(1)
	{ 
		entry = FAT__clusEntry(startClus, pDisk);
		if((entry == startClus)||(entry == 0))
		{
			// Unexpected error, simply return;
			// entry == startClus, cluster cross-linked.
			// entry == 0, cluster chain has to be ended by EOC.
			return FALSE;
		}

		if( (entry != startClus+1)&&(contiguousClusNum != 0xffff) )
		{
			for( kk = 1; kk < numFATs; kk++ )
			{
				FAT__updateCopyOfFAT(startUpdtClus, startUpdtClus+1, contiguousClusNum, kk, pDisk);
				FAT__updateCopyOfFAT(startClus, entry, 1, kk, pDisk);
			}
			
			if( entry >= EOC ) break;
			
			startUpdtClus     = entry;
			contiguousClusNum = 0;
		}
		else
		{
			contiguousClusNum++;
		}
		
		startClus = entry;
	}
	
	return TRUE;
}


#if 0 // for future FAT12 support reference.
/*
	fatSecOffset = (unsigned short)(copy*pDisk->FATsz16_32);
		
	for(jj=0; jj<num; jj++)
	{
		sector = fatSecOffset;	

		switch(pDisk->fileSysType)
		{

			case FAT_12:

				ll = clus + (clus/2);
					
				sector += (pDisk->brPhySec + pDisk->rsvdSecCnt + 
							((unsigned long)ll/(pDisk->wordsPerLogSec<<1)) );
			
				offset = (unsigned short)((ll>>1)%pDisk->wordsPerLogSec); 

				ll = FAT__readWord(sector, offset, TRUE, pDisk);

				switch(clus % 4)
				{
					case 0:

						FAT__writeWord(sector, offset, 
							(unsigned short)( (ent << 4)|(ll&0xF) ), 
								pDisk);

						break;

					case 1:

						FAT__writeWord(sector, offset, 
							(unsigned short)((ent>>8)|(ll&0xFFF0)), 
								pDisk);

						if(offset == (pDisk->wordsPerLogSec-1) ){

							offset = 0;

							sector++;
						}

						else offset++;

						kk = FAT__readWord(sector, offset, TRUE, 
									pDisk);

						FAT__writeWord(sector, offset, 
							(unsigned short)((kk&0xFF)|((ent&0xFF)<<8)), 
							pDisk);
						break;

					case 2:

						FAT__writeWord(sector, offset, 
							(unsigned short)((ent>>4)|(ll&0xFF00)), 
							pDisk);

						if(offset == (pDisk->wordsPerLogSec-1) )
						{
							offset = 0;

							sector++;
						}

						else offset++;
						
						kk = FAT__readWord(sector, offset, TRUE, pDisk);

						FAT__writeWord(sector, offset, 
							(unsigned short)((kk&0xFFF)|((ent&0x0F)<<12)), 
											pDisk);
						break;

					case 3:

						FAT__writeWord(sector, offset, 
							(unsigned short)(ent |(ll&0xF000)), pDisk);
						break;
				}

				clus = ent;
				ent++;
				break;

			case FAT_16:
			case FAT_32:				
			default: SYS_die(FAT__UPDATECOPYOFFAT);					
		}
	}
	return TRUE;
*/	
#endif
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
