/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to add a child DB index to parent record.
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
#pragma CODE_SECTION(DB__addChildIdx, ".db_code")
///
/// Function adds a child DB index to parent record.
///
/// @param pRecord
///		Parent DB record.
/// @param fldidx
///		Child DB field index.
/// @param childMdb
///		Child MDB offset.
/// @return
/// 	TRUE if successfully added, otherwise FALSE.
///
BOOL DB__addChildIdx(DB_DATA *		pRecord, 
					 DB_FIELDIDX	fldidx, 
				     DB_MDBOFFSET	childMdb)
{
	unsigned short		ii;
	DB_RECLEN			len;
	BOOL				bFOUND;
	unsigned short *	pD;
	unsigned short *	pT;
	unsigned short *	pS;
	unsigned long		mdb;
	unsigned short      buf[4];
	
	pD = DB__locateField(pRecord, fldidx);
	len = DB__recordLen(pRecord);
	
	bFOUND = FALSE;
	while(1)
	{
		if(*pD == DB_ESCCHAR) pD++;
  		else if( (*pD==DB_RECDLMT) ||(*pD==DB_FLDDLMT) )  break;
		
		mdb = (unsigned long)(*pD++)<<16;		
		
		if(*pD == DB_ESCCHAR) pD++;		
		else if( (*pD==DB_RECDLMT) ||(*pD==DB_FLDDLMT) )  break;
		
		mdb |= (unsigned long)(*pD);

		if( mdb	== childMdb) return TRUE;
		
		else if( (mdb == 0L)&&(bFOUND == FALSE) )
		{
			pT = pD-1;
			bFOUND = TRUE;
		}
			
		pD++;
	}
	
	
	pS = buf;
	ii = (unsigned long)childMdb>>16;
	if( (ii == DB_FLDDLMT)||(ii == DB_RECDLMT)||(ii == DB_BAGDLMT)||(ii == DB_ESCCHAR) ) 
	{
		*pS++ = DB_ESCCHAR;
	}
	*pS++ = ii;
	ii = childMdb&0x0ffff;
	if( (ii == DB_FLDDLMT)||(ii == DB_RECDLMT)||(ii == DB_BAGDLMT)||(ii == DB_ESCCHAR) ) 
	{
		*pS++ = DB_ESCCHAR;
	}
	*pS++ = ii;
	ii = pS-buf;
	
	if( (bFOUND == TRUE)&&(ii == 2) )
	{
		*pT++ = (unsigned long)childMdb>>16;
		*pT   = childMdb&0x0ffff;
		return TRUE;
	}
	
	// Insert to end of field anyway.
	memmove( pD+ii, pD, len-(pD -(unsigned short *)pRecord)+1);
	pS = buf;
	while(ii--) *pD++ = *pS++;

	return TRUE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
