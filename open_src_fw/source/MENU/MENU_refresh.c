/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to refresh menu display.
///
/// <B>REVISION</B>
/// @li 10/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU_refresh, ".menu_code")
///
/// Function sends message to refresh menu display.
///
/// @param menu
///			Menu handle.
///
void MENU_refresh(HMENU menu)
{
	menu = MENU__getIdx(menu);
	if( menu == INVALID_MENU_HDL) return;
	
	MENU__refresh(menu);
}

#pragma CODE_SECTION(MENU__refresh, ".menu_code")
///
/// Function sends message to refresh menu display.
///
/// @param menu
///			Menu handle.
///
void MENU__refresh(HMENU menu)
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;
	
	mMSG_send(	lcdMsgQ, LCD_MSG_ID, 
				pTmplt->rect.ul.x<<8|pTmplt->rect.ul.y, 
				pTmplt->rect.br.x<<8|pTmplt->rect.br.y, 
				0);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
