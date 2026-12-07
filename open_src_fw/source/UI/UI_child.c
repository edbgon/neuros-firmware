/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides user interface child task handle.
///
/// <B>REVISION</B>
/// @li 10/24/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/02/2004 M.GAO	<br>
///		Move initialization code out of critical memory.
/// @li 04/08/2004 M.GAO	<br>
///		Check to shut down HDD here.
///	@li 07/23/2004 M.GAO	<br>
///		Status bar initialization message support. 
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _loadCurStateCode(CHILD_STATE);
static void _init(void);

#define UI_getChildSFhdl(s)	CSFHDL_TABLE[s]

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_child, ".saram0_3_resident")
///
/// Function serves as user interface child task handle. This task handle all
/// pop-up windows.
/// 
void UI_child( void )
{	
    st_MSG 		msgIN;
    st_MSG		msgOUT;
    CHILD_STATE c_curstate = C_NULL;
    CHILD_STATE c_oldstate = C_NULL;
	MSG_ID      id;
    MSG_DATA	d1;
    MSG_DATA	d2;
    CSFHDL 		CSFHDL_TABLE[] = 
					{			
						UI_CSF_null,
						UI_CSF_msgbox,
						UI_CSF_xim,
						UI_CSF_volume,
						UI_CSF_myfiChannel
					};

	_init();
	
    while(1)
    {
    	BOOL processed = FALSE;
    	
    	mMSG_get(uiChildMsgQ, &msgIN, SYS_FOREVER);

    	id = msgIN.id;     
    	d1 = msgIN.d1; 
    	d2 = msgIN.d2;
		
		if(KBD_MSG_ID == id)
		{
			SYS_autoffReset();
			SYS_autoResumePlayReset();
		}

   		if( TMR_MSG_ID == id )
   		{
   		 	if(THDDPOWEROFF == d1)
   		 	{
   		 		HDD_shutdown();
   				continue;   		 	
   		 	}
   		 	else if(TSYSBUSY == d1)
    		{
    			mMENU_statusBar(STBAR_SYSBUSY, NULL);
    			processed = TRUE;
    		}
    		else if(TSYSNOTBUSY == d1)
			{
				mMENU_statusBar(STBAR_SYSIDLE, NULL);
				processed = TRUE;
			}
		}
		else if( SYS_MSG_ID == id )
		{
			if(SMEMBAR_UPDT == d1)
			{
				mMENU_statusBar(STBAR_MEMORY, d2);
				processed = TRUE;
			}
			else if(SBATLEVEL_UPDT == d1)
			{
				mMENU_statusBar(STBAR_BATTERY, d2);
				processed = TRUE;
			}
			else if(SRTC_UPDT == d1)
			{
				mMENU_statusBar(STBAR_TIME, d2);
				processed = TRUE;
			}
			else if(SINITSTATUSBAR == d1)
			{
				mMENU_statusBar(STBAR_CREATE, 0);
	    		// Display full battery bar.
	    		mMENU_statusBar(STBAR_BATTERY, 3);
	    		// Display current time.
				mMENU_statusBar(STBAR_TIME, 0);
				processed = TRUE;
			}
		}
    	
    	if(FALSE == processed)
    	{	
    		c_curstate = UI_getChildSFhdl(c_oldstate)(&msgIN);
	    	while(c_curstate != c_oldstate) 
	    	{
	    		c_oldstate = c_curstate;
	    		_loadCurStateCode(c_curstate);
	    		
	    		msgOUT.id = SYS_MSG_ID;
	    		msgOUT.d1 = SSTATE_START;	    		
	    		// msgIN.d2 is carried over here.
	    		msgOUT.d2 = msgIN.d2;
	    		
	    		c_curstate = UI_getChildSFhdl(c_oldstate)(&msgOUT);
	    	}   
	    }    	
	    
	    // Report to system the following message status.
	    if( (SYS_MSG_ID == id)&&(SSTATE_END == d1) )
	    {
	    	mMSG_send(sysMsgQ, SYS_MSG_ID, SSTATE_END_ACK, DONTCARE, SYS_FOREVER);
	    }
	    
    	UI_stackassert(UI_CHILD);
    }
}


#pragma CODE_SECTION(_loadCurStateCode, ".sram3_resident")
// Function checks to load current state code into RAM.
static void _loadCurStateCode( CHILD_STATE c_state )
{
	switch( c_state ) 
	{
	case C_MSGBOX:
		GEN_load(MSGBOX_CODE);
		break;
	case C_XIM:
		GEN_load(XIM_CODE);
		break;	
	case C_VOLUME:
		GEN_load(VOLUME_CODE);
		break;
	case C_MYFICHANNEL:
		GEN_load(MYFICHANNEL_CODE);
		break;
	}	
}

#pragma CODE_SECTION(_init, ".sram3_resident")
// Function initilizes the child UI task.
static void _init(void)
{
	GEN_flushStack(0);
    GEN_reinit(DB_OBJ);
    GEN_reinit(MENU_OBJ);
    GEN_reinit(UI_OBJ);
    mMENU_init();
    // Initialize GUI heap.
	GUI_heapinit();

    uiChildMsgQ = MSG_createQ(UI_MSG_Q_LENGTH);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
