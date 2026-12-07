/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the date time setup menu.
///
/// <B>REVISION</B>
/// @li 12/22/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/rtc_inc.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
// Value update mode enumeration type definition.
typedef enum {

	INCREMENT,			/* Increase menu value by 1. */
	DECREMENT,			/* Decrease menu value by 1. */
	SET_NEW,			/* Set UI value to menu value. */
	RESTORE_ORIGINAL	/* Restore menu value to UI value. */
} VALUE_UPDATEMODE;

static void _setRTC (st_DATETIMEMENU *);
static void _hilitePreNext(st_FIELD *,MENUACTION,int *,int);
static void _updateValue(int *,int *,int,int,VALUE_UPDATEMODE);
static void _updateDateTime(HMENU, VALUE_UPDATEMODE);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(MENU__createDateTimeMenu, ".datetime_code")
///
/// Function creates the date time setup menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createDateTimeMenu(HMENU menu ) 
{
	st_MENUTMPLT * 		pTmplt;
	st_FIELD *			pFld;
	st_DATETIMEMENU *	pDT;
	//char 				month[4];
	char 				day[3];
	char 				year[5];
	char 				hour[3];
	char  				minute[3];
	
	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pDT  = (st_DATETIMEMENU*)&pTmplt->share; 
	
	/* Create date/time string. -----------------------------------------------*/
	pFld = &pTmplt->fld[1];	
	//GEN_int2ASCII(pDT->month, month, TRUE, 2);
	//pFld->dptr = (ULONG)month;
	pFld->dptr   = (ULONG)text_month_jan+3*(pDT->month-1);
	
	pFld++;	
	GEN_int2ASCII(pDT->day, day, TRUE, 2);
	pFld->dptr = (ULONG)day;

	pFld++;
	GEN_int2ASCII(pDT->year, year, TRUE, 4);
	pFld->dptr = (ULONG)year;
	
	pFld++;
	GEN_int2ASCII(pDT->hour, hour, TRUE, 2);
	pFld->dptr = (ULONG)hour;

	pFld++;
	GEN_int2ASCII(pDT->minute, minute, TRUE, 2);
	pFld->dptr = (ULONG)minute;

	pFld++;
	pFld->dptr = (pDT->am)? (ULONG)text_time_am : (ULONG)text_time_pm;

	/* Create the generic part. -----------------------------------------------*/
	MENU__create(menu);
	
	/* Highlight selected item. -----------------------------------------------*/
	pFld = &pTmplt->fld[1] + pDT->actvItem - 1;
	LCD_expandRect(&pFld->rc, 1, 1, 1, 0);
	LCD_invRect(&pFld->rc);
	LCD_shrinkRect(&pFld->rc, 1, 1, 1, 0);
}


#pragma CODE_SECTION(MENU__setDateTime, ".datetime_code")
///
/// Function serves as the date time menu action handle.
///
/// @param menu
///			Menu handle.
/// @param actID
///			menu action ID.
///
void MENU__setDateTime( HMENU menu, MENUACTION actID) 
{
	st_MENUTMPLT *		pTmplt;
	st_DATETIMEMENU *	pDT;

	/* Load display pattern template. ----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	pDT  = (st_DATETIMEMENU*)&pTmplt->share;
	
	switch ( actID ) 
	{
		case MENU_2NEXT:			
			_updateDateTime(menu, DECREMENT);
			break;
			
		case MENU_2PREV:
			_updateDateTime(menu, INCREMENT);
			break;	
		
		case MENU_SELECT:
			_hilitePreNext(&pTmplt->fld[1], MENU_2NEXT, &pDT->actvItem, 6);
			break;
			
		default:
			// Invalid action, simply return.
			return;	
	}		
}

#pragma CODE_SECTION(_updateDateTime, ".datetime_code")
// Function updates the date/time value.
static void _updateDateTime(HMENU menu, VALUE_UPDATEMODE eMode)
{
	ULONG				dptr;
	st_FIELD *			pFld = &MENU_regist[menu].tmplt.fld[1];
	int *				pValue;
	char 				string[5];
	int					decimalBits;
	st_DATETIMEMENU * 	pDT = (st_DATETIMEMENU *)&MENU_regist[menu].tmplt.share;
	
	int			max[6] = {	12, 	// Month
							31,		// Day
							2100, 	// Year
							12,		// Hour
							59,		// Minute
							1		// AM/PM
						};
								
	int			min[6] = {	1, 		// Month
							1,		// Day
							2000, 	// Year
							1,		// Hour, there is no 0:xx if using 12 hr, so start with 1
							0,		// Minute
							0		// AM/PM
						};
	
	int			monthday[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	
	/* Check to set up value boundary. */
	switch(pDT->actvItem)
	{	
		case 1:	// Month
			pValue = &pDT->month;
			decimalBits = 2;
			break;
		
		case 2:	// Day
			pValue = &pDT->day;
			decimalBits = 2;
			break;
			
		case 3:	// Year
			pValue = &pDT->year;
			decimalBits = 4;
			break;
			
		case 4:	// Hour
			pValue = &pDT->hour;	
			decimalBits = 2;
			break;
			
		case 5:	// Minute
			pValue = &pDT->minute;
			decimalBits = 2;
			break;
			
		case 6:	// AM/PM
		{
			st_FIELD * pf;
			pf = pFld + 5;
			pDT->am ^= 1;
			LCD_expandRect(&pf->rc, 1, 1, 1, 0);
			LCD_setPen(NULL);
			LCD_setBrush(NULL);
			LCD_drawRect(&pf->rc);
			pf->dptr = (pDT->am)?(ULONG)text_time_am : (ULONG)text_time_pm;
			LCD_printFld(pf, NULL);
			LCD_invRect(&pf->rc);	
			LCD_shrinkRect(&pf->rc, 1, 1, 1, 0);
			_setRTC(pDT);
			return;
		}
	}
	
	_updateValue(	pValue, 
					pValue,
					max[pDT->actvItem-1],
					min[pDT->actvItem-1],
					eMode );

	/* Reset maximum day per to current active year and month. */
	if(pDT->actvItem == 2)
	{
		/* Day is active. */
		if(pDT->year & 0x03) monthday[1] = 28;
		else monthday[1] = 29;

		if(pDT->day > monthday[pDT->month - 1])
		{
			pDT->day = monthday[pDT->month - 1];
		}	
	}
	
	else if( (pDT->actvItem == 1) ||(pDT->actvItem == 3) )
	{
		/* Month/Year is active. */	
		if(pDT->year & 0x03) monthday[1] = 28;		
		else monthday[1] = 29;

		if(pDT->day > monthday[pDT->month - 1])
		{
			st_FIELD * pf;
			pDT->day = monthday[pDT->month - 1];
		
			/* Update day display. */
			GEN_int2ASCII(pDT->day, string, TRUE, 2);			
			pf = pFld + 1;	
			LCD_expandRect(&pf->rc, 1, 1, 1, 0);
			LCD_setPen(NULL);
			LCD_setBrush(NULL);
			LCD_drawRect(&pf->rc);
			pf->dptr = (ULONG)string;		
			LCD_printFld(pf, NULL);
			LCD_invRect(&pf->rc);	
			LCD_shrinkRect(&pf->rc, 1, 1, 1, 0);			
		}
	}

	/* Update menu display. */
	if(pDT->actvItem == 1)
	{
		dptr = (ULONG)text_month_jan+3*(pDT->month-1);
	}
	else
	{
		GEN_int2ASCII(*pValue, string, TRUE, decimalBits);
		dptr = (ULONG)string;
	}

	pFld += pDT->actvItem-1;	
	
	LCD_expandRect(&pFld->rc, 1, 1, 1, 0);
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	pFld->dptr = dptr;		
	LCD_printFld(pFld, NULL);
	LCD_invRect(&pFld->rc);	
	LCD_shrinkRect(&pFld->rc, 1, 1, 1, 0);
	_setRTC(pDT);	
}


