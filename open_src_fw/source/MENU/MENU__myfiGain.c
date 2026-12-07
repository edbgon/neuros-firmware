/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the myfi gain control window menu.
///
/// <B>REVISION</B>
/// @li 01/06/2004 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define _GAIN_STEP 1

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createMyfiGainMenu, ".myfimenu_code")
///
/// Function creates the myfi gain window display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createMyfiGainMenu(HMENU menu ) 
{
	st_MENUTMPLT * 		pTmplt;
	st_BRUSH			brush;
	st_FIELD *			pFld;
	st_MYFIGAINMENU *	pGainMenu;
	st_RECT				rect;
	UINT				barNum;
	UINT				ii;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt 	  = &MENU_regist[menu].tmplt;
	pGainMenu = (st_MYFIGAINMENU*)&pTmplt->share; 
	
	/* Create shadowed frame. -------------------------------------------------*/
	MENU__createShadow(&pTmplt->rect);
	
	/* Display gain text, load gain icon. */
	pFld = &pTmplt->fld[0];
	
	for(ii = 0; ii < 2; ii++)
	{	
		pFld->rc.ul.x += pTmplt->rect.ul.x;		
		pFld->rc.ul.y += pTmplt->rect.ul.y;
		pFld->rc.br.x += pTmplt->rect.ul.x;
		pFld->rc.br.y += pTmplt->rect.ul.y;
		LCD_printFld(pFld++, NULL);
	}
	
	/* Draw gain bar. */
	
	/* Set brush. */
	brush.clr = CLR_03;
	LCD_setBrush(&brush);
	
	pFld = &pTmplt->fld[2];
	rect.ul.x = pTmplt->rect.ul.x + pFld->rc.ul.x + 10;
	rect.ul.y = pTmplt->rect.ul.y + pFld->rc.br.y - 2;
	rect.br.x = pTmplt->rect.ul.x + pFld->rc.br.x - 10;
	rect.br.y = rect.ul.y + 2;
	
	barNum = (10*(*pGainMenu->pGain - pGainMenu->minGain))/(pGainMenu->maxGain-pGainMenu->minGain);
	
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

#pragma CODE_SECTION(MENU__myfiGainControl, ".myfimenu_code")
///
/// Function controls the myfi gain window.
///
/// @param menu
///			Menu handle.
/// @param actID
///			List menu action ID.
///
void MENU__myfiGainControl( HMENU menu, MENUACTION actID) 
{	
	st_MENUTMPLT *		pTmplt;
	st_MYFIGAINMENU *	pGainMenu;
	st_BRUSH			brush;
	st_RECT				rect;
	UINT				start, end;
	int *				pCurGain;
	st_RECT *			pTmpltRect;
	st_RECT *			pFldRect;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pGainMenu = (st_MYFIGAINMENU*)&pTmplt->share; 
	
	pCurGain = pGainMenu->pGain;
	
	/* Redraw gain bar. */
	switch ( actID ) 
	{
		case MENU_2NEXT:
			if( *pCurGain == pGainMenu->minGain)	return;
			
			*pCurGain -= _GAIN_STEP;
			if(*pCurGain < pGainMenu->minGain) *pCurGain = pGainMenu->minGain;
			start = *pCurGain-pGainMenu->minGain;
			
			/* Set brush. */
			LCD_setBrush(NULL);
			break;
			
		case MENU_2PREV:
			if( *pCurGain == pGainMenu->maxGain ) return;

			start = *pCurGain-pGainMenu->minGain;
			*pCurGain += _GAIN_STEP;
			if(*pCurGain > pGainMenu->maxGain) *pCurGain = pGainMenu->maxGain;
			
			/* Set brush. */
			brush.clr = CLR_03;
			LCD_setBrush(&brush);
			
			break;	
	}
	
	if(SYS_isPlayActive())
	{
		XMIT_SetAudioGain();
	}
	
	end = start + _GAIN_STEP;	
	start = (10*start)/(pGainMenu->maxGain - pGainMenu->minGain);	
	end = (10*end)/(pGainMenu->maxGain - pGainMenu->minGain);	
	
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
