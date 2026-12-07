/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to return field index of given child DB.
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
#pragma CODE_SECTION(DB__fieldIndex, ".db_code")
///
/// Function returns field index of given child database under its parent.
/// @param id
///			Child DB ID.
/// @return
///			Field index.
///
DB_FIELDIDX DB__fieldIndex(DB_ID id)
{
	st_DBIDNODE *	node;
	DB_FIELDIDX		fldidx;

	fldidx = 0;
	node = &DB_idtree.node[id];
	
	/* The very first child does not have previous node. */
	while(node->prev)
	{
		fldidx++;
		node = node->prev;
	}
	
	return fldidx;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
