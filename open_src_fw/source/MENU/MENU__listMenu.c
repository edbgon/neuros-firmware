/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the list menu.
///
/// <B>REVISION</B>
/// @li 10/28/2003 M.GAO	<br>
///     Initial creation.
/// @li 02/18/2004 M.GAO	<br>
///		Added test jump mode support. Go to previous/next menu item but not
///		refreshing display.
/// @li 05/14/2004 M.GAO	<br>
///		Added text scrolling support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../timer/timer.h"
#include "../system/sys_main.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define MENU_DLMT_BRUSHCLR	3
#define MENU_DLMT_LEFTx 	0
#define MENU_DLMT_LEFTy 	13
#define MENU_DLMT_RIGHTx 	127
#define MENU_DLMT_RIGHTy 	14

static void _displayActiveListItem( st_MENUTMPLT *, short prevNext );

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createListMenu, ".menu_code")
///
/// Function creates a standard list text display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createListMenu(HMENU menu ) 
{
	st_MENUTMPLT *	pTmplt;
	st_LISTMENU *	pList;
	st_RECT *		pRect;
	st_FIELD *		pFld;
	st_BRUSH		brush;
	HSBAR			sbar;
	st_SIZE			size;
	st_POINT		point;
	ULONG			dptr;
	UINT			ii;
	UINT			jj;	
	unsigned char * pC;
	st_RECT			rect = {{MENU_DLMT_LEFTx, 	MENU_DLMT_LEFTy},
							{MENU_DLMT_RIGHTx, 	MENU_DLMT_RIGHTy}};
	unsigned char 	title[32];	// Title name buffer.
	
	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pList = (st_LISTMENU*)&pTmplt->share;
	
	/* Display title. ---------------------------------------------------------*/
	pFld = &pTmplt->fld[0];
	pFld->txtattr = ALIGN_HCENT | WRAP_OFF | ALIGN_VCENT | TXT_ATTR_PARTDSP;
	pFld->attr = FLD_ATTR_TXTFLD | FONT_MAIN14;		
		
	pRect = &pFld->rc;
	pRect->ul.x = 0;		
	pRect->ul.y = 0;		
	pRect->br.x = 127;		
	pRect->br.y = 13;	
	
	ii = GEN_readXstr(pList->getDptr(0, pList->getDptrCtl), (USHORT*)title, 32);
	ii = GEN_strUnpack((UINT16*)title, ii);
	
	pC = &title[0];
	while(ii--)
	{	
		*pC = toupper(*pC);
		pC++;
	}
		
	pFld->dptr = (long)title;	
	LCD_printFld(pFld, NULL);
	

	/* Draw delimiter line. ---------------------------------------------------*/
	brush.clr = MENU_DLMT_BRUSHCLR;
	LCD_setBrush(&brush);
	LCD_drawRect(&rect);
	
	
	/* Create list display template. ------------------------------------------*/		
	pRect = &pList->rect;
	for(ii = 0; ii < MENU_MAXITEMPERSCREEN; ii++)
	{
		pFld->txtattr = ALIGN_LEFT | WRAP_OFF | ALIGN_VCENT;		
		pFld->attr = FLD_ATTR_TXTFLD | FONT_MAIN14;		
		
		if(pList->itemicon != ITEM_NO_ICON)
		{
			pFld->rc.ul.x = pRect->ul.x + 1;		
		}
		else
		{
			pFld->rc.ul.x = pRect->ul.x + 11;
		}
		
		pFld->rc.ul.y = pRect->ul.y + ii*16;
		pFld->rc.br.x = pRect->br.x;
		pFld->rc.br.y = pFld->rc.ul.y + 16;	
		
		pFld++;		
	}
	
	/* Check to display icon and modify field size. ---------------------------*/
	if( pList->itemicon != ITEM_NO_ICON )
	{ 	
		dptr = ( pList->itemicon == ITEM_DIR_ICON)?
				(ULONG)graf_icon_dir: (ULONG)graf_icon_xim_small;
		
		LCD_graphSize(dptr, &size);
		
		pFld = &pTmplt->fld[0];
		pFld += pList->actvItem;
		
  		pFld->rc.br.x -= ( size.x + 3 );		

		point.x = pFld->rc.br.x + 2;			
		point.y = ((pFld->rc.br.y + pFld->rc.ul.y)/2) - (size.y/2);
		
		LCD_setFrame(&pTmplt->rect);
		LCD_loadGraph(&point, dptr);	
	} 
	else 
	{	
		/*find out current setting item, and add checkbox*/
		if(*(pList->pValue) >= (pList->topItem))
		{
			ii = *(pList->pValue)-(pList->topItem);
		
			//MENU_assert(ii<=5, MENU__CREATELISTMENU);
			if(ii < MENU_MAXITEMPERSCREEN)
			{			
				pFld = &pTmplt->fld[ii];
				
				dptr = (ULONG)graf_icon_dir;
				LCD_graphSize(dptr, &size);
	
				point.x = 2;
				point.y = ((pFld->rc.br.y + pFld->rc.ul.y)/2) - (size.y/2);
				
				LCD_setFrame(&pTmplt->rect);
				LCD_loadGraph(&point, dptr); 	
			}
		}
	}	
	
	/* Start to display items. ------------------------------------------------*/
	pFld = &pTmplt->fld[0];
	jj = (pList->btmItem - pList->topItem);
	for(ii = 0; ii <= jj; ii++)
	{		
		pFld->dptr = pList->getDptr((UINT)(pList->topItem + ii ), pList->getDptrCtl);
		LCD_printFld(pFld++, NULL);
	}
	
	// Set up scrolling control.
	#ifndef NO_TEXT_SCROLLING
	pFld = &pTmplt->fld[pList->actvItem];
	pFld->dptr = 
	#endif
	
	// Get the active item data pointer again, this is to set up the data buffer
	// thus it always contains the display data of active item.
	pList->getDptr((UINT)(pList->topItem+pList->actvItem ),	pList->getDptrCtl );
	
	#ifndef NO_TEXT_SCROLLING
	{
		st_LCDINFO 		info;
		
		LCD_printFld(pFld, &info);
		if(info.num + 2 < LCD__dataLen(pFld->dptr) )
		{
			// Scroll needed.
			pList->scrollCount = 7;
			TMR_create(TMR_TXTSCROLL, 12, TTXTSCROLL, 0, AUTO_RELOAD);
		}
		else
		{
			pList->scrollCount = -1;
			TMR_delete(TMR_TXTSCROLL);
		}
	}
	#endif
	
	/* Highlight selected item. -----------------------------------------------*/
	rect.ul.x = pRect->ul.x;
	rect.br.x = pRect->br.x;
	rect.ul.y = pRect->ul.y + pList->actvItem*16;
	rect.br.y = rect.ul.y + 16;
	LCD_invRect(&rect);
	
	/* Check to create scroll bar ---------------------------------------------*/
	if( (pList->itemNum-1) > MENU_MAXITEMPERSCREEN )
	{	
		/* A scroll bar is needed. Let's set up SBAR controls. */
		point.x = pRect->br.x + 1;
		point.y = pRect->ul.y - 2;

		rect.ul.x = 0;
		rect.ul.y = 0;
		rect.br.x = SB_DEFAULTWIDTH;
		rect.br.y = pRect->br.y - pRect->ul.y + 4;

		sbar = MENU__sbarInit(	
					menu, 
					&point, 
					&rect, 
					1, 
					(UINT)(pList->actvItem+pList->topItem), 
					(UINT)(pList->itemNum - 1), 
					(UINT)(MENU_MAXITEMPERSCREEN), 
					VERT_SBAR);

		pTmplt->sbar = sbar;  
	}
	else pTmplt->sbar = INVALID_SBAR_HDL;
}

