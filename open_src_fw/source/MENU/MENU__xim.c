/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the XIM menu.
///
/// <B>REVISION</B>
/// @li 10/31/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _shrinkRect(st_RECT *, int);
static void _expandRect(st_RECT *, int);
static void _displayXIM(st_MENUTMPLT *);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createXIM, ".menu_code")
///
/// Function creates an XIM. 
///
/// @param menu
/// 		Menu handle.
///
void MENU__createXIM(HMENU menu) 
{
	st_MENUTMPLT *	pTmplt;
	
	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;

	/* Create shadowed frame. -------------------------------------------------*/
	MENU__createShadow(&pTmplt->rect);

	/* Display XIM. -----------------------------------------------------------*/		
	_displayXIM( pTmplt );
}


#pragma CODE_SECTION(MENU__XIMaction, ".menu_code")
///
/// Function serves as the XIM action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			List menu action ID.
///
void MENU__XIMaction( HMENU menu, MENUACTION actID) 
{	
	st_MENUTMPLT *	pTmplt;
	st_XIMENU *		pXim;
	st_RECT			rect;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pXim   = (st_XIMENU*)&pTmplt->share;
	switch ( actID ) 
	{		
		case MENU_2PREV:
			if(pXim->actvItem == 0)
			{
				if(pXim->topItem == 0) 
				{
					// Reached the top, roll over.
					pXim->btmItem = pXim->itemNum - 1;					
					pXim->topItem = (pXim->itemNum > XIM_MAXITEMPERSCREEN )?
							pXim->btmItem - XIM_MAXITEMPERSCREEN + 1 : 0;
					pXim->actvItem = pXim->btmItem - pXim->topItem;
				}
				
				else
				{
					pXim->btmItem--;	
					pXim->topItem--;
				}
				
				/* Clear current display. */
				LCD_setBrush(NULL);				
				LCD_setPen(NULL);
				
				/* First adjustify the display rectangle. */
				pXim->rect.ul.y -= 2;
				
				_shrinkRect(&pXim->rect, 1);				
				LCD_drawRect(&pXim->rect);
				
				_expandRect(&pXim->rect, 1);
				
				/* Restore XIM display rectangle. */
				pXim->rect.ul.y += 2;
				_displayXIM(pTmplt);				
			}
			else 
			{
				pXim->actvItem--;
	
				/* Highlight current selected item. -------------------------------*/
				rect.ul.x = pXim->rect.ul.x + 2;
				rect.br.x = pXim->rect.br.x - 2;
				rect.ul.y = pXim->rect.ul.y + pXim->actvItem*16;
				rect.br.y = rect.ul.y + 16;
				LCD_invRect(&rect);
				
				/* Dehighlight previous selected item. ----------------------------*/
				rect.ul.y = pXim->rect.ul.y + (pXim->actvItem + 1)*16;
				rect.br.y = rect.ul.y + 16;
				LCD_invRect(&rect);
			}
			break;
			
		case MENU_2NEXT:			
			if(	++pXim->actvItem > (pXim->btmItem - pXim->topItem))
			{
				pXim->actvItem--;

				if(pXim->btmItem == (pXim->itemNum - 1)) 
				{
					// Reached the bottom, roll over.
					pXim->topItem =
					pXim->actvItem = 0;	
					
					pXim->btmItem = (pXim->itemNum > XIM_MAXITEMPERSCREEN )?
							pXim->topItem + XIM_MAXITEMPERSCREEN - 1 : pXim->itemNum - 1;
				}
				else
				{
					pXim->topItem++;				
					pXim->btmItem++;
				}
				
				/* Clear current display. */
				LCD_setBrush(NULL);				
				LCD_setPen(NULL);
				
				/* First adjustify the display rectangle. */
				pXim->rect.ul.y -= 2;
				_shrinkRect(&pXim->rect, 1);
				LCD_drawRect(&pXim->rect);
				
				_expandRect(&pXim->rect, 1);

				/* Restore XIM display rectangle. */
				pXim->rect.ul.y += 2;				
				_displayXIM(pTmplt);
			}
			
			else 
			{
				/* Highlight current selected item. -------------------------------*/
				rect.ul.x = pXim->rect.ul.x + 2;			
				rect.br.x = pXim->rect.br.x - 2;			
				rect.ul.y = pXim->rect.ul.y + pXim->actvItem*16;			
				rect.br.y = rect.ul.y + 16;
				LCD_invRect(&rect);	
				
				/* Dehighlight previous selected item. ----------------------------*/
				rect.ul.y = pXim->rect.ul.y + (pXim->actvItem - 1)*16;			
				rect.br.y = rect.ul.y + 16;							
				LCD_invRect(&rect);
			}			
			break;	
		case MENU_CLOSE:
		case MENU_SELECT:
			*pXim->pValue = pXim->actvItem + pXim->topItem;
			break;			
	}	
}


