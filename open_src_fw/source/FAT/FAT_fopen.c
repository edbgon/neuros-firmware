/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to open a file.
///
/// <B>REVISION</B>
/// @li 10/13/2003 M.GAO	<br>
///     Initial creation.
/// @li 11/12/2003 M.GAO	<br>
///		Added runtime ID protection to file pointer.
/// @li 07/09/2004 M.GAO	<br>
///		Update file starting cluster into the directory entry right after
///		creation to support file revival after system crash.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_fopen, ".fat_code")
/// 
/// Function opens the file specified by pName in a mode specified by eMode
/// under current working directory. Functoin will NOT change the current 
/// working directory. Function will NOT open or create any directory. 
/// pName is NOT case sensitive.
///
/// @param pName
///			file name.
/// @param eMode
///			file open mode.
/// @return
///			file pointer if successfully opened, other wise NULL.
///
File * FAT_fopen(const char * pName, FOPEN_MODE eMode ) 
{
	st_CURWORKDIR *			pDir = FAT__getCurWorkDir();
	st_CURWORKDIR			dir;
	
	dir = *pDir;

	return FAT__fopen(pName, eMode, &dir);	
}


#pragma CODE_SECTION(FAT_bfopen, ".fat_code")
/// 
/// Function opens the file with supplied file object buffer.
///
/// @param pName
///			file name.
/// @param eMode
///			file open mode.
/// @param file
///			file object pointer, if NULL, operation is the same as that of FAT_fopen.
/// @return
///			file pointer if successfully opened, other wise NULL.
///
File * FAT_bfopen(const char * pName, FOPEN_MODE eMode, File * file ) 
{
	st_CURWORKDIR *			pDir = FAT__getCurWorkDir();
	st_CURWORKDIR			dir;
	
	dir = *pDir;
	
	if(file) 
	{
		file->flag = 0;
		return FAT__bfopen(pName, eMode, file, &dir);
	}
	
	return FAT__fopen(pName, eMode, &dir);	
}

//#pragma CODE_SECTION(FAT_frevive, ".fat_code")
#pragma CODE_SECTION(FAT_frevive, ".diskdb_code")
///
/// Function checks to revive unclosed file.
///
/// @param pName
///			file name.
/// @return
///			TRUE if file successfully revived, otherwise FALSE.
///
BOOL FAT_frevive(const char * pName)
{
	st_CURWORKDIR *			pDir = FAT__getCurWorkDir();
	st_CURWORKDIR			dir;
	char *					pNext;
	long					handle;
	st_FATFILEINFO			info;
	st_FATDISK *			pDisk;

	dir = *pDir;
	
	if(FAT__chg2PathDir(pName, &pNext, &dir) == FALSE)	return FALSE;

	pDisk = dir.pDisk;	
	
	handle = FAT__findFirst(pNext, &info, &dir );
	if(handle != -1) 
	{
		unsigned long 	nextClus, 
						curClus = info.startClus,
						clusNum = 1;

		FAT_findClose(handle);
		
		while(curClus != pDisk->EOC)
		{
			nextClus = FAT__clusEntry(curClus, pDisk);
			if(nextClus == 0L)
			{
				FAT__updateCopyOfFAT(curClus, pDisk->EOC, 1, 0, pDisk);
				FAT__updateSecondCopyOfFAT(info.startClus, pDisk);
				
				// Update the size field of directory entry.
				{
					unsigned short 	tmpSizeHi, tmpSizeLo, wordOffset;
					unsigned long	phySec, size;
					
					size = clusNum*pDisk->wordsPerClus*2;

					tmpSizeHi = (unsigned short)((size >>16) & 0x0000FFFF);
					tmpSizeHi = ((tmpSizeHi<<8) & 0xFF00) | ((tmpSizeHi>>8) & 0x00FF);
				
					tmpSizeLo = (unsigned short)((size) & 0x0000FFFF);
					tmpSizeLo = ((tmpSizeLo<<8) & 0xFF00) | ((tmpSizeLo>>8) & 0x00FF);
			
					// Update dir entry.
					phySec 		= info.phySec;
					wordOffset 	= info.wordOffset;
							
					// size LOW 
					FAT__writeWord(phySec, (unsigned short)(wordOffset + 14), &tmpSizeLo, 1, pDisk);
			
					// size HIGH 
					FAT__writeWord(phySec, (unsigned short)(wordOffset + 15), &tmpSizeHi, 1, pDisk);	
				}
				
				FAT__flush(pDisk);
				break;
			}
			else
			{
				curClus = nextClus;
				clusNum++;
			}			
		}
		
		return TRUE;
	}
	
	return FALSE;
}


#pragma CODE_SECTION(FAT__fopen, ".fat_code")
/// 
/// Function opens the file specified by pName in a mode specified by eMode
/// under given working directory. Functoin will NOT change the current 
/// working directory. Function will NOT open or create any directory. 
/// pName is NOT case sensitive.
///
/// @param pName
///			file name.
/// @param eMode
///			file open mode.
/// @param pDir
///			working directory.
/// @return
///			file pointer if successfully opened, other wise NULL.
///
File * FAT__fopen(const char * pName, FOPEN_MODE eMode, st_CURWORKDIR * pDir ) 
{
	File  *					file;

	file = (File *)malloc(sizeof(File));
	if(file)
	{
		if(NULL == FAT__bfopen(pName, eMode, file, pDir))
		{
			free(file);
			file = NULL;
		}
		else file->flag = FILE_OBJ_ALLOCATED;
	}
	
	return file;	
}


