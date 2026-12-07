/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides LCD contrast menu support.
///
/// <B>REVISION</B>
/// @li 12/20/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
/*
#pragma CODE_SECTION(UI_MSF_contrast, ".contrast_code")
///
/// Function serves as the LCD contrast menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_contrast( st_MSG * msgIN )
{	
	return S_MENU;
}
*/

#pragma CODE_SECTION(UI_MENU_contrast, ".contrast_code")
///
/// Funciton sets up the LCD contrast setup menu display. 
void UI_MENU_contrast( void ) 
{			
	MENU_buf[0] = DP_CONTRAST;
	MENU_buf[1] = (int)&sysParam.contrast;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