#pragma CODE_SECTION(MENU__listMenuAction, ".menu_code")
///
/// Function serves as the list MENU action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			List menu action ID.
///
void MENU__listMenuAction( HMENU menu, MENUACTION actID) 
{
	st_MENUTMPLT *	pTmplt;
	st_LISTMENU *	pList;
	MENUACTION		jumpID = (MENUACTION)(actID&0xC000);
	st_FIELD *		pFld;
	st_RECT			rect;
	st_POINT		point;
	UINT 			step;
	ULONG			dptr;
	st_SIZE			size;
	USHORT			ii;
	BOOL			bRefresh = TRUE;
	
	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pList  = (st_LISTMENU *)&pTmplt->share;
	
	#ifndef NO_TEXT_SCROLLING
	if(MENU_TXTSCROLL == actID)
	{
		if(-1 != pList->scrollCount)
		{
			if(++pList->scrollCount >= 8)
			{
				st_LCDINFO 		info;
				unsigned short	buf[LCD_STR_DATABUF_SZ];
				unsigned short	offset;
				
				if(pList->scrollCount >= 0x7fff)
				{
					pList->scrollCount = 0;
					offset = 0;
				}
				else offset = pList->scrollCount-8;

				pFld = &pTmplt->fld[pList->actvItem];
				pFld->dptr = pList->getDptr((UINT)(pList->topItem+pList->actvItem ), 
							pList->getDptrCtl);

				LCD__loadData(buf, LCD_STR_DATABUF_SZ, pFld->dptr+offset/2);
				pFld->dptr = (unsigned long)buf+(offset&0x01);

				LCD_setPen(NULL);
				LCD_setBrush(NULL);
				LCD_drawRect(&pFld->rc);
				LCD_printFld(pFld, &info);
				LCD_invRect(&pFld->rc);
				if(info.num >= LCD__dataLen(pFld->dptr) )
				{
					pList->scrollCount = 0x7fff;
				}
			}
		}
		return;
	}	
	#endif
	
	if( MENU_TPREV == actID)
	{
		actID = MENU_2PREV;
		bRefresh = FALSE;	
	}
	else if(MENU_TNEXT == actID)
	{
		actID = MENU_2NEXT;
		bRefresh = FALSE;
	}
	else if(MENU_TSELECT == actID)
	{
		actID = MENU_SELECT;
		bRefresh = FALSE;
	}
	
	if( jumpID )
	{
		/* Fetch step. */
		step = actID & 0x3FF;

		/* Clear the entrire MENU display area. */
		LCD_setBrush(NULL);	
		LCD_setPen(NULL);	
		LCD_drawRect(&pTmplt->rect);
		
		/* If scroll bar present, release it. */
		if(pTmplt->sbar != INVALID_SBAR_HDL)
		{
			MENU__sbarDelete(pTmplt->sbar);
		}

		if(MENU_JUMPUP == jumpID)
		{
			while(step--)
			{
				if(pList->actvItem == 0)
				{
					if(pList->topItem == 1) 
					{
						pList->btmItem = pList->itemNum - 1;
						pList->topItem = (pList->itemNum > MENU_MAXITEMPERSCREEN )?
											pList->itemNum - MENU_MAXITEMPERSCREEN : 1;
						pList->actvItem = pList->btmItem - pList->topItem;
						continue;	
					}
	
					pList->btmItem--;
					pList->topItem--;
				}
				else pList->actvItem--;
			}	
		}
		else
		{			
			while(step--)
			{
				if( ++pList->actvItem > (pList->btmItem - pList->topItem)) 
				{	
					pList->actvItem--;	
					if(pList->btmItem == (pList->itemNum - 1)) 
					{	
						pList->topItem = 1;	
						pList->btmItem = (pList->itemNum > MENU_MAXITEMPERSCREEN )?
											MENU_MAXITEMPERSCREEN : pList->itemNum - 1;
						pList->actvItem = 0;						
						continue;						
					}
	
					pList->topItem++;					
					pList->btmItem++;
				}			
			}		
		}	
		
		*(pList->pActvItem) = pList->actvItem + pList->topItem;
		MENU__createListMenu(menu);		
		return;
	}
	
	switch ( actID ) 
	{		
		case MENU_2PREV:
			if(pList->actvItem == 0)
			{
				if(pList->topItem == 1) 
				{
					// bobris: Scroll Wrap off, stay on the first item.
					if(SYS_isScrollWrapOff()) return;
					pList->btmItem = pList->itemNum - 1;
					pList->topItem = (pList->itemNum > MENU_MAXITEMPERSCREEN )?
										pList->itemNum - MENU_MAXITEMPERSCREEN : 1;
					pList->actvItem = pList->btmItem - pList->topItem;

					/* If scroll bar present, release it. */
					if(pTmplt->sbar != INVALID_SBAR_HDL)
					{			
						MENU__sbarDelete(pTmplt->sbar);
					}
					
					/* Clear the entrire MENU display area. */
					LCD_setBrush(NULL);
					LCD_setPen(NULL);
					LCD_drawRect(&pTmplt->rect);

					*(pList->pActvItem) = pList->actvItem + pList->topItem;
					MENU__createListMenu(menu);					
					
					return;
				}

				pList->btmItem--;
				pList->topItem--;
				
				if(TRUE == bRefresh)
				{
					/* Scroll down. */
					LCD_setBrush(NULL);
					LCD_scroll(	&pList->rect, NULL, SC_VERT, -16);
				
					/* Reposition scroll bar. -------------------------------------*/
					MENU__sbarReposition(pTmplt->sbar, (short)( pList->topItem - 1));	
				}
			}
			else pList->actvItem--;
			
			if(TRUE == bRefresh) _displayActiveListItem(pTmplt, -1);
			else pList->getDptr((UINT)(pList->topItem + pList->actvItem), pList->getDptrCtl );
			break;
			
		case MENU_2NEXT:			
			if( ++pList->actvItem > (pList->btmItem - pList->topItem)) 
			{
				pList->actvItem--;
				if(pList->btmItem == (pList->itemNum - 1)) 
				{
					// bobris: Scroll Wrap off, stay on the last item.
					if(SYS_isScrollWrapOff()) return;
					pList->topItem = 1;
					pList->btmItem = (pList->itemNum > MENU_MAXITEMPERSCREEN )?
										MENU_MAXITEMPERSCREEN : pList->itemNum - 1;					
					pList->actvItem = 0;

					/* If scroll bar present, release it. */
					if(pTmplt->sbar != INVALID_SBAR_HDL)
					{			
						MENU__sbarDelete(pTmplt->sbar);
					}
					
					/* Clear the entrire MENU display area. */
					LCD_setBrush(NULL);
					LCD_setPen(NULL);
					LCD_drawRect(&pTmplt->rect);
					
					*(pList->pActvItem) = pList->actvItem + pList->topItem;
					MENU__createListMenu(menu);					
					return;
				}

				pList->topItem++;				
				pList->btmItem++;
				
				if(TRUE == bRefresh)
				{
					/* Scroll up. */
					LCD_setBrush(NULL);
					LCD_scroll(	&pList->rect, NULL, SC_VERT,	16);
					
					/* Reposition scroll bar. -------------------------------------*/
					MENU__sbarReposition(pTmplt->sbar, (short)(pList->actvItem + pList->topItem ));					
				}
			}			
			
			if(TRUE == bRefresh) _displayActiveListItem(pTmplt, 1);
			else pList->getDptr((UINT)(pList->topItem + pList->actvItem), pList->getDptrCtl );
			break;	

		case MENU_SELECT:

			/* Refresh current menu */
			if( (pList->itemicon == ITEM_NO_ICON)&&(TRUE == bRefresh) )
			{		
				// remove previous seted item's check box. 
				if(pList->actvItem != (*pList->pValue - pList->topItem))
				{				
					if( *(pList->pValue) >= pList->topItem )
					{
						ii = (*pList->pValue) - (pList->topItem);
						//MENU_assert(ii<=5, MENU__LISTMENUACTION);
						//if(ii >= 0 && ii <= 5)
						{					
							pFld = &pTmplt->fld[ii];
							
							dptr = (ULONG)graf_icon_dir;			
							LCD_graphSize(dptr, &size);
							
							rect.ul.x = 2;
							rect.ul.y = ((pFld->rc.br.y + pFld->rc.ul.y)/2) - (size.y/2);
							rect.br.x = rect.ul.x + size.x - 1;  
							rect.br.y = rect.ul.y + size.y - 1;
							
							LCD_setBrush(NULL);
							LCD_setPen(NULL);
							LCD_drawRect(&rect);
						}
					}
				}
		
				// add check box ahead of current item,and invert it.
				pFld = &pTmplt->fld[pList->actvItem];//Points to the active item. 
				
				dptr = (ULONG)graf_icon_dir;
				LCD_graphSize(dptr, &size);
				
				point.x = 2;
				point.y = ((pFld->rc.br.y + pFld->rc.ul.y)/2) - (size.y/2);
				LCD_setFrame(&pTmplt->rect);
				LCD_loadGraph(&point, dptr);
		
				// invert check box
				rect.ul.x = point.x;
				rect.ul.y = point.y;
				rect.br.x = rect.ul.x + size.x - 1;  
				rect.br.y = rect.ul.y + size.y - 1;
				LCD_invRect(&rect);
			}
			
			/* Set value. */
			*pList->pValue = pList->actvItem + pList->topItem;
			break;   
	}	
	
	*(pList->pActvItem) = pList->actvItem + pList->topItem;
}

