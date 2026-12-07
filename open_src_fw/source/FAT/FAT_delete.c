/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to delete file under current working directory.
///
/// <B>REVISION</B>
/// @li 10/18/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/15/2004 M.GAO	<br>
///		Directly report error if target directory does not exist.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_delete, ".fat_code")
///
/// Function deletes file ONLY under current working directory. 
///
/// @param pName
///			File to be deleted.
/// @return
///			TRUE if file is successfully deleted or does not exist, otherwise
///			FALSE.
///
BOOL FAT_delete( const char * pName )
{
	char *			pNext;
	long			handle;
	st_CURWORKDIR *	pDir = FAT__getCurWorkDir();
	st_CURWORKDIR	dir;
	st_FATFILEINFO	info;
	
	dir = *pDir;

	if(FAT__chg2PathDir(pName, &pNext, &dir) == FALSE)
		return FALSE;
		
	handle = FAT__findFirst(pNext, &info, &dir);
	if(-1 == handle) return FALSE;
	
	FAT__findClose(handle);
	
	FAT__delete(&info, &dir);

	return FAT__flush(dir.pDisk);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
