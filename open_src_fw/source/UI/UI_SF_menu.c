/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides menu state handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/20/2004 M.GAO	<br>
///		When PLAY is initiated and no play history available, set start entry
///		as DONTCARE, let the playQ routine determine what track to start from 
///		based on current shuffle mode.
/// @li 02/09/2004 M.GAO	<br>
///		Preserve random pattern if playback history is available.
/// @li 02/12/2004 M.GAO	<br>
///		Sleep timer hidden feature support.
/// @li 02/13/2004 M.GAO	<br>
///		LinkIt style MyFi hidden feature support.
/// @li 02/23/2004 M.GAO	<br>
///		Added hidden feature button sequence detection support.
/// @li 03/08/2004 M.GAO	<br>
///		Moved hidden feature support to SYS_main.c.
/// @li 03/29/2004 M.GAO	<br>
///		Handle repeat button to speed GUI up, also specially handle FWD/RWD
///		to support DJ menu.
/// @li 04/30/2004 M.GAO	<br>
///		Menu also handles XIM message.
/// @li 05/13/2004 M.GAO	<br>
///		Check to restart playback if play command was initiated from play
///		queue menu.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../generic/eeprom.h"
#include "../system/sys_clock.h"
#include "../system/sys_main.h"
#include "../system/sys_hiddenfeature.h"
#include "../audio/audio.h"
#include "ui.h"

