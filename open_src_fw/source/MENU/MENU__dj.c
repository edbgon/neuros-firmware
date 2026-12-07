/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2004 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the DJ menu.
///
/// <B>REVISION</B>
/// @li 03/29/2004 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "tmplt.h"
#include "../system/sys_main.h"
#include "../audio/audio.h"
#include "../ui/ui.h"
#include "../decoder/decoder.h"
#include "../message/message.h"

#ifdef DJ_SUPPORT

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define _FREPEAT_STEP   (8)
#define _FDIVIDER       (16)
#define _FSTEP 			(512)
#define _FMIN_DISTANCE 	(_FSTEP*_FDIVIDER)


static void _updateDjSpeedDisplay(st_MENUTMPLT *);
static void	_hiliteDjItem(st_MENUTMPLT *);
static void	_updateDjABmodeDisplay(st_MENUTMPLT *);
static void	_updateDjABdisplay(st_MENUTMPLT *);

static void _setA( void );
static void _setB( void );

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createDjMenu, ".djmenu_code")
///
/// Function creates the DJ menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createDjMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_RECT	*		pRect;
	st_FIELD *		pFld;
	st_PEN			pen;
	st_BRUSH		brush;
	st_RECT			rect;
	UINT			ii, fldNum;	
	ULONG			dptr;

	/* Load display pattern template. -----------------------------------------*/
	pTmplt  = &MENU_regist[menu].tmplt;
			
	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);	
	
	// Create rectangles.
	pFld = &pTmplt->fld[1];
	pen.sz.x = pen.sz.y = 1;
	pen.shp = PEN_RECT;
	pen.clr = 3;
	LCD_setPen(&pen);
	LCD_setBrush(NULL);
	for( ii = 0; ii < 4; ii++)
	{
		pFld->rc.ul.y -= 3;
		LCD_drawRect(&pFld->rc);
		pFld->rc.ul.y += 3;
		pFld++;
	}
	
	// Display all static strings.
	pFld = &pTmplt->fld[1];
	for( ii = 1; ii < 9; ii++)
	{
		LCD_printFld(pFld++, NULL);
	}
	
	_hiliteDjItem(pTmplt);
	_updateDjABmodeDisplay(pTmplt);
	_updateDjSpeedDisplay(pTmplt);
	_updateDjABdisplay(pTmplt);
}

