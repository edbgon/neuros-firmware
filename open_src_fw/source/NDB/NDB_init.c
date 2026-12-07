/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module initializes NDB module.
///
/// <B>REVISION</B>
/// @li 05/26/2004 M.GAO	<br>
///     Initial creation.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"
#include "../system/sys_assert.h"
#include "../menu/tmplt.h"
#include "ndb.h"
#ifdef SP_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
extern const unsigned char _char_sorting_table[];

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(NDB_init, ".ndb_code")
///
/// Function initializes NDB module.
/// 
void NDB_init( void )
{
	GEN_readXdata((ULONG)ndb_sorting_table, (USHORT *)_char_sorting_table, 128);
}

#endif
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
