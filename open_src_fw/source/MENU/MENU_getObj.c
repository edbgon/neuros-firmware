/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to fetch the menu control object.
///
/// <B>REVISION</B>
/// @li 10/30/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU_getObj, ".menu_code")
///
/// Function returns the menu control object.
/// 
/// @param menu
///			Menu handle.
/// @return
///			Control object address, otherwise NULL.
///
void * MENU_getObj(HMENU menu)
{
	menu = MENU__getIdx(menu);
	if( menu == INVALID_MENU_HDL) return NULL;	
	
	else return (void *)&MENU_regist[menu].tmplt.share;
}	


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
