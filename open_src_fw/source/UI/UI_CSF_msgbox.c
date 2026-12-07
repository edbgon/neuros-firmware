/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides child message box state handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/27/2004 M.GAO	<br>
///		Only YESNO buttoned message box can return a BTN_NO message.
/// @li 04/05/2004 M.GAo	<br>
///		Pop window should not pass over SBROWSE message.
/// @li 04/27/2004 M.GAO	<br>
///		Pop window shall pass over the SENDOFMUSIC message.
/// @li 05/15/2004 M.GAO	<br>
///		Filtered text scrolling control message.
/// @li 06/03/2004 M.GAO	<br>
///		Do not pass over the animation timer message.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _msgboxCancel(void);

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU	menu;
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_CSF_msgbox, ".sram3_resident")
///
/// Function serves as the child message box state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
CHILD_STATE UI_CSF_msgbox( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	st_MSGBOX *		pMbx;
	
	if(SYS_MSG_ID == id)
	{
		switch(d1)
		{
			case SSTATE_START:
			{
				g_curMSGBX = d2;
				MENU_buf[0] = DP_MSGBOX;
		   		MENU_buf[1] = d2;
		   		menu = mMENU_create((void*)&MENU_buf[0]);
				return C_MSGBOX;
			}
			case SBROWSE:
			case SAUDIOTIME_UPDT: return C_MSGBOX;
			case SSTATE_END:
			case SDISKDBREADY:
			{
				_msgboxCancel();
				return C_NULL;
			}
			case SENDOFMUSIC:
			{
				_msgboxCancel();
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
			{
				TMR_delete(TMR_MSGBOXCANCEL);
				pMbx = (st_MSGBOX *)mMENU_getObj(menu);
				//UI_assert((UINT)pMbx, UI_CSF_MSGBOX2);
				if(!pMbx) d2 = BTN_CANCEL;
				else
				{
					switch(pMbx->button)
					{				
						case MBX_BTN_NULL:		d2 = BTN_NULL;							break;
						case MBX_BTN_OK:		d2 = BTN_OK;							break;	
						case MBX_BTN_OKCANCEL: 	d2 = (pMbx->value)? BTN_CANCEL:BTN_OK; 	break;
						case MBX_BTN_YESNO: 	d2 = (pMbx->value)? BTN_NO:BTN_YES; 	break;
						case MBX_BTN_PCCANCEL:	d2 = (pMbx->value)? BTN_PCDELETE:BTN_NO;break;
						case MBX_BTN_NEUROSCANCELPC: 	
							if(pMbx->value == 0) 		d2 = BTN_NEUROS;
							else if(pMbx->value == 1) 	d2 = BTN_CANCEL;
							else						d2 = BTN_PCDELETE;
							break;
					}
				}
				
		    	mMENU_action(menu, MENU_CLOSE);
		    	mMSG_send(uiMsgQ, SYS_MSG_ID, SMSGBOX_EXIT, d2, SYS_FOREVER);	
		    	return C_NULL;
		    }
		    case KEY_UP:
		    case KEY_HUP:
		    case KEY_RUP:
		    {
				mMENU_action(menu, MENU_2PREV);
				return C_MSGBOX;
			}	
			case KEY_DOWN:	
			case KEY_HDOWN:
			case KEY_RDOWN:
			{
				mMENU_action(menu, MENU_2NEXT);
				return C_MSGBOX;
			}
			case KEY_BACK:
			case KEY_REWIND:
			case KEY_FORWARD:
			{
				_msgboxCancel();
				return C_NULL;
			}
		}
	}
	else if(TMR_MSG_ID == id)
	{
		switch(d1)
		{
			case THISIANIMATION:
			case TRECANIMATION:
			case TRECVUMETER:
			case TTXTSCROLL:	return C_MSGBOX;
			case TMSGBOX_CANCEL:
			case TRESUMEPLAY:
			{
				_msgboxCancel();
				return C_NULL;
			}
		}
	}
	
	// Pass the rest of the message to UI_main.
	MSG_send(uiMsgQ, msgIN, SYS_FOREVER);    
	
	return C_MSGBOX;
}

#pragma CODE_SECTION(_msgboxCancel, ".sram3_resident")
// Function cancels current active message box.
static void _msgboxCancel(void)
{
	st_MSGBOX *	pMbx;
	MSG_DATA	d2;
	
	TMR_delete(TMR_MSGBOXCANCEL);

	pMbx = (st_MSGBOX *)mMENU_getObj(menu);
	//UI_assert((UINT)pMbx, UI_CSF_MSGBOX);
	if(!pMbx)	d2 = BTN_CANCEL;
	else 
	{
		switch(pMbx->button)
		{
			case MBX_BTN_NULL:				d2 = BTN_NULL;		break;
			case MBX_BTN_OK: 				d2 = BTN_OK;		break;
			case MBX_BTN_YESNO:				d2 = BTN_NO; 		break;
			case MBX_BTN_PCCANCEL:
			case MBX_BTN_NEUROSCANCELPC: 	
			case MBX_BTN_OKCANCEL: 			d2 = BTN_CANCEL; 	break;
		}
	}
   	mMENU_action(menu, MENU_CLOSE);
   	mMSG_send(uiMsgQ, SYS_MSG_ID, SMSGBOX_EXIT, d2, SYS_FOREVER);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
