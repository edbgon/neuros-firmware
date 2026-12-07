/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides function to scroll rectangle area display.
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
#pragma CODE_SECTION(LCD_scroll, ".lcd_code")
///
/// Function scrolls contents inside the specified rectangle in given mode and
/// step size. If brush is specified, the background will be painted to fill
/// the area left by scrolling.
///
/// NOTE: operation is not affected by active LCD frame.
///
/// @param pRect
///        points to specified rectangle.
/// @param pBrush
///        points to specified brush.
/// @param mode
///        scroll mode specifier.
/// @param pixelStep
///        step size in pixel.
///  
void LCD_scroll( const st_RECT *	pRect, 
				 const st_BRUSH *	pBrush,
				 LCD_SCMODE			mode, 
				 short				pixelStep )
{
	short 						step;
	unsigned short *			pBuf;
	unsigned short *			pTmp;
	unsigned short *			pS;
	unsigned short				clmWords;
	unsigned short				clmNum;
	unsigned short				stmask, endmask;
	unsigned short				wdoffset;
	unsigned short				ii, jj;
	unsigned short				ulX, ulY, brX, brY;	
	st_RECT						rect;
	st_BRUSH					brush;
	
	LCD_assertRect(*pRect, LCD_SCROLL);
	
	if( 0 == pixelStep ) return;
	if(pBrush == NULL)
	{	
		brush.clr = 0;
		pBrush = &brush;
	}
	
	ulX = pRect->ul.x;
	ulY = pRect->ul.y;
	brX = pRect->br.x;
	brY = pRect->br.y;
	
	// Generate start word bit mask. 
	// preshift = pRect->ul.y%16;
	ii = ulY&0x0F;
	stmask = _sbit_mask[ii];
	
	// Calculate total words per column.
	clmWords = ((brY - ulY + ii) >> 4 ) + 1;
	
	// Generate the end word bit mask.
	jj = (brY&0x0F)+1;
	endmask = _ebit_mask[jj];

	// Calculate total column numbers.
	clmNum = brX - ulX + 1;
	
	step = ( 0>pixelStep)? -pixelStep: pixelStep;	
	switch(mode)
	{
	case SC_HORZ:
		rect.ul.y = ulY;
		rect.br.y = brY;
		
		if( step >= clmNum )
		{ 
			LCD__paintRect(pRect, pBrush);
			return;
		}
		
		clmNum -= step;		
		if( 0 > pixelStep ) // scroll right
		{
			step = -8;
			rect.ul.x = ulX;			
			rect.br.x = ulX-pixelStep-1;
			pBuf = LCD_mbuf + brX*8 + ulY/16;
		}
		else // scroll left.
		{
			step = 8;
			rect.ul.x = brX-pixelStep+1;
			rect.br.x = brX;
			pBuf = LCD_mbuf + ulX*8 + ulY/16;		
		}
		
		pTmp = pBuf;
		pixelStep *= 8;			
			
		// Reversed start mask.
		ulX = ~stmask;
				
		// Process the start word.
		for(ii = 0; ii < clmNum; ii++ )
		{
			*pBuf &= stmask;
			*pBuf |= (*(pBuf+pixelStep)&ulX);
			pBuf += step;
		}
				
		// Process the whole column word if any.
		for(jj = 0; jj < clmWords - 2; jj++)
		{
			pBuf = ++pTmp;
			for(ii = 0; ii < clmNum; ii++ )
			{
				*pBuf = *(pBuf+pixelStep);
				pBuf += step;
			}
		}

		if( 1 < clmWords )
		{
			// Process the end word.
			pBuf = pTmp+1;
			ulX = ~endmask;
			for(ii = 0; ii < clmNum; ii++ )
			{
				*pBuf &= endmask;
				*pBuf |= ((*(pBuf+pixelStep))&ulX);
				pBuf += step;		
			}						
		}			
		break;
		
	case SC_VERT:
		rect.ul.x = ulX;
		rect.br.x = brX;
		
		if( step >= brY-ulY+1 )
		{ 
			LCD__paintRect(pRect, pBrush);
			return;
		}
		
		if( 0 > pixelStep ) // scroll down
		{
			rect.ul.y = ulY;			
			rect.br.y = ulY-pixelStep-1;
			pBuf = LCD_mbuf + ulX*8 + brY/16;
			
			if( 1 == clmWords )
			{
				endmask |= stmask;
				ulX =~endmask;
				for(ii = 0; ii < clmNum; ii++ )
				{
					*pBuf = (((*pBuf&ulX)>>step)&ulX)|(*pBuf&endmask);
					pBuf += 8;
				}
				break;
			}
			
			// Column cross words.
			wdoffset = step/16;	
			clmWords -= 2+wdoffset-1;
			
			step &= 0x0f;
			ulY = 16-step;			
			
			pTmp = pBuf;	
					
			ulX = ~endmask;
			pixelStep = ~stmask; // reversed start mask.
			
			for(ii = 0; ii < clmNum; ii++ )
			{
				pBuf = pTmp;
				pS = pBuf-wdoffset;
				
				// Process end word.
				*pBuf = (*pBuf&endmask)|(((*pS>>step)|(*(pS-1)<<ulY))&ulX);
				pBuf--;
				pS--;
				// Process the whole column word if any.
				for(jj = 1; jj < clmWords; jj++)
				{
					*pBuf = *pS>>step;
					*pBuf |= *(pS-1)<<ulY;
					pBuf--;
					pS--;
				}
				
				// Process the start word.
				*pBuf = ((*pS&pixelStep)>>step)|(*pS&stmask);
				
				pTmp += 8;
			}
		}
		else // scroll up.
		{
			rect.ul.y = brY-pixelStep+1;			
			rect.br.y = brY;
			pBuf = LCD_mbuf + ulX*8 + ulY/16;
			
			if( 1 == clmWords )
			{
				endmask |= stmask;
				ulX =~endmask;
				for(ii = 0; ii < clmNum; ii++ )
				{
					*pBuf = (((*pBuf&ulX)<<step)&ulX)|(*pBuf&endmask);
					pBuf += 8;
				}
				break;
			}
			
			// Column cross words.
			wdoffset = step/16;	
			clmWords -= 2+wdoffset-1;
			
			step &= 0x0f;
			ulY = 16-step;			
			
			pTmp = pBuf;	
					
			ulX = ~endmask;
			pixelStep = ~stmask; // reversed start mask.
			
			for(ii = 0; ii < clmNum; ii++ )
			{
				pBuf = pTmp;
				pS = pBuf+wdoffset;
				
				// Process start word.
				*pBuf = (*pBuf&stmask)|(((*pS<<step)|(*(pS+1)>>ulY))&pixelStep);
				pBuf++;
				pS++;
				
				// Process the whole column word if any.
				for(jj = 1; jj < clmWords; jj++)
				{
					*pBuf = *pS<<step;
					*pBuf |= *(pS+1)>>ulY;
					pBuf++;
					pS++;
				}
				
				// Process the end word.
				*pBuf = ((*pS&ulX)<<step)|(*pS&endmask);
				
				pTmp += 8;
			}
		}
		break;
		
	case SC_CIRH:
	case SC_CIRV:
	default:	break;
	}
	
	LCD__paintRect(&rect, pBrush);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
