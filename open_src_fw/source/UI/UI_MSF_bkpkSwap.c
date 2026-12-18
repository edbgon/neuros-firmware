/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides backpack swap menu support.
///
/// <B>REVISION</B>
/// @li 12/19/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"
#include "../system/sys_hardware.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT actvItem   = 1;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_bkpkSwap, ".bkpkswap_code")
///
/// Function serves as the backpack swap menu handle. 
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_bkpkSwap( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		switch(actvItem)
		{				
			case 1: // Controls.
				GEN_pushStack(MENU_BKPKSWAP);
				GEN_pushStack(MENU_BKPKSWAPCTLS);
				return S_MENU;
			
			case 2: // Restore flash.
				if( (SYS_isHDDpresent())&&(!(SYS_isNandRestoreFailed())) )
				{
					// Wait till disk/DB is ready.
					if(FALSE == SYS_deleteDiskDbTask(0)) 
						UI_msgbxCreate(MSGBX_SYSBUSY);
					else
						UI_msgbxCreate(MSGBX_NANDRESTOREQUERY);					
				}
				break;
		}	
	}
	else if( (SYS_MSG_ID == id)&&(SMSGBOX_EXIT == d1) )
	{
		if( (BTN_YES == d2)&&(MENU_curMsgbx() == MSGBX_NANDRESTOREQUERY) )
		{
			UI_msgbxCreate(MSGBX_NANDRESTOREWAIT);
			SYS_createDiskDbTask(DDT_RESTORENAND);
		}
		else if( (BTN_NULL == d2)&&(MENU_curMsgbx() == MSGBX_NANDRESTOREWAIT) )
		{
			if(FALSE == SYS_deleteDiskDbTask(0)) 
			{
				UI_msgbxCreate(MSGBX_NANDRESTOREWAIT);
			}
			else
			{
				if(SYS_isNandRestoreFailed())
				{
					UI_msgbxCreate(MSGBX_NONANDBAKFILE);
					if(SYS_isSyncDbNeeded())
					{
						MENU_voidMsgbx();
						SYS_deleteDiskDbTask(SYS_FOREVER);
						SYS_createDiskDbTask(DDT_SYNCDB);
					}
				}
				else
				{
					mMSG_send(sysMsgQ, KBD_MSG_ID, KEY_HPLAY, DONTCARE, SYS_FOREVER);
				}
			}
		}
	}	
	
	return S_MENU_STAY;
}

/*
#pragma CODE_SECTION(UI_MSF_bkpkSwapCtls, ".bkpkswap_code")
///
/// Function serves as the backpack swap controls menu handle. 
STATE UI_MSF_bkpkSwapCtls( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		GEN_pushStack(MENU_BKPKSWAPCTLS);
	}
	
	return S_MENU_STAY;
}
*/

#pragma CODE_SECTION(UI_MENU_bkpkSwap, ".bkpkswap_code")
///
/// Funciton sets up the backpack swap menu display.
void UI_MENU_bkpkSwap ( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	UI_setupTextMenu(	(ULONG)VMENU_BKPKSWAP, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}


#pragma CODE_SECTION(UI_MENU_bkpkSwapCtls, ".bkpkswap_code")
///
/// Funciton sets up the backpack swap controls menu display. 
void UI_MENU_bkpkSwapCtls ( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = sysParam.bkpkSwap;
	UI_setupTextMenu(	(ULONG)VMENU_BKPKSWAPCTLS, 
						(UINT*)&sysParam.bkpkSwap, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_lockSwitch, ".bkpkswap_code")
///
/// bobris: sets up the lock switch value menu (On / Off; bobris: Backlight,
/// the switch keeps the light on and never locks). The selection is
/// written straight into sysParam.lockSwitch, as with the other value menus.
void UI_MENU_lockSwitch ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 3)) hiliteItem = sysParam.lockSwitch;
	UI_setupTextMenu(	(ULONG)VMENU_LOCKSWITCH, 
						(UINT*)&sysParam.lockSwitch, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MSF_xtraGear, ".bkpkswap_code")
///
/// bobris: Settings > Xtra Gear menu handle (extra options, several after
/// the 2.26-os community firmware).
// bobris: Xtra Gear's own selection (not shared with the backpack swap menu).
static UINT xgActvItem = 1;

