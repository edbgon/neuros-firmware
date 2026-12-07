/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides various ID management routines.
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
#pragma CODE_SECTION(DB_childID, ".db_code")
///
/// Function returns child DB ID givent the child field index.
///
/// @param rootID
///			Root DB ID.
/// @param fldIdx
///			Child field index.
/// @return
///			Child DB ID.
///
DB_ID DB_childID(DB_ID rootID, DB_FIELDIDX fldIdx)
{
	st_DBIDNODE * node;

	node = &DB_idtree.node[rootID];
	
	node = node->child;
	while(fldIdx--)
	{
		node = node->next;
	}
	
	return node->id;	
}

#pragma CODE_SECTION(DB_parentID, ".db_code")
///
/// Function returns parent DB ID of the givent the child DB.
///
/// @param id
///			Child DB ID.
/// @return
///			Parent DB ID.
///
DB_ID DB_parentID(DB_ID id)
{
	st_DBIDNODE * node;

	node = &DB_idtree.node[id];
	
	/* Traverse to parent. */
	if(node->parent) node = node->parent;
	
	return node->id;	
}

#pragma CODE_SECTION(DB__rootID, ".db_code")
/// 
/// Function returns root DB ID of specified child ID.
/// 
/// @param id
///			Current DB ID.
/// @return
///			Corresponding root DB ID.
///
DB_ID DB__rootID(DB_ID id)
{	
	st_DBIDNODE * node;

	node = &DB_idtree.node[id];
	
	/* Traverse to root. */
	while(node->parent)	node = node->parent;
	
	return node->id;	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
