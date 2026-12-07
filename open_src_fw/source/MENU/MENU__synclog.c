/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the sync log menu.
///
/// <B>REVISION</B>
/// @li 01/02/2004 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_main.h"
#include "menu.h"
#include "menu_assert.h"
#include "tmplt.h"
#include "../ui/ui.h"
#include "../db/db.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createSynclogMenu, ".menu_code")
///
/// Function creates the preset view menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createSynclogMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	st_RECT			rect;
	char			str[16];
	
	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);
		
	pFld = &pTmplt->fld[2];
	GEN_int2ASCII(sysParam.synclog.pending, str, FALSE, 0);
	pFld->dptr = (ULONG)str;
	LCD_printFld(pFld, NULL);		
		
	pFld = &pTmplt->fld[4];
	GEN_int2ASCII(sysParam.synclog.failed, str, FALSE, 0);
	pFld->dptr = (ULONG)str;
	LCD_printFld(pFld, NULL);				

	pFld = &pTmplt->fld[6];
	GEN_int2ASCII(sysParam.synclog.completed, str, FALSE, 0);
	pFld->dptr = (ULONG)str;
	LCD_printFld(pFld, NULL);		
}
				

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
