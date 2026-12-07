/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides autosync state handle.
///
/// <B>REVISION</B>
/// @li 10/23/2003 M.GAO	<br>
///     Initial creation.
/// @li 03/31/2004 M.GAO	<br>
///		Modified GEN_getIgbl prototype.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "../usb/usb.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static HMENU	menu;
static USHORT  	counter = 0;
static BOOL		bZero;
static ULONG	syncIconList[33] = {
			(ULONG)graf_icon_autosync,			
			(ULONG)graf_icon_autosync1,
			(ULONG)graf_icon_autosync2,
			(ULONG)graf_icon_autosync3,
			(ULONG)graf_icon_autosync4,
			(ULONG)graf_icon_autosync5,
			(ULONG)graf_icon_autosync6,
			(ULONG)graf_icon_autosync7,
			(ULONG)graf_icon_autosync8,
			(ULONG)graf_icon_autosync9,
			(ULONG)graf_icon_autosync10,
			(ULONG)graf_icon_autosync11,
			(ULONG)graf_icon_autosync12,
			(ULONG)graf_icon_autosync13,
			(ULONG)graf_icon_autosync14,
			(ULONG)graf_icon_autosync15,			
			(ULONG)graf_icon_autosync16,
			(ULONG)graf_icon_autosync17,
			(ULONG)graf_icon_autosync18,
			(ULONG)graf_icon_autosync19,
			(ULONG)graf_icon_autosync20,
			(ULONG)graf_icon_autosync21,
			(ULONG)graf_icon_autosync22,
			(ULONG)graf_icon_autosync23,
			(ULONG)graf_icon_autosync24,
			(ULONG)graf_icon_autosync25,
			(ULONG)graf_icon_autosync26,
			(ULONG)graf_icon_autosync27,
			(ULONG)graf_icon_autosync28,
			(ULONG)graf_icon_autosync29,
			(ULONG)graf_icon_autosync30,
			(ULONG)graf_icon_autosync31,
			(ULONG)graf_icon_autosync32
		};
		
/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/

#pragma CODE_SECTION(UI_PSF_autosync, ".sync_code")
///
/// Function serves as the autosync state handle.
/// 
/// @param msgIN
///			Input message.
/// @return
///			Next state.
///
PARENT_STATE UI_PSF_autosync( st_MSG * msgIN )
{	
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2;
	ULONG			dptr;

	switch(id)
	{
	case SYS_MSG_ID:
		if(SSTATE_START == d1)
    	{
    		// Make sure the cable is still plugged.
    		if(USB_isCableRemoved())
    		{
    			SYS_createDiskDbTask(DDT_AFTERSYNC);
				return P_NULL;
    		}
    		
    		// Create GUI.
    		MENU_buf[0] = DP_AUTOSYNC;								
			menu = mMENU_create((void *)&MENU_buf[0]);
    		
    		// Tell system to start USB interface.
    		mMSG_send(sysMsgQ, SYS_MSG_ID, SUSB_START, d2, SYS_FOREVER);	
    		
    		TMR_create(TMR_AUTOSYNC, 4, TSYNCDISPLAY, 0, AUTO_RELOAD);
    		bZero = FALSE;
    		return P_AUTOSYNC;
    	}
    	
    	if(SUSB_UNPLUG == d1)
    	{
			SYS_createDiskDbTask(DDT_AFTERSYNC);
			mMSG_send(sysMsgQ, SYS_MSG_ID, SUSB_STOP, DONTCARE, SYS_FOREVER);	    		
    		TMR_delete(TMR_AUTOSYNC);
    		mMENU_action(menu, MENU_CLOSE);     		
    		return P_NULL;
    	}
    	break;
    
    case TMR_MSG_ID:
    	
    	if(TSYNCDISPLAY == d1)
    	{
    		#ifdef USB20_SUPPORT
    		if(TRUE == USB_is20active())
    		{
    			if(USB20_isTrafficPresent()) 
    			{
    				bZero = FALSE;
    				TMR_create(TMR_ZEROTRAFFIC, 320, TZEROTRAFFIC, 0, NO_RELOAD);
    			}
    		}
    		else
    		#endif
    		{
	    		BOOL  removeAllowed;
	    		ULONG txRate;
	    		ULONG rxRate;
	    		
	    		USB_isRemoveAllowed(&removeAllowed);
	    		USB_getTxRate(&txRate);
	    		USB_getRxRate(&rxRate);
	    		
	    		if( (FALSE == removeAllowed) ||	(txRate+rxRate > 300) )
	    		{
	    		 	bZero = FALSE;
	    		 	TMR_create(TMR_ZEROTRAFFIC, 320, TZEROTRAFFIC, 0, NO_RELOAD);
		   		}    		
		   	}
    		
    		if(bZero == FALSE)
    		{
    			dptr = syncIconList[counter];
    			mMENU_update(menu, 1, dptr, FALSE);
    			
    			mMENU_update(menu, 2, 0,    FALSE);
    			mMENU_update(menu, 4, 0,    FALSE);
    			mMENU_refresh(menu);
    		}    		
    		
    		if(++counter == 33) counter = 1;
    		return P_AUTOSYNC;
    	}
    	
    	if(TZEROTRAFFIC == d1)
    	{
    		bZero = TRUE;
    		dptr = syncIconList[0];
   			mMENU_update(menu, 1, dptr, FALSE);    			
   			mMENU_update(menu, 3, 0,    FALSE);
   			mMENU_update(menu, 5, 0,    FALSE);   			
   			mMENU_refresh(menu);
    		return P_AUTOSYNC;
    	}
    }
    
    return P_AUTOSYNC;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
