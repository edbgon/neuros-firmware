/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to format specified disk.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/26/2004 M.GAO	<br>
///		FAT initialization overflow fix for HDD that is bigger than 80GB.
/// @li 06/02/2004 M.GAO	<br>
///		Round FAT size up by one.
/// @li 06/04/2004 M.GAO	<br>
///		FAT size should take the two reserved entryies into account.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_param.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
BOOL FAT__format(st_FATDISK *, FAT_FORMAT_TYPE, unsigned long);
extern BOOL FAT__globalsInit(st_FATDISK *);

extern void MBR_FAT16_32_128MB( void );
extern void BR_FAT16_128MB( void );
extern void BR_FAT32_128MB( void );

static BOOL _false(st_FATDISK *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(FAT_format, ".fatinit_code")
///
/// Function will reformat the entire volume at given level. 
/// It will rewrite the MBR and BR, clear the entire FAT table if low level 
/// format is performed. 
///
/// @param disk
///			Disk specifier.
/// @param type
///			format type.
///	@param rsvSecs
///			Reserved number of sectors that are not FAT accessible.
/// @return
///			TRUE if successfully formated, otherwise FALSE.
///

BOOL FAT_format( DISK_ID disk, FAT_FORMAT_TYPE type, unsigned long rsvSecs)
{	
	st_FATDISK *	pDisk;
	
	if( DISK_C == disk)
	{			
		pDisk = &DiskC;		
		DiskC.readSec = HDD_readSec;
		DiskC.readSecs = HDD_readSecs;	// bobris
		DiskC.writeSecs = HDD_writeSecs;	// bobris
		DiskC.writeSec = HDD_writeSec;
		DiskC.lock = &LCK_fathdd;
		DiskC.lock2 = &LCK_fathdd2;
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
	}		
	else return FALSE;
	
	switch( type ) 
	{
		case FAT_HIGH_LEVEL_FORMAT:
			if ( FAT__format(pDisk, FAT_HIGH_LEVEL_FORMAT, rsvSecs ) == TRUE ) break;
		case FAT_LOW_LEVEL_FORMAT:
			if ( FAT__format(pDisk, FAT_LOW_LEVEL_FORMAT, rsvSecs ) == TRUE ) break;
		case FAT_MEDIA_FORMAT:
			if ( FAT__format(pDisk, FAT_MEDIA_FORMAT, rsvSecs ) == TRUE ) break;	
		default: return FALSE;
	}	
	
	if(DISK_D == disk)
	{
		USHORT ii;
		//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
		#include "../system/sys_param.h"
		// THIS REALLY SHOULD BE A GUI CALL, PLACE HERE TO 
		// SAVE CODE SPACE.-----------------------12/18/03. MG.
		// Clear HDD DB sync status.
		SYS_getParams(HDD_DB_STATUS, &ii);
		ii &= ~SP_HDS_NANDSYNCED;
		SYS_setParams(HDD_DB_STATUS, &ii);
		ii = SP_NDC_EMPTY;
		SYS_setParams(NAND_DB_CONTENTS, &ii);
		//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	}
				
	// If successfully format, unmount the disk then. It is the caller's
	// responsibility to make sure that disk is mounted before any FAT
	// operation.
	return FAT__unmountDisk(disk);	
}

#pragma CODE_SECTION(FAT__format, ".fatinit_code")
///
/// Function formats the media.
/// The LBA sequence is ( from small LBA to large LBA): 
/// FAT file system, rsvSecs sectors, BOOTLOADER_SEC_LEN sectors, MEDIA_RSV_SEC_LEN sectors.
///
/// @param pDisk
///			Disk structure pointer.
/// @param type
///			format type.
///	@param rsvSecs
///			Reserved number of sectors that are not FAT accessible.
/// @return
///			TRUE if successfully formated, otherwise FALSE.
///
BOOL FAT__format( st_FATDISK * pDisk, FAT_FORMAT_TYPE type, unsigned long rsvSecs)
{
	unsigned long		sec;	
	unsigned short		num;
	unsigned short		ii;	
	unsigned short		ramBR[256];
	unsigned short		byte0, byte1, byte2, byte3;
	unsigned long		freeClus;
	unsigned short 		fatType;
	unsigned long 		navMaxAddr = 0;
	long 				fatTotlSec;
	unsigned long 		tmpUL;
	unsigned short 		totSec1;
	unsigned short 		totSec2;
	
	if ( FAT_MEDIA_FORMAT != type )
	{
		if ( pDisk == &DiskC )	navMaxAddr = HDD_mount();

		else 					navMaxAddr = NAND_mount();
	}
	else
	{
		if ( pDisk == &DiskC )
		{
			HDD_format();
			navMaxAddr = HDD_mount();
		}
		else 
		{
			NAND_format();
			navMaxAddr = NAND_mount();
		}	
	}	

	if( navMaxAddr == 0 ) return FALSE;

	pDisk->flag = 0;
	pDisk->curActvPhySec = FAT_INVALIDSEC;
	pDisk->curActvFatPhySec = FAT_INVALIDSEC;

	pDisk->newStartSrchClus = FAT_FIRSTCLUS;

	//  If not high-level format, then needs to do FAT low level format.
	// 
	//  FAT low-level format:
	//	a. read in BR data from constant table.
	//	b. storage media-level format.
	//	c. modify MBR and BR data based on step b.
	//	d. write modified MBR & BR data into storage media.
	//	e. same as FAT high-level format.
	if ( FAT_HIGH_LEVEL_FORMAT != type )
	{
		if ( pDisk == &DiskC )
		{			
			GEN_readXdata((unsigned long)BR_FAT32_128MB, ramBR, 256);
			
			// the total sector = max address +1
			fatTotlSec = navMaxAddr + 1;

			// reserve sectors
			fatTotlSec -= rsvSecs+MEDIA_RSV_SEC_LEN;

			// the total sectors of FAT volume does not include the reserved sector 
			// between MBR and BR, because BR's physical sector number is 32, so the
			// reserved sector number is 32.
			fatTotlSec -= 32;

			if ( fatTotlSec <= 0 )	return _false(pDisk);
			
			// specify total sector number
			byte0 =   fatTotlSec		  & 0x000000FF;
			byte1 = ( fatTotlSec >>   8) & 0x000000FF;
			byte2 = ( fatTotlSec >>  16) & 0x000000FF;
			byte3 = ( fatTotlSec >>  24) & 0x000000FF;
			totSec1 = ( byte0 << 8 ) | byte1;
			totSec2 = ( byte2 << 8 ) | byte3;
			ramBR[32>>1] = totSec1;
			ramBR[34>>1] = totSec2;
			
			// specify sector per cluster
			ramBR[6] &= 0xFF00;
			ramBR[6] |= HDD_SEC_PER_CLUSTER;
			
			// specify FATSz32
			// ( fatTotlSec / HDD_SEC_PER_CLUSTER)*(DirEntrySize=4 bytes) / (bytePerSec=512 bytes)
			//tmpUL = ( (fatTotlSec+HDD_SEC_PER_CLUSTER*128-1) / ( HDD_SEC_PER_CLUSTER * 128 ));
			tmpUL = (fatTotlSec+HDD_SEC_PER_CLUSTER-1) / (HDD_SEC_PER_CLUSTER);
			tmpUL = (tmpUL+2+127)/128;
			
			byte0 =   tmpUL         & 0x000000FF;
			byte1 = ( tmpUL >>   8) & 0x000000FF;
			byte2 = ( tmpUL >>  16) & 0x000000FF;
			byte3 = ( tmpUL >>  24) & 0x000000FF;
			ramBR[18] = ( byte0 << 8 ) | byte1;
			ramBR[19] = ( byte2 << 8 ) | byte3;

			// specify FAT type - FAT32
			fatType = 0xB;
		}

		else 
		{
			GEN_readXdata((unsigned long)BR_FAT16_128MB, ramBR, 256);
			
			// the total sector = max address + 1
			fatTotlSec = navMaxAddr+1-(MEDIA_RSV_SEC_LEN+BOOTLOADER_SEC_LEN); 
			fatTotlSec -= rsvSecs;

			// the total sectors of FAT volume does not include the reserved sector 
			// between MBR and BR, because BR's physical sector number is 32, so the
			// reserved sector number is 32.
			fatTotlSec -= 32;

			if ( fatTotlSec <= 0 )	return _false(pDisk);

			/** start backing up bootloader code **/
			if ( FAT_MEDIA_FORMAT == type ) 
			{
				// the start of reserve area
				tmpUL = navMaxAddr - MEDIA_RSV_SEC_LEN - BOOTLOADER_SEC_LEN + 1;

				// backup bootloader code to reserved area
				BTLDR_backup( tmpUL );

				// save the start sector of bootloader reserve area
				SYS_setParams( BTLDR_BACKUP_START_SECTOR, &tmpUL );
			}
			/** finish backup bootloader code **/
			
			// specify total sector number
			byte0 =   fatTotlSec		  & 0x000000FF;
			byte1 = ( fatTotlSec >>   8) & 0x000000FF;
			byte2 = ( fatTotlSec >>  16) & 0x000000FF;
			byte3 = ( fatTotlSec >>  24) & 0x000000FF;
			ramBR[32>>1] = ( byte0 << 8 ) | byte1;
			ramBR[34>>1] = ( byte2 << 8 ) | byte3;
			totSec1 = ramBR[32>>1];
			totSec2 = ramBR[34>>1];

			// specify sector per cluster
			// FORCE to be FAT16.
			ramBR[6] &= 0xFF00;
			
			ii = 32;
			while (1)
			{
				if ( ((fatTotlSec - 32 - 32 - 32 ) / ii) < 4085 )
					ii >>= 1;
				else
					break;
			}
			ramBR[6] |= ii;

			// specify FATSz16
			//byte0 = ( (fatTotlSec+ii*256-1)  / ( ii * 256 ));
			byte0 = (fatTotlSec+ii-1) / ii;
			byte0 = (byte0+2+255)/256;
			
			// Rounded to half of NAND block size (64 pages).
			byte0 += 31;
			byte0 >>= 5;
			byte0 <<= 5;
			ramBR[11] = (byte0 << 8) | (byte0>>8);

			 // specify FAT type - FAT16
			fatType = 6;
		}

		// BR sector number is hardcoded to 0x20 in constant table.
		pDisk->brPhySec = 0x20;
		if ( pDisk->writeSec(pDisk->brPhySec, &ramBR[0], FALSE) == FALSE )
			return _false(pDisk);

		if ( pDisk == &DiskC )
		{		
			if ( pDisk->writeSec(pDisk->brPhySec + 6, &ramBR[0], FALSE) == FALSE )
				return _false(pDisk);
		}

		GEN_readXdata((unsigned long)MBR_FAT16_32_128MB, ramBR, 256);

		// update the total sector number to MBR's partition table
		ramBR[0x1CA>>1] = totSec1;
		ramBR[0x1CC>>1] = totSec2;

		// updata the FAT type to MBR's partition table
		// replace the 0x1C2 byte, 0x1c2/2 = 225
		ramBR[225] = ( ramBR[ 225 ] & 0x00FF ) | ( fatType << 8 ); 
		
		if( pDisk->writeSec(0, &ramBR[0], FALSE) == FALSE )
			return _false(pDisk);
	}


	// FAT high-level format OR FAT low-level format step e.
	if( FAT__globalsInit(pDisk) == FALSE ) return _false(pDisk); // Initialize disk globals.


	for( ii = 0; ii < 256; ii++ ) ramBR[ii] = 0;

	// Zero out the root directory entries in root dir cluster. 
	if ( pDisk->fileSysType != FAT_32 ) {	
	
		// FAT12/16, calculate the number of sectors and the starting
		// sector number of root cluster
		num = (pDisk->rootEntCnt*16)/pDisk->wordsPerLogSec;
		sec = pDisk->rootDirSec + pDisk->brPhySec;
	}
	else if ( pDisk->fileSysType == FAT_32 ) 
	{
		// FAT32, zero out the 1st root dir cluster.
		num = pDisk->secPerClus;

		// then read BPB_RootClus, the cluster number of the 1st cluster
		// of the root directory
		sec = FAT__calcPhySecOfClus( (unsigned long) pDisk->rootDirCluster, pDisk );
	}
	for( ii = 0; ii < num; ii++ )
	{		
		if(pDisk->writeSec( sec++,	ramBR, FALSE) == FALSE )
			return _false(pDisk);
	}

	
	// Zero out the fat tables.
	sec = pDisk->brPhySec + pDisk->rsvdSecCnt;

	for( num = 0; num < pDisk->numFATs; num++ ) 
	{	
		unsigned long jj;
		for( jj = 0; jj < pDisk->FATsz16_32; jj++ ) 
		{				
			if(pDisk->writeSec( sec++, ramBR, FALSE) == FALSE )
				return _false(pDisk);
		}
	}			


#ifndef _FAT_REMOVE_FAT12_SUPPORT
	if ( pDisk->fileSysType == FAT_12 ) 
	{
		/* Fill FAT[0] and FAT[1] */
			
		/*** FAT__format#BF001
		FAT__updateFATspecial( pDisk, 0, 0xFF8 );
		FAT__updateFATspecial( pDisk, 1, 0xFFF );
		***/
		FAT__updateFAT( 0, 0xFF8, 1, pDisk );
		FAT__updateFAT( 1, 0xFFF, 1, pDisk );
	}
	else if ( pDisk->fileSysType == FAT_16 ) 
#else
	if ( pDisk->fileSysType == FAT_16 ) 
#endif	
	{
		/* Fill FAT[0] and FAT[1] */		
		/** FAT__format#BF001
		FAT__updateFATspecial( pDisk, 0, 0xFFF8 );
		FAT__updateFATspecial( pDisk, 1, 0xFFFF );
		**/
		//FAT__updateFAT( 0, 0xFFF8, 1, pDisk );
		// Removable disk.
		FAT__updateFAT( 0, 0xFFF0, 1, pDisk );
		FAT__updateFAT( 1, 0xFFFF, 1, pDisk );

		FAT__updateFAT( 1, 0xFFFF, 1, pDisk );
	}
	else if ( pDisk->fileSysType == FAT_32 ) 
	{		   
		// Update FSInfo sector
		for (ii=0; ii<256; ii++) ramBR[ii] = 0;

		// FSI TrailSig
		ramBR[508/2] = 0x0000;
		ramBR[510/2] = 0x55AA;

		pDisk->writeSec( pDisk->brPhySec + 2, ramBR, FALSE);
		pDisk->writeSec(pDisk->brPhySec + 2 + 6, ramBR, FALSE);

		// FSI_LeadSig 
		ramBR[0] = 0x5252;
		ramBR[1] = 0x6141;
	
		// FSI_StrucSig 
		ramBR[484/2] = 0x7272;
		ramBR[486/2] = 0x4161;

		/* FSI_Free_Count */
		// since disk's just formated, all data clusters are free.
		freeClus = pDisk->maxClus - 1;
		//freeClus = (unsigned long) FAT__diskFreeSpace( pName, FALSE);

		pDisk->freeClusNum = freeClus;

		ramBR[488/2] = (unsigned short)(((freeClus & 0x000000FF)<<8) |
									   ((freeClus>>8) & 0x000000FF));
	
		ramBR[490/2] = (unsigned short)(((freeClus>> 8) & 0x0000FF00) |
									    ((freeClus>>24) & 0x000000FF));
								   
		// FSI_Nxt_Free 
		ramBR[492/2] = (unsigned short)(((pDisk->newStartSrchClus & 0x000000FF)<<8) |
										((pDisk->newStartSrchClus>>8) & 0x000000FF));
	
		ramBR[494/2] = (unsigned short)(((pDisk->newStartSrchClus>> 8) & 0x0000FF00) |
									    ((pDisk->newStartSrchClus>>24) & 0x000000FF));
	
		pDisk->writeSec(pDisk->fsInfoSec, ramBR, FALSE);		
		pDisk->writeSec(pDisk->fsInfoSec + 6, ramBR, FALSE);		
	
	
		/* Register root dir cluster in FAT */		
		FAT__updateFAT(pDisk->rootDirCluster, pDisk->EOC, 1, pDisk);
		
		
		/* Fill FAT[0] and FAT[1] */		
		//FAT__updateFAT( 0, 0xFFFFFFF8, 1, pDisk );
		// Removable disk.
		FAT__updateFAT( 0, 0xFFFFFFF0, 1, pDisk );
		FAT__updateFAT( 1, 0xFFFFFFFF, 1, pDisk );
		
		// last two updateFATs cause freeClusNum lost 2 cluster
		// since pDisk->maxClus already calculate the first 2 cluster
		// so we should adjust the freeClusNum.
		pDisk->freeClusNum+=2;
	}
	
	return TRUE;
}

#pragma CODE_SECTION(_false, ".fatinit_code")
// Function unmounts media before returning FALSE.
static BOOL _false(st_FATDISK * pDisk) 
{ 
	if(pDisk == &DiskC) HDD_unmount(); 
	else 				NAND_unmount(); 
	
	return FALSE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
