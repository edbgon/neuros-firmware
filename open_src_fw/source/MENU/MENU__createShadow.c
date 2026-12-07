/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages to create a shadowed display.
///
/// <B>REVISION</B>
/// @li 10/31/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createShadow, ".menu_code")
///
/// Function creates shadowed window.
///
/// @param pRect
///			Window display area rectangle.
/// @param brYoffset
///			Bottom Y offset to the default.
///
void MENU__createShadow( st_RECT * pRect) 
{	
	st_PEN			pen;
	st_BRUSH		brush;
	st_RECT			rect;
	
	/* Set brush. */
	brush.clr = CLR_03;		
	LCD_setBrush(&brush);	
	LCD_setPen(NULL);
	
	rect.ul.x = pRect->ul.x + SHADOW_WIDTH + SHADOW_BGD_SPACE + SHADOW_SPACE;		
	rect.br.x = pRect->br.x - SHADOW_BGD_SPACE;		
	rect.ul.y = pRect->ul.y + SHADOW_HEIGHT + SHADOW_BGD_SPACE + SHADOW_SPACE;
	rect.br.y = pRect->br.y - SHADOW_BGD_SPACE;
		
	LCD_drawRect(&rect);

	LCD_setBrush(NULL);		
	rect.ul.x = pRect->ul.x + SHADOW_BGD_SPACE;
	rect.br.x = pRect->br.x - SHADOW_WIDTH - SHADOW_BGD_SPACE;
	rect.ul.y = pRect->ul.y + SHADOW_BGD_SPACE;
	rect.br.y = pRect->br.y - SHADOW_HEIGHT - SHADOW_BGD_SPACE;
	LCD_drawRect(&rect);


	/* Set pen. */
	pen.sz.x = pen.sz.y = 1;
	pen.shp = PEN_RECT;
	pen.clr = 3;
	LCD_setPen(&pen);
		
	rect.br.x -= SHADOW_SPACE;		
	rect.br.y -= SHADOW_SPACE;		
	LCD_drawRect(&rect);		
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
