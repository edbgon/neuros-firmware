/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides functions to manage the working directory path.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

#ifdef _RECORD_CURWORKDIR_PATH
/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__pathTruncate, ".fat_code")
///
/// Function truncate current path and go up once.
///
/// @param path
///			working direcotry path.
///
void FAT__pathTruncate(char * path)
{
	unsigned short	usLen;
	
	usLen = strlen(path) - 1;
	path += usLen;
	
	while(usLen--)
	{
		path--;
		if(*path == '/')
		{
			*(path+1) = 0;
			break;
		}
	}
}

#pragma CODE_SECTION(FAT__pathAppend, ".fat_code")
///
/// Function appends a name string to path.
///
/// @param path
///			working direcotry path.
/// @param pName
///			name string.
/// 
void FAT__pathAppend(char * path, const char * pName)
{
	unsigned short	usLen;
	
	usLen = strlen(path);
	path += usLen;
	while( (usLen < FAT_MAXLFN)&&(*pName != '/')&&(*pName != 0) )
	{
		*path++ = *pName++;
	}
	
	*path++ = '/';
	*path = 0;
}

#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