//#pragma CODE_SECTION(MENU__djControl, ".djmenu_code")
#pragma CODE_SECTION(MENU__djControl, ".menu_code")
///
/// Function serves as the DJ control menu action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			menu action ID.
///
void MENU__djControl(HMENU menu, MENUACTION actID)
{
	st_MENUTMPLT * 	pTmplt;
	st_DJMENU *		pDjMenu;
	MENUACTION		jumpID = (MENUACTION)(actID&0xC000);
	
	/* Load display pattern template. ----------------------------------------*/
	pTmplt  = &MENU_regist[menu].tmplt;
	pDjMenu = (st_DJMENU*)&pTmplt->share;
	
	if(MENU_TIME_UPDT == actID)
	{
		if(AUDIO_getFilePtr()>Ui.abPtr)	Ui.abStep = (AUDIO_getFilePtr()-Ui.abPtr)/_FDIVIDER;
		else                            Ui.abStep = 0;
		Ui.abPtr = AUDIO_getFilePtr();
		
		if( (0 == Ui.abMode)||(0 == Ui.abStart) )
		{
			Ui.aPtr =
			Ui.bPtr = AUDIO_getFilePtr();
			_updateDjABdisplay(pTmplt);
		}
		else if( 1 == Ui.abStart )
		{
			Ui.bPtr = AUDIO_getFilePtr();
			_updateDjABdisplay(pTmplt);
		}
		return;
	}
	
	Ui.abStep = (Ui.abStep > 0)? Ui.abStep : _FSTEP;
	
	if(MENU_FWD == actID)
	{	
		if( (0 == Ui.abMode)||(0 == Ui.abStart) )
		{	
			DECODER_ffwd();	
		}
		else if( 1 == Ui.abMode )
		{
			if(1 == Ui.abStart ) 
			{
				_setB();
				_updateDjABdisplay(pTmplt);
			}
			else
			{
				mMSG_send(uiParentMsgQ, KBD_MSG_ID, KEY_FORWARD, DONTCARE, 0);
			}
		}
		return;
	}			
	else if(MENU_RWD == actID)
	{
		if( 0 == Ui.abMode )
		{
			AUDIO_setInterface(AI_PAUSE);
			SYS_delayMicrosecond(250000);
			AUDIO_setInterface(AI_START);
			AUDIO_setInterface(AI_UNMUTE);
		}
		else 
		{
			if( 2 != Ui.abStart )
			{
				_setA();
				_updateDjABdisplay(pTmplt);
			}
			else				
			{
				mMSG_send(uiParentMsgQ, KBD_MSG_ID, KEY_REWIND, DONTCARE, 0);
			}
		}
		return;
	}
	
	if(jumpID)
	{
		UINT step;
		
		/* Fetch step. */
		step = actID & 0x3FF;
		
		if(MENU_JUMPUP == jumpID)
		{
			if(0 == *pDjMenu->pActvItem)
			{
				while( (*pDjMenu->pSpeed > pDjMenu->minSpeed)&&(step--) )	
					*pDjMenu->pSpeed -= 1;
				AUDIO_speedReset(sysParam.speed);
				_updateDjSpeedDisplay(pTmplt);
			}
			else if( (2 == *pDjMenu->pActvItem)&&(Ui.abMode) )
			{
				while( step-- )	
				{
					if(Ui.aPtr >= Ui.abStep*_FREPEAT_STEP)
						Ui.aPtr -= Ui.abStep*_FREPEAT_STEP;
					else if(Ui.aPtr >= Ui.abStep)
						Ui.aPtr -= Ui.abStep;
					else break;
				}
				_updateDjABdisplay(pTmplt);
			}
			else if( (3 == *pDjMenu->pActvItem)&&(Ui.abMode) )
			{
				while( step-- )	
				{
					if(Ui.bPtr >= Ui.aPtr+(_FDIVIDER+_FREPEAT_STEP)*Ui.abStep)
						Ui.bPtr -= Ui.abStep*_FREPEAT_STEP;
					else if(Ui.bPtr >= Ui.aPtr+_FDIVIDER*Ui.abStep)
						Ui.bPtr -= Ui.abStep;
					else break;
				}
				_updateDjABdisplay(pTmplt);
			}
		}
		else
		{
			if(0 == *pDjMenu->pActvItem)
			{
				while( (*pDjMenu->pSpeed < pDjMenu->maxSpeed)&&(step--) )	
					*pDjMenu->pSpeed += 1;
				AUDIO_speedReset(sysParam.speed);
				_updateDjSpeedDisplay(pTmplt);
			}
			else if( (2 == *pDjMenu->pActvItem)&&(Ui.abMode) )
			{
				while( step-- )	
				{
					if(Ui.aPtr+(_FDIVIDER+_FREPEAT_STEP)*Ui.abStep <= Ui.bPtr)
						Ui.aPtr += Ui.abStep*_FREPEAT_STEP;
					else if(Ui.aPtr+_FDIVIDER*Ui.abStep <= Ui.bPtr)
						Ui.aPtr += Ui.abStep;
					else break;
				}						
				_updateDjABdisplay(pTmplt);
			}
			else if( (3 == *pDjMenu->pActvItem)&&(Ui.abMode) )
			{
				while( step-- )	
				{
					if(Ui.bPtr+_FREPEAT_STEP*Ui.abStep <= Ui.abLen)
						Ui.bPtr += Ui.abStep*_FREPEAT_STEP;
					else if(Ui.bPtr+Ui.abStep <= Ui.abLen)
						Ui.bPtr += Ui.abStep;
					else break;
				}
				_updateDjABdisplay(pTmplt);
			}
		}	
	}
	else
	{		
		switch ( actID ) 
		{
			case MENU_2NEXT:
				switch(*pDjMenu->pActvItem)
				{
	   			case 0: 
	   				if(*pDjMenu->pSpeed < pDjMenu->maxSpeed)	*pDjMenu->pSpeed += 1;
					AUDIO_speedReset(sysParam.speed);
					_updateDjSpeedDisplay(pTmplt);
	   				break;
	   				
	   			case 1:
	   				Ui.abMode ^= 1;
	   				if(Ui.abMode == 0)
	   				{
	   					Ui.abStart = 0;
	   				}
	   				_updateDjABmodeDisplay(pTmplt);
	   				break;
	   				
	   			case 2:
	   				if( Ui.abMode )
	   				{
	   					if( Ui.aPtr+_FDIVIDER*Ui.abStep <= Ui.bPtr )	
							Ui.aPtr += Ui.abStep;
						_updateDjABdisplay(pTmplt);
					}
					break;
					
	   			case 3:
	   				if( Ui.abMode )
	   				{
	   					if( Ui.bPtr+Ui.abStep <= Ui.abLen )	
							Ui.bPtr += Ui.abStep;
						else Ui.bPtr = Ui.abLen;
						_updateDjABdisplay(pTmplt);
					}
	   				break;	   			
	   			}	
				break;	
				
			case MENU_2PREV:
				switch(*pDjMenu->pActvItem)
				{
	   			case 0: 
	   				if(*pDjMenu->pSpeed > pDjMenu->minSpeed)	*pDjMenu->pSpeed -= 1;
					AUDIO_speedReset(sysParam.speed);
					_updateDjSpeedDisplay(pTmplt);
	   				break;
	   				
	   			case 1:
	   				Ui.abMode ^= 1;
	   				if(Ui.abMode == 0)
	   				{
	   					Ui.abStart = 0;
	   				}
	   				_updateDjABmodeDisplay(pTmplt);
	   				break;
	   				
	   			case 2:
	   				if( Ui.abMode )
	   				{
	   					if( Ui.aPtr >= Ui.abStep )	
							Ui.aPtr -= Ui.abStep;
						else Ui.aPtr = 0L;
						_updateDjABdisplay(pTmplt);
					}
	   				break;	   	
	   				
	   			case 3:
	   				if( Ui.abMode )
	   				{
	   					if( Ui.bPtr >= Ui.aPtr+_FDIVIDER*Ui.abStep )	
							Ui.bPtr -= Ui.abStep;	
						_updateDjABdisplay(pTmplt);
					}
					break;
	   			}	
				break;	
			
			case MENU_SELECT:
				_hiliteDjItem(pTmplt);
				*pDjMenu->pActvItem += 1;
				*pDjMenu->pActvItem &= 0x03;
				_hiliteDjItem(pTmplt);
				
				if(*pDjMenu->pActvItem == 2)
				{
					if( (Ui.abMode)&&(Ui.abStart == 0) ) 
					{
						_setA();
						_updateDjABdisplay(pTmplt);
					}
				}
				else if(*pDjMenu->pActvItem == 3)
				{
					if( (Ui.abMode)&&(Ui.abStart == 1) ) 
					{
						_setB();
						_updateDjABdisplay(pTmplt);
					}
				}
				return;
				
			default:			
				/* Invalid action, simply return. */
				return;	
		}	
	}	
}


