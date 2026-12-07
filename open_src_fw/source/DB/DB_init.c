/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to initialize database module.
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

#pragma CODE_SECTION(DB_init, ".dbinit_code")
/// 
/// Function initializes DB controls.
///
/// @return
///			TRUE if successfully initialized, otherwise FALSE.
///
BOOL DB_init(void)
{
	unsigned short		ii;
	
	/* Clear database regisration table. */
	for ( ii = 0; ii < DB_MAX_ID; ii++ ) DB_registration[ii].fname = NULL;
	
	/* Reset database ID tree. */
	DB_idtree.counter = 0;	

	/* Reset all available query controls. */
	for( ii = 0; ii < DB_OPENMAX; ii++ ) DB_qctl[ii].free = TRUE;

	/* Initialize DB tree globale controls. */	
	//DB_ctl.actvHdl = DB_INVALID_HDL;
	
	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
