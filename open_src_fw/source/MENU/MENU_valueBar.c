/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides value bar support routines.
///
/// <B>REVISION</B>
/// @li 10/28/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _vbarPosition(HVBAR, ULONG);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__vbarInit, ".menu_code")
///
/// Function creates a value bar inside of a MENU.
///
/// @param menu
///			Owner menu handle.
/// @param pPnt
///			Upper left start point.
/// @param pRect
///			Bar envelope rectangle.
/// @param initVal
///			Initial bar value.
/// @param range
///			Range in pixels.
///	@param color
///			Bar color.
/// @param orient
///			Bar orientation.
/// @return
///			Value bar handle if successfully created a value bar, otherwise
///			return INVALID_VBAR_HDL.
///
HVBAR MENU__vbarInit(HMENU			menu,		
				   st_POINT *		pPnt,		
				   st_RECT *		pRect,		
				   ULONG			initVal,	
				   ULONG			range,		
				   UINT				color,		
				   UINT				orient		
				   )
{
	UINT				ii;
	HVBAR				bar;
	st_PEN				pen;
	st_VBAR *			pBar;
	st_RECT				rect;
	st_VBAR_REGIST * 	pReg;
	
	//menu = MENU__getIdx(menu);
	//if( menu == INVALID_MENU_HDL) return INVALID_VBAR_HDL;
	
	pReg = &VBAR_regist[0];
	
	/* Check to generate and set up VBAR handle. -----------------------------*/
	for(ii = 0; ii < MENU_MAXVBAR; ii++)
	{
		if(pReg->free == TRUE) 
		{
			pReg->free = FALSE;
			pReg->menu = menu;		
			break;
		}
		pReg++;
	}

	if(ii == MENU_MAXVBAR) return INVALID_VBAR_HDL;
	
	bar = ii;
	

	/* Copy bar controls over. -----------------------------------------------*/
	pBar = &VBAR_regist[bar].bar;
	
	pBar->attr = orient;
	pBar->color = color;
	pBar->cur = 0;
	pBar->range = range;

	rect.ul.x = pPnt->x + pRect->ul.x;
	rect.ul.y = pPnt->y + pRect->ul.y;
	rect.br.x = pPnt->x + pRect->br.x;
	rect.br.y = pPnt->y + pRect->br.y;


	if( (pBar->attr & VB_ORIENTATION) == VERT_VBAR )
	{
		pBar->len = rect.br.y - rect.ul.y - 2;
		pBar->width = rect.br.x - rect.ul.x - 1;
		pBar->origin = rect.br.y - 1;
		pBar->curPnt.x = rect.ul.x + 1;		
		pBar->curPnt.y = rect.br.y - 1;
	}
	else
	{
		pBar->len = rect.br.x - rect.ul.x - 2;
		pBar->width = rect.br.y - rect.ul.y - 1;
		pBar->origin = rect.ul.x + 1;
		pBar->curPnt.x = rect.ul.x + 1;		
		pBar->curPnt.y = rect.ul.y + 1;
	}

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
	LCD_drawRect(&rect);

	/* Draw positioning rectangle. */
	_vbarPosition(bar, initVal);	
	
	/* Before return, check to restore. --------------------------------------*/
	MENU__restore(menu);

	return bar;
}

#pragma CODE_SECTION(MENU__vbarReposition, ".menu_code")
///
/// Function repositions the value bar.
///
/// @param bar
///			Value bar handle.
/// @param value
///			Value bar value.
///
void MENU__vbarReposition(HVBAR bar, ULONG value)
{
	HMENU		menu = VBAR_regist[bar].menu;
	
	/* Check to preserve. -----------------------------------------------------*/
	MENU__preserve(menu);
	
	/* Reposition value bar. --------------------------------------------------*/
	if(value <= VBAR_regist[bar].bar.range) 
	{		
		_vbarPosition(bar, value);
	}
	
	/* Before return, check to restore. ---------------------------------------*/
	MENU__restore(menu);
}


#pragma CODE_SECTION(MENU__vbarDelete, ".menu_code")
///
/// Function disables the value bar and releases proper data object.
///
/// @param bar
///			Value bar handle.
///
void MENU__vbarDelete(HVBAR bar)
{
	VBAR_regist[bar].free = TRUE;
}

#pragma CODE_SECTION(_vbarPosition, ".menu_code")
// Function sets the value bar position.
static void _vbarPosition(HVBAR bar, ULONG val)
{
	st_RECT			rect;
	st_VBAR *		pBar;
	st_BRUSH		brush;
	BOOL			clr;

	pBar = &VBAR_regist[bar].bar;

	if(val == pBar->cur ) return;

	if( (pBar->attr & VB_ORIENTATION) == VERT_VBAR )
	{		
		/* Vertical value bar. */	
		rect.ul.x = pBar->curPnt.x;
		rect.br.x = pBar->curPnt.x + pBar->width - 1;

		if( val > pBar->cur )
		{
			rect.ul.y = pBar->origin - ((ULONG)((ULONG)val * pBar->len)/pBar->range);
			rect.br.y = pBar->curPnt.y;
			pBar->curPnt.y = rect.ul.y;
			clr = FALSE;
		}
		else
		{
			rect.ul.y = pBar->curPnt.y;
			rect.br.y = pBar->origin - ((ULONG)((ULONG)val * pBar->len)/pBar->range);
			pBar->curPnt.y = rect.br.y;
			clr = TRUE;
		}
	}
	else
	{
		/* Horizontal value bar. */
		rect.ul.y = pBar->curPnt.y;
		rect.br.y = pBar->curPnt.y + pBar->width - 1;

		if( val > pBar->cur )
		{
			rect.ul.x = pBar->curPnt.x;
			rect.br.x = pBar->origin + ((ULONG)((ULONG)val * pBar->len)/pBar->range);
			pBar->curPnt.x = rect.br.x;
			clr = FALSE;
		}
		else
		{
			rect.ul.x = pBar->origin + ((ULONG)((ULONG)val * pBar->len)/pBar->range);
			rect.br.x = pBar->curPnt.x;
			pBar->curPnt.x = rect.ul.x;
			clr = TRUE;
		}			
	}


	/* Set up pen and brush. */
	LCD_setPen(NULL);
	if(clr ==  TRUE)	LCD_setBrush(NULL);
	else
	{
		/* Create a brush. */
		brush.clr = (UCHAR)pBar->color;
		LCD_setBrush(&brush);
	}

	LCD_drawRect(&rect);
	pBar->cur =  val;
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
