/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to change directory based on specified path.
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
#pragma CODE_SECTION(FAT__chg2PathDir, ".fat_code")
///
/// Function changes directory to directory part of a given path ignoring
/// the last part, no matter it is a directory or file. For example,
/// function will do the same thing on "dir1/dir2/file" and "dir1/dir2/dir".
///
///	@param pName
///			Path name.
/// @param pNext
///			last part path start.
/// @param pDir
/// 		working directory.
/// @return
///			TRUE if directory successfully changed and pNext points to a
///			valid path, otherwise FALSE.
///
BOOL FAT__chg2PathDir( const char * pName, char ** pNext, st_CURWORKDIR * pDir )
{
	unsigned short	usNum = 1;
	char *			pC = (char *)pName;
	unsigned short	ii = 0;
	
	if ( *pC == 0 )	return FALSE;

	while( (*pC != 0) && (ii < FAT_MAXLFN ) )
	{		
		if(*pC++ == '/') usNum++;
		ii++;
	}

	if( FAT_MAXLFN <= ii)	return FALSE;
	
	pC--;
	if( '/' == *pC ) usNum--;
	
	if( 1 == usNum )
	{
		*pNext = (char *)pName;
		return TRUE;
	}

	pC = (char *)pName;	
	while( --usNum )
	{
		if( FALSE == FAT__cd(pC, pDir)) return FALSE;
		while( '/' != *pC++ );
	}
	
	*pNext = pC;
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
