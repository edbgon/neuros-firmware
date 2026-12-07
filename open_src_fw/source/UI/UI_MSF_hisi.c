/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides HiSi menu support.
///
/// <B>REVISION</B>
/// @li 10/31/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT				actvItem = 1;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_hisi, ".hisimenu_code")
///
/// Function serves as the hisi setup menu handle. 
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_hisi( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 
    MSG_DATA		d2 = msgIN->d2; 
	DB_ID dbID;
	
	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		// Wait till disk/DB is ready.
		if(FALSE == SYS_deleteDiskDbTask(0)) 
		{
			UI_msgbxCreate(MSGBX_SYSBUSY);
		}
		else
		{
			GEN_pushStack(MENU_HISI);
			switch(actvItem)
			{				
				case 1: // ided.
					dbID = DBnav.idedhisi;		break;
				case 2: // unided.
					dbID = DBnav.unidedhisi;	break;
				case 3: // failed.
					dbID = DBnav.failedhisi;	break;
			}	
	
			GEN_pushStack(S_MENU);
			GEN_pushStack(DB_INVALID_ID);
				
			GEN_pushStack(1); // actvItem
			GEN_pushStack(0); // fldEntry
			GEN_pushStack(-1); // fldIdx
			GEN_pushStack(dbID);
						
			return S_DBMENU;
		}
	}	
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_hisi, ".hisimenu_code")
///
/// Funciton sets up the hisi setup menu display. 
void UI_MENU_hisi( void )
{
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	UI_setupTextMenu(	(ULONG)VMENU_HISI, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
