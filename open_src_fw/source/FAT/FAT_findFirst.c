/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to find first directory or file under current
/// working directory.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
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
#pragma CODE_SECTION(FAT_findFirst, ".fat_code")
///
/// Function finds the first valid directory or file under current directory.
/// If any time function returns a valid handle, caller has to call 
/// FAT_findClose(...) to release control objects.
/// If pName is NULL, function returns the first valid entry, this is so-called
/// limited wildcard support.
///
/// @param pName
///			Dir/file name to be found if any.
/// @param pInfo
///			Dir/file info buffer.
/// @return
///			find handle that can be used by findnext(...), -1 otherwise.
///
long FAT_findFirst(const char * pName, st_FATFILEINFO * pInfo )
{
	st_CURWORKDIR 	dir;
	st_CURWORKDIR * pDir = FAT__getCurWorkDir();
	
	dir = *pDir;
	
	return( FAT__findFirst(pName, pInfo, &dir) );
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
