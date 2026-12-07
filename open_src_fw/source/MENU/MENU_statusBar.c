/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the status bar.
///
/// <B>REVISION</B>
/// @li 10/26/2003 M.GAO	<br>
///     Initial creation.
/// @li 01/29/2004 M.GAO	<br>
///		Added battery voltage display hidden feature.
/// @li 02/12/2004 M.GAO	<br>
///		Sleep timer display support.
/// @li 06/09/2004 M.GAO	<br>
///		Boundary fix for memory bar display.
/// @li 07/22/2004 M.GAO
///		Added support to do the charging animation.
///
/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "menu.h"
#include "menu_assert.h"
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../system/sys_hiddenfeature.h"
#include "../audio/audio.h"
#include "../battery/battery.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
/* Status bar delimiter line. */
#define STBAR_DLMT_BRUSHCLR	3
#define STBAR_DLMT_PENCLR	3
#define STBAR_DLMT_LEFTx 	0
#define STBAR_DLMT_LEFTy 	114
#define STBAR_DLMT_RIGHTx 	127
#define STBAR_DLMT_RIGHTy 	115

/* Memory bar constant definitions. */
#define MEMBAR_ULx			18
#define MEMBAR_ULy			120
#define MEMBAR_BRx			69
#define MEMBAR_BRy			125

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
extern st_BATTERY BatteryData;
extern int BAT_smoothVoltage;		// bobris: BAT_main.c
extern int BAT_slowVoltage;			// bobris: BAT_main.c
int MENU_batShownPct = -1;			// bobris: percent on screen (-1: take the next value)
#define batShownPct MENU_batShownPct

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(_batPercent, ".menu_code")
// bobris: rough charge left from the battery voltage (V * 4096), by points
// on a typical discharge curve: one Li-ion cell (hard disk backpacks, as
// BAT_main picks) or two NiMH cells. Linear between the points.
static const int batLiion[6][2] = { {16794, 100}, {16179, 75}, {15770, 50},
									{15442, 25},  {15073, 10}, {14746, 0} };
static const int batNimh[6][2]  = { {11059, 100}, {10363, 75}, {9994, 50},
									{9667, 25},   {8970, 5},   {8602, 0} };
static unsigned short _batPercent(int v)
{
	const int (*t)[2] = SYS_isHDDpresent()? batLiion : batNimh;
	unsigned short ii;
	if(v >= t[0][0]) return 100;
	for(ii = 1; ii < 6; ii++)
	{
		if(v >= t[ii][0])
		{
			long dv = (long)(v - t[ii][0]) * (t[ii-1][1] - t[ii][1]);
			return (unsigned short)(t[ii][1] + dv / (t[ii-1][0] - t[ii][0]));
		}
	}
	return 0;
}

