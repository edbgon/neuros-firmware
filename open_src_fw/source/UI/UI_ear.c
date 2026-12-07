/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides GUI level EAR support.
///
/// <B>REVISION</B>
/// @li 01/02/2004 M.GAO	<br>
///     Initial creation.
/// @li 01/16/2004 M.GAO	<br>
///		Always update membar after new EAR is put.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../basicboot/bootmode.h"
#include "../ear/ear.h"
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static BOOL _processEAR(PEAR_DATA);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/


/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_pendingEarDiskSpace, ".sram0_resident")
///
/// Function returns pending device-to-PC EAR disk space in kilobytes.
///
long UI_pendingEarDiskSpace(void)
{
	const char *	disk;
	char			strSYNCDIR[16];	
	char			strWOID2PCEAR[16];
	File *			fp;
	long			lTmp = 0L;
	
	GEN_readXstr((ULONG)text_syncDir, (USHORT*)strSYNCDIR, 16);
	GEN_readXstr((ULONG)text_neuros2pcEar, (USHORT*)strWOID2PCEAR, 16);
	
	disk = SYS_isHDDpresent()? strDISKC:strDISKD;
	FAT_cd(disk);
	if(FAT_cd(strSYNCDIR) == TRUE)
	{
		fp = FAT_fopen(strWOID2PCEAR, rb);
		if(fp)
		{
			FAT_fseek(fp, 5, SEEK_HEAD);
			FAT_fread(fp, (USHORT*)&lTmp, 2);
			FAT_fclose(fp);
		}	
	}
	sysParam.memSync = lTmp;
	
	if( (SYS_isHDDpresent())&&(!SYS_isPlayActive())) 
	{
		HDD_setPowerMode( HDD_POWEROFF, 0 );
	}
	
	return lTmp;
}


#pragma CODE_SECTION(UI_processEAR, ".sram0_resident")
///
/// Function checks to handle all EAR requests if there is any.
///
void UI_processEAR( void )
{
	EAR_DATA		earData[MAX_DEVICE_EAR_LENGTH];
	BOOL			bREBOOT = FALSE;
	const char *	disk;
	char			strSYNCDIR[16];	
	char			strPC2WOIDEAR[16];
	
	GEN_readXstr((ULONG)text_syncDir, (USHORT*)strSYNCDIR, 16);
	GEN_readXstr((ULONG)text_pc2neurosEar, (USHORT*)strPC2WOIDEAR, 16);
	
	disk = SYS_isHDDpresent()? strDISKC:strDISKD;

	if(EAR_getFirst(disk, earData, TRUE) == TRUE)
	{
		do
		{
			if(_processEAR(earData) == TRUE)
				bREBOOT = TRUE;
		
		} while( EAR_getNext(earData) == TRUE );	
		
		EAR_getClose();
	}
	
	// Remove EAR file.
	FAT_cd(disk);
	
	if(FAT_cd(strSYNCDIR) == FALSE ) return;
	
	FAT_delete(strPC2WOIDEAR);
	
	
	/// Done with EAR, check to reboot system.
	if(bREBOOT == TRUE)
	{
		// Unmount disk to flush.
		FAT_unmountDisk(DISK_D);
		if(SYS_isHDDpresent())FAT_unmountDisk(DISK_C);
	 	GEN_reboot();
	}
	
	if( (SYS_isHDDpresent())&&(!SYS_isPlayActive())) 
	{
		HDD_setPowerMode( HDD_POWEROFF, 0 );
	}
}


#pragma CODE_SECTION(UI_earPut, ".sram0_resident")
///
/// Function adds an EAR entry to the EAR file and refresh membar if needed.
///
/// @param drive
///			Drive letter string.
/// @param id
///				device to PC EAR id.
/// @param pData
///				EAR request support data pointer.
///	@param dataLen
///				EAR support data length in words.
/// @param diskSpace
///				EAR disk space usage in kilo bytes. (1024).
/// @return
///				TRUE if request successfully added, otherwise FALSE.
///
BOOL UI_earPut(	const char *	drive,
				D2PEAR_ID		id,
				PEAR_DATA		pData,
				USHORT			dataLen,
				long			diskSpace ) 
{
	if(diskSpace < 0)
	{
		if(-diskSpace > FAT_freeSpace((drive == strDISKD)?DISK_D:DISK_C) )
		{
			// Disk full.
			return FALSE;
		}		
	}
	
	EAR_put(drive,id,pData,dataLen,diskSpace);
	//if(diskSpace)
	{
		UI_updateMembar();
	}
	
	if( (SYS_isHDDpresent())&&(!SYS_isPlayActive())) 
	{
		HDD_setPowerMode( HDD_POWEROFF, 0 );
	}
	
	return TRUE;
}

#pragma CODE_SECTION(_processEAR, ".sram0_resident")
// Function processes individual EAR request, return TRUE if reboot is needed.
static BOOL _processEAR( PEAR_DATA pEarData)
{
	int * p;
	
	switch(pEarData[0])
	{	
		case UPDATE_FIRMWARE:
			// Firmware has to be specified in an absolute path.
			if( (pEarData[1] == 'C') || (pEarData[1] == 'c'))
			{
				char firmwareDir[16];
				GEN_readXstr((ULONG)text_firmwareDir, (USHORT*)firmwareDir, 16);
				// Copy it to NAND drive.
				FAT_cd(strDISKC);
				FAT_copyDir(firmwareDir, strDISKD, NULL, 0);
			}
			
			// Set magic word to inform basic boot.
			p = (int*) 0xFFFE;
			*p++ = MW_LAUNCH;
			*p = BOOT_AUTOLAUNCH1;			 
			return TRUE;
					
		default:	break;	
	}
	
	return FALSE;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
