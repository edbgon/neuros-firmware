/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides functions to copy a single file or directory.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/28/2004 M.GAO	<br>
///		Fetch current working directory before parsing the src and dst directory.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
///
/// Default copy buffer length.
#define COPY_BUF_LEN 256

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(FAT_copyFile, ".fatinit_code")
/// 
/// Copy srcFile to dstFile. NOTE that if file name does not contain drive letter, 
/// file shall be relative to current working directory.
///
/// NOTE that, the source file must be different from the destination file. This 
/// function does not deal with the situation that the both files are the same name
/// and in the same direcotry. For example, 
/// FAT_copyFile( "c:/abc/a.mp3", "c:/abc/a.mp3"); // wrong, same file same directory!!
///
/// @param srcFile
///			Source file name.
/// @param dstFile
///			Destination file name.
/// @param cpybuf
///			Supplied copy buffer if not NULL.
/// @param buflen
///			Supplied copy buffer length.
/// @return 
///			TRUE if successfully copied, otherwise FALSE.
///
BOOL FAT_copyFile( const char * srcFile,
				   const char * dstFile,
				   USHORT *		cpybuf,
				   USHORT		buflen )
{
	File *srcFP, *dstFP;
	USHORT 	 localbuf[COPY_BUF_LEN];
	USHORT 	 len;
	USHORT * buf;
	
	if(buflen&&cpybuf) buf = cpybuf;
	else
	{
		buflen = COPY_BUF_LEN;
		buf    = localbuf;
	}
	 
	FAT_assert(srcFile&&dstFile, FAT_COPYFILE);

	/* open source file with read mode */
	srcFP = FAT_fopen( srcFile, rb );
	if ( srcFP == NULL ) return FALSE;

	/* open destination file with write mode */
	dstFP = FAT_fopen( dstFile, wb );
	if ( dstFP == NULL ) 
	{
		FAT_fclose(srcFP);
		return FALSE;
	}
	
	while ( 1 )
	{
		len = FAT_fread( srcFP, buf, buflen );
		if(len) FAT_fwrite( dstFP, buf, len );
		else break;
	}

	FAT_fclose( dstFP );
	FAT_fclose( srcFP );
	return TRUE;
}

