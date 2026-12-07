/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides UI null state handle.
///
/// <B>REVISION</B>
/// @li 10/27/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/14/2004 M.GAO	<br>
///		Upon receiving of MENU BROWSE or DBMENU BROWSE command, S_NULL state
///		should not be pushed onto stack.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_clock.h"
#include "../system/sys_main.h"
#include "../codec/codec.h"
#include "ui.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_SF_null, ".sram3_resident")
///
/// Function serves as the NULL state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
STATE UI_SF_null( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
    
	switch(id)
	{
	case SYS_MSG_ID:
		switch(d1)
		{
			case SSTATE_START:
	    	{
       			// End of browsing, send system the message being
	    		// waiting for.
	    		MSG_DATA mD1 = (MSG_DATA)(GEN_popStack());
	    		if(DONTCARE != mD1)
	    		{
	    			MSG_DATA mD2 = (MSG_DATA)(GEN_popStack());
					mMSG_send(sysMsgQ, SYS_MSG_ID, mD1, mD2, SYS_FOREVER);
				}
	    		return S_NULL;
	    	}
	    	case SSTATE_END:
	    	{
	    		mMSG_send(sysMsgQ, SYS_MSG_ID, SSF_NULL, DONTCARE, SYS_FOREVER);
	    		return S_NULL;
	    	}
	    	case SBROWSE:
	    	{
	    		STATE retstate = S_NULL;
	    		if(GEN_stackDepth()) retstate = (STATE)GEN_popStack();
	    		if(S_NULL == retstate)
			    {
			    	MENU_STATE ms;
			    	ms = (SYS_isDiagnosisMode())? MENU_DIAGNOSIS:MENU_MAIN;
			    	GEN_pushStack(DONTCARE);
			    	GEN_pushStack(SENDOFMENU);
			    	GEN_pushStack(S_NULL);
			    	GEN_pushStack(MENU_NULL);
			    	GEN_pushStack(ms);    				
			    	retstate = S_MENU;
			    }
			    return retstate;
	    	}
	    	case SMENUBROWSE:
	    	{
	    		UINT * pD = (UINT*)d2;
    			//GEN_pushStack(S_NULL);
			    			
    			GEN_pushStack(*pD++);
    			if(*pD != DONTCARE)	GEN_pushStack(*pD);
    			pD++;
    			
    			GEN_pushStack(S_NULL);
    			GEN_pushStack(MENU_NULL);
    			GEN_pushStack(*pD);
    			return S_MENU;	    	
	    	}
	    	case SDBBROWSE:
	    	{
	    		UINT * pD = (UINT*)d2;
			    //GEN_pushStack(S_NULL);
			    			
				GEN_pushStack(*pD++);
	   			if(*pD != DONTCARE)	GEN_pushStack(*pD);
    			pD++;
    			
	   			GEN_pushStack(S_NULL);
			    GEN_pushStack(DB_INVALID_ID);
			    			
			    GEN_pushStack(*pD++);
			    GEN_pushStack(*pD++);
			    GEN_pushStack(*pD++);
			    GEN_pushStack(*pD);
			    return S_DBMENU;
			}
		}    	
    	break;
    
    case TMR_MSG_ID:
    	break;
    }
    
    // Route the rest of the messages to parent UI.
   	MSG_send(uiParentMsgQ, msgIN, SYS_FOREVER);
	return S_NULL;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