#pragma CODE_SECTION(_updateDjSpeedDisplay, ".djmenu_code")
static void _updateDjSpeedDisplay(st_MENUTMPLT * 	pTmplt)
{
	st_FIELD *		pFld;
	st_DJMENU *		pDjMenu;
	st_RECT			rect;
	st_POINT		pnt;
	char 			percent[8];
	char *			pC;
	int *			p;
	ULONG 			ii = 0L;

	/* Load display pattern template. -----------------------------------------*/
	pDjMenu = (st_DJMENU *)&pTmplt->share;

	// Display speed percentage.
	pFld      = &pTmplt->fld[7];
	pC        = &percent[0];
	if(*pDjMenu->pSpeed > pDjMenu->normalSpeed)
	{
		*pC++ = '-';
		ii = (ULONG)(*pDjMenu->pSpeed - pDjMenu->normalSpeed);
	}
	else if(*pDjMenu->pSpeed < pDjMenu->normalSpeed)
	{
		*pC++ = '+';
		ii = (ULONG)(pDjMenu->normalSpeed - (*pDjMenu->pSpeed));
	}
	
	ii *= 10000;
	ii /= 512;
	
	if(ii/1000) { *pC++ = ii/1000 + '0'; ii %= 1000; }
	*pC++ = ii/100 + '0';
	*pC++ = '.';
	ii %= 100;
	*pC++ = ii/10 + '0';
	ii %= 10;
	*pC++ = ii + '0';
	*pC++ = '%';
	*pC = 0;
	pFld->dptr = (ULONG)percent;
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
  	LCD_drawRect(&pFld->rc);
	LCD_printFld(pFld, NULL);
	
	// Display speed bar.
	pFld++;
	
	LCD_setFrame(&pTmplt->rect);
	pnt = pFld->rc.ul;
	LCD_loadGraph(&pnt, (ULONG)graf_icon_speedbar);	
	//pnt.x += (pDjMenu->maxSpeed-*pDjMenu->pSpeed)*58/(pDjMenu->maxSpeed-pDjMenu->minSpeed);
	pnt.x += 4;
	pnt.y += (*pDjMenu->pSpeed-pDjMenu->minSpeed)*58/(pDjMenu->maxSpeed-pDjMenu->minSpeed);
	LCD_loadGraph(&pnt, (ULONG)graf_icon_speedbarptr);
}


