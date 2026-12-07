/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to mount specified disk.
///
/// <B>REVISION</B>
/// @li 10/07/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/01/2004 M.GAO	<br>
///		Added code to monitor free cluster number change.
/// @li 03/19/2004 M.GAO	<br>
///		Report mount error if free cluster number is wrong.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
BOOL FAT__globalsInit(st_FATDISK *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_mountDisk, ".fatinit_code")
///
/// Function checks to mount specified disk and reports mount message.
/// FAT_mountDisk(...) and FAT_unmountDisk(...) can only be called by
/// operating system.
///
/// @param disk
///			Disk specifier.
/// @return
///			Mount message based on media status.
///
FAT_MOUNT_MSG FAT_mountDisk( DISK_ID disk ){

	unsigned short	usTmp;
	st_FATDISK *	pDisk;
	unsigned long	navMaxAddr;

	if( DISK_C == disk)
	{
		if(SYS_isHDDpresent())
		{
			pDisk = &DiskC;			
			DiskC.readSec = HDD_readSec;
			DiskC.readSecs = HDD_readSecs;	// bobris
			DiskC.writeSecs = HDD_writeSecs;	// bobris
			DiskC.writeSec = HDD_writeSec;
			DiskC.lock = &LCK_fathdd;
			DiskC.lock2 = &LCK_fathdd2;
			navMaxAddr = HDD_mount();
		}
		else return FAT_MOUNT_MEDIA_NOT_PRESENT;
	}
	else if( DISK_D == disk )
	{
		pDisk = &DiskD;
		DiskD.readSec = NAND_readSec;
		DiskD.readSecs = 0;	// bobris: NAND reads stay one sector at a time
		DiskD.writeSecs = 0;	// bobris: and NAND writes
		DiskD.writeSec = NAND_writeSec;
		DiskD.lock = &LCK_fatnand;
		DiskD.lock2 = &LCK_fatnand2;
		navMaxAddr = NAND_mount();		
	}
	else return FAT_MOUNT_UNKNOWN_ERROR;

	if ( navMaxAddr == 0 ) return FAT_MOUNT_MEDIA_FAILURE;
 
	pDisk->flag = 0;
	
	// enable word/sector interface.
	pDisk->curActvPhySec = FAT_INVALIDSEC;
	pDisk->curActvFatPhySec = FAT_INVALIDSEC;
	
	if(FAT__globalsInit(pDisk) == TRUE)
	{		
		// Double check if BR/MBR does not match current media.
		if(pDisk->totalSec16_32 <= navMaxAddr)
		{		
			unsigned long num = (unsigned long)FAT__freeClusNum(disk);
			
			if( 0xffffffff != num )
			{
				pDisk->freeClusNum = num;
				pDisk->oldFreeClusNum = num;
				
				if ( pDisk->fileSysType == FAT_32 ) 
				{	
					/* FSI_Nxt_Free */
					FAT__readWord( pDisk->fsInfoSec, 492>>1, &usTmp, 1, TRUE, pDisk );
					pDisk->newStartSrchClus = usTmp;
					FAT__readWord( pDisk->fsInfoSec, 494>>1, &usTmp, 1, TRUE, pDisk );
					pDisk->newStartSrchClus |= (unsigned long)usTmp<<16;
		
					if ( pDisk->newStartSrchClus == 0x0FFFFFFF )
						pDisk->newStartSrchClus = FAT_FIRSTCLUS;
				}
				else 
				{
					pDisk->newStartSrchClus = FAT_FIRSTCLUS;
				}
		
				// init the pSearch and pStart, they should be equal when no file is open.
				pDisk->wrFileNum 		= 0;
				pDisk->minAvlblClus 	= pDisk->maxClus;
				pDisk->oldStartSrchClus = pDisk->newStartSrchClus;
				
				return FAT_MOUNT_SUCCESS;
			}
		}
	}
	
	// Unmount media before return.
	if( DISK_C == disk)	HDD_unmount();
	else				NAND_unmount();
		
	return FAT_MOUNT_FAT_FAILURE;
}

