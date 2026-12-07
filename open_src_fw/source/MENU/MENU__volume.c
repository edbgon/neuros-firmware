/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the volume window menu.
///
/// <B>REVISION</B>
/// @li 11/18/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define _VOLUME_STEP 3

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createVolumeMenu, ".menu_code")
///
/// Function creates the volume window display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createVolumeMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_BRUSH		brush;
	st_FIELD *		pFld;
	st_VOLUMEMENU *	pVolMenu;
	st_RECT			rect;
	UINT			barNum;
	UINT			ii;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt 	 = &MENU_regist[menu].tmplt;
	pVolMenu = (st_VOLUMEMENU*)&pTmplt->share; 
	
	/* Create shadowed frame. -------------------------------------------------*/
	MENU__createShadow(&pTmplt->rect);
	
	/* Display volume text, load speaker icon. */
	pFld = &pTmplt->fld[0];
	
	for(ii = 0; ii < 2; ii++)
	{	
		pFld->rc.ul.x += pTmplt->rect.ul.x;		
		pFld->rc.ul.y += pTmplt->rect.ul.y;
		pFld->rc.br.x += pTmplt->rect.ul.x;
		pFld->rc.br.y += pTmplt->rect.ul.y;
		LCD_printFld(pFld++, NULL);
	}
	
	/* Draw volume bar. */
	
	/* Set brush. */
	brush.clr = CLR_03;
	LCD_setBrush(&brush);
	
	pFld = &pTmplt->fld[2];
	rect.ul.x = pTmplt->rect.ul.x + pFld->rc.ul.x + 10;
	rect.ul.y = pTmplt->rect.ul.y + pFld->rc.br.y - 2;
	rect.br.x = pTmplt->rect.ul.x + pFld->rc.br.x - 10;
	rect.br.y = rect.ul.y + 2;
	
	barNum = (10*(*pVolMenu->pVolume))/pVolMenu->maxVolume;
	
	for ( ii = 0; ii < barNum + 1; ii++ ) 
	{	
		LCD_drawRect(&rect);
		rect.ul.x--;
		rect.br.x++;
		rect.ul.y -= 5;
		rect.br.y = rect.ul.y + 2;	
	}
	
	rect.ul.x = pTmplt->rect.ul.x + pFld->rc.ul.x;
	rect.ul.y = pFld->rc.br.y - 39;
	rect.br.x = pTmplt->rect.ul.x + pFld->rc.br.x;
	rect.br.y =  rect.ul.y;
	LCD_drawRect(&rect);
}

#pragma CODE_SECTION(MENU__volumeControl, ".menu_code")
///
/// Function controls the volume window.
///
/// @param menu
///			Menu handle.
/// @param actID
///			List menu action ID.
///
void MENU__volumeControl( HMENU menu, MENUACTION actID) 
{	
	st_MENUTMPLT *	pTmplt;
	st_VOLUMEMENU *	pVolMenu;
	st_BRUSH		brush;
	st_RECT			rect;
	UINT			start, end;
	int *			pCurVol;
	int *			pMaxVol;
	st_RECT *		pTmpltRect;
	st_RECT *		pFldRect;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pVolMenu = (st_VOLUMEMENU*)&pTmplt->share; 
	
	pCurVol = pVolMenu->pVolume;
	
	pMaxVol = (int*)&pVolMenu->maxVolume;
	
	/* Redraw volume bar. */
	switch ( actID ) 
	{
		case MENU_2NEXT:
			if( *pCurVol == 0)	return;
			
			*pCurVol -= _VOLUME_STEP;
			if(*pCurVol < 0) *pCurVol = 0;
			start = *pCurVol;
			
			/* Set brush. */
			LCD_setBrush(NULL);
			break;
			
		case MENU_2PREV:
			if( *pCurVol == *pMaxVol ) return;

			start = *pCurVol;
			*pCurVol += _VOLUME_STEP;
			if(*pCurVol > *pMaxVol) *pCurVol = *pMaxVol;
			
			/* Set brush. */
			brush.clr = CLR_03;
			LCD_setBrush(&brush);
			
			break;	
	}
	
	end = start + _VOLUME_STEP;	
	start = (10*start)/(*pMaxVol);	
	end = (10*end)/(*pMaxVol);
	
	if( start != end )
	{	
		pTmpltRect = &pTmplt->rect;
		pFldRect = &pTmplt->fld[2].rc;

		rect.ul.x = pTmpltRect->ul.x + pFldRect->ul.x + 10 - end;
		rect.ul.y = pTmpltRect->ul.y + pFldRect->br.y - 2 - (end*5);
		rect.br.x = pTmpltRect->ul.x + pFldRect->br.x - 10 + end;
		rect.br.y = rect.ul.y + 2;
		
		LCD_setPen(NULL);
		LCD_drawRect(&rect);
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
