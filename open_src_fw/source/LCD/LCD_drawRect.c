/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to draw a rectangle.
///
/// <B>REVISION</B>
/// @li 10/05/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "lcd.h"
#include "lcd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD_drawRect, ".lcd_code")
///
/// Function draws a rectangle in current LCD frame.
///
/// @param pRect
///        Rectangle to be drawn.
///
void LCD_drawRect( const st_RECT * pRect )
{
	st_RECT			rect;
	st_BRUSH		brush;
	unsigned short	ulX, ulY, brX, brY;	
	
	ulX = pRect->ul.x;
	ulY = pRect->ul.y;
	brX = pRect->br.x;
	brY = pRect->br.y;

	LCD_assertRect(*pRect, LCD_DRAWRECT);

	if(Lcd.pen.clr != 0)
	{
		brush.clr = Lcd.pen.clr;
		LCD__paintRect(pRect, &brush);
		// Check if pen is too large.
		if( ((brX-ulX) <= Lcd.pen.sz.x)||((brY-ulY) <= Lcd.pen.sz.y) ) return;
	}
	rect.ul.x = ulX+Lcd.pen.sz.x;
	rect.ul.y = ulY+Lcd.pen.sz.y;
	rect.br.x = brX-Lcd.pen.sz.x;
	rect.br.y = brY-Lcd.pen.sz.y;
	
	LCD__paintRect(&rect, &Lcd.brush);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
