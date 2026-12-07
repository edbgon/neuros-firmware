/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to copy bitmap to given location.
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
#pragma CODE_SECTION(LCD__copyBmp, ".lcd_code")
///
/// Function copies bitmap to specified location. Also a boundary check will 
/// be carried out per to the active LCD frame, thus bitmap data can possibly
/// be modified during function call.
///
/// @param pBmp
///         bitmap data pointer.
/// @param pCs
///         bitmap cursor position.
/// @param pSz
///         bitmap size.
///
void LCD__copyBmp( unsigned short * pBmp, const st_CURSOR * pCs, const st_SIZE * pSz )
{ 
	unsigned short 	csX = pCs->x;
	unsigned short 	csY = pCs->y;
	unsigned short 	szX = pSz->x;
	unsigned short 	szY = pSz->y;	
	st_RECT			rect;
	unsigned short	rshift;
	unsigned short  lshift;
	unsigned short	hoffset;
	unsigned short	colNum;
	unsigned short  wordPerClm = (szY-1)/16+1;
	unsigned short * pD;
	unsigned short * pS;
	unsigned short * pT;
	unsigned short	ii, jj, kk;	
	
	LCD_assert((unsigned int)pBmp, LCD__COPYBMP);
	
	// Check display boundarys.
	if( (csX > Lcd.frame.br.x) || 
		(csY > Lcd.frame.br.y) ||
		( (csX + szX - 1) < Lcd.frame.ul.x) || 
		( (csY + szY - 1) < Lcd.frame.ul.y) )  return;	
	
	// Check upper left X. 
	if( csX < Lcd.frame.ul.x ) 
	{
		rect.ul.x = Lcd.frame.ul.x;
  		hoffset = (Lcd.frame.ul.x - csX) * wordPerClm;
	}
	else 
	{
		rect.ul.x = csX;
		hoffset = 0;
	}
	
	// Check upper left Y.
	if( csY < Lcd.frame.ul.y ) 
	{
		rect.ul.y = 0;
		lshift = Lcd.frame.ul.y - csY;
	}
	else 
	{
		rect.ul.y = csY;
		lshift = 0;
	}	
	
	// Check bottom right X.
	if( csX + szX - 1 > Lcd.frame.br.x ) 
	{
		rect.br.x = Lcd.frame.br.x;
	}
	else
	{
		rect.br.x = csX + szX - 1;
	}
	
	// Check bottom right Y.
	if((csY + szY - 1) > Lcd.frame.br.y)
	{
		rect.br.y = Lcd.frame.br.y;
		
		// Shif buffer if necessary.
		colNum = rect.br.x-rect.ul.x+1;
		
		pS = pBmp + hoffset + lshift/16;
		pD = pBmp;
		
		lshift = lshift%16;
		rshift = 16 - lshift;
		jj = (rect.br.y-rect.ul.y)/16;
		
		for( ii = 0; ii < colNum; ii++ ) 
		{
			pT = pS;
			for( kk = 0; kk <= jj; kk++ )
			{
				*pD = *pS++<<lshift;
				*pD++ |= *pS>>rshift;
			}
			pS = pT + wordPerClm;
		}
	}
	else 
	{
		rect.br.y = csY + szY - 1;
	}

	LCD__wrRect(&rect, pBmp);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
