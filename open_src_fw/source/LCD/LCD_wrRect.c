/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to write LCD display data.
///
/// <B>REVISION</B>
/// @li 10/06/2003 M.GAO	<br>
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
#pragma CODE_SECTION(LCD_wrRect, ".lcd_code")
///
/// Function writes rectangle area display data into LCD image buffer.
/// together with LCD_rdRect(...), application can directly manipulate the 
/// image buffer data.
///
/// NOTE: this function does not do any frame boundary check.
///
/// @param pRect
///			Rectangle written.
/// @param pData
///			Display data pointer.
///
void LCD_wrRect( const st_RECT * pRect, const unsigned short * pData )
{
	st_RECT	frame;
	
	LCD_assertRect(*pRect, LCD_WRRECT);
	LCD_assert( (unsigned int)pData, LCD_WRRECT2);
	
	frame = Lcd.frame;
	
	Lcd.frame.ul.x = 
	Lcd.frame.ul.y = 0;
	Lcd.frame.br.x = LCD_XMAX;
	Lcd.frame.br.y = LCD_YMAX;	
	LCD__wrRect(pRect, pData+1);
	
	Lcd.frame = frame;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