#pragma CODE_SECTION(_hiliteDjItem, ".djmenu_code")
static void	_hiliteDjItem(st_MENUTMPLT * pTmplt)
{
	st_FIELD *		pFld;
	
	pFld = &pTmplt->fld[1] + *pTmplt->share.dj.pActvItem;
	pFld->rc.ul.x++;
	pFld->rc.ul.y-= 2;
	pFld->rc.br.x--;
	pFld->rc.br.y--;
	LCD_invRect(&pFld->rc);
	pFld->rc.ul.x--;
	pFld->rc.ul.y+= 2;
	pFld->rc.br.x++;
	pFld->rc.br.y++;
}


#pragma CODE_SECTION(_updateDjABmodeDisplay, ".djmenu_code")
static void	_updateDjABmodeDisplay(st_MENUTMPLT * pTmplt)
{
	st_POINT pnt;
	
	LCD_setFrame(&pTmplt->rect);
	pnt.x = 37;
	pnt.y = (Ui.abMode)? 37 : 51;
	LCD_loadGraph(&pnt, (ULONG)graf_icon_radioselect);
	pnt.y = (Ui.abMode)? 51 : 37;
	LCD_loadGraph(&pnt, (ULONG)graf_icon_radiodeselect);
}

#pragma CODE_SECTION(_updateDjABdisplay, ".djmenu_code")
// ctl: 0, update A. 1, update B.
static void	_updateDjABdisplay(st_MENUTMPLT * pTmplt)
{
	st_POINT pnt;
	
	LCD_setFrame(&pTmplt->rect);
	pnt.x = 80;
	pnt.y = 37;
	LCD_loadGraph(&pnt, (ULONG)graf_icon_abbar);
	
	pnt.x += 4;
	pnt.y = 37+ ((Ui.aPtr>>4)*60)/(Ui.abLen>>4);
	LCD_loadGraph(&pnt, (ULONG)graf_icon_aptr);
	pnt.x += 14;
	pnt.y = 37 + ((Ui.bPtr>>4)*60)/(Ui.abLen>>4);
	LCD_loadGraph(&pnt, (ULONG)graf_icon_bptr);
}


#pragma CODE_SECTION(_setA, ".djmenu_code")
// Function sets up A point for A/B mode.
static void _setA( void )
{
	Ui.aPtr = AUDIO_getFilePtr();
	Ui.abStart = 1;
}

#pragma CODE_SECTION(_setB, ".djmenu_code")
// Function sets up B point for A/B mode.
static void _setB( void )
{
	ULONG	distance;
						
	Ui.bPtr = AUDIO_getFilePtr();
	
	distance = (Ui.abStep)? Ui.abStep*_FDIVIDER : _FMIN_DISTANCE;
	if(Ui.bPtr-Ui.aPtr < distance)
	{
		if(Ui.abLen - Ui.aPtr > distance) 
		{
			Ui.bPtr = Ui.aPtr+distance;
		}
		else
		{
			if(Ui.abLen >= distance)
			{
				Ui.bPtr = Ui.abLen;
				Ui.aPtr = Ui.abLen-distance;
			}
			else return; // File too short.
		}
	}
	Ui.abStart = 2;
}

#endif

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