#pragma CODE_SECTION(FAT__bfopen, ".fat_code")
/// 
/// Function opens the file specified by pName in a mode specified by eMode
/// under given working directory. Functoin will NOT change the current 
/// working directory. Function will NOT open or create any directory. 
/// pName is NOT case sensitive.
///
/// @param pName
///			file name.
/// @param eMode
///			file open mode.
/// @param file
///			file object pointer.
/// @param pDir
///			working directory.
/// @return
///			file pointer if successfully opened, other wise NULL.
///
File * FAT__bfopen(const char * pName, FOPEN_MODE eMode, File * file, st_CURWORKDIR * pDir ) 
{
	unsigned short			usNum;
	unsigned short			wordOffset;
	unsigned long			phySec;
	unsigned long			clus;	
	long					handle;
	char *					pNext;
	st_FATDISK *			pDisk;
	st_FATFILEINFO			info;
	File *					fcpy = file;
	
	if(FAT__chg2PathDir(pName, &pNext, pDir) == FALSE)	return NULL;

	file->hdlID = FAT__getHdlID();
	if(file->hdlID == 0) 
	{
		return NULL;
	}
	
	handle = FAT__findFirst(pNext, &info, pDir );
	if(handle != -1) FAT_findClose(handle);
	

	pDisk 				= pDir->pDisk;	
	file->mode 			= eMode;
	file->pDisk 		= pDisk;
	file->flushedSize 	= 0;
	file->ptr 			= 0;
	
	if(rb == eMode)
	{
		if( (handle == -1) ||(info.size == 0) )
		{
			file = NULL;
		}
		else
		{
			clus = info.startClus;				
			usNum = FAT__findNxtOcupdClus(clus, pDisk);
	
			file->size = (info.size + 1)/2;
			file->startClus = clus;
			file->curClus = clus;
			file->preBroknClus = clus;
			file->nxtBroknClus = clus+usNum;
					
			file->curPhySec = FAT__calcPhySecOfClus(clus, pDisk);
			file->curSecOffsetInClus = 0;
			file->curWordOffsetInSec = 0;
		}
	}
	
	else if( (-1==handle)&&((wb==eMode)||(ab==eMode)||(r_b==eMode)) )
	{
		if(FAT__createFile(pNext,0, &phySec, &wordOffset, pDir) == FALSE)
		{
			file = NULL;
		}
		else
		{
			usNum = FAT__findNxtAvlblClus(&clus, pDisk->maxFndClus, pDisk);
			if(usNum == 0)
			{
				file = NULL;
			}
			else
			{
				file->dirEntphySec 		= phySec;
				file->dirEntwordOffset	= wordOffset;
			
				file->startUpdtClus = clus;
				file->startClus 	= clus;				
				file->curClus 		= clus;
				file->preBroknClus 	= clus;
				file->nxtBroknClus 	= clus + usNum - 1;
				file->centClus 		= clus + usNum/2;
				file->curPhySec 	= FAT__calcPhySecOfClus(clus, pDisk);
				
				file->size 			= 0L;
				file->curSecOffsetInClus = 0;
				file->curWordOffsetInSec = 0;
				
				// Update the start cluster field of directory entry.
				{
					unsigned short 	tmpClusHi, tmpClusLo, wordOffset;
					unsigned long	phySec;

					// Byte-swap to match "PC endian"
					tmpClusHi = (unsigned short)((file->startClus >>16) & 0x0000FFFF);
					tmpClusHi = ((tmpClusHi<<8) & 0xFF00) | ((tmpClusHi>>8) & 0x00FF);
				
					tmpClusLo = (unsigned short)(file->startClus & 0x0000FFFF);
					tmpClusLo = ((tmpClusLo<<8) & 0xFF00) | ((tmpClusLo>>8) & 0x00FF);
	
					// Update dir entry.
					phySec 		= file->dirEntphySec;
					wordOffset 	= file->dirEntwordOffset;
							
					// start cluster low.
					FAT__writeWord(phySec, (unsigned short)(wordOffset + 13), &tmpClusLo, 1, pDisk);
							
					// start cluster high.
					FAT__writeWord(phySec, (unsigned short)(wordOffset + 10), &tmpClusHi, 1, pDisk);
					
					FAT__flush(pDisk);
				}
			}
		}		
	}
	
	else if( wb == eMode )
	{
		FAT__releaseClus(info.startClus, pDisk);
		file->dirEntphySec 		= info.phySec;
		file->dirEntwordOffset	= info.wordOffset;

		usNum = FAT__findNxtAvlblClus(&clus, pDisk->maxFndClus, pDisk);
		if(usNum == 0)
		{
			file = NULL;
		}
		else
		{
			file->startUpdtClus = clus;
			file->startClus 	= clus;				
			file->curClus 		= clus;
			file->preBroknClus 	= clus;
			file->nxtBroknClus 	= clus + usNum - 1;
			file->centClus 		= clus + usNum/2;
			file->curPhySec 	= FAT__calcPhySecOfClus(clus, pDisk);
			
			file->size 			= 0L;
			file->curSecOffsetInClus = 0;
			file->curWordOffsetInSec = 0;
		}
	}
	
	else if( (ab == eMode)||(r_b == eMode) )
	{
		file->size	 			= (info.size + 1)>>1;
		file->flushedSize 		= file->size;				

		file->dirEntphySec 		= info.phySec;
		file->dirEntwordOffset	= info.wordOffset;
				
		clus 					= info.startClus;
		file->startClus 		= clus;
		FAT__fseek(file, 0, SEEK_TAIL);

		clus 				= file->curClus;
		file->startUpdtClus = clus;
		file->centClus 		= clus;
	}

	else 
	{
		file = NULL;
	}

	if( (file)&&((wb==eMode)||(ab==eMode)||(r_b==eMode)) )
	{
		pDisk->wrFileNum++;
	}
	
	if(NULL == file)
	{
		FAT__releaseHdlID(fcpy);
	}
	return file;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
