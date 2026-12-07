/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to return various DB file name.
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
#pragma CODE_SECTION(DB__name, ".db_code")
///
/// Function returns the database header file name.
///
/// @param id
///			DB ID.
/// @param ext
///			Extention specifier.
/// @return
///			DB file name pointer.
DB_FNAME DB__name(DB_ID id, DB_FEXTNAME	ext)
{	
	unsigned short	len = DB_registration[id].len;
#ifdef DB_REGIST2SRAM
	static char     DBnameBUF[DB_MAXLFN]; 
	char *		    pC = &DBnameBUF[len-1];
	GEN_rdSRAM(DB_registration[id].fname, (unsigned short *)DBnameBUF, len+1);	
#else
	char *          pC = DB_registration[id].fname;
#endif
	
	switch( ext ) 
	{
		case MDB:
			*pC-- = 'b';
			*pC-- = 'd';
			*pC   = 'm';
			break;
		
		case SAI:
			*pC-- = 'i';
			*pC-- = 'a';
			*pC   = 's';
			break;
	
		case PAI:
			*pC-- = 'i';
			*pC-- = 'a';
			*pC   = 'p';
			break;
	}
	
#ifdef DB_REGIST2SRAM
	return (DB_FNAME)DBnameBUF;
#else	
	return DB_registration[id].fname;
#endif		

}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
