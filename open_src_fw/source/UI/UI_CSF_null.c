/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides child NULL state handle.
///
/// <B>REVISION</B>
/// @li 10/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/16/2004 M.GAO	<br>
///		Process SBATLOW_SHUTDOWN message here.
/// @li 02/01/2004 M.GAO	<br>
///		Low battery uses its own off timer.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_CSF_null, ".sram3_resident")
///
/// Function serves as the child NULL state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
CHILD_STATE UI_CSF_null( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	switch(id)
	{
	case SYS_MSG_ID:
		switch(d1)
		{
			case SSTATE_START:				return C_NULL;
			case SMSGBOX_CREATE:			return C_MSGBOX;
    		case SXIM_CREATE:				return C_XIM;
    		case SVOLWIN_CREATE:  			return C_VOLUME;
    		case SMYFICHANNELWIN_CREATE:	return C_MYFICHANNEL;
    		case SBATLOW_SHUTDOWN:
    		{
   				msgIN->d2 = MSGBX_BATTERYLOW;
   				TMR_create(TMR_LOWBAT_AUTOFF, 250, TSHUTDOWN, 0, NO_RELOAD);
   				return C_MSGBOX;
    		}
    		case SSTATE_END:
	    	{
	    		mMSG_send(sysMsgQ, SYS_MSG_ID, SCSF_NULL, DONTCARE, SYS_FOREVER);
	      		return C_NULL;
	    	}
	    }
    	break;
    
    case TMR_MSG_ID:
    	break;
    }
    
   	// Route the rest of the messages to parent UI.
   	MSG_send(uiMsgQ, msgIN, SYS_FOREVER);
	return C_NULL;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
