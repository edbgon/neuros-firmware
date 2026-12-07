/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides LCD field print function.
///
/// <B>REVISION</B>
/// @li 10/01/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../message/message.h"
#include "lcd.h"
#include "lcd_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void LCD__lnfifo(const st_FIELD *, st_LCDINFO *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(LCD_printFld, ".lcd_code")
///
/// Function prints out the specified rectangle area.
/// 
/// @param pFld
///			output field data object pointer.
/// @param pInfo
///			output information associated, if NULL, no info generated.
///
void LCD_printFld( const st_FIELD * pFld, st_LCDINFO * pInfo )
{	
	unsigned short		num, ii, w, chars=0;
	unsigned short 		Yoffset;
	unsigned short *	pC;
	st_LINEINFO *		pLnInfo;
	st_CURSOR			cs;
	
	LCD_assert((unsigned short)pFld, LCD_PRINTFLD);
	LCD_assertRect(pFld->rc, LCD_PRINTFLD2);
	
	if(	pFld->dptr == 0 ) return;
	
	Lcd.frame = pFld->rc;
	
	if( !(pFld->attr&FLD_ATTR_CURSOR) ) LCD_setCursor(pFld->rc.ul.x, pFld->rc.ul.y);
	
	if( pFld->attr&FLD_ATTR_TXTFLD )
	{
		LCD_setFont((LCD_FONT)(pFld->attr&FLD_ATTR_TXTFONT)); 
		LCD__loadData(LCD_dbuf, LCD_STR_DATABUF_SZ, pFld->dptr);
		LCD__lnfifo(pFld, pInfo);
		
		pLnInfo = &LCD_lnfifo.lninfo[0];
		Yoffset = LCD_lnfifo.Yoffset;
		while( num = pLnInfo->chNum )
		{
			LCD_setCursor(pLnInfo->ul.x, pLnInfo->ul.y+Yoffset);
		
			pC = pLnInfo->pC;
			for(ii = 0; ii < num; ii++)
			{				
				w = LCD__copyChar(*pC++);	
				if(w) Lcd.cs.x += (w + Lcd.chsp);		
			}
			
			if( Lcd.cs.y+Lcd.font.h-1 <= pFld->rc.br.y ) 
			{
				chars += num;
				cs.x = Lcd.cs.x;
				cs.y = Lcd.cs.y;
			}
			
			if(pLnInfo->moreCh)
			{
				w = LCD__copyChar(pLnInfo->moreCh);	
				if(w) Lcd.cs.x += (w + Lcd.chsp);		
			}			
			
			pLnInfo++;		
		}

		/* Setup print info. */
		if(pInfo) 
		{	
			if(chars == 0)
			{
				chars = num;
				cs.x = Lcd.cs.x;	
				cs.y = Lcd.cs.y;
			}
			else
			{
				
				pC = LCD_lnfifo.lninfo[0].pC+chars;
				while(cs.x > pFld->rc.br.x)
				{
					chars--;
					pC--;
					cs.x = cs.x-LCD__charWidth(*pC)-Lcd.chsp;
				}
			}

			pInfo->num = chars;	
			pInfo->cs = cs;
		}
	}

	else LCD__loadGraph(&Lcd.cs, pFld->dptr);		
}

