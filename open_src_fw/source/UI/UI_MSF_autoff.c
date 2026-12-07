/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides auto off menu support.
///
/// <B>REVISION</B>
/// @li 10/26/2003 M.GAO	<br>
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
#pragma CODE_SECTION(UI_MSF_autoff, ".autoff_code")
///
/// Function serves as the auto off menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_autoff( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		if(sysParam.autoOffTime == 1) 	SYS_autoffDisable();
		else if(!SYS_isPlayActive())	SYS_autoffEnable();
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_autoff, ".autoff_code")
///
/// Funciton sets up the auto off setup menu display. 
void UI_MENU_autoff( void ) 
{			
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.autoOffTime;
	UI_setupTextMenu(	(ULONG)VMENU_AUTOOFF, 
						(UINT*)&sysParam.autoOffTime, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
