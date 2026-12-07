/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to unmount database.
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

#pragma CODE_SECTION (DB_unmount, ".dbinit_code")
/// 
/// Function unmounts specified database. Function shall check to unmount 
/// corresponding child databases if any and update parent database if 
/// available. Function will clear corresponding registration entries and
/// release allocated memory.
///
/// @param id
///			DB ID.
/// @return
///			TRUE if DB successfully unmounted, otherwise FALSE.
///
BOOL DB_unmount(DB_ID id)
{	
	return TRUE;	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
