/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to mount database.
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

#pragma CODE_SECTION (DB_mount, ".dbinit_code")
/// 
/// Function mounts the specified database . Function shall check DB integrity
/// and register DB to system. If successed, ID tree will be built/updated to 
/// support menu system.
///
/// @param name
///			DB name.
/// @return
///			Root DB ID.
///
DB_ID DB_mount(const DB_FNAME name)
{
	// CD to corresponding sub-directory.
	if(DB__cdDBdir(name) == FALSE ) return DB_INVALID_ID;

	return( DB__register(name, NULL, NULL) );
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
