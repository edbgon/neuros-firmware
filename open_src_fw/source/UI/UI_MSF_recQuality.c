/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides record quality menu support.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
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

#pragma CODE_SECTION(UI_MENU_recordQuality, ".recquality_code")
///
/// Funciton sets up the record quality setup menu display. 
void UI_MENU_recordQuality( void ) 
{			
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.recQuality;
	UI_setupTextMenu(	(ULONG)VMENU_RECORDQUALITY, 
						(UINT*)&sysParam.recQuality, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
