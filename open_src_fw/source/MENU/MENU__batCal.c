/*****************************************************************************
                           C   M O D U L E   F I L E

    bobris branch: Xtra Gear > Battery Cal.

******************************************************************************/

/// @file
///
/// Two-point battery voltage calibration. Shows the 2.23 reading ("Raw
/// reading", ~8 s average) and the voltage to save for it ("Battery is");
/// Up/Down set the latter in 0.01 V steps to match a multimeter and Select
/// saves the pair as a calibration point. The first point goes to slot 1; a
/// second one at least 0.15 V away fills slot 2, after that the nearer
/// point is replaced. BAT_correct (BAT_main.c) draws a straight line through
/// the two points (with one point, a ratio through zero), used for every
/// reading: icon levels, Voltage, Percent, low battery. Below 2.00 V the
/// value shows "Reset": Select then clears both points. Back leaves without
/// saving.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_main.h"
#include "../battery/battery.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
extern st_BATTERY	BatteryData;
extern int			BAT_rawSmooth;		// BAT_main.c: averaged reading before calibration
extern int			BAT_smoothVoltage;	// BAT_main.c: averaged calibrated reading
extern int			MENU_batShownPct;	// MENU_statusBar.c
extern void			calPts0(void);		// tmplt_player.inc texts
extern void			calPts1(void);
extern void			calPts2(void);
extern void			calReset(void);

#define CAL_FLD_RAW		2
#define CAL_FLD_VALUE	4
#define CAL_FLD_STATUS	5
#define CAL_CV_MIN		200		// 2.00 V; one step below shows "Reset"
#define CAL_CV_MAX		500
#define CAL_MIN_GAP		614		// 0.15 V (V * 4096) between the two points

/*-- STATIC DATA ------------------------------------------------------------*/
static char				calRead[8];		// "6.18 V"
static char				calActual[8];	// "4.05 V"
static unsigned short	calCv;			// value being set, centivolts (CAL_CV_MIN-1 = reset)

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_calCv2str, ".menu_code")
static void _calCv2str(unsigned short cv, char * s)
{
	s[0] = '0' + cv/100;
	s[1] = '.';
	s[2] = '0' + (cv/10)%10;
	s[3] = '0' + cv%10;
	s[4] = ' ';
	s[5] = 'V';
	s[6] = 0;
}

#pragma CODE_SECTION(_calToCv, ".menu_code")
// V * 4096 -> centivolts, 0..999.
static unsigned short _calToCv(int v)
{
	unsigned long n;
	if(v <= 0) return 0;
	n = ((unsigned long)v * 100L + 2048L) / 4096L;
	return (n > 999)? 999 : (unsigned short)n;
}

#pragma CODE_SECTION(_calPoints, ".menu_code")
static unsigned short _calPoints(void)
{
	return (unsigned short)((sysParam.calRaw1 > 0) + (sysParam.calRaw2 > 0));
}

#pragma CODE_SECTION(_calFill, ".menu_code")
// Set the three changing fields' text.
static void _calFill(st_MENUTMPLT * pTmplt)
{
	unsigned short n = _calPoints();
	_calCv2str(_calToCv(BAT_rawSmooth), calRead);
	pTmplt->fld[CAL_FLD_RAW].dptr = (ULONG)calRead;
	if(calCv < CAL_CV_MIN) pTmplt->fld[CAL_FLD_VALUE].dptr = (ULONG)calReset;
	else
	{
		_calCv2str(calCv, calActual);
		pTmplt->fld[CAL_FLD_VALUE].dptr = (ULONG)calActual;
	}
	pTmplt->fld[CAL_FLD_STATUS].dptr = (0 == n)? (ULONG)calPts0 :
									   (1 == n)? (ULONG)calPts1 : (ULONG)calPts2;
}

#pragma CODE_SECTION(_calRedraw, ".menu_code")
static void _calRedraw(st_FIELD * pFld)
{
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_drawRect(&pFld->rc);
	LCD_printFld(pFld, NULL);
}

#pragma CODE_SECTION(MENU__createBatCalMenu, ".menu_code")
void MENU__createBatCalMenu(HMENU menu) 
{
	st_MENUTMPLT * 	pTmplt = &MENU_regist[menu].tmplt;

	calCv = _calToCv(BAT_smoothVoltage);
	if(calCv < CAL_CV_MIN) calCv = CAL_CV_MIN;
	if(calCv > CAL_CV_MAX) calCv = CAL_CV_MAX;
	_calFill(pTmplt);
	MENU__create(menu);
}

#pragma CODE_SECTION(_calSave, ".menu_code")
// Save calCv against the current averaged raw reading as a point.
static void _calSave(void)
{
	int		raw = BAT_rawSmooth;
	int		t;
	BOOL	p1 = (sysParam.calRaw1 > 0), p2 = (sysParam.calRaw2 > 0);
	int		slot;
	
	if(calCv < CAL_CV_MIN)
	{
		sysParam.calRaw1 = sysParam.calTrue1 = 0;
		sysParam.calRaw2 = sysParam.calTrue2 = 0;
	}
	else
	{
		if(raw <= 0) return;
		t = (int)(((long)calCv * 4096L + 50L) / 100L);
		if(!p1 && !p2) slot = 1;
		else if(p1 && !p2)
			slot = ((t - sysParam.calTrue1 >= CAL_MIN_GAP)||(sysParam.calTrue1 - t >= CAL_MIN_GAP))? 2 : 1;
		else if(!p1 && p2)
			slot = ((t - sysParam.calTrue2 >= CAL_MIN_GAP)||(sysParam.calTrue2 - t >= CAL_MIN_GAP))? 1 : 2;
		else
		{
			// Both set: replace the one nearer to the new value.
			int d1 = t - sysParam.calTrue1, d2 = t - sysParam.calTrue2;
			if(d1 < 0) d1 = -d1;
			if(d2 < 0) d2 = -d2;
			slot = (d1 <= d2)? 1 : 2;
		}
		if(1 == slot) { sysParam.calRaw1 = raw; sysParam.calTrue1 = t; }
		else          { sysParam.calRaw2 = raw; sysParam.calTrue2 = t; }
	}
	SYS_saveParams();
	BAT_calChanged();
	MENU_batShownPct = -1;
}

#pragma CODE_SECTION(MENU__batCalAction, ".menu_code")
void MENU__batCalAction( HMENU menu, MENUACTION actID) 
{
	st_MENUTMPLT *	pTmplt = &MENU_regist[menu].tmplt;

	switch ( actID ) 
	{
		case MENU_2PREV:
			if(calCv < CAL_CV_MAX) calCv++;
			break;
		case MENU_2NEXT:
			if(calCv >= CAL_CV_MIN) calCv--;	// down to CAL_CV_MIN-1 = Reset
			break;
		case MENU_SELECT:
			_calSave();
			return;
		default:
			return;	
	}
	
	_calFill(pTmplt);
	_calRedraw(&pTmplt->fld[CAL_FLD_VALUE]);
	_calRedraw(&pTmplt->fld[CAL_FLD_RAW]);
	_calRedraw(&pTmplt->fld[CAL_FLD_STATUS]);
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