extern int MENU__lyricsTiming(void);	// bobris: MENU__lyrics.c

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static STATE _menuStateEnd(void);
static STATE _menuHdl(st_MSG *);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU		menu;
static MENU_STATE	curMenu;	
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_SF_menu, ".smenu_code")
///
/// Function serves as the menu state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
STATE UI_SF_menu( st_MSG * msgIN )
{	
	MSG_ID      		id = msgIN->id;     
    MSG_DATA			d1 = msgIN->d1; 
    MSG_DATA			d2 = msgIN->d2;
	STATE				retState;
	
	switch(id)
	{
	case SYS_MSG_ID:
		switch(d1)
		{
			case SSTATE_START:
	    	{
	    		// | curMenu	 |
	    		// +-------------+
	    		// | ParentMenu  |
	    		// +-------------+
	    		// | Caller State|
	    		// +-------------+
	    		// If parentMenu == MENU_NULL, return to caller state.
	    		// What menu needs to be displayed?
	    		curMenu = (MENU_STATE)GEN_popStack();
	    		
	    		GEN_load((CODE_CONST)UI_getMenuCode(curMenu));
	    		UI_getMenuHdl(curMenu)();
				menu = mMENU_create((void*)&MENU_buf[0]);
		   		return S_MENU;
	    	}
    		case SSTATE_END: 	return _menuStateEnd();
    		case SXIM_EXIT:
    		case SPOWERUP:
    		case SMSGBOX_EXIT:	return _menuHdl(msgIN);
    		case SSTART2PLAY:
	    	{
	    		// Wait till disk/DB is ready.
				if(FALSE == SYS_deleteDiskDbTask(0)) 
				{
					UI_msgbxCreate(MSGBX_SYSBUSY);
					return S_MENU;
				}
	    		mMENU_action(menu, MENU_SELECT);			
	    		mMENU_action(menu, MENU_CLOSE);
	    		
	    		// Specially handle DB Record Info menu, make sure it shutdown
	    		// before playback window is set active. This is due to a 
	    		// potential DB access conflict.
	    		if(MENU_DBRECORDINFO == curMenu)
	    		{
	    			// Throw away MENU_NULL, and directly browse to S_DBMENU.
		    		GEN_popStack();
		    	}
		    	else 
		    	{
		    		GEN_pushStack(curMenu);
		    		GEN_pushStack(S_MENU);
		    	}
	    		
	    		// Play history if available.
	    		// Play from queue if not empty
	    		// Play all else.
	    		SYS_notUseSavedRandomPattern();
	    		if( (FALSE == UI_isPresetValid(0))||
	    			(PRESET_RADIO == UI_presetType(0))||
	    			(MENU_PLAYQ == curMenu) )
	    		{
	    			#ifdef M3U_SUPPORT
	    			if(UI_m3uEntryNum(0))
	    			{
	    				// play from queue.
	    				UI_presetAudio(0, 0x1234, UI_m3uActvItem(0), DONTCARE, DONTCARE, 0);
	    			}
	    			else
	    			#endif
	    			{
	    				// play all.
	    				UI_presetAudio(0, DBnav.audio, DONTCARE, 0, -1, 0);
	    			}
	    		}
	    		else
	    		{
	    			SYS_useSavedRandomPattern();
	    		}

				GEN_pushStack(DONTCARE);
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTART2PLAY, 0, SYS_FOREVER);
				
				if(0xA5A5 == d2) SYS_HF_linkitEnable();
				
				return S_NULL;
	    	}
	    	case SRESUMEPLAY:
	    	{
				mMENU_action(menu, MENU_SELECT);
				mMENU_action(menu, MENU_CLOSE);
	    		
				// Specially handle DB Record Info menu, make sure it shutdown
	    		// before playback window is set active. This is due to a 
	    		// potential DB access conflict.
	    		if(MENU_DBRECORDINFO == curMenu)
	    		{
	    			// Throw away MENU_NULL, and directly browse to S_DBMENU.
		    		GEN_popStack();
		    	}
		    	else 
		    	{
		    		GEN_pushStack(curMenu);
		    		GEN_pushStack(S_MENU);
		    	}
								
				GEN_pushStack(DONTCARE);
				MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
				return S_NULL;
	    	}
	    	#ifdef DJ_SUPPORT    	
	    	case SAUDIOTIME_UPDT:
	    	{
	    		if(MENU_DJ == curMenu) mMENU_action(menu, MENU_TIME_UPDT);
	    		if(MENU_SONGMAP == curMenu) mMENU_action(menu, MENU_TIME_UPDT);	// bobris
	    		break;
	    	}
	    	#endif
	    }
    	break;
    	
    case KBD_MSG_ID:
    	// bobris: Metronome and Spectrum keep Play and FF/REW (Play would
    	// start the music, FF/REW skip tracks): short FF/REW = MENU_FWD/RWD,
    	// held = MENU_TNEXT/TPREV, Play = MENU_TSELECT.
    	if((MENU_METRO == curMenu) || (MENU_SPECTRUM == curMenu))
    	{
    		switch(d1)
    		{
    			case KEY_PLAY:		mMENU_action(menu, MENU_TSELECT);	return S_MENU;
    			case KEY_FORWARD:	mMENU_action(menu, MENU_FWD);		return S_MENU;
    			case KEY_REWIND:	mMENU_action(menu, MENU_RWD);		return S_MENU;
    			case KEY_HFORWARD:
    			case KEY_RFORWARD:	mMENU_action(menu, MENU_TNEXT);		return S_MENU;
    			case KEY_HREWIND:
    			case KEY_RREWIND:	mMENU_action(menu, MENU_TPREV);		return S_MENU;
    		}
    	}
    	// bobris: Lyrics and Cover keep Now Playing's volume: Up/Down go to
    	// the play state (it opens the volume window), on Lyrics unless
    	// Select switched it to timing. FF/REW reach it below as from any menu.
    	if(((MENU_LYRICS == curMenu) && !MENU__lyricsTiming()) || (MENU_COVER == curMenu))
    	{
    		switch(d1)
    		{
    			case KEY_UP:	case KEY_HUP:	case KEY_RUP:
    			case KEY_DOWN:	case KEY_HDOWN:	case KEY_RDOWN:
    				MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
    				return S_MENU;
    		}
    	}
    	switch(d1)
    	{
    	case KEY_RDOWN:
    	{
	    	unsigned short ii;
	    	ii = KSCROLL_STEP(d2);
    		ii = (ii > 6)? 6 : ii;
    		mMENU_action(menu, MENU_JUMPDN|(2*ii));
    	}
    	// Run through.
    	case KEY_DOWN:
    	case KEY_HDOWN:
    		mMENU_action(menu, MENU_2NEXT);
    		if(SYS_HF_sleepTimer())
    		{
    			if(sysParam.sleepTimer>1) sysParam.sleepTimer--;
    			sysParam.sleepCount = sysParam.sleepTimer;
    			mMSG_send(sysMsgQ, SYS_MSG_ID, SRTC_UPDT, 0, 0);
    		}
    		return S_MENU;

    	case KEY_RUP:
    	{
	    	unsigned short ii;
	    	ii = KSCROLL_STEP(d2);
    		ii = (ii > 6)? 6 : ii;
    		mMENU_action(menu, MENU_JUMPUP|(2*ii));
    	}
    	// Run through.    	
    	case KEY_UP:
    	case KEY_HUP:
    		mMENU_action(menu, MENU_2PREV);
    		if(SYS_HF_sleepTimer())
    		{
    			if(sysParam.sleepTimer<480)sysParam.sleepTimer++;
    			sysParam.sleepCount = sysParam.sleepTimer;
    			mMSG_send(sysMsgQ, SYS_MSG_ID, SRTC_UPDT, 0, 0);
    		}
    		return S_MENU;
		
		case KEY_SELECT:		
			mMENU_action(menu, MENU_SELECT);
			return _menuHdl(msgIN);
		
		#ifdef M3U_SUPPORT
		case KEY_PLAY:
    		if( (SYS_isAudioActive())&&(MENU_PLAYQ == curMenu) )
    		{
    			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);	
    		}
			break;
		#endif
		case KEY_BACK:	return(_menuStateEnd());
		
		// bobris: Song Map cursor; FF/REW must not reach the play state there
		case KEY_HREWIND:
		case KEY_RREWIND:
		case KEY_HFORWARD:
		case KEY_RFORWARD:
			if(MENU_SONGMAP == curMenu)
			{
				if(KEY_RREWIND == d1) mMENU_action(menu, (MENUACTION)((int)MENU_JUMPUP | 1));
				if(KEY_RFORWARD == d1) mMENU_action(menu, (MENUACTION)((int)MENU_JUMPDN | 1));
				return S_MENU;
			}
			break;

		#ifdef DJ_SUPPORT
		case KEY_REWIND:
			if((MENU_DJ == curMenu) || (MENU_SONGMAP == curMenu))
			{
				mMENU_action(menu, MENU_RWD);
				return S_MENU;
			}
			break;
				
		case KEY_FORWARD:
			if((MENU_DJ == curMenu) || (MENU_SONGMAP == curMenu))
			{
				mMENU_action(menu, MENU_FWD);
				return S_MENU;
			}
			break;
		#endif
		
		#ifdef SP_SUPPORT
		case KEY_HBACK:
			{
				SYS_deleteDiskDbTask(SYS_FOREVER);
				SYS_createDiskDbTask(DDT_PROFILER);
				return S_MENU;
			}
		#endif
			
    	}
    	break;
    	
    case TMR_MSG_ID:
    	switch(d1)
    	{
    		case TTXTSCROLL:
    			mMENU_action(menu, MENU_TXTSCROLL);
    			return S_MENU;
    		case TGTUNER:	// bobris: the next look of the tuner, metronome, spectrum, lyrics, cover
    			if((MENU_GTUNER == curMenu) || (MENU_METRO == curMenu) || (MENU_SPECTRUM == curMenu) || (MENU_LYRICS == curMenu) || (MENU_COVER == curMenu))
    				mMENU_action(menu, MENU_TIME_UPDT);
    			return S_MENU;
    	
    	}
    	break;
    }
    
   	MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
	return S_MENU;
}

