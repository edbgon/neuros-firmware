/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to change directory to specified path.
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
BOOL FAT__cdRoot(DISK_ID disk, st_CURWORKDIR * pDir);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__cd, ".fat_code")
///
/// Function changes directory to specified path.
///
///	@param pName
///			Path name, search for '/' or NULL terminator.
/// @param pDir
/// 		working directory.
/// @return
///			TRUE if directory successfully changed, otherwise FALSE.
///
BOOL FAT__cd( const char * pName, st_CURWORKDIR * pDir )
{
	long			handle;
	st_FATFILEINFO	info;
	
	// Is this root?
	if( '/' == *pName )
	{
		if		(pDir->pDisk == &DiskD) return FAT__cdRoot(DISK_D, pDir);
		else if	(pDir->pDisk == &DiskC) return FAT__cdRoot(DISK_C, pDir);
		else 							return FALSE;
	}
	
	// Is this root?
	if( (':' == *(pName+1))&& ('/' == *(pName+2)) )
	{
		if		(('D' == *pName)||('d' == *pName)) 	return FAT__cdRoot(DISK_D, pDir);
		else if	(('C' == *pName)||('c' == *pName)) 	return FAT__cdRoot(DISK_C, pDir);
		else 										return FALSE;
	}
	

	if(FAT__strcmp(pName, ".") == 0 )									return TRUE;
	if( (FAT__strcmp(pName, "..") == 0) && (pDir->bIsRoot == TRUE) )	return TRUE;

	handle = FAT__findFirst(pName, &info, pDir);
	if(handle == -1 ) return FALSE;
	FAT_findClose(handle);

	// update the data cluster number of the current working directory
	pDir->startClus = info.startClus;	
	
	// It is root directory when startClus turns to 0 here.
	if( pDir->startClus == 0 ) 	pDir->bIsRoot = TRUE;
	else						pDir->bIsRoot = FALSE;
		
#ifdef _RECORD_CURWORKDIR_PATH
	if ( FAT__strcmp((const char *)pName, "..") == 0 ) FAT__pathTruncate(pDir->path);
	else FAT__pathAppend(pDir->path, (const char *)pName);
#endif
	
	return TRUE;
}


#pragma CODE_SECTION(FAT__cdRoot, ".fat_code")
///
/// Function changes directory to root of given disk. 
///
/// @param disk
///			Disk ID.
/// @param pDir
/// 		working directory.
/// @return
///			TRUE if directory successfully changed, otherwise FALSE.
///
BOOL FAT__cdRoot(DISK_ID disk, st_CURWORKDIR * pDir)
{
	unsigned short 	ii;
	
#ifdef _RECORD_CURWORKDIR_PATH
	char *			pC = pDir->path;
		
		for(ii=0; ii<FAT_MAXLFN; ii++) *pC++=0;		
		if(DISK_D == disk) 	strcpy(pDir->path, strDISKD);
		else				strcpy(pDir->path, strDISKC);
#endif							

	pDir->bIsRoot = TRUE;
	pDir->startClus = 0;
	
	if(DISK_D == disk)	pDir->pDisk = &DiskD;				
	else 				pDir->pDisk = &DiskC;

	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
