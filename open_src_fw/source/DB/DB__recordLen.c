/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to return length of record in words.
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
#pragma CODE_SECTION(DB__recordLen, ".db_code")
/// 
/// Function returns length in words of the specified record field. 
///
/// @param pRecord
///			DB record.
/// @return
///			Record length in words.
///
DB_RECLEN DB__recordLen(const DB_DATA * pRecord)
{	
	unsigned short *	pR;
	
	pR = (unsigned short *) pRecord;
	
	if(*pR == DB_RECDLMT)	return 0;

	while( 1 ) 
	{
		pR++;
		
		if( *pR == DB_RECDLMT ) 
		{
			if( *(pR-1) != DB_ESCCHAR ) break;
		}		
	}
	
	return (pR-(unsigned short *)pRecord+1);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