#pragma CODE_SECTION(_hilitePreNext, ".datetime_code")
// Function highlights the previous/next menu item.
static void _hilitePreNext( st_FIELD * 	pStartFld,
							MENUACTION 	actID,
							int *		pActvItem,
							int			maxItem) 
{
	st_FIELD *		pFld;

	/* Locate the active field and dehighlight it. */	
	pFld = pStartFld + (*pActvItem) - 1;
	LCD_expandRect(&pFld->rc, 1, 1, 1, 0);
	LCD_invRect(&pFld->rc);
	LCD_shrinkRect(&pFld->rc, 1, 1, 1, 0);

	if( actID == MENU_2NEXT ) 
	{		
		if(*pActvItem == maxItem) *pActvItem = 1;
		else	*pActvItem = *pActvItem + 1;
	}			
	else 
	{			
		if(*pActvItem == 1) *pActvItem = maxItem;
		else	*pActvItem = *pActvItem - 1;
	}	
	
	/* Highlight the active item. */
	pFld = pStartFld + (*pActvItem) - 1;
	LCD_expandRect(&pFld->rc, 1, 1, 1, 0);
	LCD_invRect(&pFld->rc);
	LCD_shrinkRect(&pFld->rc, 1, 1, 1, 0);
}

#pragma CODE_SECTION(_updateValue, ".datetime_code")
// Function updates value per to specified mode.
static void _updateValue( 	int * 				pUIvalue, 
							int * 				pMENUvalue,
							int 				max,
							int					min, 
							VALUE_UPDATEMODE 	eMode ) 
{
	switch( eMode ) 
	{		
		case DECREMENT:
			if(*pMENUvalue <= min)	*pMENUvalue = max;
			else					*pMENUvalue = *pMENUvalue - 1;
			break;
		
		case INCREMENT:
			if(*pMENUvalue >= max)	*pMENUvalue = min;
			else					*pMENUvalue = *pMENUvalue + 1;
			break;

		case SET_NEW:
			*pUIvalue = *pMENUvalue;
			break;
			
		case RESTORE_ORIGINAL:
			*pMENUvalue = *pUIvalue;	
			break;
	}
}

//#pragma CODE_SECTION(_setRTC, ".datetime_code")
#pragma CODE_SECTION(_setRTC, ".sram1_resident")
// Function resets the RTC chip.
static void _setRTC ( st_DATETIMEMENU * pDateTime )
{
	st_TIME			t;
	
	/* Set RTC chip. */
	t.Minute = RTC_INT2BCD(pDateTime->minute);

	if(pDateTime->am == 0)
	{	
		if ( pDateTime->hour == 12 )
			t.Hour = RTC_INT2BCD(pDateTime->hour);// 12PM is still 12:00 in 24 hr
		else
			t.Hour = RTC_INT2BCD(pDateTime->hour + 12);
	}
	else
	{	
		// 12AM is 00:00 in 24 hr
		if ( pDateTime->hour == 12 )
			t.Hour = RTC_INT2BCD( 0 );
		else
			t.Hour = RTC_INT2BCD(pDateTime->hour);
	}
	
	t.Day   = RTC_INT2BCD(pDateTime->day);
	t.Month = RTC_INT2BCD(pDateTime->month);
	t.Year  = RTC_INT2BCD(pDateTime->year%100);
	
	RTC_setTime(&t);
	
	/* Push message to update status bar clock. */
	mMSG_send(sysMsgQ, SYS_MSG_ID, SRTC_UPDT, DONTCARE, SYS_FOREVER);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
