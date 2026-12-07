/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to set field data pointer.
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
#pragma CODE_SECTION(DB__locateField, ".db_code")
///
/// Function locates poition of the specified field.
/// 
/// @param pRecord
///			DB record data.
/// @param fldIdx
///			Field index.
/// @return
///			Field data start pointer if specified field found, otherwise NULL.
///
DB_DATA * DB__locateField(const DB_DATA * pRecord, DB_FIELDIDX fldIdx)
{

	const unsigned short *	pSrc;
	unsigned short			count;
	
	count = 0;
	
	/* Skip the record flag. */
	pSrc = (unsigned short *)pRecord + 1;

	if( fldIdx != 0 )
	{
		while( 1 ) 
		{	
			if(*pSrc == DB_ESCCHAR) pSrc += 2;
			
			if(*pSrc == DB_RECDLMT) 
			{				
				/* End of record, field not found. */
				return NULL;
			}
	
			if(*pSrc == DB_FLDDLMT) 
			{				
				/* Field detected. */
				count++;
				
				if( count == fldIdx ) 
				{
					pSrc++;
					break;
				}
			}
			
			pSrc++;
		}
	}
	
	return((DB_DATA *)pSrc);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
