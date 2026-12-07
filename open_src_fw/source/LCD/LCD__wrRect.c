/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to write a rectangle area.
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
#pragma CODE_SECTION(LCD__wrRect, ".lcd_code")
///
/// Function writes to the Mirror buffer the specified data positioned by the 
/// specified rectangle. The upper half buffer corresponds to the significant
/// bit of the gray scaled LCD pixel. It is the caller's responsibility to
/// make sure rectangle always drops in valid display area. It is also the 
/// caller's responsibility to make sure pData points to valid data.
///
/// @param pRect
///         rectangle data object pointer.
/// @param pData
///         rectangle data pointer.
///
void LCD__wrRect( const st_RECT * pRect, const unsigned short * pD )
{
	unsigned short			*	pBuf;
	unsigned short			*	pTmp;
	const unsigned short	*	pDtmp;
	unsigned short 				dptrOffset;
	unsigned short				clmWords;
	unsigned short				clmNum;
	unsigned short				stmask, endmask, rvsendmask;
	unsigned short				preshift, nextshift;
	unsigned short				ii, jj, tmp;	
	unsigned short				ulX, ulY, brX, brY;
	
	LCD_assertRect(*pRect, LCD__WRRECT);
	LCD_assert((unsigned short)pD, LCD__WRRECT2);
	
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
	rvsendmask = ~endmask;

	// Calculate total words per column.
	clmWords = ((brY - ulY + preshift) >> 4 ) + 1;

	// Calculate total column numbers.
	clmNum = brX - ulX + 1;
	
	// If column does not cross word boundary.
	if(clmWords == 1)
	{
		endmask |= stmask;
		stmask = _sbit_mask[brY-ulY+1];

		/* Write buffer. */
		for(ii = 0; ii < clmNum; ii++ )
		{
			*pBuf &= endmask;
			*pBuf |= (((*pD++)&stmask)>>preshift);
			pBuf += 8;
		}		
		return;
	}	
	
	dptrOffset = ((brY-ulY) >> 4) + 1;
	pTmp = pBuf;
	pDtmp = pD;
		
	// Write buffer while column crosses word boundary.
	// Process the start word.
	for(ii = 0; ii < clmNum; ii++ )
	{
		*pBuf &= stmask;
		*pBuf |= (*pD>>preshift);
		pBuf += 8;
		pD += dptrOffset;
	}
	
	pD = pDtmp;
	
	// Process the whole column word if any.
	for(jj = 0; jj < clmWords - 2; jj++)
	{
		pBuf = ++pTmp;		
		for(ii = 0; ii < clmNum; ii++ )
		{
			*pBuf = (*pD++)<<nextshift;
			*pBuf |= ((*pD) >> preshift);
			pBuf += 8;
			pD += dptrOffset-1;
		}
		pD = ++pDtmp;
	}
	
	// Process the end word.
	pBuf = pTmp + 1;
	for(ii = 0; ii < clmNum; ii++ )
	{
		*pBuf &= endmask;
		tmp = (*pD++)<<nextshift;
		tmp |= ( (*pD) >> preshift);
		tmp &= rvsendmask;
		
		*pBuf |= tmp;
		
		pBuf += 8;		
		pD += dptrOffset-1;
	}
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
