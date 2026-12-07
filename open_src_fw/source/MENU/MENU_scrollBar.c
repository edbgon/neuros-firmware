/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides scroll bar support routines.
///
/// <B>REVISION</B>
/// @li 10/28/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static _sbarPosition(HSBAR, UINT, BOOL);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__sbarInit, ".menu_code")
///
/// Function creates a scroll bar inside of a MENU.
///
/// NOTE: One scrolling step might take several pixels.
/// 
/// @param menu
///			Owner menu handle.
/// @param pPnt
///			Upper left start point.
/// @param pRect
///			Bar envelope rectangle.
/// @param space
///			Space between frame and bar.
/// @param initVal
///			Initial position value.
/// @param range
///			Range in steps.
///	@param szScreen
///			Screen size in steps.
/// @param orient
///			Bar orientation.
/// @return
///			Scroll bar handle if successfully created a scroll bar, otherwise
///			return INVALID_SBAR_HDL.
///
HSBAR MENU__sbarInit(HMENU			menu, 
				   	st_POINT *		pPnt, 
				   	st_RECT *		pRect,		
				   	UINT			space,		
				   	UINT			initVal,	
				   	UINT			range,		
				   	UINT			szScreen,	
				   	UINT			orient)
{
	UINT				ii;
	HSBAR				bar;
	st_PEN				pen;
	st_SBAR *			pBar;
	st_SBAR_REGIST * 	pReg;
	
	//menu = MENU__getIdx(menu);
	//if( menu == INVALID_MENU_HDL) return INVALID_SBAR_HDL;
	
	pReg = &SBAR_regist[0];
	
	/* Check to generate and set up BAR handle. ------------------------------*/
	for(ii = 0; ii < MENU_MAXSBAR; ii++)
	{
		if(pReg->free == TRUE) 
		{
			pReg->free = FALSE;
			pReg->menu = menu;		
			break;
		}
		pReg++;
	}

	if(ii == MENU_MAXSBAR) return INVALID_SBAR_HDL;
	
	bar = ii;
	

	/* Copy bar controls over. -----------------------------------------------*/
	pBar = &pReg->bar;
	
	pBar->attr     = orient;
	pBar->szScreen = szScreen;
	pBar->initVal  =
	pBar->actVal   = initVal;
	pBar->cur      = (initVal > pBar->szScreen)? initVal - pBar->szScreen: 0;

	pBar->rect.ul.x = pPnt->x + pRect->ul.x;
	pBar->rect.ul.y = pPnt->y + pRect->ul.y;
	pBar->rect.br.x = pPnt->x + pRect->br.x;
	pBar->rect.br.y = pPnt->y + pRect->br.y;

	pBar->range = range - szScreen;
	pBar->space = space;


	/* Check to preserve. ----------------------------------------------------*/
	MENU__preserve(menu);
	

	/* Start to create scroll bar. -------------------------------------------*/

	/* Create a pen. */
	pen.clr = 3;
	pen.shp = PEN_RECT;	
	pen.sz.x = 1;
	pen.sz.y = 1;

	LCD_setPen(&pen);
	
	/* Draw bar rectangle. */
	LCD_setBrush(NULL);
	LCD_drawRect(&pBar->rect);	
	

	/* Set up bar controls. */
	if( (pBar->attr & SB_ORIENTATION) == VERT_SBAR )
	{	
		/* Reserve one pixel at the start and end of bar. */
		pBar->rect.ul.y++;		
		pBar->rect.br.y--;
		pBar->slideLen = pBar->rect.br.y - pBar->rect.ul.y - 1;
	}
	else
	{	
		/* Reserve one pixel at the start and end of bar. */
		pBar->rect.ul.x++;		
		pBar->rect.br.x--;	
		pBar->slideLen = pBar->rect.br.x - pBar->rect.ul.x - 1;
	}

	pBar->len = (pBar->slideLen*szScreen)/range;
	pBar->len = (pBar->len > SB_MINLENGTH)? pBar->len : SB_MINLENGTH;

	pBar->slideLen -= pBar->len;

	/* Draw positioning rectangle. */
	_sbarPosition(bar, pBar->cur, FALSE);

	
	/* Before return, check to restore. --------------------------------------*/
	MENU__restore(menu);

	return bar;
}


#pragma CODE_SECTION(MENU__sbarReposition, ".menu_code")
///
/// Function repositions the scroll bar.
///
/// @param bar
///			Scroll bar handle.
/// @param value
///			Scroll bar value size in steps.
///
void MENU__sbarReposition(HSBAR bar, short value)
{
	st_SBAR	* 	pBar;
	HMENU		menu;

	
	pBar = &SBAR_regist[bar].bar;

	/* Check if value is out of range. ---------------------------------------*/
	if( (value > (pBar->range + pBar->szScreen) )||(value < 0 ) ) return;

	/* SBAR records its own position. ----------------------------------------*/
	pBar->actVal = value;


	/* Check to see if bar needs to be repositioned. */
	if( (value <= pBar->cur + pBar->szScreen )&&(value >= pBar->cur ) )	return;


	/* Check to preserve. -----------------------------------------------------*/
	menu = SBAR_regist[bar].menu;
	MENU__preserve(menu);
	

	/* Clear the previous position. -------------------------------------------*/
	_sbarPosition(bar, pBar->cur, TRUE);

	/* Sets the new positon. --------------------------------------------------*/
	pBar->cur = ( value > (pBar->cur + pBar->szScreen) )? 
		value - pBar->szScreen : value;

	_sbarPosition(bar, pBar->cur, FALSE);
	
	
	/* Before return, check to restore. ---------------------------------------*/
	MENU__restore(menu);
}

#pragma CODE_SECTION(MENU__sbarDelete, ".menu_code")
///
/// Function disables the scroll bar and releases proper data object.
///
/// @param bar
///			Scroll bar handle.
///
void MENU__sbarDelete(HSBAR bar)
{
	SBAR_regist[bar].free = TRUE;
}


#pragma CODE_SECTION(_sbarPosition, ".menu_code")
// Function sets or clears the scroll bar position.
static _sbarPosition(HSBAR bar, UINT val, BOOL clr)
{
	st_RECT			rect;
	st_SBAR*		pBar;
	st_PEN			pen;
	st_BRUSH		brush;

	pBar = &SBAR_regist[bar].bar;

	if( (pBar->attr & SB_ORIENTATION) == VERT_SBAR )
	{
	
		rect.ul.x = pBar->rect.ul.x + pBar->space + 1;
		rect.ul.y = pBar->rect.ul.y + ((ULONG)((ULONG)val*pBar->slideLen)/pBar->range) + 1;
		rect.br.x = pBar->rect.br.x - pBar->space - 1;
		rect.br.y = rect.ul.y + pBar->len - 1;
	}
	else
	{
		rect.ul.x = pBar->rect.ul.x + ((ULONG)((ULONG)val*pBar->slideLen)/pBar->range) + 1;
		rect.ul.y = pBar->rect.ul.y + pBar->space + 1;
		rect.br.x = rect.ul.x + pBar->len - 1;
		rect.br.y = pBar->rect.br.y - pBar->space - 1;
	}

	if(clr ==  TRUE)
	{
		LCD_setPen(NULL);
		LCD_setBrush(NULL);
	}
	else
	{
		/* Create a pen. */
		//pen.clr = 3;
		//pen.shp = PEN_RECT;		
		//pen.sz.x = 1;		
		//pen.sz.y = 1;
		//LCD_setPen(&pen);

		/* Create a brush. */
		brush.clr = 3;
		LCD_setBrush(&brush);
	}

	LCD_drawRect(&rect);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
