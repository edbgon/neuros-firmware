/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to update menu display.
///
/// <B>REVISION</B>
/// @li 10/26/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU_update, ".menu_code")
///
/// Function sends message to update menu display.
///
/// @param menu
///			Menu handle.
/// @param item
///			Menu item that is going to be updated.
/// @param bReverse
///			Reverse display.
/// @param dptr
///			Updated menu data pointer.
///
void MENU_update(HMENU menu, USHORT item, ULONG dptr, BOOL bReverse)
{
	UINT 				ii;
	st_MENU_REGIST * 	pReg;
	st_FIELD *			pFld;
	
	if(Menu.level<0)	return; 
	
	menu = MENU__getIdx(menu);
	if( menu == INVALID_MENU_HDL) return;

	MENU__preserve(menu);
	
	pReg = &MENU_regist[menu];
	pFld = &pReg->tmplt.fld[item];
	
	/* Clear display area. */
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	
	if(dptr) pFld->dptr = dptr;		
	LCD_printFld(pFld, NULL);
	
	if(bReverse == TRUE) LCD_invRect(&pFld->rc);	

	/*
	for(ii = 0; ii < MENU_MAXBLINK; ii++){
				
		if(BLINK_regist[ii].menu == menu){
					
			if(BLINK_regist[ii].pData) free(BLINK_regist[ii].pData);

			BLINK_regist[ii].pData = (UINT *)LCD_rdRect(&BLINK_regist[ii].rect);
		}
	}
	*/

	MENU__restore(menu);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
