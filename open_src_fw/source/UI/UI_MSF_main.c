/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides main menu support.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/13/2004 M.GAO	<br>
///		Added linkIt style MyFi hidden feature support.
/// @li 04/28/2004 M.GAO	<br>
///		Added M3U support.
/// @li 05/31/2004 M.GAO	<br>
///		Added self-profiler support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"
#include "../system/sys_hiddenfeature.h"
#include "../keyboard/keyboard.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#ifdef M3U_SUPPORT
#define _Q 1
#else
#define _Q 0
#endif

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT				actvItem = 1;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_main, ".mainmenu_code")
///
/// Function serves as the main menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_main( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	USHORT			ii;

	if( (SYS_MSG_ID == id)&&(SPOWERUP == d1) )
	{
		GEN_pushStack(MENU_MAIN);
		return S_POWERUP;
	}
	else if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		
		switch(actvItem)
		{
			case 3+_Q: // PC audio collection (bobris: HiSi entry removed)
			#ifdef SP_SUPPORT
			{
    			if(FALSE == SYS_deleteDiskDbTask(0)) 
				{
					UI_msgbxCreate(MSGBX_SYSBUSY);
					break;
				}
				GEN_pushStack(MENU_MAIN);				
				GEN_pushStack(MENU_AUDIO);	return S_MENU;
			}			
			#endif
			case 1: // Audio. 
			{
				DB_ID dbID;									
				// Wait till disk/DB is ready.
				if(FALSE == SYS_deleteDiskDbTask(0)) 
				{
					UI_msgbxCreate(MSGBX_SYSBUSY);
					break;
				}
				
				dbID = (actvItem == 1)? DBnav.audio:DBnav.pcaudio;
				
				GEN_pushStack(MENU_MAIN);    			
    			GEN_pushStack(S_MENU);
    			GEN_pushStack(DB_INVALID_ID);
    			
    			GEN_pushStack(1); // dbEntry
    			GEN_pushStack(0); // fldEntry
    			GEN_pushStack(-1);// fldIdx
    			GEN_pushStack(dbID);
				return S_DBMENU;
			}	
			case 2+_Q: // FM Radio.
			{
				// Will eventually return to current menu.				
				GEN_pushStack(MENU_MAIN);
				GEN_pushStack(S_MENU);
				
				// This simply yields, don't send messages.
				GEN_pushStack(DONTCARE);
   				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTARTRADIO, DONTCARE, SYS_FOREVER);	
   				
   				if(KBD_isKeyDown(KREWIND)) SYS_HF_linkitEnable();			
				return S_NULL;
			}
			case 4+_Q: // Settings.  					
				GEN_pushStack(MENU_MAIN);				
				GEN_pushStack(MENU_SETTINGS);	return S_MENU;

			case 5+_Q: // bobris: Tools.
				GEN_pushStack(MENU_MAIN);
				GEN_pushStack(MENU_TOOLS);		return S_MENU;
				
			#ifdef M3U_SUPPORT
			case 2: // Play Queue
				// Wait till disk/DB is ready.
				if(FALSE == SYS_deleteDiskDbTask(0)) 
				{
					UI_msgbxCreate(MSGBX_SYSBUSY);
					break;
				}
				
				if(0 == UI_m3uEntryNum(0))
				{
					UI_msgbxCreate(MSGBX_EMPTYQ);
					break;
				}
				else
				{
					GEN_pushStack(MENU_MAIN);
					GEN_pushStack(MENU_PLAYQ);	return S_MENU;
				}
			#endif
			//case 6: // Now playing.
		}
	}

	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_main, ".mainmenu_code")
///
/// Funciton sets up the main menu display. 
void UI_MENU_main( void ) 
{			
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	//ii = (SYS_isPlayActive())? 7: 6;
	//actvItem = (actvItem > ii-1)? ii-1:actvItem;
	//GEN_writeXdata((ULONG)VMENU_MAIN, &ii, 1);
	UI_setupTextMenu(	(ULONG)VMENU_MAIN, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
