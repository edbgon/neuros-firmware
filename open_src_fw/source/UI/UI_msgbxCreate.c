/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to create message box.
///
/// <B>REVISION</B>
/// @li 12/16/2003 M.GAO	<br>
///     Initial creation.
/// @li 06/09/2004 M.GAO	<br>
///		Message hold for only 5 seconds to prevent system deadlock.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../menu/menu.h"
#include "../message/message.h"
#include "../system/sys_clock.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_msgbxCreate, ".sram0_resident")
///
/// Function sends out system message to create a message box menu.
/// 
/// @param msgbx
///			Message box ID.
///
void UI_msgbxCreate( MSGBX_ID msgbx )
{		
	mMSG_send(uiChildMsgQ, SYS_MSG_ID, SMSGBOX_CREATE, msgbx, SYSTEM_TICK_SECOND*5);	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
