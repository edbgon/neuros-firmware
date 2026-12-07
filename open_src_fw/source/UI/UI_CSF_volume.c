/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides child volume window state handle.
///
/// <B>REVISION</B>
/// @li 11/18/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/05/2004 M.GAo	<br>
///		Pop window should not pass over SBROWSE message.
/// @li 04/27/2004 M.GAO	<br>
///		Pop window shall pass over the SENDOFMUSIC message.
/// @li 05/15/2004 M.GAO	<br>
///		Filtered text scrolling control message.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../audio/audio.h"
#include "../system/sys_main.h"
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU	menu;
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_CSF_volume, ".sram3_resident")
///
/// Function serves as the child volume window state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
CHILD_STATE UI_CSF_volume( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	
	if(SYS_MSG_ID == id)
	{
		switch(d1)
		{
			case SSTATE_START:
			{
				MENU_buf[0] = DP_VOLUME;
		   		MENU_buf[1] = (UINT)&sysParam.volume;
		   		MENU_buf[2] = MAX_VOLUME;
		   		menu = mMENU_create((void*)&MENU_buf[0]);
		   		TMR_create(TMR_VOLUMEWINDOW, 200, TVOLUMEWINDOW, 0, NO_RELOAD);
				return C_VOLUME;
			}
			case SBROWSE:
			case SAUDIOTIME_UPDT: return C_VOLUME;
			case SSTATE_END:
			{
				TMR_delete(TMR_VOLUMEWINDOW);
		    	mMENU_action(menu, MENU_CLOSE);
		    	return C_NULL;
			}
			case SENDOFMUSIC:
			{
				TMR_delete(TMR_VOLUMEWINDOW);
		    	mMENU_action(menu, MENU_CLOSE);
		    	MSG_send(uiMsgQ, msgIN, SYS_FOREVER);    
		    	return C_NULL;
			}
		}
	}
	else if(KBD_MSG_ID == id)
	{
		switch(d1)
		{
			case KEY_BACK:
			case KEY_FORWARD:
			case KEY_REWIND:
			case KEY_SELECT:
			{
				TMR_delete(TMR_VOLUMEWINDOW);
		    	mMENU_action(menu, MENU_CLOSE);
		    	return C_NULL;
			}
			case KEY_UP:
			case KEY_HUP:
			case KEY_RUP:
			{
				TMR_reset(TMR_VOLUMEWINDOW);
				mMENU_action(menu, MENU_2PREV);
				CODEC_hpVolume(sysParam.volume);
				return C_VOLUME;
			}
			case KEY_DOWN:
			case KEY_HDOWN:
			case KEY_RDOWN:	
			{
				TMR_reset(TMR_VOLUMEWINDOW);
				mMENU_action(menu, MENU_2NEXT);
				CODEC_hpVolume(sysParam.volume);
				return C_VOLUME;
			}
		}
	}
	else if(TMR_MSG_ID == id)
	{
		switch(d1)
		{
			case TTXTSCROLL: return C_VOLUME;
			case TVOLUMEWINDOW:
    		{
				TMR_delete(TMR_VOLUMEWINDOW);
		    	mMENU_action(menu, MENU_CLOSE);
		    	return C_NULL;
		    }
		}
    }
    
	// Pass the rest of the message to UI_main.
	MSG_send(uiMsgQ, msgIN, SYS_FOREVER);    
	
    return C_VOLUME;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
