/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides user interface level generic support routines.
///
/// <B>REVISION</B>
/// @li 01/03/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/19/2004 M.GAO	<br>
///		Fixed free space overflow.
/// @li 06/09/2004 M.GAO	<br>
/// 	Hold membar update message only for 5 seconds to prevent system deadlock.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../basicboot/bootmode.h"
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_clock.h"
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_updateMembar, ".sram3_resident")
///
/// Functoin sets up to update the memory bar display.
///
void UI_updateMembar( void )
{
	ULONG 	totalsp;
	ULONG 	freesp;
	long	pendingsp;
	USHORT 	percent;
		
	if(SYS_isHDDpresent())
	{	
		totalsp = FAT_totalSpace(DISK_C);
		freesp  = FAT_freeSpace(DISK_C);
   	}
   	else 
   	{
		totalsp = FAT_totalSpace(DISK_D);
		freesp  = FAT_freeSpace(DISK_D);
   	}
   	pendingsp = UI_pendingEarDiskSpace();
   	
   	freesp /= 16;
   	totalsp /= 16;
   	pendingsp /= 16;
   	
   	percent  = (freesp*100)/totalsp;
   	percent |= (((freesp+pendingsp)*100)/totalsp)<<8;
	mMSG_send(sysMsgQ, SYS_MSG_ID, SMEMBAR_UPDT, percent, SYSTEM_TICK_SECOND*5);	
}



#pragma CODE_SECTION(UI_rdSynclog, ".sram3_resident")
///
/// Function reads back the synclog file and sets up globals.
void UI_rdSynclog(void)
{
	File * 	file;
	USHORT 	logHeader[8];
	char	logfname[16];
	
	if(SYS_isHDDpresent())	FAT_cd(strDISKC);
	else 					FAT_cd(strDISKD);
	
	GEN_readXstr((ULONG)text_logfname, (USHORT*)logfname, 16);
	file = FAT_fopen(logfname, rb);
	if( file )
	{		
		if( FAT_fread(file, logHeader, 8) == 8 )
		{			
			if(	(logHeader[0] == 0x4449)&&(logHeader[1] == 0x4C47) )
			{
				sysParam.synclog.completed = logHeader[2];
				sysParam.synclog.failed = logHeader[3];
				FAT_fclose(file);
				return;
			}
		}				
		FAT_fclose(file);
	}

	/* No valid log file available. */
	sysParam.synclog.completed = 
	sysParam.synclog.failed    = 0;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
