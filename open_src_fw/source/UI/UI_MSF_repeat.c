/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides repeat menu support.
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
#pragma CODE_SECTION(UI_MSF_repeat, ".repeat_code")
///
/// Function serves as the repeat menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_repeat( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		if(SYS_isPlayActive())
		{
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SREPEATCHANGED, DONTCARE, SYS_FOREVER);	
		}
	}	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_repeat, ".repeat_code")
///
/// Funciton sets up the repeat setup menu display. 
void UI_MENU_repeat( void ) 
{			
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.repeat;
	UI_setupTextMenu(	(ULONG)VMENU_REPEAT, 
						(UINT*)&sysParam.repeat, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
