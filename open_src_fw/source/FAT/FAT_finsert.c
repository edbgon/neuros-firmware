/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to carry out data insertion into file.
///
/// <B>REVISION</B>
/// @li 10/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 05/04/2004 M.GAO	<br>
///		Rewrite to get rid of the buffer size limit.
/// @li 05/26/2004 M.GAO	<br>
///		Added support to append data to the end of file with arbitrary length.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define BUF_LEN					512

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT_finsert, ".fat_code")
///
/// This function is used to insert data inside of file. This is a standalong
/// function, meaning no OPEN/CLOSE action needed before/after.
/// Basically there are tow insert modes:
/// 1. endOffset = 0
/// When insert data, the origin data from the insert point will be moved backward
/// to make space for new data. So the file's boundary and size will change after
/// new data is inserted.
/// 2. endOffset > 0
/// In this situation, endOffset must larger than ( offset + len ),
/// when insert data, the old data before endOffset will be moved backward,
/// the old data after endOffset will stay there. So the size and boundary
/// of the file will not be changed. For example, a file is 50 words long,
/// offset = 10; len = 2; endOffset = 20, after function returns, the words
/// after 20 remain the same, data at 10 and 11 are new, data from 12 to
/// 19 are old data, but they have been moved from location 10, the old data
/// data at 18 and 19 have been removed since they have crossed the boundary
/// at 20.
///
/// @param file
///			file pointer, has to be opened in r_b mode.
/// @param offset
///			the insert point counting from begining of file.
/// @param pData
///			the data to be inserted.
/// @param len
///			the length of the new data in words.
/// @param endOffset
///   		the boundary of the old data to be moved.
/// @return
///			TRUE if successful, otherwise FALSE.
///
BOOL FAT_finsert(File *					file, 
				 unsigned long			offset, 
				 const unsigned short * pData, 
				 unsigned short			len,
				 unsigned long			endOffset)
{
	unsigned short	buf[BUF_LEN];
	unsigned short	rdLen;
	unsigned short	wrLen;
	unsigned long	startOffset;
	
	if( 0 == len ) return TRUE;
	if( (endOffset < offset+len)&&(0 != endOffset) ) return TRUE;
	
	
	if(0 == endOffset) 
	{
		unsigned long oldSize;
		
		oldSize  	= file->size;
		
		if(file->size < offset+len)
		{
			unsigned short tmp;
			
			tmp = file->size-offset;
			
			FAT_fseek(file, 0, SEEK_TAIL);
			FAT_fwrite(file, (unsigned short *)pData-tmp, len-tmp);
			len = tmp;
			
			endOffset   = file->size;
			startOffset = offset;
		}
		else
		{
			endOffset   = file->size;
			startOffset = endOffset-len;			
		}
		
		rdLen = len;			

		while(rdLen)
		{
			if(rdLen > BUF_LEN)	wrLen = BUF_LEN;
			else wrLen = rdLen;
	
			FAT_fseek(file, startOffset, SEEK_HEAD);
			FAT_fread(file, buf, wrLen);
			
			FAT_fseek(file, endOffset, SEEK_HEAD);
			FAT_fwrite(file, buf, wrLen);
			
			rdLen -= wrLen;
			startOffset += wrLen;
			endOffset += wrLen;
		}
		
		endOffset = oldSize;
	}

	startOffset = endOffset - len;
	rdLen = startOffset - offset;	
		
	while(rdLen)
	{
		if(rdLen > BUF_LEN)	wrLen = BUF_LEN;
		else wrLen = rdLen;
	
		FAT_fseek(file, startOffset-wrLen, SEEK_HEAD);
		FAT_fread(file, buf, wrLen);
			
		FAT_fseek(file, endOffset-wrLen, SEEK_HEAD);
		FAT_fwrite(file, buf, wrLen);
			
		rdLen -= wrLen;
		startOffset -= wrLen;
		endOffset -= wrLen;
	}
		
	FAT_fseek(file, offset, SEEK_HEAD);
	FAT_fwrite(file, (unsigned short *)pData, len);
	
	return TRUE;
}



/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
