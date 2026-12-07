/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides EQ menu support.
///
/// <B>REVISION</B>
/// @li 12/20/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/28/2004 M.GAO	<br>
///		EQ index needs to be subtracted by 2.
/// @li 02/17/2004 M.GAO	<br>
///		When EQ is off, pass NULL data to autio interface.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT hiliteItem = 0;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_eq, ".eqmenu_code")
///
/// Function serves as the EQ selection menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_eq( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		if(1 == nandSysParam.eq.curEqIdx )
		{
			// Off
			if(SYS_isAudioActive())
			{
				AUDIO_setEQ(NULL);
			}			
		}
		else if(8 == nandSysParam.eq.curEqIdx)
		{
			GEN_pushStack(MENU_EQ);
			hiliteItem = 0;
			SYS_loadDefaultEq();
			
 			if(SYS_isAudioActive())
 			{
 				AUDIO_setEQ(nandSysParam.eq.eqBands[nandSysParam.eq.curEqIdx-2]);	
 			}
			return S_MENU;			
		}
		else
		{
			GEN_pushStack(MENU_EQ);
			GEN_pushStack(MENU_SETEQ);
			
			if(SYS_isAudioActive())
 			{
 				AUDIO_setEQ(nandSysParam.eq.eqBands[nandSysParam.eq.curEqIdx-2]);	
 			}
 			
			return S_MENU;
		}
	}	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_eq, ".eqmenu_code")
///
/// Funciton sets up the EQ selection menu display. 
void UI_MENU_eq( void ) 
{			
	if(0 == hiliteItem) hiliteItem = nandSysParam.eq.curEqIdx;
	UI_setupTextMenu(	(ULONG)VMENU_EQ, 
						(UINT*)&nandSysParam.eq.curEqIdx, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}

#pragma CODE_SECTION(UI_MENU_seteq, ".eqmenu_code")
///
/// Funciton sets up the EQ value setup menu display. 
void UI_MENU_seteq( void ) 
{			
	MENU_buf[0] = DP_EQ;
	MENU_buf[1] = nandSysParam.eq.curEqIdx;
	MENU_buf[2] = (USHORT)&nandSysParam.eq.eqBands[nandSysParam.eq.curEqIdx-2];
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