/* Static Functions. ---------------------------------------------------------*/
#pragma CODE_SECTION(_displayActiveListItem, ".menu_code")
// Function redisplays the active item and the previous/next one.
//
// prevNext: 1, 	redisplay previous item.
//			-1, 	redisplay next item.
static void _displayActiveListItem( st_MENUTMPLT * pTmplt, short prevNext )
{
	st_LISTMENU*	pList;
	st_RECT *		pRect;
	st_FIELD*		pFld;
	st_FIELD*		pFld1;
	st_POINT		point;
	st_RECT			rect;
	ULONG			dptr;
	st_SIZE			size;
	short			tmp;
	int 			ii;
		
	pList = (st_LISTMENU*)&pTmplt->share;
	
	/* Clear display area for two contiguous items. */
	tmp	= (prevNext == 1)? pList->actvItem - 1: pList->actvItem;
	pRect = &pList->rect;
	
	rect.ul.x = pRect->ul.x;		
	rect.ul.y = pRect->ul.y + tmp*16;
	rect.br.x = pRect->br.x;
	rect.br.y = rect.ul.y + 32;
	
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
  	LCD_drawRect(&rect);

	/* Points to item next to the active item. */
	pFld = &pTmplt->fld[pList->actvItem - prevNext];

	/* Check to display icon and modify field size. ---------------------------*/
	if( pList->itemicon != ITEM_NO_ICON )
	{  		
		dptr = ( pList->itemicon == ITEM_DIR_ICON)?
				(ULONG)graf_icon_dir: (ULONG)graf_icon_xim_small;
		
		LCD_graphSize(dptr, &size);

		/* Restore the field size. */
		pFld->rc.br.x = pRect->br.x;	
  		
  		/* Load icon for active item. */
  		pFld += prevNext;  		
  		pFld->rc.br.x = pRect->br.x - ( size.x + 3 );	

		point.x = pFld->rc.br.x + 2;
		
		point.y = ((pFld->rc.br.y + pFld->rc.ul.y)/2) - (size.y/2);
		
		LCD_setFrame(&pTmplt->rect);
		LCD_loadGraph(&point, dptr);		 	
	
		pFld -= prevNext;
	}
	else
	{	
		/*find out current setting item, and add checkbox*/
	
		ii = (*pList->pValue) - (pList->topItem);
		if(ii >= 0 && ii <= 5){
		
			pFld1 = &pTmplt->fld[ii];
			
			dptr = (ULONG)graf_icon_dir;
			LCD_graphSize(dptr, &size);
			point.x = 2;
			point.y = ((pFld1->rc.br.y + pFld1->rc.ul.y)/2) - (size.y/2);
			
			LCD_setFrame(&pTmplt->rect);
			LCD_loadGraph(&point, dptr);		
		}
	}
		
	/* Redisplay item next to the active item. */
	pFld->dptr = pList->getDptr((UINT)(pList->topItem + pList->actvItem - prevNext),
								pList->getDptrCtl );
	LCD_printFld(pFld, NULL);
	
	
	pFld += prevNext;
	
	/* Redisplay active item. */
	pFld->dptr = pList->getDptr((UINT)(pList->topItem + pList->actvItem),
								pList->getDptrCtl );
	#ifndef NO_TEXT_SCROLLING
	{
		st_LCDINFO 		info;
				
		LCD_printFld(pFld, &info);
		if(info.num + 2 < LCD__dataLen(pFld->dptr) )
		{
			// Scroll needed.
			pList->scrollCount = 7;
			TMR_create(TMR_TXTSCROLL, 12, TTXTSCROLL, 0, AUTO_RELOAD);
		}
		else
		{
			pList->scrollCount = -1;
			TMR_delete(TMR_TXTSCROLL);
		}
	}
	#else
		LCD_printFld(pFld, NULL);
	#endif		

	/* Highlight active item. -------------------------------------------------*/
	rect.ul.x = pRect->ul.x;
	rect.br.x = pRect->br.x;
	rect.ul.y = pRect->ul.y + pList->actvItem*16;
	rect.br.y = rect.ul.y + 16;
	LCD_invRect(&rect);	
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
