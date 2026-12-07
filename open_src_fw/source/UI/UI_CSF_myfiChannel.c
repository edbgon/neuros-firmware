/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides child myfi Channel window state handle.
///
/// <B>REVISION</B>
/// @li 12/30/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/04/2004 M.GAO	<br>
/// 	Mute MyFi while changing channel.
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
#include "../fmxmit/xmit_inc.h" 		

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _exit(void);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU	menu;
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_CSF_myfiChannel, ".sram3_resident")
///
/// Function serves as the child myfi channel window state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
CHILD_STATE UI_CSF_myfiChannel( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	
	if( SYS_MSG_ID == id)
	{
		switch(d1)
		{
			case SSTATE_START:
			{
				MENU_buf[0] = DP_MYFICHANNEL;
				MENU_buf[1] = (UINT)&sysParam.myfiChannel;// current fm out channel.
				MENU_buf[2] = MAX_CHANNEL;			// max fm out channel.			
				MENU_buf[3] = MIN_CHANNEL;			// min fm out channel.			
				menu = mMENU_create((void *)&MENU_buf[0]);
			
		   		TMR_create(TMR_MYFICHANNELWINDOW, 200, TMYFICHANNELWINDOW, 0, NO_RELOAD);
				return C_MYFICHANNEL;
			}
			case SBROWSE:
			case SAUDIOTIME_UPDT: return C_MYFICHANNEL;
			case SSTATE_END:
			{
				_exit();
		    	return C_NULL;
			}
			case SENDOFMUSIC:
			{
				_exit();
				MSG_send(uiMsgQ, msgIN, SYS_FOREVER);    
		    	return C_NULL;
			}
		}
	}
	else if(KBD_MSG_ID == id)
	{
		switch(d1)
		{
			case KEY_SELECT:
			case KEY_BACK:
			case KEY_REWIND:
			case KEY_FORWARD:
			{
				_exit();
		    	return C_NULL;
			}		
			case KEY_UP:
			case KEY_HUP:
			case KEY_RUP:
			{
				AUDIO_setInterface(AI_PAUSE);
				TMR_reset(TMR_MYFICHANNELWINDOW);
				mMENU_action(menu, MENU_2PREV);
				XMIT_SetFreq(XMIT_SET, (MAX_CHANNEL-sysParam.myfiChannel)/2);
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SMYFICHANNELCHANGED,DONTCARE, SYS_FOREVER);
				return C_MYFICHANNEL;
			}
			case KEY_DOWN:
			case KEY_HDOWN:
			case KEY_RDOWN:	
			{
				AUDIO_setInterface(AI_PAUSE);
				TMR_reset(TMR_MYFICHANNELWINDOW);
				mMENU_action(menu, MENU_2NEXT);
				XMIT_SetFreq(XMIT_SET, (MAX_CHANNEL-sysParam.myfiChannel)/2);
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SMYFICHANNELCHANGED,DONTCARE, SYS_FOREVER);
				return C_MYFICHANNEL;
			}
		}
	}
	else if(TMR_MSG_ID == id)
	{
		switch(d1)
		{
			case TTXTSCROLL: return C_MYFICHANNEL;
			case TMYFICHANNELWINDOW:
			{
				_exit();
		    	return C_NULL;			
			}
		}
	}

   	// Pass the rest of the message to UI_main.
	MSG_send(uiMsgQ, msgIN, SYS_FOREVER);    
	
    return C_MYFICHANNEL;
}

#pragma CODE_SECTION(_exit, ".myfichannel_code")
// Function exits MyFi channel window.
static void _exit(void)
{
   	TMR_delete(TMR_MYFICHANNELWINDOW);
   	mMENU_action(menu, MENU_CLOSE);
   	if(!SYS_isAudioPaused())
   	{
   		AUDIO_setInterface(AI_START);
   		AUDIO_setInterface(AI_UNMUTE);
   	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
