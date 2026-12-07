/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides user interface task handle.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"
#include "../audio/audio.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _loadCurStateCode(STATE);
#define UI_getSFhdl(s)	SFHDL_TABLE[s]

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_main, ".saram0_3_resident")
///
/// Function serves as user interface task handle. This task is responsible
/// to handle all menu browsing.
/// 
void UI_main( void )
{	
    st_MSG 		msgIN;
    st_MSG		msgOUT;
    MSG_ID      id;
    MSG_DATA	d1;
    MSG_DATA	d2;
    STATE		curstate = S_NULL;
    STATE		oldstate = S_NULL;
    SFHDL 		SFHDL_TABLE[] = 
				{			
					UI_SF_null,
					UI_SF_menu,
					UI_SF_autoscan,
					UI_SF_dbmenu,
					UI_SF_powerup
				};

    uiMsgQ = MSG_createQ(UI_MSG_Q_LENGTH);
    
    while(1)
    {
    	mMSG_get(uiMsgQ, &msgIN, SYS_FOREVER);
    	id = msgIN.id;     
    	d1 = msgIN.d1; 
    	d2 = msgIN.d2;

    	curstate = UI_getSFhdl(oldstate)(&msgIN);
    	while(curstate != oldstate) 
    	{
    		oldstate = curstate;
    		_loadCurStateCode(curstate);
    		
    		msgOUT.id = SYS_MSG_ID;
    		msgOUT.d1 = SSTATE_START;
    		// msgIN.d2 is carried over here.
	    	msgOUT.d2 = msgIN.d2;

    		curstate = UI_getSFhdl(oldstate)(&msgOUT);
    	}   
	
		// Report to system the following message status.
	    if( (SYS_MSG_ID == id)&&(SSTATE_END == d1) )
	    {
	    	mMSG_send(sysMsgQ, SYS_MSG_ID, SSTATE_END_ACK, DONTCARE, SYS_FOREVER);
	    }
	    	
    	UI_stackassert(UI_MAIN);
    }
}

#pragma CODE_SECTION(_loadCurStateCode, ".sram3_resident")
// Function checks to load current state code into RAM.
static void _loadCurStateCode( STATE state )
{
	switch( state ) 
	{
	case S_AUTOSCAN:
		// Shut down any audio if active.
		if(SYS_isAudioActive())
		{
			AUDIO_queryIdle();
			mMSG_send(uiParentMsgQ, SYS_MSG_ID, SSTATE_END, DONTCARE, SYS_FOREVER);
			AUDIO_waitIdle(SYS_FOREVER);
			SYS_audioNotActive();
		}
		GEN_load(AUTOSCAN_CODE);
		break;
	case S_MENU:
		GEN_load(SMENU_CODE);
		break;
	case S_DBMENU:
		GEN_load(DBMENU_CODE);
		break;
	case S_POWERUP:
		GEN_load(POWERUP_CODE);
		break;
	}	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
