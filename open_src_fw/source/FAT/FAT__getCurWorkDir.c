/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to return current working directory of given task.
///
/// <B>REVISION</B>
/// @li 10/15/2003 M.GAO	<br>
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
#pragma CODE_SECTION(FAT__getCurWorkDir, ".fat_code")
///
/// Function returns the current working directory of current task.
///
/// @return
///			Current workding directory.
///
st_CURWORKDIR * FAT__getCurWorkDir( void )
{
	TSK_Handle 		task;
	st_WORKDIRREG * pAvailableReg = NULL;
	st_WORKDIRREG *	pReg = &workdirREG[0];
	unsigned short	ii = MAX_CONCURRENT_WORKDIR;
	
	// Don't bother me at this time.
	TSK_disable();
	
	task = TSK_self();
	while(ii)
	{
		if(pReg->task == task) break;
		if(pReg->task == NULL) pAvailableReg = pReg;
		pReg++; 
		ii--;
	}
	
	if( 0==ii )
	{
		if( NULL==pAvailableReg ) SYS_die(FAT__GETCURWORKDIR);
		else
		{
			pAvailableReg->task = task;
			pReg = pAvailableReg;	
		}	
	}
	
	TSK_enable();
	
	return pReg->pDir;
}

#pragma CODE_SECTION(FAT_releaseCurWorkDir, ".fat_code")
///
/// Function release the current working directory of given task.
///
/// @param task
/// 		Task handle.
///
void FAT_releaseCurWorkDir(TSK_Handle task)
{
	unsigned short	ii = MAX_CONCURRENT_WORKDIR;
	st_WORKDIRREG *	pReg = &workdirREG[0];
	
	// Don't bother me at this time.
	TSK_disable();

	while(ii--)
	{
		if(pReg->task == task)
		{
			pReg->task = NULL;
			break;
		}
		pReg++; 
	}
		
	TSK_enable();
}

#pragma CODE_SECTION(FAT__clearWorkDirReg, ".fat_code")
///
/// Function clears all workding directory registration.
///
void FAT__clearWorkDirReg( void )
{
	unsigned short	ii = MAX_CONCURRENT_WORKDIR;
	st_WORKDIRREG *	pReg = &workdirREG[0];
	st_CURWORKDIR *	pDir = &sysWORKDIR[0];
	
	// Don't bother me at this time.
	TSK_disable();

	while(ii--)
	{
		pReg->task = NULL;
		pReg->pDir = pDir;
		pDir++;
		pReg++; 
	}

	TSK_enable();
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