#pragma CODE_SECTION(FAT__globalsInit, ".fatinit_code")
/// 
/// This function initialize file system globals defined in fat.h. 
///
/// @param pDisk
///			Disk specifier string.
///	@return
///			TRUE if successfully initialized, otherwise FALSE.
///
BOOL FAT__globalsInit(st_FATDISK * pDisk)
{
	unsigned long	BR_phySec;		
	unsigned long	ulTmp;
	unsigned short	usTmp;
	unsigned short	usRsvdSecCnt;
	unsigned short	usRootDirSec;	/* Number of sectors for root. */
	unsigned long	ulDataSec;		/* Number of data sectors. */
	unsigned long	ulCntOfClus;	/* Number of clusters. */
	unsigned short	mbrSigniture;
	unsigned short 	brSigniture;
	
	FAT__readWord(0L, (0x1FF)>>1, &mbrSigniture, 1, TRUE, pDisk);
	
	FAT__readWord(0L, 0x1C6>>1, &usTmp, 1, TRUE, pDisk);
	BR_phySec = usTmp;
	FAT__readWord(0L, 0x1C8>>1, &usTmp, 1, TRUE, pDisk);
	BR_phySec |= (unsigned long)usTmp<<16;
	
	FAT__readWord(BR_phySec, (0x1FF)>>1, &brSigniture, 1, TRUE, pDisk);

	if ( (mbrSigniture != 0xAA55) || (brSigniture != 0xAA55) ) return FALSE;
	
	pDisk->brPhySec = BR_phySec;

	FAT__readWord(BR_phySec, 0xB>>1, &usTmp, 1, FALSE, pDisk);
	pDisk->wordsPerLogSec = usTmp&0x0ff;
	FAT__readWord(BR_phySec, 0xC>>1, &usTmp, 1, FALSE, pDisk);
	pDisk->wordsPerLogSec |= (usTmp&0x0ff00);
	pDisk->wordsPerLogSec /= 2;
	
	FAT__readWord(BR_phySec, 0xD>>1, &usTmp, 1, FALSE, pDisk);
	pDisk->secPerClus = usTmp&0x0ff;
	
	FAT__readWord(BR_phySec, 0xE>>1, &usRsvdSecCnt, 1, TRUE, pDisk);
	pDisk->rsvdSecCnt = usRsvdSecCnt;
    
	FAT__readWord(BR_phySec, 0x10>>1, &usTmp, 1, TRUE, pDisk);
	pDisk->numFATs = usTmp&0x0ff;

	FAT__readWord(BR_phySec, 0x11>>1, &usTmp, 1, FALSE, pDisk);
	pDisk->rootEntCnt = usTmp&0x0ff;
	FAT__readWord(BR_phySec, 0x12>>1, &usTmp, 1, FALSE, pDisk);
	pDisk->rootEntCnt |= (usTmp&0x0ff00);
	
	FAT__readWord(BR_phySec, 0x16>>1, &usTmp, 1, TRUE, pDisk);
	ulTmp = (unsigned long)usTmp;
	
    if(ulTmp == 0)
    {
		FAT__readWord(BR_phySec, 0x24>>1, &usTmp, 1, TRUE, pDisk);
		ulTmp = (unsigned long)usTmp;
		FAT__readWord(BR_phySec, 0x26>>1, &usTmp, 1, TRUE, pDisk);
		ulTmp |= (unsigned long)usTmp<<16;
    }
	pDisk->FATsz16_32 = ulTmp;

	FAT__readWord(BR_phySec, 0x13>>1, &usTmp, 1, FALSE, pDisk);
	ulTmp = (unsigned long)usTmp&0x0ff;
	FAT__readWord(BR_phySec, 0x14>>1, &usTmp, 1, FALSE, pDisk);
	ulTmp |= (unsigned long)usTmp&0x0ff00;
    if(ulTmp == 0)
    {
		// Either FAT12/16 with a sector count >= 0x10000 or 
		// it is FAT32 anyway. 
        FAT__readWord(BR_phySec, 0x20>>1, &usTmp, 1, TRUE, pDisk);
        ulTmp = (unsigned long)usTmp;
        FAT__readWord(BR_phySec, 0x22>>1, &usTmp, 1, TRUE, pDisk);
        ulTmp |= (unsigned long)usTmp<<16;
    }  
	pDisk->totalSec16_32 = ulTmp;

	
	// Calculate to determine FAT type. See Microsoft FAT32 
	// file system specification. 
	usRootDirSec = ( (pDisk->rootEntCnt * 16 ) + pDisk->wordsPerLogSec) / 
					pDisk->wordsPerLogSec;
	ulDataSec = pDisk->totalSec16_32 - usRsvdSecCnt - 
					( pDisk->numFATs * (unsigned long)pDisk->FATsz16_32 ) - usRootDirSec;
	ulCntOfClus = ulDataSec / pDisk->secPerClus;

#ifndef _FAT_REMOVE_FAT12_SUPPORT
	if(ulCntOfClus < 4085 )
	{
			pDisk->fileSysType = FAT_12;
			pDisk->EOC = 0xFF8;
	}
	else if(ulCntOfClus < 65525 ) 
#else
	if(ulCntOfClus < 65525 ) 
#endif
	{
			pDisk->fileSysType = FAT_16;
			pDisk->EOC = 0xFFF8;
	}
	else 
	{
			pDisk->fileSysType = FAT_32;
			pDisk->EOC = 0x0FFFFFF8;
	}
	
	FAT__readWord(BR_phySec, 0x2C>>1, &usTmp, 1, TRUE, pDisk);
	pDisk->rootDirCluster = (unsigned long)usTmp;
	FAT__readWord(BR_phySec, 0x2E>>1, &usTmp, 1, TRUE, pDisk);
	pDisk->rootDirCluster |= (unsigned long)usTmp<<16;
	
	pDisk->maxClus = ulCntOfClus + 1;

	pDisk->wordsPerClus = pDisk->wordsPerLogSec * pDisk->secPerClus;

	pDisk->rootDirSec = ((unsigned long)pDisk->numFATs * pDisk->FATsz16_32) + (unsigned long)usRsvdSecCnt;


	pDisk->dataStartSec = (unsigned long)((pDisk->rootEntCnt * 16) / 
			pDisk->wordsPerLogSec) + pDisk->rootDirSec;


    pDisk->maxDirEntPerClus = pDisk->wordsPerClus / 16;
	
	// To allocate 1Mbyte for one attempt.
	pDisk->maxFndClus = (0x80000L)/pDisk->wordsPerClus;


	// Initialize fsInfoSec variable 
	FAT__readWord(BR_phySec, 48>>1, &usTmp, 1, TRUE, pDisk);
	pDisk->fsInfoSec = (unsigned long)usTmp + pDisk->brPhySec;

	// initialize all FAT global controls here.
	GEN_zeroOut((UINT16*)FATfindObj, sizeof(st_FATFIND)*MAX_CONCURRENT_FIND);
	FAT__clearWorkDirReg();
		
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
