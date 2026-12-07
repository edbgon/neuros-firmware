/*****************************************************************************
                           C   M O D U L E   F I L E

    Copyright (c) 2003 Neuros Audio LLC, All rights reserved.

******************************************************************************/

/// @file
///
/// This module provides system assert support functions.
///
/// <B>REVISION</B>
/// @li 10/01/2003 M.GAO	<br>
///     Initial creation.
///

/*-- HEADER FILE INCLUDES ---------------------------------------------------*/
#include "sys_hardware.h"
#include "sys_assert.h"
#include "sys_main.h"
#include "../keyboard/keyboard.h"
#include "../menu/menu.h"
#include "../lcd/lcd.h"
#include "../basicboot/bootmode.h"

/*-- LOCAL DEFINITIONS ------------------------------------------------------*/
static void _hexErrCode(char *, unsigned int);
static void _bail(void);

/*-- STATIC DATA ------------------------------------------------------------*/

/*-- GLOBAL DATA ------------------------------------------------------------*/
TSK_Stat statbuf;
int g_ERROR = 0;
static char errCode[2];

/*-- FUNCTIONS --------------------------------------------------------------*/
#pragma CODE_SECTION(SYS_assert, ".sram0_resident")
///
/// Function asserts the given condition and reports error code if condition
/// becomes false.
///
/// @param cond
///			asserted condition.
/// @param err
////		error code.
/// 
void SYS_assert( unsigned int cond, unsigned int err )
{	
	if(!cond) SYS_die(err);
}

#pragma CODE_SECTION(SYS_die, ".sram0_resident")
///
/// Function halts the system and reports the error code.
///
/// @param err
///		error code.
///
void SYS_die( unsigned int err )
{
	HWI_disable();
	g_ERROR = err;
	DROM_SWITCH(0);
	HWI_disable();
	// Set to use internal safe stack.
	asm(" stm #0456H, SP");
	asm(" nop");
	asm(" nop");
	asm(" nop");
	
	// Reinitialize the menu interface.
	GEN_load(MSGBOX_CODE);
	GEN_reinit(LCD_OBJ);
	LCD_setPen(NULL);
	LCD_setBrush(NULL);
	LCD_setFont(FONT_MAIN14);
	if(0 == g_ERROR) LCD_power(LCD_POWER_ON, 22);
	mMENU_init();
	
	// Print out the error code.
	_hexErrCode(errCode, g_ERROR);
	
	MENU_buf[0] = DP_MSGBOX;
	MENU_buf[1] =(g_ERROR == 0)? MSGBX_ASSERTHW:MSGBX_ASSERT;
   	GEN_writeXdata((ULONG)text_assert, (USHORT*)errCode, 2);
   	mMENU_create((void*)&MENU_buf[0]);
   	LCD_refreshAll();   		
	_bail();
}

#pragma CODE_SECTION(SYS_initStack, ".sram0_resident")
///
/// Function clears the task stack to support BIOS stack status.
///
/// @param stk
///			Task stack pointer.
/// @param len
///			Stack length in words.
///
void SYS_initStack( int * stk, int len )
{
	while(len--) *stk++ = 0xBEEF;
}

#pragma CODE_SECTION(_hexErrCode, ".sram0_resident")
// Function creates the hex error code.
static void _hexErrCode(char * str, unsigned int err)
{
	unsigned short n, odd, ii;
	odd = 0;
	for( ii = 0; ii < 16; ii += 4 )
	{
		odd ^= 1;
		if(odd)	*str = 0;
		else	*str <<= 8;
		
		n = err>>(12-ii);
		n &= 0x0f;
		*str |= (n > 9)? n-10+'A':n+'0';
		
		if(!odd) str++;
	}
}

#pragma CODE_SECTION(_bail, ".sram0_resident")
// Function bails out and restarts system.
static void _bail(void)
{
	int counter = 100;
	while(1)
	{
		if( KBD_isKeyDown(KPLAY) == FALSE ) counter = 100;
		SYS_delayMicrosecond(20000);
		if(--counter == 0)
		{
			int * p = (int*) 0xFFFE;
			*p++ = MW_LAUNCH;							
			*p   = BOOT_MAIN;
			GEN_reboot();	
		}
	}
}

/*****************************************************************************
				Neuros Audio LLC. Confidential Proprietary
 *****************************************************************************/
