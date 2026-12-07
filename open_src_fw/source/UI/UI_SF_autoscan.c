/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides autoscan state handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/11/2004 M.GAO	<br>
///		Remove test code, restore to old channel if autoscan is canceled.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_clock.h"
#include "../system/sys_main.h"
#include "../fmxmit/xmit_inc.h"
#include "../autoscan/autoscan.h"
#include "../codec/codec.h"
#include "ui.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define BASETIMER				1			// base timer is 20ms
#define ANIMATIONTIMER			10			// once every 200ms

static void _displayMyfiChannel(int);
					
/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU	menu;
static int		iconCount;		
static int		animation;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_SF_autoscan, ".autoscan_code")
///
/// Function serves as the autoscan state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
STATE UI_SF_autoscan( st_MSG * msgIN )
{	
	ULONG			dptr;
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	ULONG			scanIconList[12] = {			
						(ULONG)graf_icon_seek1,
						(ULONG)graf_icon_seek2,
						(ULONG)graf_icon_seek3,
						(ULONG)graf_icon_seek4,
						(ULONG)graf_icon_seek5,
						(ULONG)graf_icon_seek6,
						(ULONG)graf_icon_seek7,						
						(ULONG)graf_icon_seek8,
						(ULONG)graf_icon_seek9,
						(ULONG)graf_icon_seek10,
						(ULONG)graf_icon_seek11,
						(ULONG)graf_icon_seek12
						};

	switch(id)
	{
	case SYS_MSG_ID:
		switch(d1)
		{
			case SSTATE_START:
	    	{
	    		SYS_autoffDisable();
	    		AUTOSCAN_init();
	    		// bobris: Autoscan Mute (Settings > Xtra Gear).
	    		if(SYS_isAutoscanMute()) CODEC_hpVolume(0);
	    		
	    		TMR_create(TMR_AUTOSCAN, BASETIMER, TAUTOSCAN, 0, AUTO_RELOAD);
	    		
	    		animation = 0;
	    		iconCount = 0;
	    		MENU_buf[0] = DP_AUTOSCAN;
	    		menu = mMENU_create((void*)&MENU_buf[0]);
		   		return S_AUTOSCAN;
	    	}
	    	case SSTATE_END:
	    	{
	    		mMENU_action(menu, MENU_CLOSE);
				TMR_delete(TMR_AUTOSCAN);
				AUTOSCAN_stop();
				if(SYS_isAutoscanMute()) CODEC_hpVolume(sysParam.volume);
				return S_MENU;
	    	}
	    	case SBROWSE:
	    	case SMENUBROWSE:
	    	case SDBBROWSE:
	    	case SSTART2PLAY: return S_AUTOSCAN;
		}    	
    	break;
    	
    case KBD_MSG_ID:
    	switch(d1)
    	{
		case KEY_BACK:
			mMENU_action(menu, MENU_CLOSE);
			TMR_delete(TMR_AUTOSCAN);
			AUTOSCAN_stop();
			if(SYS_isAutoscanMute()) CODEC_hpVolume(sysParam.volume);
			return S_MENU;
    	}
    	break;
    	
    case TMR_MSG_ID:
    	
    	if(TAUTOSCAN == d1)
    	{
    		BOOL ret;
    		int  channel;
    		
    		if(!SYS_isHPpresent())
    		{
    			mMENU_action(menu, MENU_CLOSE);
    			TMR_delete(TMR_AUTOSCAN);
    			AUTOSCAN_stop();
				if(SYS_isAutoscanMute()) CODEC_hpVolume(sysParam.volume);
				return S_MENU;
    		}
    		
    		ret = AUTOSCAN_scan(&channel);
    		if((++animation == ANIMATIONTIMER)||(TRUE == ret))
    		{
    			animation = 0;	
    			// bobris: keep muted in case the audio mode switch set the
    			// headphone volume after AUTOSCAN_init.
    			if(SYS_isAutoscanMute()) CODEC_hpVolume(0);
	    		_displayMyfiChannel(channel);
				
				dptr = scanIconList[iconCount++];			
				mMENU_update(menu, 1, dptr, FALSE);
				if(iconCount == 12) iconCount = 0;
				
				if(TRUE == ret)
				{
					sysParam.myfiChannel = MAX_CHANNEL-(2*(channel));
					mMENU_update(menu, 5, 0, FALSE);
					TMR_delete(TMR_AUTOSCAN);
				}				
	    		mMENU_refresh(menu);
	    	}
    		return S_AUTOSCAN;
    	}
    	
    	break;
    }
    
   	MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
	return S_AUTOSCAN;
}

#pragma CODE_SECTION(_displayMyfiChannel, ".autoscan_code")
// Function displays the active myfi channel.
static void _displayMyfiChannel(int TestChannel)
{
	char 			strStation[10];
	ULONG			dptr;
	int 			ii;

	/* Station to string. */
	ii = GEN_int2ASCII(MAX_CHANNEL-(2*TestChannel), strStation, FALSE, 0);
	
	/* Insert '.' */
	strStation[ii+1] = 0;	
	strStation[ii] = strStation[ii-1];	
	strStation[ii-1] = '.';
	
	dptr = (ULONG)strStation;			
	mMENU_update(menu, 3, dptr, FALSE);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
