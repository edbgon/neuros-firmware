/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the menu system handle.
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
#pragma CODE_SECTION(MENU_isValid, ".menu_code")
///
/// Function checks to see if given menu handle is valid.
///
/// @param menu
///			Test menu handle.
/// @retur 
///			TRUE if handle if valid, otherwise FALSE.
///
BOOL MENU_isValid(HMENU	menu)
{
	if( (menu&0xfff0) == MENU_id[menu&0x0f]) return TRUE;
	
	return FALSE;
}


#pragma CODE_SECTION(MENU__createHdl, ".menu_code")
///
/// Function creates a menu handle based on index.
/// 
/// @param idx
///			Current menu index.
/// @return
///			Valid menu handle if successful, otherwise INVALID_MENU_HDL.
///
HMENU MENU__createHdl(int idx)
{
	UINT ii = MENU_id[MENU_MAXMENU]+1;
	
	//if(idx < 0) return INVALID_MENU_HDL;
	if(ii == 0xfff)    ii = 1;
	MENU_id[MENU_MAXMENU] = ii;
	ii 				<<= 4;
	MENU_id[idx]      = ii;
	return (ii|idx);
}


#pragma CODE_SECTION(MENU__deleteHdl, ".menu_code")
///
/// Function removes a menu handle from the registration.
///
/// @param menu
///			Menu handle.
///
void MENU__deleteHdl(HMENU	menu)
{
	UINT ii  = menu&0xfff0;
	UINT idx = menu&0x0f;
	
	if( ii == MENU_id[idx])
	{
		MENU_id[idx] = 0;
	}
}


#pragma CODE_SECTION(MENU__getIdx, ".menu_code")
///
/// Function returns the menu index from a given menu handle.
///
/// @param menu
///			Menu handle.
/// @return
///			Menu index if successful, otherwise -1.
int MENU__getIdx(HMENU menu)
{
	UINT ii  = menu&0xfff0;
	UINT idx = menu&0x0f;
	
	if( (ii == MENU_id[idx])&&(ii != 0) ) 	return idx;
	else                    				return -1;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
