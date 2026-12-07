/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module returns the specified field of menu.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
#pragma CODE_SECTION(MENU_getField, ".menu_code")
///
/// Function fetches the specified MENU field pointer.
st_FIELD * MENU_getField(HMENU menu, USHORT item)
{
	menu = MENU__getIdx(menu);
	if( menu == INVALID_MENU_HDL) return;	
					
	return(&MENU_regist[menu].tmplt.fld[item]);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
