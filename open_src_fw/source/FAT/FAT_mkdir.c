/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to create directory under current working directory.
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
#pragma CODE_SECTION(FAT_mkdir, ".fat_code")
///
/// Function creates directory under current working directory if not exists 
/// already. Root directory can NOT be created by definition. Function does not 
/// translate path delimiters, which means only one directory can be created
/// per call.
/// No character validity function here, it is the caller's responsibility to 
/// make sure pDirName points to valid dir name.
///
/// @param pDirName
///			Directory name.
/// @return
/// 		TRUE if directory successfully created, otherwise FALSE.
///
BOOL FAT_mkdir(const char * pDirName)
{
	st_CURWORKDIR *		pDir = FAT__getCurWorkDir();
	st_CURWORKDIR		dir;
		
	dir = *pDir;
	
	return(FAT__mkdir(pDirName, &dir));
}


#pragma CODE_SECTION(FAT__mkdir, ".fat_code")
///
/// Function creates directory under given working directory if not exists 
/// already. Root directory can NOT be created by definition. Function does not 
/// translate path delimiters, which means only one directory can be created
/// per call.
/// No character validity function here, it is the caller's responsibility to 
/// make sure pDirName points to valid dir name.
///
/// @param pDirName
///			Directory name.
/// @return
/// 		TRUE if directory successfully created, otherwise FALSE.
///
BOOL FAT__mkdir(const char * pDirName, st_CURWORKDIR * pDir)
{
	long 				handle;
	char *				pNext;
	st_FATFILEINFO 		info;
		
	if(FAT__chg2PathDir(pDirName, &pNext, pDir) == FALSE)
		return FALSE;
		
	handle = FAT__findFirst(pNext, &info, pDir);
	if(handle != -1)
	{
		FAT_findClose(handle);
		return TRUE;			
	}
	
	return(FAT__createFile((const char *)pNext, FAT_ATTR_DIR, NULL, NULL, pDir));
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
