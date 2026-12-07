/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides DJ menu support.
///
/// <B>REVISION</B>
/// @li 03/29/2004 M.GAO	<br>
///     Initial creation.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"
#include "../audio/audio.h"

#ifdef DJ_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT hiliteItem = 0;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_dj, ".djmenu_code")
///
/// Function serves as the DJ selection menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_dj( st_MSG * msgIN )
{
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_dj, ".djmenu_code")
///
/// Funciton sets up the DJ selection menu display. 
void UI_MENU_dj( void ) 
{
	hiliteItem = 0;			
	MENU_buf[0] = DP_DJ;
	MENU_buf[1] = (UINT16)&sysParam.speed;
	MENU_buf[2] = MAX_SPEED;
	MENU_buf[3] = MIN_SPEED;
	MENU_buf[4] = NORMAL_SPEED;
	MENU_buf[5] = (UINT16)&hiliteItem;
}

#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