#pragma CODE_SECTION(FAT_copyDir, ".fatinit_code")
/// 
/// Copy all files in srcDir to dstDir. NOTE that this function recursively copy the 
/// subdirectory to dstDir.
/// If directory name does not contain drive letter, directory shall be relative to 
/// current working directory. 
/// If dstDir is NULL, copy source dirctory to current working directory.
/// The current directory will be dstdir after the copying is done.
///
/// NOTE that the dstDir doesn't include the destination directory name, for example
/// FAT_copyDir( "c:/woid", "d:/" ); This will create D:/woid, if d:/ alread has woid directory
/// it will go to that dir, then copy all content
/// to d:/woid.  FAT_copyDir( "c:/woid", "d:/woid" ) meaning copy content of c:/woid to
/// d:/woid/woid.
///
/// NOTE that the source directory must be different from the target directory.
/// This function doesn't handle this case. For example, 
/// FAT_copyDir( "c:/woid", "c:/"); // wrong, same directory!!
///
/// NOTE that the srcDir can NOT be root directory. This will be fixed in near future.
/// This function uses stack to copy directory recursivly, so be careful, don't copy a directory
/// which has too many sub-dir
///
/// @param srcDir
///			Source directory name.
/// @param dstDir
///			Destination directory name.
/// @param cpybuf
///			Supplied copy buffer if not NULL.
/// @param buflen
///			Supplied copy buffer length.
/// @return 
///			TRUE if successfully copied, otherwise FALSE.
///
BOOL FAT_copyDir( const char * srcDir,
				  const char * dstDir,
				  USHORT *	   cpybuf,
				  USHORT	   buflen )
{
	char *			pSrcNext;
	char *			pDstNext;
	File *			dstFP;
	File *			srcFP;
	st_FATDISK *	pDisk;
	USHORT 			len;
	USHORT			usNum;
	USHORT			oldRoundCounter;
	USHORT			newRoundCounter;
	ULONG			clus;
	long			handle;
	unsigned long	srcClus;
	BOOL			bSrcIsRoot;
	BOOL			bDirFound = TRUE;
	BOOL			bSecondRound = FALSE;
 	st_FATFILEINFO 	info;
	USHORT 			localbuf[COPY_BUF_LEN];
	USHORT *        buf;
	st_CURWORKDIR 	srcWorkDir;
	st_CURWORKDIR	dstWorkDir;

	srcWorkDir = *FAT__getCurWorkDir();
	dstWorkDir = srcWorkDir;
	
	if(buflen&&cpybuf) buf = cpybuf;
	else
	{
		buflen = COPY_BUF_LEN;
		buf    = localbuf;
	}
		
	FAT_assert(srcDir&&dstDir, FAT_COPYDIR);

	if(FAT__chg2PathDir(srcDir, &pSrcNext, &srcWorkDir) == FALSE)	return FALSE;
	if(FAT__chg2PathDir(dstDir, &pDstNext, &dstWorkDir) == FALSE)	return FALSE;

	// Let's remember where current directory starts and if it is the ROOT.
	srcClus 	= srcWorkDir.startClus;	
	bSrcIsRoot 	= srcWorkDir.bIsRoot;
	
	// Directory does not exist, report error.
	if(FAT__cd(pSrcNext, &srcWorkDir) == FALSE) return FALSE;
	if(FAT__cd(pDstNext, &dstWorkDir) == FALSE) return FALSE;
	FAT__mkdir(pSrcNext, &dstWorkDir);
	FAT__cd(pSrcNext, &dstWorkDir);			
	
	oldRoundCounter = 0;
	newRoundCounter = 0;

	// Check to copy.
	while(1)
	{
		bDirFound = FALSE;
		
		// Skip '.' and '..' entries.
		handle = FAT__findFirst(NULL, &info, &srcWorkDir);
		FAT__findNext(handle, &info);
		
		// First round, copy all files.
		while( FAT__findNext(handle, &info) != FALSE )
		{
			if( (info.attr & ( FAT_ATTR_DIR|FAT_ATTR_VOLUME)) == FAT_ATTR_DIR )
			{								
				if(bSecondRound == TRUE)
				{
					if(0 == oldRoundCounter) 
					{
						bSecondRound = FALSE;
						newRoundCounter++;
					}
					else oldRoundCounter--;
				}
				else
				{
					FAT__findClose(handle);
					
					// New subdir found, cd to it.
					bSecondRound 	= FALSE;
					bDirFound 		= TRUE;					
				
					// Go one subdir further.
					FAT__cd((const char *)info.lname, &srcWorkDir);
					FAT__mkdir((const char *)info.lname, &dstWorkDir);
					FAT__cd((const char *)info.lname, &dstWorkDir);				
					break;
				}
			}
			else 
			{
				// If it is a file, copy it directly.
				// rb mode open src.
				srcFP = (File *)malloc(sizeof(File));
				if(srcFP == NULL) return FALSE;
				srcFP->hdlID = FAT__getHdlID();
				if(srcFP->hdlID == 0) 
				{
					free(srcFP);
					return FALSE;
				}
				
				pDisk 				= srcWorkDir.pDisk;
				srcFP->mode 		= rb;
				srcFP->pDisk 		= pDisk;
				srcFP->flushedSize 	= 0;
				srcFP->ptr 			= 0;
				srcFP->flag 		= FILE_OBJ_ALLOCATED;
				clus = info.startClus;				
				usNum = FAT__findNxtOcupdClus(clus, pDisk);
				
				srcFP->size = (info.size + 1)/2;
				srcFP->startClus = clus;
				srcFP->curClus = clus;
				srcFP->preBroknClus = clus;
				srcFP->nxtBroknClus = clus+usNum;
								
				srcFP->curPhySec = FAT__calcPhySecOfClus(clus, pDisk);
				srcFP->curSecOffsetInClus = 0;
				srcFP->curWordOffsetInSec = 0;

				dstFP = FAT__fopen((const char *)info.lname, wb, &dstWorkDir );
				
				if(dstFP == NULL)
				{
				 	FAT_fclose(srcFP);
				 	return FALSE;
				}
				while ( 1 )
				{
					len = FAT_fread( srcFP, buf, buflen );
					if(len) FAT_fwrite( dstFP, buf, len );
					else break;
				}
				FAT_fclose( dstFP );
				FAT_fclose( srcFP );	
			}
		}
		
		if(bDirFound == FALSE) 
		{
			// This subdir is fully copied now, cd to parent.
			bSecondRound 	= TRUE;			
			oldRoundCounter = newRoundCounter;
			FAT__findClose(handle);			   			
   		
			// Go up one level.
			FAT__cd(strDOTDOT, &srcWorkDir);
			FAT__cd(strDOTDOT, &dstWorkDir);
			
			if( (srcClus == srcWorkDir.startClus)&&(bSrcIsRoot ==  srcWorkDir.bIsRoot) )	break; 
		}
	}
	return TRUE;	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