//#pragma CODE_SECTION(_menuStateEnd, ".smenu_code")
#pragma CODE_SECTION(_menuStateEnd, ".sram3_resident")
// Function shuts down current menu state.
static STATE _menuStateEnd(void)
{
	mMENU_action(menu, MENU_BACK);
	mMENU_action(menu, MENU_CLOSE);			

	curMenu = (MENU_STATE)GEN_popStack();
	
	// reached the menu root?
	if(curMenu == MENU_NULL) return((STATE)GEN_popStack());

	GEN_load(UI_getMenuCode(curMenu));
	UI_getMenuHdl(curMenu)();
	menu = mMENU_create((void*)&MENU_buf[0]);
	return S_MENU;
}

//#pragma CODE_SECTION(_menuHdl, ".smenu_code")
#pragma CODE_SECTION(_menuHdl, ".sram3_resident")
// Function calls specific menu handle to process messages.
static STATE _menuHdl(st_MSG * msgIN)
{
	STATE retState;
	
	retState = UI_getMenuFunctionHdl(curMenu)(msgIN);
	if(S_MENU_STAY == retState) return S_MENU;
	
	mMENU_action(menu, MENU_CLOSE);
	
	if(S_MENU == retState)
	{				
		curMenu = GEN_popStack();    	
		if(curMenu == MENU_NULL) return((STATE)GEN_popStack());
			
    	GEN_load(UI_getMenuCode(curMenu));
    	UI_getMenuHdl(curMenu)();
		menu = mMENU_create((void*)&MENU_buf[0]);
	}

	return retState;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