STATE UI_MSF_xtraGear( st_MSG * msgIN )
{
	if( (KBD_MSG_ID == msgIN->id)&&(KEY_SELECT == msgIN->d1) )
	{
		GEN_pushStack(MENU_XTRAGEAR);
		switch(xgActvItem)
		{
			case 1: GEN_pushStack(MENU_SCROLLWRAP);		return S_MENU;
			case 2: GEN_pushStack(MENU_FMSTEP);			return S_MENU;
			case 3: GEN_pushStack(MENU_AUTOSCANMUTE);	return S_MENU;
			case 4: GEN_pushStack(MENU_HIGHLIGHT);		return S_MENU;
			case 5: GEN_pushStack(MENU_LOCKSWITCH);		return S_MENU;
			case 6: GEN_pushStack(MENU_PLAYCACHE);		return S_MENU;
			case 7: GEN_pushStack(MENU_HISIKEY);		return S_MENU;
			case 8: GEN_pushStack(MENU_BATDISPLAY);		return S_MENU;
			case 9: GEN_pushStack(MENU_CHARGER);		return S_MENU;
			case 10: GEN_pushStack(MENU_BATCAL);		return S_MENU;
			case 11: GEN_pushStack(MENU_CROSSFEED);	return S_MENU;
		}
		GEN_popStack();
	}
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_xtraGear, ".bkpkswap_code")
/// bobris: sets up the Xtra Gear menu display.
void UI_MENU_xtraGear ( void )
{
	static UINT hiliteItem = 0;
	if((xgActvItem < 1) || (xgActvItem > 11)) xgActvItem = 1;
	if((hiliteItem < 1) || (hiliteItem > 11)) hiliteItem = xgActvItem;
	UI_setupTextMenu(	(ULONG)VMENU_XTRAGEAR, 
						(UINT*)&xgActvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}

#pragma CODE_SECTION(UI_MENU_scrollWrap, ".bkpkswap_code")
/// bobris: Scroll Wrap value menu.
void UI_MENU_scrollWrap ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 2)) hiliteItem = (sysParam.scrollWrap == 2)? 2 : 1;
	UI_setupTextMenu(	(ULONG)VMENU_SCROLLWRAP, 
						(UINT*)&sysParam.scrollWrap, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_fmStep, ".bkpkswap_code")
/// bobris: FM step (Granularity) value menu.
void UI_MENU_fmStep ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 2)) hiliteItem = (sysParam.fmStep == 2)? 2 : 1;
	UI_setupTextMenu(	(ULONG)VMENU_FMSTEP, 
						(UINT*)&sysParam.fmStep, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_autoscanMute, ".bkpkswap_code")
/// bobris: Autoscan Mute value menu.
void UI_MENU_autoscanMute ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 2)) hiliteItem = (sysParam.autoscanMute == 2)? 2 : 1;
	UI_setupTextMenu(	(ULONG)VMENU_AUTOSCANMUTE, 
						(UINT*)&sysParam.autoscanMute, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_highlight, ".bkpkswap_code")
/// bobris: Now Playing value menu (Songs / Artists on the top line).
void UI_MENU_highlight ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 2)) hiliteItem = (sysParam.highlight == 2)? 2 : 1;
	UI_setupTextMenu(	(ULONG)VMENU_HIGHLIGHT, 
						(UINT*)&sysParam.highlight, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_playCache, ".bkpkswap_code")
/// bobris: Play Cache value menu (On = 2.23 NAND play cache, Off = read the
/// track straight from the disk; for SSDs).
void UI_MENU_playCache ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 2)) hiliteItem = (sysParam.playCache == 2)? 2 : 1;
	UI_setupTextMenu(	(ULONG)VMENU_PLAYCACHE, 
						(UINT*)&sysParam.playCache, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


#pragma CODE_SECTION(UI_MENU_batDisplay, ".bkpkswap_code")
/// bobris: Battery Display value menu: status bar shows the icon (2.23), the
/// voltage ("4.02") or a rough percentage ("85%").
void UI_MENU_batDisplay ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 3)) hiliteItem = sysParam.batDisplay;
	UI_setupTextMenu(	(ULONG)VMENU_BATDISPLAY, 
						(UINT*)&sysParam.batDisplay, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_batCal, ".bkpkswap_code")
/// bobris: Battery Calibration screen (MENU__batCal.c).
void UI_MENU_batCal ( void )
{
	MENU_buf[0] = DP_BATCAL;
}

