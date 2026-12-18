/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides backlight menu support.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 07/29/2004 M.GAO	<br>
///		If power is plugged, backlight will be either on or off.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"
#include "../system/sys_led.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_backlight, ".backlight_code")
///
/// Function serves as the backlight menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_backlight( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 

	// bobris: not while the lock switch holds the light on (Lock Switch =
	// Backlight); moving the switch back applies the new setting.
	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1)&&(!SYS_lockLight) )
	{
		// Check to apply backlight control.
		if(!SYS_isPowerPlugged())
		{
			if(sysParam.backlight != 1)
			{
				ULONG backlite[2] = {500, 1500};
				SYS_onOffLEDs(KBD_LED, LED_ON);
				TMR_create(TMR_BACKLIGHT, backlite[sysParam.backlight-2], 
							TBACKLIGHTOFF, 0, NO_RELOAD);
			}
			else 
			{
				TMR_delete(TMR_BACKLIGHT);
				SYS_onOffLEDs(KBD_LED, LED_OFF);
			}
		}
		else 
		{
			TMR_delete(TMR_BACKLIGHT);
			if(sysParam.backlight != 1)	SYS_onOffLEDs(KBD_LED, LED_ON);
			else SYS_onOffLEDs(KBD_LED, LED_OFF);
		}
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_backlight, ".backlight_code")
///
/// Funciton sets up the backlight setup menu display. 
void UI_MENU_backlight( void ) 
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.backlight;
	UI_setupTextMenu(	(ULONG)VMENU_BACKLIGHT, 
						(UINT*)&sysParam.backlight, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
