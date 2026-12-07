/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to change directory to specified path.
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
#pragma CODE_SECTION(FAT_cd, ".fat_code")
///
/// Function changes current workding directory to specified path. Directory 
/// name MUST take the following format:
///
/// "DRIVE:/XDIR/YDIR/" 
/// "/XDIR/YDIR/"
/// "XDIR/YDIR/"
/// the tailing '/' character is OPTIONAL.
///
/// pName is NOT case sensitive.
///
///	@param pName
///			Path name.
/// @return
///			TRUE if directory successfully changed, otherwise FALSE.
///
BOOL FAT_cd(const char * pName)
{
	char *			pNext;
	st_CURWORKDIR *	pDir = FAT__getCurWorkDir();


	if(FAT__chg2PathDir(pName, &pNext, pDir) == FALSE)
		return FALSE;
		
	return FAT__cd(pNext, pDir);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
