/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the play queue menu.
///
/// <B>REVISION</B>
/// @li 04/28/2004 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "tmplt.h"
#include "../ui/ui.h"
#include "../message/message.h"

#ifdef M3U_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createPlayQueueMenu, ".playqmenu_code")
///
/// Function creates the play queue menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createPlayQueueMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_RECT	*		pRect;
	st_FIELD *		pFld;
	st_PEN			pen;
	st_BRUSH		brush;
	st_RECT			rect;
	UINT			ii, fldNum;	
	ULONG			dptr;

	/* Load display pattern template. -----------------------------------------*/
	pTmplt  = &MENU_regist[menu].tmplt;
			
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);	
	
}

#pragma CODE_SECTION(MENU__playQueueControl, ".playqmenu_code")
///
/// Function serves as the play queue control menu action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			menu action ID.
///
void MENU__playQueueControl(HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT * 	pTmplt;
}


#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
