/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the message box menu.
///
/// <B>REVISION</B>
/// @li 10/28/2003 M.GAO	<br>
///     Initial creation.
/// @li 04/06/2004 M.GAO	<br>
///		Assert does not support long value.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createMsgBox, ".menu_code")
///
/// Function creates the generic message box display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createMsgBox(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_RECT	*		pRect;
	st_FIELD *		pFld;
	st_PEN			pen;
	st_BRUSH		brush;
	st_RECT			rect;
	UINT			ii, fldNum;	
	ULONG			dptr;
	st_MSGBOX *		pMbx;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pMbx   = (st_MSGBOX*)&pTmplt->share; 
			
	/* Draw evelope window. --------------------------------------------------*/
	rect = pTmplt->rect;
	
	pRect = &pTmplt->rect;
	pRect->ul.x += 2;
	pRect->ul.y += 2;
	pRect->br.x--;
	pRect->br.y--;	
	brush.clr = 3;
	LCD_setBrush(&brush);
	LCD_drawRect(&pTmplt->rect);
	
	pen.sz.x = pen.sz.y = 1;
	pen.shp = PEN_RECT;
	pen.clr = 3;
	
	LCD_setPen(&pen);
	LCD_setBrush(NULL);
	
	/* Adjust envelope size to leave one pixcel space around. */
	pRect->ul.x--;
	pRect->ul.y--;
	pRect->br.x--;
	pRect->br.y--;	
	LCD_drawRect(&pTmplt->rect);
	
	/* Display all items. -----------------------------------------------------*/
	pFld = &pTmplt->fld[0];
	
	// Draw special message box.
	if( MBX_BTN_NULL == pMbx->button )
	{
		dptr = pFld->dptr;
		MENU_assert(dptr != 0, MENU__MSGBOX);
		GEN_readXdata(dptr, (USHORT *)&fldNum, 1);
		if( 0 == fldNum )
		{
			// Fill text in msgbox envelope.
			pFld->rc.br.y += 50;
			pFld->rc.ul.x += 2;
			pFld->rc.br.x -= 2;
			pFld->txtattr = ALIGN_HCENT|ALIGN_VCENT|WRAP_WORD;
			GEN_readXdata(dptr+2, (USHORT *)&pFld->dptr, 2);
			LCD_printFld(pFld, NULL);
		}
		else
		{
			dptr += 2;
			for( ii = 0; ii < fldNum; ii++)
			{	
				GEN_readXdata(dptr, (USHORT *)pFld, sizeof(st_FIELD) );
				dptr += sizeof(st_FIELD);
				LCD_printFld(pFld, NULL);	
			}
		}
	}
	else
	{	
		if(pFld->dptr == 0)
		{	
			/* Title Not present, adjust icon and text display location. */
			pFld++; // Icon
			pFld->rc.ul.y -= 10;
			pFld->rc.br.y -= 10;
			
			pFld++; // Msg text
			pFld->rc.ul.y -= 10;
			pFld->rc.br.y -= 10;
		}
		else
		{
			/* Title present, draw delimiter line. */
			pRect->ul.x += 1;
			pRect->ul.y += 12;
			pRect->br.x -= 1;
			pRect->br.y  = pRect->ul.y + 1;
			LCD_setBrush(&brush);		
			LCD_drawRect(pRect);
		}
		
		switch(pMbx->button)
		{
		case MBX_BTN_NEUROSCANCELPC:
			pFld = &pTmplt->fld[3];
			LCD_drawRect(&pFld->rc);
			
			/* Run through */
		case MBX_BTN_PCCANCEL:
		case MBX_BTN_OKCANCEL:
		case MBX_BTN_YESNO:
			pFld = &pTmplt->fld[4];
			LCD_drawRect(&pFld->rc);
				
			/* run through. */
		case MBX_BTN_OK:
			pFld = &pTmplt->fld[5];
			LCD_drawRect(&pFld->rc);
			break;	
		}
		
		pFld = &pTmplt->fld[0];
		for( ii = 0; ii < pTmplt->fldNum; ii++)	LCD_printFld(pFld++, NULL);
		
		switch(pMbx->button)
		{
		case MBX_BTN_NEUROSCANCELPC:
			pFld = &pTmplt->fld[3];
			pFld->rc.ul.x++;
			pFld->rc.ul.y++;
			pFld->rc.br.x--;
			pFld->rc.br.y--;
			
			pFld++;
			pFld->rc.ul.x++;
			pFld->rc.ul.y++;
			pFld->rc.br.x--;
			pFld->rc.br.y--;
			LCD_invRect(&pFld->rc);
	
			pFld++;
			pFld->rc.ul.x++;
			pFld->rc.ul.y++;
			pFld->rc.br.x--;
			pFld->rc.br.y--;
			break;
	 	
	 	case MBX_BTN_PCCANCEL:
	 	case MBX_BTN_OKCANCEL:
	 	case MBX_BTN_YESNO:
			pFld = &pTmplt->fld[4];
			pFld->rc.ul.x++;
			pFld->rc.ul.y++;
			pFld->rc.br.x--;
			pFld->rc.br.y--;
			
			pFld++;
			pFld->rc.ul.x++;
			pFld->rc.ul.y++;
			pFld->rc.br.x--;
			pFld->rc.br.y--;
			
			LCD_invRect(&pFld->rc);
			break;
	
		case MBX_BTN_OK:
			pFld = &pTmplt->fld[5];
			pFld->rc.ul.x++;
			pFld->rc.ul.y++;
			pFld->rc.br.x--;
			pFld->rc.br.y--;
	
			LCD_invRect(&pFld->rc);
			break; 
		}	
	}
	
	pTmplt->rect = rect;	
}

#pragma CODE_SECTION(MENU__msgBoxAction, ".menu_code")
///
/// Function serves as the message box action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			List menu action ID.
///
void MENU__msgBoxAction( HMENU menu, MENUACTION actID) 
{
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	st_MSGBOX *		pMbx;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pMbx   = (st_MSGBOX*)&pTmplt->share; 
		
	switch(pMbx->button)
	{
	case MBX_BTN_NEUROSCANCELPC:
		pFld = &pTmplt->fld[3 + pMbx->value];
		LCD_invRect(&pFld->rc);
				
		switch(actID)
		{			
			case MENU_2PREV:
				if(pMbx->value == 0) pMbx->value = 2;
				else pMbx->value--;
				break;

			case MENU_2NEXT:			
				if(pMbx->value == 2) pMbx->value = 0;
				else pMbx->value++;
				break;
		}

		pFld = &pTmplt->fld[3 + pMbx->value];
		LCD_invRect(&pFld->rc);
		break;
		
	case MBX_BTN_OKCANCEL:
	case MBX_BTN_YESNO:
	case MBX_BTN_PCCANCEL:
		pFld = &pTmplt->fld[4];
		LCD_invRect(&pFld->rc);
			
		pFld++;
		LCD_invRect(&pFld->rc);
		
		pMbx->value ^= 1;
		break;
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
