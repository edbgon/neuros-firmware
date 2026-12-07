/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the LCD contrast menu.
///
/// <B>REVISION</B>
/// @li 12/20/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createContrastMenu, ".menu_code")
///
/// Function creates the LCD contrast menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createContrastMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	st_CONTRAST *	pCont;
	st_RECT			rect;
	
	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pCont  = (st_CONTRAST*)&pTmplt->share; 
	
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);
		
	/* Create value bar to display contrast value. ----------------------------*/
	pFld = &pTmplt->fld[2];
	
	rect.ul.x = 	
	rect.ul.y = 0;
	rect.br.x = pFld->rc.br.x - pFld->rc.ul.x + 1;
	rect.br.y = pFld->rc.br.y - pFld->rc.ul.y + 1;
	
	pCont->vbar = MENU__vbarInit( menu, 
								&pFld->rc.ul, 
								&rect, 
								*(pCont->pContrast), 
								MAX_CONTRAST, 
								3, 
								0);
}



#pragma CODE_SECTION(MENU__setContrast, ".menu_code")
///
/// Function serves as the contrast control menu action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			menu action ID.
///
void MENU__setContrast( HMENU menu, MENUACTION actID) 
{
	st_MENUTMPLT *	pTmplt;
	st_CONTRAST *	pCont;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pCont  = (st_CONTRAST*)&pTmplt->share;
	
	switch ( actID ) 
	{
		case MENU_2NEXT:
			if(pCont->contrast == 0) return;			
			pCont->contrast--;
			break;
			
		case MENU_2PREV:
			if(pCont->contrast == MAX_CONTRAST) return;	
			pCont->contrast++;
			break;	
		
		case MENU_SELECT:
		case MENU_BACK:
			// Set value.
			*(pCont->pContrast) = pCont->contrast;
			break;
			
		default:
			// Invalid action, simply return.
			return;	
	}	
	
	MENU__vbarReposition(pCont->vbar, pCont->contrast);

	// Set to current contrast value.
	LCD_contrast(pCont->contrast);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
