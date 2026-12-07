/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to invert a rectangle area.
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
#pragma CODE_SECTION(LCD_invRect, ".lcd_code")
///
/// Function inverts the rectangle area.
///
/// @param pRect
///         rectangle data object pointer.
///
void LCD_invRect( const st_RECT * pRect )
{
	unsigned short			*	pBuf;
	unsigned short			*	pTmp;
	unsigned short				clmWords;
	unsigned short				clmNum;
	unsigned short				stmask, endmask, rvsendmask;
	unsigned short				preshift;
	unsigned short				ii, jj, tmp;	
	unsigned short				ulX, ulY, brX, brY;
	
	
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
	stmask = _sbit_mask[preshift];
	
	// Generate the end word bit mask.
	endmask = _ebit_mask[(brY&0x0F) + 1];
	rvsendmask = ~endmask;

	// Calculate total words per column.
	clmWords = ((brY - ulY + preshift) >> 4 ) + 1;

	// Calculate total column numbers.
	clmNum = brX - ulX + 1;
	
	// If column does not cross word boundary.
	if(clmWords == 1)
	{
		endmask |= stmask;
		stmask = ~endmask;

		/* Write buffer. */
		for(ii = 0; ii < clmNum; ii++ )
		{
			*pBuf = (*pBuf&endmask)|((~(*pBuf))&stmask);
			pBuf += 8;
		}		
		return;
	}	
	
	pTmp = pBuf;
		
	// Write buffer while column crosses word boundary.
	// Process the start word.
	tmp = ~stmask;
	for(ii = 0; ii < clmNum; ii++ )
	{
		*pBuf = (*pBuf&stmask)|((~(*pBuf))&tmp);
		pBuf += 8;
	}
	
	// Process the whole column word if any.
	for(jj = 0; jj < clmWords - 2; jj++)
	{
		pBuf = ++pTmp;		
		for(ii = 0; ii < clmNum; ii++ )
		{
			*pBuf = ~(*pBuf);
			pBuf += 8;
		}
	}
	
	// Process the end word.
	pBuf = pTmp + 1;
	for(ii = 0; ii < clmNum; ii++ )
	{
		*pBuf = (*pBuf&endmask)|((~(*pBuf))&rvsendmask);
		pBuf += 8;		
	}
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
