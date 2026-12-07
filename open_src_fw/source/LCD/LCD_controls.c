/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides functions to set various LCD controls.
///
/// <B>REVISION</B>
/// @li 09/26/2003 M.GAO	<br>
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
#pragma CODE_SECTION(LCD_setBrush, ".lcd_code")
///
/// Function sets up the active LCD brush, if no brush is passed in, clear 
/// the LCD brush.
///
/// @param brush
/// 		Brush object pointer.
///
void LCD_setBrush( const st_BRUSH* brush )
{	
	if(brush)
	{		
		memcpy(&Lcd.brush, brush, sizeof(st_BRUSH));
	}
	else
	{
		/* If NULL brush, clear brush. */
		Lcd.brush.clr = 0;
	}
}

#pragma CODE_SECTION(LCD_setPen, ".lcd_code")
///
/// Function sets up the active LCD pen, if no pen is passed in, clear 
/// the LCD pen.
///
/// @param pen
/// 		Pen object pointer.
///

void LCD_setPen( const st_PEN* pen )
{
	if(pen)
	{		
		memcpy(&Lcd.pen, pen, sizeof(st_PEN));
	}
	else
	{
		/* If NULL pen, clear all parameters. */
		Lcd.pen.clr = 0;
		Lcd.pen.shp = 0;
		Lcd.pen.sz.x = 0;
		Lcd.pen.sz.y = 0;
	}
}

#pragma CODE_SECTION(LCD_setFont, ".lcd_code")
/// 
/// Function sets the selected font and loads all the font controls.
///
/// @param font
///        Font specifier.
///
void LCD_setFont( LCD_FONT font )
{
	unsigned short	temp[6];	

	if(FONT_NULL == font) return;
	
	Lcd.fontID = font;

	// Get the start address of fontX table and height of the font.
  	GEN_readXdata((unsigned long)FONT_TABLES + (unsigned short)font*6, &temp[0], 6);

	Lcd.font.tabAddr = ((unsigned long)temp[0]<<16) | (unsigned long)temp[1];
	GEN_readXdata((unsigned long)Lcd.font.tabAddr, &Lcd.font.tabLen, 1); 
	
	// Load character height, width, gray level, character space, line space.
	Lcd.font.h = temp[2];
	Lcd.font.w = temp[3];

	Lcd.chsp = temp[4];
	Lcd.lnsp = temp[5];

	Lcd.font.gray = 3;

	Lcd.pChbuf = &LCD_chBuf[0];	
}

#pragma CODE_SECTION(LCD_setCursor, ".lcd_code")
///
/// Function sets the active LCD cursor.
///
/// @param x
///        position in x-axis.
/// @param y
///        position in y-axis.
/// 
void LCD_setCursor( short x, short y )
{	
	Lcd.cs.x = x;
	Lcd.cs.y = y;		
}


#pragma CODE_SECTION(LCD_setFrame, ".lcd_code")
///
/// Function sets up the display frame control
///
/// @param frame
///
void LCD_setFrame( const st_RECT * frame )
{
	Lcd.frame = *frame;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
