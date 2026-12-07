/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module defines all LCD module globals.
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
unsigned short	LCD_mbuf [LCD_MIRROR_BUF_SZ];	// LCD mirror buffer.
unsigned short 	LCD_dbuf[LCD_STR_DATABUF_SZ];	// LCD string data buffer.
unsigned short	LCD_chBuf[LCD_CHAR_FONT_BUF_SZ];// LCD character font buffer.
st_LCD 			Lcd;
st_LINEFIFO		LCD_lnfifo;

// Start word bit mask.
const short _sbit_mask[17] = {
	0x0000, 0x8000, 0xc000, 0xe000, 0xf000, 0xf800, 0xfc00, 0xfe00, 
	0xff00, 0xff80, 0xffc0, 0xffe0, 0xfff0, 0xfff8, 0xfffc, 0xfffe, 0xffff };

// End word bit mask.
const short _ebit_mask[17] = {
	0xffff, 0x7fff, 0x3fff, 0x1fff, 0x0fff, 0x07ff, 0x03ff, 0x01ff, 
	0x00ff, 0x007f, 0x003f, 0x001f, 0x000f, 0x0007, 0x0003, 0x0001, 0x0000 };

/*-- FUNCTIONS --------------------------------------------------------------*/

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
