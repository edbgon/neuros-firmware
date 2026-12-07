/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to validate short file name string.
///
/// <B>REVISION</B>
/// @li 10/15/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "fat.h"
#include "fat_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(FAT__isSnameChar, ".fat_code")
/// 
/// Function checks to see if character is valid for short file name, 
/// following MS standard. Function is called to generate short name, thus
/// ' ' and '.' are not counted as valid character.
///
/// @param Ch
///			character.
/// @return
/// 		TRUE if it is valid short name character, otherwise FALSE.
///
BOOL FAT__isSnameChar(char Ch)
{
	if( Ch & 0x80 ) return TRUE; /* > 127 */
	
	if( (Ch < '#' )&&( Ch != '!') ) return FALSE;
	
	if( Ch < '*' ) return TRUE;

	if( (Ch <'0') && ( Ch != '-') ) return FALSE;

	if( Ch < ':' ) return TRUE;

	if( Ch < '@' ) return FALSE;

	if( Ch < '[' ) return TRUE;

	if( Ch < '^') return FALSE;

	if( Ch < '|' ) return TRUE;

	if( (Ch != '}')&&(Ch != '~') ) return FALSE;

	return TRUE;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
