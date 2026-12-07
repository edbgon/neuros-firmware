/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides software stack support functions.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/06/2004 M.GAO	<br>
///		Increased stack depth.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "generic.h"
#include "../system/sys_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define STACKLEN (64)

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT16 _Stack_Len;
static UINT16 _Stack[STACKLEN];

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(GEN_pushStack, ".sram0_resident")
void GEN_pushStack(UINT16 iVal)
{
    //if (_Stack_Len == STACKLEN) return;
    if (_Stack_Len == STACKLEN) SYS_die(SYS_GEN_PUSHSTACK);

    else  _Stack[_Stack_Len++] = iVal;
}

#pragma CODE_SECTION(GEN_flushStack, ".sram0_resident")
void GEN_flushStack( UINT16 stackDepth )
{
    _Stack_Len = stackDepth;
}

#pragma CODE_SECTION(GEN_popStack, ".sram0_resident") 
UINT16 GEN_popStack( void )
{
	if (_Stack_Len == 0) return NULL;

	else
	{
		_Stack_Len--;
		return _Stack[_Stack_Len];
	}
}

#pragma CODE_SECTION(GEN_stackDepth, ".sram0_resident") 
UINT16 GEN_stackDepth( void )
{
    return _Stack_Len;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
