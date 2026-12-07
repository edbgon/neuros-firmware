/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to copy character to given location.
///
/// <B>REVISION</B>
/// @li 09/28/2003 M.GAO	<br>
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
#pragma CODE_SECTION(LCD__copyChar, ".lcd_code")
///
/// Function copies bitmap in character buffer into the LCD mirror buffer at
/// location specified by LCD cursor. Also a boundary check will be carried
/// out per to the active LCD frame. 
///
/// @param ch
///         character to be copied.
/// @return
///			character width in pixel.
///
unsigned short LCD__copyChar( unsigned short ch )
{
	st_SIZE			sz;
	unsigned short	width;
	
	LCD_assert((ch&0xff00)==0, LCD__COPYCHAR);
	
	width = LCD__charWidth(ch);		
	if(0 == width) return 0;	// bobris: was a bare return (only worked at -o0)
	
	// Read in the font bitmap data.
	GEN_readXdata((unsigned long)Lcd.chAddr+1, LCD_chBuf, ((Lcd.font.h-1)/16+1)*width);

	sz.x = width;
	sz.y = Lcd.font.h;
	LCD__copyBmp(LCD_chBuf, &Lcd.cs, &sz);
	
	return width;
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
