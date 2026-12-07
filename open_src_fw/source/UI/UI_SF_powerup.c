/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides powerup state handle.
///
/// <B>REVISION</B>
/// @li 12/18/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_clock.h"
#include "../system/sys_main.h"
#include "../system/sys_param.h"
#include "../system/rtc_inc.h" 
#include "../codec/codec.h"
#include "ui.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_SF_powerup, ".powerup_code")
///
/// Function serves as the powerup state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
STATE UI_SF_powerup( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;

	if(SYS_MSG_ID == id)
	{
		if( SSTATE_START == d1)
		{
			SYS_createDiskDbTask(DDT_STARTUP);
			SYS_deleteDiskDbTask(SYS_FOREVER);		
			
			if(SYS_isUnable2MountHDD())
			{
				UI_msgbxCreate(MSGBX_HDDMOUNTFAILURE);
			}
			else if((SYS_isBkpkSwapPending())&&(1 == sysParam.bkpkSwap))
			{
				UI_msgbxCreate(MSGBX_BKPKSWAPQUERY);
			}
			else
			{
				mMSG_send(sysMsgQ, SYS_MSG_ID, SCREATETASK, DDT_SYNCDB, SYS_FOREVER);
				return S_MENU;
			}
			return S_POWERUP;
		}
		else if(SMSGBOX_EXIT == d1)
		{
			if(BTN_YES == d2)
			{
				if(MENU_curMsgbx() == MSGBX_BKPKSWAPQUERY)
				{
					UI_msgbxCreate(MSGBX_NANDBAKWAIT);
					SYS_createDiskDbTask(DDT_SAVENAND);
				}
				else if(MENU_curMsgbx() == MSGBX_NANDSAVEFAILED)
				{
					mMSG_send(sysMsgQ, SYS_MSG_ID, SCREATETASK, DDT_SYNCDB, SYS_FOREVER);
					return S_MENU;
				}
				return S_POWERUP;
			}
			else if(BTN_NO == d2)
			{
				if(MENU_curMsgbx() == MSGBX_BKPKSWAPQUERY)
				{
					mMSG_send(sysMsgQ, SYS_MSG_ID, SCREATETASK, DDT_SYNCDB, SYS_FOREVER);
					return S_MENU;
				}
				else if(MENU_curMsgbx() == MSGBX_NANDSAVEFAILED)
				{
					mMSG_send(sysMsgQ, KBD_MSG_ID, KEY_HPLAY, DONTCARE, SYS_FOREVER);
					return S_MENU;
				}
				return S_POWERUP;
			}
			else if(BTN_OK == d2)
			{
				if(MENU_curMsgbx() == MSGBX_HDDMOUNTFAILURE)
				{
					GEN_flushStack(0);
					GEN_pushStack(DONTCARE);
					GEN_pushStack(SDIAGNOSIS);
					GEN_pushStack(S_NULL);
					GEN_pushStack(MENU_NULL);
					GEN_pushStack(MENU_DIAGNOSIS);
					SYS_diagnosisMode();
					return S_MENU;					
				}
			}
		}
	}

	if(MENU_curMsgbx() == MSGBX_NANDBAKWAIT)
	{
		if(FALSE == SYS_deleteDiskDbTask(0))
			UI_msgbxCreate(MSGBX_NANDBAKWAIT);
		else
		{
			if(!SYS_isNandBakDone())
			{
				UI_msgbxCreate(MSGBX_NANDSAVEFAILED);
			}
			else
			{
				mMSG_send(sysMsgQ, SYS_MSG_ID, SCREATETASK, DDT_SYNCDB, SYS_FOREVER);
				return S_MENU;
			}
		}
	}
	
	return S_POWERUP;
}
			
/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
