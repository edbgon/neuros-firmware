/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to write a rectangle area.
///
/// <B>REVISION</B>
/// @li 09/30/2003 M.GAO	<br>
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
#pragma CODE_SECTION(LCD__paintRect, ".lcd_code")
///
/// Function paints the specified rectangle using the specified brush.
/// Function does not do rectangle validity check, it is the caller's
/// responsibility to make sure rectangle is valid.
///
/// @param pRect
///         rectangle data object pointer.
/// @param pBrush
///         brush data object pointer.
///
void LCD__paintRect( const st_RECT * pRect, const st_BRUSH * pBrush )
{	
	unsigned short				pattern;	
	unsigned short			*	pBuf;
	unsigned short			*	pTmp;
	unsigned short				clmWords;
	unsigned short				clmNum;
	unsigned short				stmask, endmask;
	unsigned short				preshift, nextshift;
	unsigned short				ii, jj;
	unsigned short				ulX, ulY, brX, brY;	
	
	LCD_assertRect(*pRect, LCD__PAINTRECT);
	
	if(pBrush == NULL)	pBrush = &Lcd.brush;	
	pattern = (pBrush->clr)? 0xFFFF : 0;
	
	pBuf = LCD_mbuf;
	
	ulX = pRect->ul.x;
	ulY = pRect->ul.y;
	brX = pRect->br.x;
	brY = pRect->br.y;
	
	// Calculate the start word. 
	pBuf += ulX*8 + ulY/16;

	// Generate start word bit mask. 
	// preshift = pRect->ul.y%16;
	preshift = ulY&0x0F;
	nextshift = 16 - preshift;
	stmask = _sbit_mask[preshift];
	
	// Generate the end word bit mask.
	endmask = _ebit_mask[(brY&0x0F) + 1];

	// Calculate total words per column.
	clmWords = ((brY - ulY + preshift) >> 4 ) + 1;

	// Calculate total column numbers.
	clmNum = brX - ulX + 1;
	
	// If column does not cross word boundary.
	if(clmWords == 1)
	{
		endmask |= stmask;
		stmask = (pattern&_sbit_mask[brY-ulY+1])>>preshift;

		// Write buffer.
		for(ii = 0; ii < clmNum; ii++ )
		{
			*pBuf &= endmask;
			*pBuf |= stmask;
			pBuf += 8;
		}		
		return;
	}	
	
	pTmp = pBuf;		
	// Write buffer while column crosses word boundary.
	// Process the start word.
	for(ii = 0; ii < clmNum; ii++ )
	{
		*pBuf &= stmask;
		*pBuf |= (pattern>>preshift);
		pBuf += 8;
	}
	
	// Process the whole column word if any.
	for(jj = 0; jj < clmWords - 2; jj++)
	{
		pBuf = ++pTmp;	
				
		stmask = (pattern<<nextshift)|(pattern>>preshift);		
		for(ii = 0; ii < clmNum; ii++ )
		{
			*pBuf = stmask;
			pBuf += 8;
		}
	}
	
	// Process the end word.
	pBuf = pTmp + 1;	
	stmask = ((pattern<<nextshift)|(pattern>>preshift))&(~endmask);		
	for(ii = 0; ii < clmNum; ii++ )
	{
		*pBuf &= endmask;		
		*pBuf |= stmask;
		
		pBuf += 8;		
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
