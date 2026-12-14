/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module manages the properties menu.
///
/// <B>REVISION</B>
/// @li 01/02/2004 M.GAO	<br>
///     Initial creation.
/// @li 02/12/2004 M.GAO	<br>
///		Added owner ID display support.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "../system/sys_hardware.h"
#include "../system/sys_main.h"
#include "../system/rtc_inc.h"
#include "menu.h"
#include "menu_assert.h"
#include "../ui/ui.h"
#include "../ear/ear.h"
#include "../generic/eeprom.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
#define hex2ascii(x)  ((x) < 10)? (x) + 48: (x) + 55

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/

/*-- FUNCTIONS --------------------------------------------------------------*/
#ifdef OS_METER
// bobris: test aid (build.py METER=1): the kernel meter (OS_kernel.c) as
// "I45 S20 1-40": a letter or priority, then a two-digit percent of the
// last 5 s. One character a word (as GEN_createSizeString).
extern unsigned int OS_meter[12];
#pragma CODE_SECTION(_meter, ".menu_code")
static void _meter(char *w, const char *tag, const int *idx, int n)
{
	int		i, k = 0, v;

	for(i = 0; i < n; i++)
	{
		v = OS_meter[idx[i]];
		if(v > 99) v = 99;
		if(i) w[k++] = ' ';
		w[k++] = tag[i];
		if(tag[i] >= '1' && tag[i] <= '9') w[k++] = '-';
		w[k++] = '0' + v / 10;
		w[k++] = '0' + v % 10;
	}
	w[k] = 0;
}
#endif

#pragma CODE_SECTION(MENU__createPropertiesMenu, ".menu_code")
///
/// Function creates the properties menu display. 
///
/// @param menu
///			Menu handle.
///
void MENU__createPropertiesMenu(HMENU menu ) 
{
	st_MENUTMPLT * 	pTmplt;
	st_FIELD *		pFld;
	char   			str[16];
	ULONG			freeSpace;
	
	/* Load display pattern template. -----------------------------------------*/
	pTmplt = &MENU_regist[menu].tmplt;
	
	/* Create the generic part. -----------------------------------------------*/
	if(!SYS_isNeurosPro())
	{
		pTmplt->fldNum -= 2;
	}
	
	MENU__create(menu);
	
	// Version.
	pFld = &pTmplt->fld[6];	
	if(SYS_is20HDD())
	{
		char 	strVer[16];
		char *	pC;
		USHORT	ver;

		ver = (RTC__spi(RTC_SPIRD, SPI_VERSION_MAJOR + PSOCBATRD)<<8)&0x0ff00;
		ver |= (RTC__spi(RTC_SPIRD, SPI_VERSION_MINOR + PSOCBATRD)&0x0ff);
		
		GEN_readXstr((ULONG)text_OSversion, (USHORT*)strVer, 16);
		pC = strVer + strlen(strVer);
		*pC++ = ('.'<<8)|(hex2ascii((ver>>12)&0x0f));
		*pC++ = ((hex2ascii((ver>>8)&0x0f))<<8)|(hex2ascii((ver>>4)&0x0f));
		*pC++ = (hex2ascii(ver&0x0f))<<8;
		*pC = 0;
		
		pFld->dptr = (ULONG)strVer;
	}
	else pFld->dptr = (ULONG)text_OSversion;
	LCD_printFld(pFld, NULL);
	
	// Mem. free
	freeSpace = FAT_freeSpace(SYS_isHDDpresent()?DISK_C: DISK_D);
	pFld = &pTmplt->fld[2];
	GEN_createSizeString(freeSpace, str);
	pFld->dptr = (ULONG)str;
	LCD_printFld(pFld, NULL);
	
	// Mem. pending
	pFld = &pTmplt->fld[4];
	GEN_createSizeString(sysParam.memSync + freeSpace, str);
	pFld->dptr = (ULONG)str;
	LCD_printFld(pFld, NULL);
	
#ifdef OS_METER
	{
		// I idle, S sound SWIs/interrupts, 1..7 tasks of that priority
		// (7 decoder, 6 disk/system, 5 keys, 4 UI, 3 screen, 2 UI busy, 1 cache)
		static const int a[3] = { 0, 1, 2 }, b[3] = { 8, 7, 6 }, c[3] = { 5, 4, 3 };
		char m1[16], m2[16], m3[16];

		_meter(m1, "IS1", a, 3); pFld = &pTmplt->fld[2]; pFld->dptr = (ULONG)m1; LCD_printFld(pFld, NULL);
		_meter(m2, "765", b, 3); pFld = &pTmplt->fld[4]; pFld->dptr = (ULONG)m2; LCD_printFld(pFld, NULL);
		_meter(m3, "432", c, 3); pFld = &pTmplt->fld[6]; pFld->dptr = (ULONG)m3; LCD_printFld(pFld, NULL);
	}
#endif
	if(SYS_isNeurosPro())
	{
		unsigned short owner[6];
		
		// Display owner name.
		pFld = &pTmplt->fld[10];
		
		GEN_eepromRead(OWNER_NAME, 10, (int *)owner);
		owner[5] = 0;
		pFld->dptr = (ULONG)owner;
		LCD_printFld(pFld, NULL);
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
