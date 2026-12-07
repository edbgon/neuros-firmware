/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides shuffle menu support.
///
/// <B>REVISION</B>
/// @li 12/20/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/20/2004 M.GAO	<br>
///		Added code to monitor shuffle mode value change.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static int oldShuffleMode;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_shuffle, ".shuffle_code")
///
/// Function serves as the shuffle menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_shuffle( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		if(SYS_isPlayActive())
		{
			if(oldShuffleMode != sysParam.shuffle)
			{
				oldShuffleMode = sysParam.shuffle;
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSHUFFLECHANGED, DONTCARE, SYS_FOREVER);			
			}
		}
	}	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_shuffle, ".shuffle_code")
///
/// Funciton sets up the shuffle setup menu display. 
void UI_MENU_shuffle( void ) 
{			
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.shuffle;
	oldShuffleMode = sysParam.shuffle;
	UI_setupTextMenu(	(ULONG)VMENU_SHUFFLE, 
						(UINT*)&sysParam.shuffle, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