#pragma CODE_SECTION(UI_MENU_charger, ".bkpkswap_code")
/// bobris: Charger Switch value menu: Detect (2.23) or Ignore the plug sense line
/// (for a charge port that reads "plugged" with nothing connected).
void UI_MENU_charger ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 2)) hiliteItem = (sysParam.charger == 2)? 2 : 1;
	UI_setupTextMenu(	(ULONG)VMENU_CHARGER, 
						(UINT*)&sysParam.charger, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_crossfeed, ".bkpkswap_code")
/// bobris: Crossfeed value menu (Off / Low / High): headphone crossfeed on
/// music (AUDIO_xfeed.c), applied from the next sound block.
void UI_MENU_crossfeed ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 3)) hiliteItem = sysParam.crossfeed;
	UI_setupTextMenu(	(ULONG)VMENU_CROSSFEED, 
						(UINT*)&sysParam.crossfeed, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_gtuner, ".bkpkswap_code")
/// bobris: Guitar Tuner screen (MENU__gtuner.c).
void UI_MENU_gtuner ( void )
{
	MENU_buf[0] = DP_GTUNER;
}

#pragma CODE_SECTION(UI_MENU_songmap, ".bkpkswap_code")
/// bobris: Song Map screen (MENU__songmap.c).
void UI_MENU_songmap ( void )
{
	MENU_buf[0] = DP_SONGMAP;
}

#pragma CODE_SECTION(UI_MENU_metro, ".bkpkswap_code")
/// bobris: Metronome screen (MENU__metro.c).
void UI_MENU_metro ( void )
{
	MENU_buf[0] = DP_METRO;
}

#pragma CODE_SECTION(UI_MENU_spectrum, ".bkpkswap_code")
/// bobris: Spectrum screen (MENU__spectrum.c).
void UI_MENU_spectrum ( void )
{
	MENU_buf[0] = DP_SPECTRUM;
}

#pragma CODE_SECTION(UI_MENU_lyrics, ".bkpkswap_code")
/// bobris: Lyrics screen (MENU__lyrics.c).
void UI_MENU_lyrics ( void )
{
	MENU_buf[0] = DP_LYRICS;
}

#pragma CODE_SECTION(UI_MENU_cover, ".bkpkswap_code")
/// bobris: Cover screen (MENU__cover.c).
void UI_MENU_cover ( void )
{
	MENU_buf[0] = DP_COVER;
}

#pragma CODE_SECTION(UI_MSF_tools, ".bkpkswap_code")
/// bobris: Main menu > Tools: extra features that aren't settings.
static UINT toolsActvItem = 1;

STATE UI_MSF_tools( st_MSG * msgIN )
{
	if( (KBD_MSG_ID == msgIN->id)&&(KEY_SELECT == msgIN->d1) )
	{
		GEN_pushStack(MENU_TOOLS);
		switch(toolsActvItem)
		{
			case 1: GEN_pushStack(MENU_GTUNER);		return S_MENU;
			case 2: GEN_pushStack(MENU_METRO);		return S_MENU;
			case 3: GEN_pushStack(MENU_SPECTRUM);	return S_MENU;
		}
		GEN_popStack();
	}
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_tools, ".bkpkswap_code")
/// bobris: sets up the Tools menu display.
void UI_MENU_tools ( void )
{
	static UINT hiliteItem = 0;
	if((toolsActvItem < 1) || (toolsActvItem > 3)) toolsActvItem = 1;
	if((hiliteItem < 1) || (hiliteItem > 3)) hiliteItem = toolsActvItem;
	UI_setupTextMenu(	(ULONG)VMENU_TOOLS, 
						(UINT*)&toolsActvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}

#pragma CODE_SECTION(UI_MENU_hisiKey, ".bkpkswap_code")
/// bobris: HiSi Key value menu (Record = one press starts recording, Off =
/// 2.23 behaviour without HiSi: a double press records).
void UI_MENU_hisiKey ( void )
{
	static UINT hiliteItem = 0;
	if((hiliteItem < 1) || (hiliteItem > 2)) hiliteItem = (sysParam.hisiKey == 1)? 1 : 2;
	UI_setupTextMenu(	(ULONG)VMENU_HISIKEY, 
						(UINT*)&sysParam.hisiKey, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
