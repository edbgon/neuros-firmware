/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to fetch DB record.
///
/// <B>REVISION</B>
/// @li 10/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "db.h"
#include "db_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(DB__getRecord, ".db_code")
/// 
/// Function reads back a record from specified file. It is the caller's 
/// responsibility to make sure buffer is long enough to hold the record
/// with maximum length.
///
/// @param file
///			DB data file.
/// @param pData
///			DB record data buffer.
/// @return
///			TRUE if valid record is found, otherwise FALSE.
///
BOOL DB__getRecord(File * file, DB_DATA * pData)
{
	unsigned short *    p;
	unsigned short		len;
	
	// This is from queryFirst.
	if(pData == NULL) return TRUE;
	
	// Let's split it to speed up, since normally record will be 
	// 256 words less.
	
	p = (unsigned short *)pData;
	len = FAT_fread(file, p, DB_MAXRECLEN/2);
	
	// check for record delimiter, for safe?.
	while( 1 ) 
	{
		if( *p == DB_RECDLMT ) 
		{			
			if( *(p-1) != DB_ESCCHAR ) return TRUE;
		}
		p++;
		if ( (p-(unsigned short *)pData) >= len ) break;
	}

	// Second attempt.
	if( len != DB_MAXRECLEN/2) return FALSE;
	
	p = (unsigned short *)pData+DB_MAXRECLEN/2;
	len = FAT_fread(file, p, DB_MAXRECLEN/2);
	
	// check for record delimiter, for safe?.
	while( 1 ) 
	{
		if( *p == DB_RECDLMT ) 
		{			
			if( *(p-1) != DB_ESCCHAR ) return TRUE;
		}
		p++;
		if ( (p-(unsigned short *)pData) == len ) break;
	}
	
	return TRUE;	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
