/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides myFi menu support.
///
/// <B>REVISION</B>
/// @li 10/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"
#include "../fmxmit/xmit_inc.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT				actvItem = 1;
static UINT				oldMyfiMode;
static UINT				oldMyfiQuality;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_myfi, ".myfimenu_code")
///
/// Function serves as the myfi setup menu handle. 
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_myfi( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		GEN_pushStack(MENU_MYFI);
		switch(actvItem)
		{				
			case 1: /* mode. */
				oldMyfiMode = sysParam.myfiMode;
				GEN_pushStack(MENU_MYFI_MODE);
				return S_MENU;
			
			case 2: /* myfi quality. */
				oldMyfiQuality = sysParam.myfiQuality;
				GEN_pushStack(MENU_MYFI_QUALITY);
				return S_MENU;
				
			case 3: /* myfi gain. */
				GEN_pushStack(MENU_MYFI_GAIN);
				return S_MENU;
				
			case 4: /* Auto scan. */			
				if(SYS_isHPpresent()) return S_AUTOSCAN;
				else 
				{
					UI_msgbxCreate(MSGBX_HEADPHONEPLUG);
					GEN_popStack();
				}
				break;
		}	
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MSF_myfiMode, ".myfimenu_code")
///
/// Function serves as the myfi mode setup menu handle. 
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_myfiMode( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
	
	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		if( (SYS_isPlayActive())&&(oldMyfiMode != sysParam.myfiMode) )
		{
			oldMyfiMode = sysParam.myfiMode;
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SMIFIMODECHANGED, DONTCARE, SYS_FOREVER);				
		}
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MSF_myfiQuality, ".myfimenu_code")
///
/// Function serves as the myfi quality setup menu handle. 
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_myfiQuality( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
	
	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		if( (SYS_isPlayActive())&&(oldMyfiQuality != sysParam.myfiQuality) )
		{
			oldMyfiQuality = sysParam.myfiQuality;
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SMIFIQUALITYCHANGED, DONTCARE, SYS_FOREVER);				
		}
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_myfi, ".myfimenu_code")
///
/// Funciton sets up the myfi setup menu display.
void UI_MENU_myfi ( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	UI_setupTextMenu(	(ULONG)VMENU_MYFI, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}


#pragma CODE_SECTION(UI_MENU_myfiGain, ".myfimenu_code")
///
/// Funciton sets up the myfi gain setup menu display. 
void UI_MENU_myfiGain ( void )
{
	MENU_buf[0] = DP_MYFIGAIN;
	MENU_buf[1] = (UINT16)&sysParam.myfiGain;
	MENU_buf[2] = MAXAUDIOGAIN;
	MENU_buf[3] = MINAUDIOGAIN;
}


#pragma CODE_SECTION(UI_MENU_myfiMode, ".myfimenu_code")
///
/// Funciton sets up the myfi mode setup menu display. 
void UI_MENU_myfiMode ( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.myfiMode;
	UI_setupTextMenu(	(ULONG)VMENU_MYFI_MODE, 
						(UINT*)&sysParam.myfiMode, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


#pragma CODE_SECTION(UI_MENU_myfiQuality, ".myfimenu_code")
///
/// Funciton sets up the myfi quality setup menu display. 
void UI_MENU_myfiQuality ( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.myfiQuality;
	UI_setupTextMenu(	(ULONG)VMENU_MYFI_QUALITY, 
						(UINT*)&sysParam.myfiQuality, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