#pragma CODE_SECTION(_displayXIM, ".menu_code")
// Function displays an XIM. 
static void _displayXIM(st_MENUTMPLT * pTmplt) 
{
	st_XIMENU *		pXim;
	st_FIELD *		pFld;
	st_RECT			rect;
	st_POINT		point;
	st_SIZE			size;
	UINT			ii;
	
	pXim = (st_XIMENU*)&pTmplt->share;
	
	/* Create display template. -----------------------------------------------*/		
	pFld = &pTmplt->fld[0];	
	for(ii = 0; ii < XIM_MAXITEMPERSCREEN; ii++)
	{
		pFld->txtattr = ALIGN_LEFT | WRAP_OFF | ALIGN_VCENT;		
		pFld->attr = FLD_ATTR_TXTFLD | FONT_MAIN14;	
					
		pFld->rc.ul.x = pXim->rect.ul.x + 3;		
		pFld->rc.ul.y = pXim->rect.ul.y + ii*16;		
		//pFld->rc.br.x = pXim->rect.br.x - 3;		
		pFld->rc.br.x = pXim->rect.br.x - 2;		
		pFld->rc.br.y = pFld->rc.ul.y + 16;	
		
		pFld++;	
	}
	
	if( pXim->itemNum > XIM_MAXITEMPERSCREEN )
	{	
		LCD_graphSize((ULONG)graf_icon_ximuparrow, &size);
		if( pXim->topItem != 0)
		{		
			pFld = &pTmplt->fld[0];			
			//point.x = pFld->rc.br.x - size.x + 1;			
			point.x = pFld->rc.br.x - size.x;			
			point.y = ((pFld->rc.br.y + pFld->rc.ul.y)/2) - (size.y/2);		
			LCD_setFrame(&pTmplt->rect);
			LCD_loadGraph(&point, (ULONG)graf_icon_ximuparrow);		 	
			
			pFld->rc.br.x = point.x - 3;
		}
		
		if( pXim->btmItem != (pXim->itemNum - 1 ) )
		{		
			pFld = &pTmplt->fld[4];
			//point.x = pFld->rc.br.x - size.x + 1;			
			point.x = pFld->rc.br.x - size.x;			
			point.y = ((pFld->rc.br.y + pFld->rc.ul.y)/2) - (size.y/2);	
			LCD_setFrame(&pTmplt->rect);	
			LCD_loadGraph(&point, (ULONG)graf_icon_ximdownarrow );		 	
			
			pFld->rc.br.x = point.x - 3;			
		} 		
	}
	
	/* Start to display items. ------------------------------------------------*/
	pFld = &pTmplt->fld[0];
	
	for(ii = 0; ii <= (pXim->btmItem - pXim->topItem); ii++)
	{		
		/* Locate XIM header. */
		pFld->dptr = pXim->dptr + (pXim->topItem + ii)*6 + 2;
		
		/* Locate display data pointer. */
		pFld->dptr += 2;
		
		GEN_readXdata(pFld->dptr, (USHORT *)&pFld->dptr, 2);
		
		/* Skip the display data header. */
		pFld->dptr++;
		
		LCD_printFld(pFld++, NULL);
	}
	

	/* Highlight selected item. -----------------------------------------------*/
	rect.ul.x = pXim->rect.ul.x + 2;
	rect.br.x = pXim->rect.br.x - 2;
	rect.ul.y = pXim->rect.ul.y + pXim->actvItem*16;
	rect.br.y = rect.ul.y + 16;
	LCD_invRect(&rect);
}

#pragma CODE_SECTION(_shrinkRect, ".menu_code")
static void _shrinkRect(st_RECT * pRect, int size)
{
	pRect->ul.x += size;	
	pRect->ul.y += size;	
	pRect->br.x -= size;	
	pRect->br.y -= size;
}


#pragma CODE_SECTION(_expandRect, ".menu_code")
static void _expandRect(st_RECT * pRect, int size)
{
	pRect->ul.x -= size;	
	pRect->ul.y -= size;	
	pRect->br.x += size;
	pRect->br.y += size;
}



/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
