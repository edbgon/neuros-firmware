/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides play queue menu support.
///
/// <B>REVISION</B>
/// @li 04/28/2004 M.GAO	<br>
///     Initial creation.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "m3u.h"
#include "xim.h"
#include "../system/sys_main.h"

#ifdef M3U_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static ULONG _getM3uDptr(UINT, ULONG);
static STATE _ximAction(UINT);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(UI_MSF_playQueue, ".playqmenu_code")
///
/// Function serves as the play queue selection menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_playQueue( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	USHORT			ii;

	if( (SYS_MSG_ID == id)&&(SXIM_EXIT == d1) )
	{
		return(_ximAction(d2));
	}
	else if( (SYS_MSG_ID == id)&&(SMSGBOX_EXIT == d1) )
	{
   		switch(MENU_curMsgbx())
   		{
   			case MSGBX_REMOVEQALL:
   			{
   				if(BTN_YES == d2)
   				{
   					UI_m3uClear(0);
   					if( SYS_isPlayActive() )
   					{
   						mMSG_send(uiParentMsgQ, SYS_MSG_ID, SPLAYQCHANGED, 2, SYS_FOREVER);
   					}
   					return S_MENU;
   				}
   				break;
   			}
   			case MSGBX_REMOVEQRECORD:
   			{
   				if(BTN_YES == d2)
   				{
   					UI_m3uRemove(0, UI_m3uActvItem(0));
   					if(UI_m3uEntryNum(0)) GEN_pushStack(MENU_PLAYQ);
   					if( SYS_isPlayActive() )
					{
						mMSG_send(uiParentMsgQ, SYS_MSG_ID, SPLAYQCHANGED, 1, SYS_FOREVER);
					}					
   					return S_MENU;
   				}
   				break;
   			}
   		}
	}
	else if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		mMSG_send(uiChildMsgQ, SYS_MSG_ID, SXIM_CREATE, XIMWIN_PLAYQ, SYS_FOREVER);
	}
	return S_MENU_STAY;
}


#pragma CODE_SECTION(UI_MENU_playQueue, ".playqmenu_code")
///
/// Funciton sets up the play queue selection menu display. 
void UI_MENU_playQueue( void ) 
{
	UINT 		topItem;
	UINT 		actvItem;
	USHORT * 	pD;
	
	actvItem = UI_m3uActvItem(0);

	/* Check to maintain valid item controls. */
	while(actvItem  > UI_m3uEntryNum(0) ) actvItem--;

	actvItem = actvItem-1;
	topItem = 1;
	while(actvItem >= MENU_MAXITEMPERSCREEN)
	{
		actvItem--;
		topItem++;
	}

	pD = (USHORT *)&MENU_buf[0];
	*pD++ = DP_LISTMENU;	
	*pD++ = UI_m3uEntryNum(0) + 1; 			// itemNum				
	*pD++ = actvItem;						// actvItem				
	*pD++ = topItem; 						// topItem
	*pD++ = ITEM_XIM_ICON; 					// itemicon.
	*pD++ = ((ULONG)_getM3uDptr>>16);
	*pD++ = ((ULONG)_getM3uDptr) & 0xFFFF;
				
	*pD++ = (USHORT)0;						// getdptr controls
	*pD++ = (USHORT)0;
				
	*pD++ = (USHORT)UI_m3uActvItemPtr(0);	// pValue
	*pD   = (USHORT)UI_m3uActvItemPtr(0);	// pActvItem
}

#pragma CODE_SECTION(_getM3uDptr, ".playqmenu_code")
// Function returns data pointer of play queue list.
static ULONG _getM3uDptr( UINT item, ULONG ctl ) 
{
	if( 0 == item ) 
	{
		return (ULONG)text_playQueue;
	}
	else
	{
		unsigned short title[512];
		//if(0 == UI_m3uEntryNum(ctl)) return (ULONG)text_qempty;
		UI_m3uGet(	(int)ctl,
					item,
					NULL,
					NULL,
					(char *)title,
					NULL,
					NULL,
					NULL,
					NULL );
		GEN_writeXdata(M3U_SRAM_BUF, title, 512);	
	}
	
	return M3U_SRAM_BUF;
}

#pragma CODE_SECTION(_ximAction, ".playqmenu_code")
// Function handles various play queue XIMs.
static STATE _ximAction(UINT ximID)
{
	XIM_ACTTYPE			actType;
	XIM_ACTID	 		actID;
	
	actType = (XIM_ACTTYPE)((ximID & 0xC000)>>14);			
	actID = (XIM_ACTID)(ximID & 0x3FFF);

	switch( actType ) 
	{
	case XIM_ACT_DEV:	/* Device completed actions. */
		actID = (XIM_ACTID)(actID | XIM_DEV_IDMASK);
		switch( actID ) 
		{
		case XIM_DEV_REMOVE:	
			// Remove records from default play queue.
			UI_msgbxCreate(MSGBX_REMOVEQRECORD);
			break;			

		case XIM_DEV_REMOVEALL:	
			// Remove all records from default play queue.
			UI_msgbxCreate(MSGBX_REMOVEQALL);
			break;			
			
		case XIM_DEV_MOVEUP:
		case XIM_DEV_MOVEDOWN:
			GEN_pushStack(MENU_PLAYQ);
			UI_m3uChgOrder(0, (XIM_DEV_MOVEUP == actID)?0:1);
			if( SYS_isPlayActive() )
			{
				mMSG_send(uiParentMsgQ, SYS_MSG_ID, SPLAYQCHANGED, DONTCARE, SYS_FOREVER);
			}	
			return S_MENU;
			
		case XIM_DEV_PLAY:
			if(SYS_isAudioActive())	
    		{
    			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);	
    		}
			mMSG_send(sysMsgQ, SYS_MSG_ID, SSTART2PLAY, DONTCARE, SYS_FOREVER);
			break;			
		}
		break;
	}
	
	// All defaults to simply close XIM and do nothing.
	return S_MENU_STAY;
}

#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
