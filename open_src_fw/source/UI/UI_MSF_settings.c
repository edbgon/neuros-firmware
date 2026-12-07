/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides settings menu support.
///
/// <B>REVISION</B>
/// @li 10/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/


/*-- STATIC DATA ------------------------------------------------------------*/
static UINT				actvItem = 1;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_settings, ".settings_code")
///
/// Function serves as the settings menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_settings( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{	
		GEN_pushStack(MENU_SETTINGS);			
		switch(actvItem){
					
			case 1: // Auto OFF.
				GEN_pushStack(MENU_AUTOFF);			return S_MENU;			
			case 2:	// FM out
				GEN_pushStack(MENU_MYFI);			return S_MENU;
			case 3:	// Shuffle. 
				GEN_pushStack(MENU_SHUFFLE);		return S_MENU;
			case 4:	// Repeat.
				GEN_pushStack(MENU_REPEAT);			return S_MENU;
			case 5:	// EQ
				GEN_pushStack(MENU_EQ);				return S_MENU;						
			case 6: // Backpack Swap.
				GEN_pushStack(MENU_BKPKSWAP);		return S_MENU;
			case 7: // Presets.
				GEN_pushStack(MENU_PRESETREVIEW);	return S_MENU;
			case 8: // Backlight.
				GEN_pushStack(MENU_BACKLIGHT);		return S_MENU;
			case 9: // Contrast.
				GEN_pushStack(MENU_CONTRAST);		return S_MENU;
			case 10: // Synclog.
				GEN_pushStack(MENU_SYNCLOG);		return S_MENU;
			case 11: // Record quality.
				GEN_pushStack(MENU_RECORDQUALITY);	return S_MENU;
			case 12: // Date time
				GEN_pushStack(MENU_DATETIME);		return S_MENU;
   			case 13: // Restore default
				UI_msgbxCreate(MSGBX_RESTOREDEFAULT);
				break;
			case 14: // Properties.
				GEN_pushStack(MENU_PROPERTIES);		return S_MENU;
			case 15: // bobris: Xtra Gear.
				GEN_pushStack(MENU_XTRAGEAR);		return S_MENU;
		}
		GEN_popStack();	
	}
	else if((SYS_MSG_ID == id)&&(SMSGBOX_EXIT == d1))
	{
		if(MENU_curMsgbx() == MSGBX_RESTOREDEFAULT)
		{
			if(BTN_YES == d2)
			{
				SYS_defaultParams();
			}
		}
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_settings, ".settings_code")
///
/// Funciton sets up the SETUP menu display. 
void UI_MENU_settings(void)
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	UI_setupTextMenu(	(ULONG)VMENU_SETTINGS, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
