/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides diagnosis menu support.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "ui.h"
#include "ui_assert.h"
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../basicboot/bootmode.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/
static UINT				actvItem = 1;

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(UI_MSF_diagnosis, ".diagnosis_code")
///
/// Function serves as the diagnosis menu state handle.
///
/// @param msgIN
///			Input message from UI.
/// @return
///			Next UI state.
///
STATE UI_MSF_diagnosis( st_MSG * msgIN )
{
	MSG_ID      	id = msgIN->id;     
    MSG_DATA		d1 = msgIN->d1; 

	if( (KBD_MSG_ID == id)&&(KEY_SELECT == d1) )
	{
		switch(actvItem)
		{				
			case 1: // nand
				GEN_pushStack(MENU_DIAGNOSIS);
				GEN_pushStack(MENU_DIAG_NAND);	
				return S_MENU;
				
			case 2: // hdd
				if(SYS_isHDDpresent())
				{
					GEN_pushStack(MENU_DIAGNOSIS);
					GEN_pushStack(MENU_DIAG_HDD);	
					return S_MENU;
				}
				break;
				
			case 3: // Exit
				SYS_reboot(BOOT_MAIN);
		}	
	}
	
	return S_MENU_STAY;
}

#pragma CODE_SECTION(UI_MENU_diagnosis, ".diagnosis_code")
///
/// Funciton sets up the diagnosis menu display. 
void UI_MENU_diagnosis( void ) 
{			
	static UINT hiliteItem = 0;
	if(0 == hiliteItem) hiliteItem = actvItem;
	UI_setupTextMenu(	(ULONG)VMENU_DIAGNOSIS, 
						(UINT*)&actvItem, 
						(UINT*)&hiliteItem,
						ITEM_DIR_ICON);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
