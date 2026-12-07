/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to delete directory under current working directory.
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
static BOOL _deleteDir(const char *, st_CURWORKDIR *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_rmdir, ".fat_code")
///
/// Function removes the given directory under current working directory and
/// any subdirs or files. 
///
/// @param pDirName
///			Directory that is going to be removed.
/// @return
///			TRUE if directory is successfully removed or does not exist,
///			otherwise FALSE.
///
BOOL FAT_rmdir(const char * pDirName )
{
 	char *			pNext;
	st_CURWORKDIR *	pDir = FAT__getCurWorkDir();
	st_CURWORKDIR	dir;
	
	dir = *pDir;

	if(FAT__chg2PathDir(pDirName, &pNext, &dir) == FALSE)
		return FALSE;
		
	_deleteDir(pNext, &dir);

	return FAT__flush(dir.pDisk);
}

#pragma CODE_SECTION(_deleteDir, ".fat_code")
// Function deletes directory under current workding directory.
// This function is written NOT recursive to make stack usage predictable.
static BOOL _deleteDir(const char * pDirName, st_CURWORKDIR * pDir )
{
	long			handle;
	unsigned long	clus;
	BOOL			bIsRoot;
	BOOL			bDirFound = TRUE;
	BOOL			bSecondRound = FALSE;
 	st_FATFILEINFO 	info;

	// Let's remember where current directory starts and if it is the ROOT.
	clus 		= pDir->startClus;	
	bIsRoot 	= pDir->bIsRoot;
	
	// Directory does not exist, do not report error.
	if(FAT__cd(pDirName, pDir) == FALSE) return TRUE;
	
	// Check to clean up current directory before deleting.
	while(1)
	{
		bDirFound = FALSE;
		
		// Skip '.' and '..' entries.
		handle = FAT__findFirst(NULL, &info, pDir);
		FAT__findNext(handle, &info);
		
		// First round, delete all files.
		while( FAT__findNext(handle, &info) != FALSE )
		{
			if( (info.attr & ( FAT_ATTR_DIR|FAT_ATTR_VOLUME)) == FAT_ATTR_DIR )
			{								
				if(bSecondRound == TRUE)
				{
					bSecondRound = FALSE;
					
					// Delete current empty directory.
					FAT__delete(&info, pDir);					
				}
				else
				{
					FAT__findClose(handle);
					
					// New subdir found, cd to it.
					bSecondRound 	= FALSE;
					bDirFound 		= TRUE;					
				
					// Go one subdir further.
					FAT__cd((const char *)info.lname, pDir);				
					break;
				}
			}
			else 
			{
				// If it is a file, delete it directly.
				FAT__delete(&info, pDir);
			}
		}
		
		if(bDirFound == FALSE) 
		{
			// This subdir is clean now, set this second round flag to 
			// delete it next.
			bSecondRound = TRUE;			
			FAT__findClose(handle);			   			
   		
			// Go up one level.
			FAT__cd(strDOTDOT, pDir);
			
			if( (clus == pDir->startClus)&&(bIsRoot == pDir->bIsRoot) )	break; 
		}
	}
	
	// Finally, find the delete the target directory.
	handle = FAT__findFirst(pDirName, &info, pDir);
	FAT__findClose(handle);
	
	// Delete current empty directory.
	FAT__delete(&info, pDir);

	return TRUE;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
