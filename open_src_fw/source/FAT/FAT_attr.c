/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to change directory/file attributes.
///
/// <B>REVISION</B>
/// @li 10/18/2003 M.GAO	<br>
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

#pragma CODE_SECTION(FAT_attr, ".fatinit_code")
/// 
/// Function changes attribute of the specified file/directory. 
///
/// @param pName
///			Dir/file name.
/// @param attr
///			Target attributes.
/// @return
///			TRUE if attributes successfully changed, otherwise FALSE.
///
BOOL FAT_attr(const char * pName, unsigned short attr)
{
	long 			handle;
	unsigned long	sec;
	unsigned short  offset, word;
	st_FATDISK *	pDisk;
	char *			pNext;
	st_CURWORKDIR *	pDir = FAT__getCurWorkDir();
	st_CURWORKDIR	dir;
	st_FATFILEINFO 	info;
	
	dir = *pDir;

	if(FAT__chg2PathDir(pName, &pNext, &dir) == FALSE)
		return FALSE;
		
	handle = FAT__findFirst(pNext, &info, &dir);	
	if(handle == -1) return FALSE;
	else
	{
		FAT_findClose(handle);
		
		pDisk 	= dir.pDisk;
		sec 	= info.phySec;
		offset 	= info.wordOffset+5;
		
		FAT__readWord(sec, offset, &word, 1, FALSE, pDisk);
		
		word &= 0xFF00;
		word |= attr;

		FAT__writeWord(sec, offset, &word, 1, pDisk);
	}

	return FAT__flush(dir.pDisk);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
