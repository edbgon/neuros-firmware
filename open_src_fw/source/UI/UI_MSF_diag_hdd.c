/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides hard drive diagnosis menu support.
///
/// <B>REVISION</B>
/// @li 12/18/2003 M.GAO	<br>
///     Initial creation.
/// @li 05/04/2004 M.GAO	<br>
///		Added HDD media format support.

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT				actvItem = 1;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_diag_hdd, ".diaghdd_code")
///
/// Function serves as the hard drive diagnosis menu handle. 
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_diag_hdd( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2; 
	
	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		switch(actvItem)
		{				
			case 1: // format.
			case 2: // media format
			    UI_msgbxCreate(MSGBX_DIAG_FORMATDISK);
				break;
		}	
	}	
	else if((SYS_MSG_ID == id)&&(SMSGBOX_EXIT == d1))
	{
		if(BTN_YES == d2)
		{
			UI_msgbxCreate(MSGBX_DIAG_FORMATWAIT);
			switch(actvItem)
			{				
				case 2: // media format
					SYS_forceMediaFormat();
				case 1: // format.
					SYS_createDiskDbTask(DDT_DIAG_FORMATHDD);
					break;					
			}
		}
		else if(BTN_NULL == d2)
		{
			if(MENU_curMsgbx() == MSGBX_DIAG_FORMATWAIT)
			{
				if(FALSE == SYS_deleteDiskDbTask(0))
					UI_msgbxCreate(MSGBX_DIAG_FORMATWAIT);
			}
		}
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_diag_hdd, ".diaghdd_code")
///
/// Funciton sets up the hard drive diagnosis menu display. 
void UI_MENU_diag_hdd( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	UI_setupTextMenu(	(ULONG)VMENU_DIAG_HDD, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