//----------------------------------------------------------------------------
// Flag bit definitions.
#define LN_LONGWORD	0x0001	// Word is so long that it crosses lines. 
#define LN_ALIGN	0x0002	// Align line coordinates.
#define LN_WRAP		0x0004	// Wrap control, set to check wrap attribute.
#define LN_NOV		0x0010	// Skip vertical alignment check.
#define LN_PARTDSP	0x0020	// Line has already been truncated.
#define LN_LOOP		0x8000	// Loop control, clear to get out of loop.
#pragma CODE_SECTION(LCD__lnfifo, ".lcd_code")
// Function analyzes the field text in LCD_dbuf and creates the line controls
// into LCD_lnfifo.
static void LCD__lnfifo(const st_FIELD * pFld, st_LCDINFO * pInfo )
{
	unsigned short		attr = pFld->attr;
	unsigned short 		txtattr = pFld->txtattr;
	unsigned short *	pC;
	unsigned short *	pT;
	unsigned short *	pWdStart;
	unsigned short		ulX, ulY, brX, brY;
	unsigned short		flag = (LN_LONGWORD | LN_LOOP );
	st_LINEINFO *		pLnInfo = &LCD_lnfifo.lninfo[0];	
	unsigned short		charWidth;
	unsigned short		spaceWidth;	// Width of current space character. 
	unsigned short		chInWord;	// Num of chars in current word.
	unsigned short		x;			// Active x coordinate. 
	unsigned short		y;			// Active y coordinate.
	unsigned short		wordSX;		// Start X of current word.
	unsigned short		lnEX;		// End X of current line, excluding space.
	
	LCD_lnfifo.Yoffset = 0;
	
	x = Lcd.cs.x;
	y = Lcd.cs.y;
	ulX = pFld->rc.ul.x;
	ulY = pFld->rc.ul.y;
	brX = pFld->rc.br.x;
	brY = pFld->rc.br.y;	
	
	pC = &LCD_dbuf[0];
	pWdStart = pC;
	pLnInfo->pC = pC;
	pLnInfo->chNum = 0;
	pLnInfo->moreCh = 0;
	pLnInfo->ul.x =
	wordSX = x;
	pLnInfo->ul.y = y;
	spaceWidth = LCD__charWidth(' ');
	
	// Is character too high?
	if( ((short)(brY-ulY+1) < (short)Lcd.font.h)&&(!(txtattr & TXT_ATTR_PARTDSP)) ) return;

	if(attr&FLD_ATTR_CURSOR)
	{
		flag |= LN_NOV;
		
		// Print out first line from current cursor.
		while( *pC )
		{
			if( (*pC != ' ') &&(*pC != '\t') )
			{
				if(x >= brX) break;				
				if (*pC == '\n') 
				{
					pC++;
					break;
				}
			}
			pLnInfo->chNum++;
			charWidth = LCD__copyChar(*pC++);
			if(charWidth) x += (charWidth + Lcd.chsp);	
		}
		
		if(pLnInfo->chNum)
		{
			y += (Lcd.lnsp + Lcd.font.h);
			x = ulX;
			
			pLnInfo++;
			pLnInfo->pC = pC;
			pLnInfo->chNum = 0;
			pLnInfo->moreCh = 0;
			pLnInfo->ul.x = x;
			pLnInfo->ul.y = y;
		}
	}
	
	while( flag & LN_LOOP ) 
	{
		pLnInfo->chNum++;		
		if(*pC <= ' ')
		{			
			switch( *pC )
			{			
			case 0:						
				flag &= ~LN_LOOP;
				flag |= LN_ALIGN;
				pT = pC-1;
				lnEX = x-Lcd.chsp;
				while(((' ' == *pT)||('\t' == *pT))&&(pT>pLnInfo->pC)) 
				{
					lnEX -= (spaceWidth+Lcd.chsp);
					pT--;
				}						
				chInWord = 0;
				break;

			case '\n': 
				flag |= LN_ALIGN;
				pWdStart = pLnInfo->pC;
				chInWord = 0;
				lnEX = x - Lcd.chsp;
				x = ulX;
				break;
				
			case ' ':			
			case '\t':
				flag &= ~LN_LONGWORD;
				x += (spaceWidth + Lcd.chsp);
				pWdStart = pC+1;	
				wordSX = x;
				break;

			default:	
				break;
			}
		} // End of if(*pC <= ' ')
		
		else
		{
			charWidth = LCD__charWidth(*pC);
			if(charWidth) 
			{
				x += charWidth;			
				if( x > brX) flag |= (LN_WRAP|LN_ALIGN);
				x += Lcd.chsp;
			}
		}// End of valid character processing. 

		if( flag & LN_WRAP ) 
		{
			flag &= ~LN_WRAP;	
			// The very first character in line?
			if( 1==pLnInfo->chNum ) 
			{
				if( !(txtattr & TXT_ATTR_PARTDSP) )
				{
					pLnInfo->chNum--;					
					flag &= ~LN_LOOP;
				}
			}
			else 
			{
				switch(txtattr & TXT_ATTR_WRAP)
				{					
				case WRAP_OFF:				
					flag &= ~LN_LOOP;
					if( txtattr & TXT_ATTR_PARTDSP ) 
					{						
						// Before taking this character, check to see if
						// cursor already goes out of boundary. 
						while( (x-charWidth-Lcd.chsp)> brX ) 
						{
							pLnInfo->chNum--;
							pC--;
							charWidth += LCD__charWidth(*pC)+Lcd.chsp;
						}
						lnEX = brX+1;
					}
					// To display "..." if partial display is turned off. 
					else
					{
						x -= (charWidth+Lcd.chsp);
						pLnInfo->chNum--;
						pLnInfo->moreCh = MORE_DSP_CHAR;
						
						chInWord = LCD__charWidth(MORE_DSP_CHAR);
						// Make enough room for special character.
						while(x > brX-chInWord)
						{							
							pC--;
							pLnInfo->chNum--;
							charWidth = LCD__charWidth(*pC);
							x -= (charWidth + Lcd.chsp);
						}						
						lnEX = x+chInWord;
					}
					break;

				case WRAP_CHAR:
					pLnInfo->chNum--;
					pC--;
					lnEX = x - (charWidth+Lcd.chsp*2);
					pT = pC;
					while(((' ' == *pT)||('\t' == *pT))&&(pT>pLnInfo->pC))
					{ 
						lnEX -= (spaceWidth+Lcd.chsp);
						pT--;
					}
					x = ulX;

					pWdStart = pC+1;
					chInWord = 0;
					break;

				default: // unknown alignment, wrap on word.
				case WRAP_WORD:					
					// Not lucky, the word can not fit the current line.
					// See if it is even worse that the word is so long
					// that the entire line can not hold it at all.
					if( flag & LN_LONGWORD ) 
					{
						// Worst case, do character wrap anyway.
						pLnInfo->chNum--;
						pC--;
						lnEX = x - (charWidth+Lcd.chsp*2);
						pT = pC;
						while(((' ' == *pT)||('\t' == *pT))&&(pT>pLnInfo->pC))
						{ 
							lnEX -= (spaceWidth+Lcd.chsp);
							pT--;
						}
						x = ulX;
	
						pWdStart = pC+1;
						chInWord = 0;
					}					
					else
					{
						flag |= LN_LONGWORD;

						chInWord = pC-pWdStart+1;
						pLnInfo->chNum -= chInWord;
						pT = pWdStart-1;
						lnEX = wordSX-Lcd.chsp;
						while(((' ' == *pT)||('\t' == *pT))&&(pT>pLnInfo->pC)) 
						{
							lnEX -= (spaceWidth+Lcd.chsp);
							pT--;
						}
						x = ulX+x-wordSX;						
						wordSX = ulX;
					} // End of WORD_WRAP.
				} // End of WRAP switch.
			}
		}

		if( flag & LN_ALIGN ) 
		{
			flag &= ~LN_ALIGN;			
			flag |= LN_LONGWORD;
			y += (Lcd.lnsp + Lcd.font.h);
			switch(txtattr & TXT_ATTR_HALIGN )
			{
			case ALIGN_RIGHT:			
				pLnInfo->ul.x = ulX+brX-lnEX+1;
				break;

			case ALIGN_HCENT:						
				pLnInfo->ul.x = ulX+(brX-lnEX+1)/2;	
				break;
				
			default:	// Unknown alignment, default to LEFT align.	
			case ALIGN_LEFT:
				pLnInfo->ul.x = ulX;
				break;
			} // End of HALIGN switch
			
			pLnInfo++;
			pLnInfo->chNum = chInWord;
			pLnInfo->moreCh = 0;
			pLnInfo->pC = pWdStart;
			pLnInfo->ul.y = y;
			
			// Check character height.
			if( (short)(brY-y+1) < (short)Lcd.font.h )
			{
				if( (flag&LN_PARTDSP)||(!(txtattr&TXT_ATTR_PARTDSP)) )	
					flag &= ~LN_LOOP;
				else flag |= (LN_NOV|LN_PARTDSP);	
			}
		} // End of alignment check. 		

		pC++;
	} // End of while.
	pLnInfo->chNum = 0;
	
	if( !(flag & LN_NOV) )
	{
		ulY = brY -(y-Lcd.lnsp)+1+Lcd.lnsp;
		
		switch(txtattr & TXT_ATTR_VALIGN )
		{
		case ALIGN_BOTTOM:
			break;

		case ALIGN_VCENT:
			ulY /= 2;
			break;

		default:
		case ALIGN_TOP:
			ulY = 0;
			break;
		}
		
		LCD_lnfifo.Yoffset = ulY;
	}	
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
