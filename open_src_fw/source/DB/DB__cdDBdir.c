/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to change to database directory.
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
#pragma CODE_SECTION(DB__cdDBdir, ".db_code")
/// 
/// Function changes directory to corresponding root DB directory.
/// 
/// @param
///			DB root registration name.
/// @return
///			TRUE if successful, otherwise FALSE.
///
BOOL DB__cdDBdir(const DB_FNAME name)
{
	char           dir[DB_MAXLFN];
	char *         pD = &dir[0];
	const char *   pC = name;
	
	// DB always resides in NAND flash.
	FAT_cd(strDISKD);
	
	// Always load DB from database directory.
	if( FAT_cd(strDBDIR) == FALSE ) return FALSE;
	
	while(*pC != '.')
	{
		*pD++ = *pC++;
	}
	*pD = 0;
	
	return(FAT_cd(dir));	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