#pragma CODE_SECTION(MENU_statusBar, ".menu_code")
///
/// Function manages the status bar. Status bar does not belong to any MENU, 
/// since this bar will present all the time.
///
/// If there is over-lapped display on status bar, we'll leave the active
/// MENU to handle it.
///
/// @param eID
///			Status bar action ID.
/// @param data
///			Status bar action support data.
///
void MENU_statusBar( STBAR_ACTION eID, USHORT data ) 
{
	static USHORT	counter = 0;
	st_RECT			rect;
	st_BRUSH		brush;
	st_FIELD		fld;
	ULONG			status[2] = {	(ULONG)graf_icon_status1,
									(ULONG)graf_icon_status2 };
	if( SYS_isBatteryAnimation() )
	{
		if(eID == STBAR_BATTERY)
		{
			// Code to do full screeen battery animation.
			ULONG batteryIcon[4] ={ (ULONG)graf_icon_anim_batteryNull,
									(ULONG)graf_icon_anim_batteryLevel1,
									(ULONG)graf_icon_anim_batteryLevel2,
									(ULONG)graf_icon_anim_batteryFull};
			
			/* Clear previous display. */
			fld.rc.ul.x = 0;
			fld.rc.ul.y = 0;
			fld.rc.br.x = 127;
			fld.rc.br.y = 127;	
				
			LCD_setBrush(NULL);
			LCD_setPen(NULL);
			LCD_drawRect(&fld.rc);
			
			if(0x1234 == data)
			{
				char strVoltage[8];
				
				fld.rc.ul.x = 15;
				fld.rc.ul.y = 30;	
				fld.dptr = (ULONG)graf_icon_anim_batteryClear;
				fld.attr = 0;
				LCD_printFld(&fld, NULL);
					
				fld.rc.ul.x = 55;
				fld.rc.ul.y = 70;		
				fld.rc.br.x = 90;
				fld.rc.br.y = 90;	
					
				// Display voltage.			
				fld.txtattr = ALIGN_LEFT | WRAP_OFF | ALIGN_VCENT | TXT_ATTR_PARTDSP;
				fld.attr = FLD_ATTR_TXTFLD | FONT_BR17;		
				fld.dptr = (ULONG)strVoltage;
				GEN_int2ASCII((ULONG)BatteryData.CurVoltage*100/4096, strVoltage, FALSE, 0);
			}
			else
			{					
				fld.rc.ul.x = 15;
				fld.rc.ul.y = 30;						
		
				if(DONTCARE == data)
				{
					//LCD_setPen(NULL);
					//LCD_setBrush(NULL);
					//LCD_drawRect(&fld.rc);
					fld.dptr = (ULONG)graf_icon_anim_batteryClear;
					fld.attr = 0;
				}
				else
				{
					data = (data>3)? 3: data;
					fld.dptr = batteryIcon[data];
					fld.attr = 0;					
				}
			}				
			LCD_printFld(&fld, NULL);		
			mMSG_send(lcdMsgQ, LCD_MSG_ID, 0x0000, 0x7F7F, 0);
		}
		return;
	}


	switch ( eID ) 
	{	
	case STBAR_CREATE: /* Create the status bar frame work. */		
		rect.ul.x = STBAR_DLMT_LEFTx;		
		rect.ul.y = STBAR_DLMT_LEFTy;		
		rect.br.x = STBAR_DLMT_RIGHTx;		
		rect.br.y = 127;		
		LCD_setBrush(NULL);
		LCD_drawRect(&rect);
		
		/* Draw delimiter line. */
		rect.ul.x = STBAR_DLMT_LEFTx;		
		rect.ul.y = STBAR_DLMT_LEFTy;		
		rect.br.x = STBAR_DLMT_RIGHTx;		
		rect.br.y = STBAR_DLMT_RIGHTy;
		brush.clr = STBAR_DLMT_BRUSHCLR;
		LCD_setBrush(&brush);
		LCD_drawRect(&rect);
		
		/* Display MEM. */		
		fld.txtattr = ALIGN_LEFT | WRAP_OFF | ALIGN_VCENT | TXT_ATTR_PARTDSP;		
		fld.attr = FLD_ATTR_TXTFLD | FONT_MODE6;				
		fld.rc.ul.x = 0;		
		fld.rc.ul.y = 121;		
		fld.rc.br.x = 18;		
		fld.rc.br.y = 127;		
		fld.dptr = (ULONG)text_mem;	
		LCD_printFld(&fld, NULL);
		
		// Draw full membar.
		/* Draw memory bar envelope. */		
		//rect.ul.x = MEMBAR_ULx;
		//rect.ul.y = MEMBAR_ULy;
		//rect.br.x = MEMBAR_BRx;
		rect.ul.x = MEMBAR_ULx-2;
		rect.ul.y = MEMBAR_ULy-3;
		rect.br.x = MEMBAR_BRx+2;
		rect.br.y = MEMBAR_BRy;
		LCD_setFrame(&rect);
		LCD_loadGraph(&rect.ul, (ULONG)graf_icon_membar);

		return;
		
	case STBAR_MEMORY: /* Memory bar control. */		
	{
		// data contains the memory percentage in a format of XXYY.
		// XX: memory percentage after potential sync.
		// YY: current memory percentage.
		MENU_assert(((data>>8)&0x0ff)<=100, MENU_STATUSBAR);
		MENU_assert((data&0x0ff)<=100, MENU_STATUSBAR2);
		
		/* Draw memory bar envelope. */		
		//rect.ul.x = MEMBAR_ULx;
		//rect.ul.y = MEMBAR_ULy;
		//rect.br.x = MEMBAR_BRx;
		rect.ul.x = MEMBAR_ULx-2;
		rect.ul.y = MEMBAR_ULy-3;
		rect.br.x = MEMBAR_BRx+2;
		rect.br.y = MEMBAR_BRy;
		LCD_setFrame(&rect);
		LCD_loadGraph(&rect.ul, (ULONG)graf_icon_membar);
		
		rect.ul.x = MEMBAR_ULx-2+(MEMBAR_BRx-MEMBAR_ULx-1)*(100-((data>>8)&0x0ff))/100;
		LCD_loadGraph(&rect.ul, (ULONG)graf_icon_memindicator);
		
		rect.ul.y += 4;
		rect.ul.x += 3;
		rect.br.y--;
		rect.br.x-= 4;
		if(rect.ul.x <= rect.br.x )
		{
			LCD_setBrush(NULL);
			LCD_setPen(NULL);
			LCD_drawRect(&rect);
		}
		
		rect.ul.x = MEMBAR_ULx;
		rect.br.x = MEMBAR_ULx+(MEMBAR_BRx-MEMBAR_ULx-1)*(100-(data&0x0ff))/100;
		if(rect.ul.x < rect.br.x )
		{
			st_BRUSH brush;
			brush.clr = 3;
			LCD_setBrush(&brush);
			LCD_setPen(NULL);
			LCD_drawRect(&rect);
		}

		break;
	}
	case STBAR_TIME:	/* Load current time. */
	{
		USHORT  minutes;
		st_TIME Time;
		char    strTime[8];
		
		if(SYS_HF_sleepTimer())
		{
			if(sysParam.sleepCount)
			{
				static int odd = 0;
				odd ^= 1;
				if((0 == odd)&&(0 != data) ) sysParam.sleepCount--;
				minutes = sysParam.sleepCount;
			}
			else
			{
				sysParam.sleepCount = sysParam.sleepTimer;
				mMSG_send(sysMsgQ, TMR_MSG_ID, TSHUTDOWN, DONTCARE, SYS_FOREVER);
			}			
		}
		else
		{
			RTC_readTime(&Time);
			Time.Hour = RTC_BCD2INT(HOUR, Time.Hour);
			if(Time.Hour > 12) Time.Hour -= 12;
			
			// 00:00 in 24 hr is 12:00am in 12 hr
			if ( Time.Hour == 0 ) Time.Hour = 12;
				
			Time.Minute = RTC_BCD2INT(MINUTE, Time.Minute);
			minutes = Time.Hour*60 + Time.Minute;
		}
		GEN_createTimeString(minutes, strTime);
		
		/* Display time string. */		
		fld.txtattr = ALIGN_HCENT | WRAP_OFF | ALIGN_VCENT | TXT_ATTR_PARTDSP;
		fld.attr = FLD_ATTR_TXTFLD | FONT_CLOCK8;		
		fld.rc.ul.x = 70;
		fld.rc.ul.y = 118;
		fld.rc.br.x = 98;
		fld.rc.br.y = 127;	
		fld.dptr = (ULONG)strTime;
	
		/* Clear previous display. */
		LCD_setBrush(NULL);
		LCD_setPen(NULL);
		LCD_drawRect(&fld.rc);
		fld.rc.ul.y = 119;
		if(SYS_HF_sleepTimer()) fld.rc.br.y = 126;
		LCD_printFld(&fld, NULL);
		
		if(SYS_HF_sleepTimer())
		{
			fld.rc.ul.x = 73;
			fld.rc.ul.y = 118;
			fld.rc.br.x = 95;
			fld.rc.br.y = 127;	
			LCD_invRect(&fld.rc);
		}
		break;
	}
	
	case STBAR_MYFI:	/* MyFi icon control. */
	{
		fld.rc.ul.x = 100;
		fld.rc.ul.y = 117;
		fld.rc.br.x = 110;
		fld.rc.br.y = 127;
		fld.dptr = (ULONG)graf_icon_myfi;
		fld.attr = 0;
		LCD_printFld(&fld, NULL);		
		break;
	}
		
	case STBAR_BATTERY: /* Battery icon control. */
	{
		ULONG batteryIcon[4] ={ (ULONG)graf_icon_batteryNull,
								(ULONG)graf_icon_batteryLevel1,
								(ULONG)graf_icon_batteryLevel2,
								(ULONG)graf_icon_batteryFull};
			
		/* Clear previous display. */
		fld.rc.ul.x = 110;
		fld.rc.ul.y = 118;
		fld.rc.br.x = 127;
		fld.rc.br.y = 127;	
	
		LCD_setBrush(NULL);
		LCD_setPen(NULL);
		LCD_drawRect(&fld.rc);
			
		if(0x1234 == data)
		{
			char strVoltage[8];
				
			// Display voltage.			
			fld.txtattr = ALIGN_RIGHT | WRAP_OFF | ALIGN_VCENT | TXT_ATTR_PARTDSP;
			fld.attr = FLD_ATTR_TXTFLD | FONT_CLOCK8;		
			fld.dptr = (ULONG)strVoltage;
			GEN_int2ASCII((ULONG)BatteryData.CurVoltage*100/4096, strVoltage, FALSE, 0);
			LCD_printFld(&fld, NULL);
			break;
		}
		if(BAT_TEXT_UPDT == data)
		{
			// bobris: Xtra Gear > Battery: "4.02" volts or "85%" (the
			// area fits 99% at most).
			char			str[8];
			unsigned short	n;
			fld.txtattr = ALIGN_RIGHT | WRAP_OFF | ALIGN_VCENT | TXT_ATTR_PARTDSP;
			fld.attr = FLD_ATTR_TXTFLD | FONT_MODE6;
			fld.dptr = (ULONG)str;
			if(3 == sysParam.batDisplay)
			{
				// From the ~30 s average. On battery the charge only goes
				// down, so the shown percent only goes down too; it only
				// goes up again on a clear rise (10+ points: charged, or a
				// new battery / calibration).
				n = _batPercent(BAT_slowVoltage);
				if(n > 99) n = 99;
				if( (batShownPct < 0) || ((int)n < batShownPct) || ((int)n >= batShownPct + 10) )
					batShownPct = n;
				n = (unsigned short)batShownPct;
				if(n >= 10) { str[0] = '0' + n/10; str[1] = '0' + n%10; str[2] = '%'; str[3] = 0; }
				else        { str[0] = '0' + n;    str[1] = '%';        str[2] = 0; }
			}
			else
			{
				n = (unsigned short)((ULONG)BAT_smoothVoltage*100/4096);	// centivolts
				if(n > 999) n = 999;
				str[0] = '0' + n/100;
				str[1] = '.';
				str[2] = '0' + (n/10)%10;
				str[3] = '0' + n%10;
				str[4] = 0;
			}
			LCD_printFld(&fld, NULL);
			break;
		}
			
		fld.rc.ul.x = 114;		

		if(DONTCARE == data)
		{
			//LCD_setPen(NULL);
			//LCD_setBrush(NULL);
			//LCD_drawRect(&fld.rc);
		}
		else
		{
			data = (data>3)? 3: data;
			fld.dptr = batteryIcon[data];
			fld.attr = 0;
			LCD_printFld(&fld, NULL);		
		}
		break;
	}
	case STBAR_SYSBUSY:
		fld.rc.ul.x = 100;		
		fld.rc.ul.y = 117;		
		fld.rc.br.x = 110;		
		fld.rc.br.y = 127;
		counter ^= 1;
		fld.dptr = status[counter];
		fld.attr = 0;
		LCD_printFld(&fld, NULL);		
		break;
		
	case STBAR_SYSIDLE:
		if(SYS_isPlayActive()&&AUDIO_isMyfiActive())
		{
			fld.rc.ul.x = 100;
			fld.rc.ul.y = 117;
			fld.rc.br.x = 110;
			fld.rc.br.y = 127;
			fld.dptr = (ULONG)graf_icon_myfi;
			fld.attr = 0;
			LCD_printFld(&fld, NULL);		
		}
		else
		{
			rect.ul.x = 100;		
			rect.ul.y = 117;		
			rect.br.x = 110;		
			rect.br.y = 127;
			LCD_setPen(NULL);
			LCD_setBrush(NULL);
			LCD_drawRect(&rect);
		}
		break;
	}
	
	mMSG_send(	lcdMsgQ, LCD_MSG_ID, 
				STBAR_DLMT_LEFTx<<8|STBAR_DLMT_LEFTy, 
				STBAR_DLMT_RIGHTx<<8|127, 
				0);
}


/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
