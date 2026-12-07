/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides NAND diagnosis menu support.
///
/// <B>REVISION</B>
/// @li 12/18/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"
#include "../system/sys_param.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT				actvItem = 1;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_diag_nand, ".diagnand_code")
///
/// Function serves as the NAND diagnosis menu handle. 
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_diag_nand( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2; 
	
	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		switch(actvItem)
		{				
			case 1: // format.
			case 2: // revive.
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
				case 1: // format.
					SYS_createDiskDbTask(DDT_DIAG_FORMATNAND);					
					break;					
				case 2: // revive.
					SYS_createDiskDbTask(DDT_DIAG_REVIVENAND);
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

#pragma CODE_SECTION(UI_MENU_diag_nand, ".diagnand_code")
///
/// Funciton sets up the NAND diagnosis menu display. 
void UI_MENU_diag_nand( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	UI_setupTextMenu(	(ULONG)VMENU_DIAG_NAND, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_NO_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
